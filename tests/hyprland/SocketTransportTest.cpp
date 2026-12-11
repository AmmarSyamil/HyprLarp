#include "hyprland/SocketTransport.hpp"
#include "utils/FileDescriptor.hpp"

#include <array>
#include <cerrno>
#include <chrono>
#include <iostream>
#include <string>
#include <string_view>
#include <sys/socket.h>
#include <thread>

int main() {
    using HyprLarp::Hyprland::SocketTransport::exchange;
    using HyprLarp::Utils::FileDescriptor;

    using namespace std::chrono_literals;

    int sockets[2];
    if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, sockets) == -1) {
        if (errno == EACCES || errno == EPERM)
            return 77;
        return 1;
    }
    const FileDescriptor client(sockets[0]);
    bool receivedCommand = false;
    constexpr std::string_view command = "j/clients";
    std::jthread server([&] {
        const FileDescriptor peer(sockets[1]);
        std::array<char, command.size()> buffer;
        if (recv(peer.get(), buffer.data(), buffer.size(), MSG_WAITALL) !=
                static_cast<ssize_t>(buffer.size()) ||
            std::string_view(buffer.data(), buffer.size()) != command)
            return;
        receivedCommand = true;
        constexpr std::string_view prefix = "[{\"pid\":";
        constexpr std::string_view suffix = "123}]";
        send(peer.get(), prefix.data(), prefix.size(), MSG_NOSIGNAL);
        std::this_thread::sleep_for(10ms);
        send(peer.get(), suffix.data(), suffix.size(), MSG_NOSIGNAL);
    });
    std::string response;
    const bool succeeded = exchange(client.get(), command, response, 2000);
    shutdown(client.get(), SHUT_RDWR);
    server.join();
    if (!succeeded || !receivedCommand || response != R"([{"pid":123}])") {
        std::cerr << "Socket transport did not reassemble a fragmented response\n";
        return 1;
    }
}
