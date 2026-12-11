#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <sys/types.h>

namespace HyprLarp::IPC {

inline constexpr char PRODUCER_SHM_NAME[] = "/Hyprlarp-Producer";

class FrameRingBuffer {
  public:
    FrameRingBuffer();
    ~FrameRingBuffer();
    FrameRingBuffer(FrameRingBuffer&&) noexcept;
    FrameRingBuffer& operator=(FrameRingBuffer&&) noexcept;

    static FrameRingBuffer open(const std::string& name = PRODUCER_SHM_NAME);
    // Installs a new inode only after the replacement ring is ready.
    static FrameRingBuffer create(const std::string& name, int width, int height);

    explicit operator bool() const noexcept;
    int width() const noexcept;
    int height() const noexcept;
    std::size_t frameBytes() const noexcept;
    ino_t inode() const noexcept;
    std::uint64_t latestSequence() const noexcept;
    std::uint32_t slotCount() const noexcept;

    // Fails without copying if the requested sequence is unavailable or busy.
    bool read(std::uint64_t sequence, std::span<std::uint8_t> output) const;
    // Only the owner can publish. Sequence numbers must increase and start above zero.
    bool publish(std::uint64_t sequence, std::span<const std::uint8_t> rgba);

  private:
    struct Mapping;
    std::unique_ptr<Mapping> mapping_;
};

} // namespace HyprLarp::IPC
