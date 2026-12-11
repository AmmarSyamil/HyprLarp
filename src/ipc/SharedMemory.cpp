#include "ipc/SharedMemory.hpp"

#include <sys/mman.h>
#include <utility>

namespace HyprLarp::IPC {

std::string sharedMemoryName(std::string_view name) {
    if (name.starts_with('/'))
        name.remove_prefix(1);
    if (name.empty() || name == "." || name == ".." || name.find('/') != std::string_view::npos ||
        name.find('\0') != std::string_view::npos)
        return {};
    return '/' + std::string(name);
}

SharedMemoryMapping::SharedMemoryMapping() noexcept : address_(MAP_FAILED) {}

SharedMemoryMapping::SharedMemoryMapping(int fd, std::size_t size, int protection) noexcept
    : address_(mmap(nullptr, size, protection, MAP_SHARED, fd, 0)), size_(size) {}

SharedMemoryMapping::~SharedMemoryMapping() {
    reset();
}

SharedMemoryMapping::SharedMemoryMapping(SharedMemoryMapping&& other) noexcept
    : address_(std::exchange(other.address_, MAP_FAILED)), size_(std::exchange(other.size_, 0)) {}

SharedMemoryMapping& SharedMemoryMapping::operator=(SharedMemoryMapping&& other) noexcept {
    if (this != &other) {
        reset();
        address_ = std::exchange(other.address_, MAP_FAILED);
        size_ = std::exchange(other.size_, 0);
    }
    return *this;
}

SharedMemoryMapping::operator bool() const noexcept {
    return address_ != MAP_FAILED;
}
void* SharedMemoryMapping::data() const noexcept {
    return *this ? address_ : nullptr;
}

void SharedMemoryMapping::reset() noexcept {
    if (*this)
        munmap(address_, size_);
    address_ = MAP_FAILED;
    size_ = 0;
}

} // namespace HyprLarp::IPC
