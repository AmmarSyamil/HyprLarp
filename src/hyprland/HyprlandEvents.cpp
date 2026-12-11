#include "HyprlandEvents.hpp"

#include "SocketTransport.hpp"

#include <cerrno>
#include <poll.h>
#include <sys/socket.h>

namespace HyprLarp::Hyprland {

bool HyprlandEvents::poll() {
    if (!socket_) {
        socket_ = SocketTransport::connectSocket(SocketTransport::socketPath(".socket2.sock"), 0);
        if (!socket_)
            return false;
    }

    pollfd pfd{socket_.get(), POLLIN, 0};
    const int ready = ::poll(&pfd, 1, 0);
    if (ready < 0) {
        if (errno != EINTR)
            socket_.reset();
        return false;
    }
    if (ready == 0)
        return false;

    if (pfd.revents & POLLIN) {
        char buffer[1023];
        const auto received = ::recv(socket_.get(), buffer, sizeof(buffer), 0);
        if (received > 0)
            return true;
        if (received < 0 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK))
            return false;
        socket_.reset();
    } else if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) {
        socket_.reset();
    }
    return false;
}

} // namespace HyprLarp::Hyprland
