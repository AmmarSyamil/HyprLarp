#include "TerminalProcess.hpp"

#include <fstream>
#include <sstream>
#include <string>
#include <unistd.h>
#include <unordered_set>

namespace HyprLarp::Terminal {
namespace {

std::string processName(pid_t pid) {
    std::ifstream file("/proc/" + std::to_string(pid) + "/comm");
    std::string name;
    std::getline(file, name);
    return name;
}

pid_t parentPid(pid_t pid) {
    std::ifstream file("/proc/" + std::to_string(pid) + "/stat");
    std::string line;
    std::getline(file, line);
    const auto end = line.rfind(')');
    if (end == std::string::npos || end + 2 >= line.size())
        return -1;

    std::istringstream fields(line.substr(end + 2));
    char state;
    pid_t parent;
    if (!(fields >> state >> parent))
        return -1;
    return parent;
}

bool knownTerminal(const std::string& name) {
    static const std::unordered_set<std::string> terminals = {"kitty",
                                                              "alacritty",
                                                              "wezterm",
                                                              "foot",
                                                              "ghostty",
                                                              "konsole",
                                                              "gnome-terminal-server",
                                                              "xfce4-terminal",
                                                              "tilix",
                                                              "st"};
    return terminals.contains(name);
}

pid_t terminalAncestor(pid_t pid) {
    for (; pid > 1; pid = parentPid(pid)) {
        if (knownTerminal(processName(pid)))
            return pid;
    }
    return -1;
}

} // namespace

pid_t findTerminalPid() {
    return terminalAncestor(getpid());
}

int isTerminalKitty() {
    for (pid_t pid = getpid(); pid > 1; pid = parentPid(pid)) {
        if (processName(pid) == "kitty")
            return 1;
    }
    return -1;
}

int isPidTerminal(pid_t pid) {
    return terminalAncestor(pid) != -1 ? 1 : 0;
}

} // namespace HyprLarp::Terminal
