#include "SocketTransport.hpp"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>

namespace HyprLarp::Hyprland::SocketTransport {
namespace {

bool waitFor(int fd, short events, int timeoutMs) {
    pollfd pfd{fd, events, 0};
    int ready;
    do {
        ready = ::poll(&pfd, 1, timeoutMs);
    } while (ready < 0 && errno == EINTR);
    return ready > 0;
}

} // namespace

std::string socketPath(std::string_view filename) {
    const char* runtime = std::getenv("XDG_RUNTIME_DIR");
    const char* signature = std::getenv("HYPRLAND_INSTANCE_SIGNATURE");
    if (!runtime || !*runtime || !signature || !*signature)
        return {};
    return (std::string(runtime) + "/hypr/" + signature + '/').append(filename);
}

Utils::FileDescriptor connectSocket(const std::string& path, int timeoutMs) {
    sockaddr_un addr{};
    if (path.empty() || path.size() >= sizeof(addr.sun_path))
        return Utils::FileDescriptor{};
    addr.sun_family = AF_UNIX;
    std::memcpy(addr.sun_path, path.c_str(), path.size() + 1);

    Utils::FileDescriptor fd(::socket(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0));
    if (!fd)
        return fd;
    if (::connect(fd.get(), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0)
        return fd;
    if (errno != EINPROGRESS || !waitFor(fd.get(), POLLOUT, timeoutMs))
        return Utils::FileDescriptor{};

    int error = 0;
    socklen_t size = sizeof(error);
    if (::getsockopt(fd.get(), SOL_SOCKET, SO_ERROR, &error, &size) < 0 || error != 0) {
        return Utils::FileDescriptor{};
    }
    return fd;
}

bool exchange(int fd, std::string_view command, std::string& response, int timeoutMs) {
    while (!command.empty()) {
        const auto sent = ::send(fd, command.data(), command.size(), MSG_NOSIGNAL);
        if (sent > 0) {
            command.remove_prefix(static_cast<std::size_t>(sent));
        } else if (sent < 0 && errno == EINTR) {
            continue;
        } else if (sent < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            if (!waitFor(fd, POLLOUT, timeoutMs))
                return false;
        } else {
            return false;
        }
    }

    // Each command connection ends at EOF; a short read is not a message boundary.
    response.clear();
    char buffer[4096];
    while (waitFor(fd, POLLIN, timeoutMs)) {
        const auto received = ::recv(fd, buffer, sizeof(buffer), 0);
        if (received > 0)
            response.append(buffer, static_cast<std::size_t>(received));
        else if (received == 0)
            return !response.empty();
        else if (errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK)
            return false;
    }
    return false;
}

} // namespace HyprLarp::Hyprland::SocketTransport
