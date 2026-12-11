#include "utils/Logger.hpp"

#include <cstdlib>
#include <iostream>
#include <syncstream>

namespace HyprLarp::Utils::Logger {
namespace {

void log(std::string_view level, std::string_view component, std::string_view message) {
    std::osyncstream(std::cerr) << '[' << component << "] " << level << ": " << message << '\n';
}

} // namespace

void debug(std::string_view component, std::string_view message) {
    static const bool enabled = [] {
        const char* setting = std::getenv("HYPRLARP_DEBUG");
        return setting && std::string_view(setting) == "1";
    }();
    if (enabled)
        log("debug", component, message);
}

void info(std::string_view component, std::string_view message) {
    log("info", component, message);
}

void error(std::string_view component, std::string_view message) {
    log("error", component, message);
}

} // namespace HyprLarp::Utils::Logger
