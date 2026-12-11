#pragma once

#include "utils/FileDescriptor.hpp"

#include <string>
#include <string_view>

namespace HyprLarp::Hyprland::SocketTransport {

std::string socketPath(std::string_view filename);
Utils::FileDescriptor connectSocket(const std::string& path, int timeoutMs);
bool exchange(int fd, std::string_view command, std::string& response, int timeoutMs);

} // namespace HyprLarp::Hyprland::SocketTransport
