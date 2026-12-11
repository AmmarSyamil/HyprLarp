#include "app/InstanceManager.hpp"

#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <system_error>

namespace HyprLarp::App {

InstanceManager::InstanceManager()
    : lock_(open("/tmp/HyprLarp.lock", O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600)) {
    if (!lock_)
        throw std::system_error(errno, std::generic_category(), "open the HyprLarp lock");
    int result;
    do {
        result = flock(lock_.get(), LOCK_EX | LOCK_NB);
    } while (result < 0 && errno == EINTR);
    if (result < 0) {
        if (errno != EWOULDBLOCK)
            throw std::system_error(errno, std::generic_category(), "lock the HyprLarp instance");
        lock_.reset();
    }
}

bool InstanceManager::isFirstInstance() const noexcept {
    return static_cast<bool>(lock_);
}

} // namespace HyprLarp::App
