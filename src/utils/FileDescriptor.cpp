#include "utils/FileDescriptor.hpp"

#include <cerrno>

namespace HyprLarp::Utils {

bool writeAll(int fd, const void* data, std::size_t size) {
    auto* bytes = static_cast<const char*>(data);
    while (size != 0) {
        const auto count = ::write(fd, bytes, size);
        if (count < 0 && errno == EINTR)
            continue;
        if (count <= 0)
            return false;
        bytes += count;
        size -= count;
    }
    return true;
}

} // namespace HyprLarp::Utils
