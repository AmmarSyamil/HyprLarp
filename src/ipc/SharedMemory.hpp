#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace HyprLarp::IPC {

// Normalizes a POSIX shm name; an empty result means the input is invalid.
std::string sharedMemoryName(std::string_view name);

class SharedMemoryMapping {
  public:
    SharedMemoryMapping() noexcept;
    SharedMemoryMapping(int fd, std::size_t size, int protection) noexcept;
    ~SharedMemoryMapping();

    SharedMemoryMapping(const SharedMemoryMapping&) = delete;
    SharedMemoryMapping& operator=(const SharedMemoryMapping&) = delete;
    SharedMemoryMapping(SharedMemoryMapping&& other) noexcept;
    SharedMemoryMapping& operator=(SharedMemoryMapping&& other) noexcept;

    explicit operator bool() const noexcept;
    [[nodiscard]] void* data() const noexcept;

  private:
    void reset() noexcept;

    void* address_;
    std::size_t size_ = 0;
};

} // namespace HyprLarp::IPC
