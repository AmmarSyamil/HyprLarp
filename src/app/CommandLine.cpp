#include "app/CommandLine.hpp"

#include <iostream>
#include <string_view>

namespace HyprLarp::App {

Mode parseCommandLine(int argc, char* argv[]) {
    if (argc < 2)
        return Mode::playback;
    const std::string_view flag = argv[1];
    if (flag == "--setting" || flag == "-s")
        return Mode::settings;
    if (flag == "--producer" || flag == "-p")
        return Mode::producer;
    if (flag == "--help" || flag == "-h")
        return Mode::help;
    return Mode::invalid;
}

void printHelp() {
    std::cout << "Usage: hyprlarp [--help | --setting | --producer]\n"
                 "  -h, --help      Show this message and exit\n"
                 "  -s, --setting   Open the configuration GUI\n"
                 "  -p, --producer  Run only the producer in the foreground\n"
                 "Without options, start playback in the current Kitty terminal.\n";
}

} // namespace HyprLarp::App
