#pragma once

#include <string_view>

namespace HyprLarp::Utils::Logger {

void debug(std::string_view component, std::string_view message);
void info(std::string_view component, std::string_view message);
void error(std::string_view component, std::string_view message);

} // namespace HyprLarp::Utils::Logger
