#include "ipc/FrameRingBuffer.hpp"
#include "ipc/SharedMemory.hpp"

#include "utils/FileDescriptor.hpp"

#include <atomic>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <limits>
#include <mutex>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace HyprLarp::IPC {
namespace {

constexpr std::uint32_t RING_BUFFER_SLOTS = 16;
constexpr std::size_t HEADER_BYTES = 4096;
constexpr auto MAX_SEQUENCE = std::numeric_limits<std::uint64_t>::max() / 2;

// Keep the original wire layout. The unused reader count remains reserved;
// kernel byte-range locks protect copies and are released if a process dies.
struct alignas(64) FrameSlot {
    std::atomic<std::uint64_t> sequence;
    std::atomic<std::uint32_t> readerCount;
    std::uint32_t padding[13];
};

struct alignas(64) ControlHeader {
    std::uint32_t width, height, stride, slots;
    std::atomic<std::uint64_t> latest;
    std::atomic<std::uint32_t> writeSlot;
    std::atomic<bool> initialized;
    std::uint32_t padding[2];
    FrameSlot metadata[RING_BUFFER_SLOTS];
};

static_assert(std::atomic<std::uint64_t>::is_always_lock_free);
static_assert(std::atomic<std::uint32_t>::is_always_lock_free);
static_assert(std::atomic<bool>::is_always_lock_free);
static_assert(offsetof(ControlHeader, metadata) == 64 && sizeof(FrameSlot) == 64);
static_assert(sizeof(ControlHeader) <= HEADER_BYTES);

struct Dimensions {
    std::uint32_t stride = 0;
    std::size_t frameSize = 0;
    std::size_t mappingSize = 0;
};

Dimensions dimensions(std::uint32_t width, std::uint32_t height) {
    if (width == 0 || height == 0 || width > std::numeric_limits<int>::max() ||
        height > std::numeric_limits<int>::max() ||
        width > std::numeric_limits<std::uint32_t>::max() / 4)
        return {};
    const auto stride = width * 4;
    if (height >
        (std::numeric_limits<std::size_t>::max() - HEADER_BYTES) / RING_BUFFER_SLOTS / stride)
        return {};
    const auto frameSize = static_cast<std::size_t>(stride) * height;
    const auto mappingSize = HEADER_BYTES + frameSize * RING_BUFFER_SLOTS;
    if (mappingSize > static_cast<std::uintmax_t>(std::numeric_limits<off_t>::max()))
        return {};
    return {stride, frameSize, mappingSize};
}

struct TemporaryName {
    char path[sizeof("/dev/shm/.hyprlarp-ring-XXXXXX")] = "/dev/shm/.hyprlarp-ring-XXXXXX";
    bool exists = false;
    ~TemporaryName() {
        if (exists)
            unlink(path);
    }
};

class SlotLock {
  public:
    SlotLock(int fd, std::uint32_t slot, bool write) : fd_(fd) {
        range_.l_type = write ? F_WRLCK : F_RDLCK;
        range_.l_whence = SEEK_SET;
        range_.l_start = offsetof(ControlHeader, metadata) + slot * sizeof(FrameSlot);
        range_.l_len = 1;
        locked_ = set(write ? F_OFD_SETLKW : F_OFD_SETLK);
    }

    ~SlotLock() {
        if (locked_) {
            range_.l_type = F_UNLCK;
            set(F_OFD_SETLK);
        }
    }

    explicit operator bool() const noexcept {
        return locked_;
    }

  private:
    bool set(int command) {
        int result;
        do {
            result = fcntl(fd_, command, &range_);
        } while (result == -1 && errno == EINTR);
        return result == 0;
    }

    int fd_;
    struct flock range_{};
    bool locked_ = false;
};

} // namespace

struct FrameRingBuffer::Mapping {
    Utils::FileDescriptor fd;
    std::string path;
    SharedMemoryMapping region;
    std::size_t size = 0;
    std::size_t bytesPerFrame = 0;
    int width = 0;
    int height = 0;
    struct stat identity{};
    bool owner = false;
    // Locks on the same open file description don't conflict with one another.
    std::mutex localAccess;

    ~Mapping() {
        if (owner) {
            struct stat current{};
            if (lstat(path.c_str(), &current) == 0 && current.st_dev == identity.st_dev &&
                current.st_ino == identity.st_ino)
                unlink(path.c_str());
        }
    }

    ControlHeader* header() const {
        return static_cast<ControlHeader*>(region.data());
    }
    std::uint8_t* slot(std::uint32_t index) const {
        return static_cast<std::uint8_t*>(region.data()) + HEADER_BYTES + index * bytesPerFrame;
    }
};

FrameRingBuffer::FrameRingBuffer() = default;
FrameRingBuffer::~FrameRingBuffer() = default;
FrameRingBuffer::FrameRingBuffer(FrameRingBuffer&&) noexcept = default;
FrameRingBuffer& FrameRingBuffer::operator=(FrameRingBuffer&&) noexcept = default;

FrameRingBuffer FrameRingBuffer::open(const std::string& name) {
    const auto normalized = sharedMemoryName(name);
    if (normalized.empty())
        return {};

    auto mapping = std::make_unique<Mapping>();
    mapping->fd.reset(shm_open(normalized.c_str(), O_RDONLY, 0));
    if (!mapping->fd || fstat(mapping->fd.get(), &mapping->identity) == -1)
        return {};
    const auto size = mapping->identity.st_size;
    if (size < static_cast<off_t>(HEADER_BYTES) ||
        static_cast<std::uintmax_t>(size) > std::numeric_limits<std::size_t>::max())
        return {};
    mapping->size = size;
    mapping->region = SharedMemoryMapping(mapping->fd.get(), mapping->size, PROT_READ);
    if (!mapping->region)
        return {};

    const auto* header = mapping->header();
    if (!header->initialized.load(std::memory_order_acquire) || header->slots != RING_BUFFER_SLOTS)
        return {};
    const auto width = header->width;
    const auto height = header->height;
    const auto dims = dimensions(width, height);
    if (dims.mappingSize != mapping->size || dims.stride != header->stride)
        return {};
    mapping->width = width;
    mapping->height = height;
    mapping->bytesPerFrame = dims.frameSize;

    FrameRingBuffer ring;
    ring.mapping_ = std::move(mapping);
    return ring;
}

FrameRingBuffer FrameRingBuffer::create(const std::string& name, int width, int height) {
    const auto normalized = sharedMemoryName(name);
    if (normalized.empty() || width <= 0 || height <= 0)
        return {};
    const auto dims = dimensions(width, height);
    if (!dims.mappingSize)
        return {};

    auto mapping = std::make_unique<Mapping>();
    mapping->path = "/dev/shm" + normalized;
    mapping->width = width;
    mapping->height = height;
    mapping->size = dims.mappingSize;
    mapping->bytesPerFrame = dims.frameSize;

    // On Linux shm_open names live on this tmpfs. Build on the same mount so
    // rename replaces the public name without touching existing mappings.
    TemporaryName temporary;
    mapping->fd.reset(mkostemp(temporary.path, O_CLOEXEC));
    if (!mapping->fd)
        return {};
    temporary.exists = true;
    if (posix_fallocate(mapping->fd.get(), 0, mapping->size) != 0 ||
        fstat(mapping->fd.get(), &mapping->identity) == -1)
        return {};
    mapping->region = SharedMemoryMapping(mapping->fd.get(), mapping->size, PROT_READ | PROT_WRITE);
    if (!mapping->region)
        return {};

    auto* header = std::construct_at(mapping->header());
    header->width = width;
    header->height = height;
    header->stride = dims.stride;
    header->slots = RING_BUFFER_SLOTS;
    header->initialized.store(true, std::memory_order_release);
    if (rename(temporary.path, mapping->path.c_str()) == -1)
        return {};
    temporary.exists = false;
    mapping->owner = true;

    FrameRingBuffer ring;
    ring.mapping_ = std::move(mapping);
    return ring;
}

FrameRingBuffer::operator bool() const noexcept {
    return static_cast<bool>(mapping_);
}
int FrameRingBuffer::width() const noexcept {
    return mapping_ ? mapping_->width : 0;
}
int FrameRingBuffer::height() const noexcept {
    return mapping_ ? mapping_->height : 0;
}
std::size_t FrameRingBuffer::frameBytes() const noexcept {
    return mapping_ ? mapping_->bytesPerFrame : 0;
}
ino_t FrameRingBuffer::inode() const noexcept {
    return mapping_ ? mapping_->identity.st_ino : 0;
}
std::uint32_t FrameRingBuffer::slotCount() const noexcept {
    return mapping_ ? RING_BUFFER_SLOTS : 0;
}

std::uint64_t FrameRingBuffer::latestSequence() const noexcept {
    return mapping_ ? mapping_->header()->latest.load(std::memory_order_acquire) : 0;
}

bool FrameRingBuffer::read(std::uint64_t sequence, std::span<std::uint8_t> output) const {
    if (!mapping_ || sequence == 0 || sequence > MAX_SEQUENCE || output.size() < frameBytes())
        return false;
    const auto index = static_cast<std::uint32_t>(sequence % RING_BUFFER_SLOTS);
    std::lock_guard access(mapping_->localAccess);
    const SlotLock lock(mapping_->fd.get(), index, false);
    if (!lock || sequence > latestSequence() ||
        mapping_->header()->metadata[index].sequence.load(std::memory_order_acquire) !=
            sequence * 2 + 1)
        return false;
    std::memcpy(output.data(), mapping_->slot(index), frameBytes());
    return true;
}

bool FrameRingBuffer::publish(std::uint64_t sequence, std::span<const std::uint8_t> rgba) {
    if (!mapping_ || !mapping_->owner || sequence == 0 || sequence > MAX_SEQUENCE ||
        rgba.size() != frameBytes())
        return false;
    const auto index = static_cast<std::uint32_t>(sequence % RING_BUFFER_SLOTS);
    std::lock_guard access(mapping_->localAccess);
    if (sequence <= latestSequence())
        return false;
    const SlotLock lock(mapping_->fd.get(), index, true);
    if (!lock)
        return false;

    auto* header = mapping_->header();
    auto& slotSequence = header->metadata[index].sequence;
    slotSequence.store(sequence * 2, std::memory_order_release);
    std::memcpy(mapping_->slot(index), rgba.data(), frameBytes());
    slotSequence.store(sequence * 2 + 1, std::memory_order_release);
    header->writeSlot.store(index, std::memory_order_relaxed);
    header->latest.store(sequence, std::memory_order_release);
    return true;
}

} // namespace HyprLarp::IPC
