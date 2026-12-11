#include "TerminalGeometry.hpp"

#include "hyprland/HyprlandIPC.hpp"
#include "utils/Logger.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <nlohmann/json.hpp>
#include <sstream>
#include <string>
#include <string_view>
#include <sys/ioctl.h>
#include <unistd.h>
#include <vector>

namespace HyprLarp::Terminal {
namespace {

struct KittyPadding {
    int left = -1;
    int top = -1;
    int right = -1;
    int bottom = -1;

    bool complete() const {
        return left >= 0 && top >= 0 && right >= 0 && bottom >= 0;
    }
};

void parsePaddingLine(const std::string& line, KittyPadding& padding) {
    std::istringstream fields(line);
    std::string key;
    if (!(fields >> key) || key.starts_with('#'))
        return;

    if (key == "window_padding_width") {
        std::vector<std::string> values;
        for (std::string value; fields >> value;)
            values.push_back(value);
        if (values.size() == 1) {
            padding.left = padding.top = padding.right = padding.bottom = std::stoi(values[0]);
        } else if (values.size() == 2) {
            padding.left = padding.right = std::stoi(values[0]);
            padding.top = padding.bottom = std::stoi(values[1]);
        } else if (values.size() == 4) {
            padding = {std::stoi(values[0]), std::stoi(values[1]), std::stoi(values[2]),
                       std::stoi(values[3])};
        }
    } else {
        std::string value;
        if (!(fields >> value))
            return;
        if (key == "window_padding_left")
            padding.left = std::stoi(value);
        else if (key == "window_padding_top")
            padding.top = std::stoi(value);
        else if (key == "window_padding_right")
            padding.right = std::stoi(value);
        else if (key == "window_padding_bottom")
            padding.bottom = std::stoi(value);
    }
}

bool readKittyConfigFile(const std::string& path, KittyPadding& padding) {
    std::ifstream file(path);
    if (!file)
        return false;
    for (std::string line; std::getline(file, line);)
        parsePaddingLine(line, padding);
    return true;
}

KittyPadding readKittyPadding() {
    KittyPadding padding;
    if (const char* dir = std::getenv("KITTY_CONFIG_DIRECTORY")) {
        if (readKittyConfigFile(std::string(dir) + "/kitty.conf", padding))
            return padding;
    }
    if (const char* dir = std::getenv("XDG_CONFIG_HOME")) {
        if (readKittyConfigFile(std::string(dir) + "/kitty/kitty.conf", padding))
            return padding;
    }
    if (const char* home = std::getenv("HOME")) {
        if (readKittyConfigFile(std::string(home) + "/.config/kitty/kitty.conf", padding))
            return padding;
    }
    if (const char* dirs = std::getenv("XDG_CONFIG_DIRS")) {
        std::istringstream paths(dirs);
        for (std::string dir; std::getline(paths, dir, ':');) {
            if (!dir.empty() && readKittyConfigFile(dir + "/kitty/kitty.conf", padding))
                return padding;
        }
    }
    readKittyConfigFile("/etc/xdg/kitty/kitty.conf", padding);
    return padding;
}

int readNumericOption(std::string_view option) {
    nlohmann::json value;
    if (!Hyprland::HyprlandIPC::getOption(option, value))
        return 0;
    if (auto it = value.find("int"); it != value.end() && it->is_number_integer()) {
        return it->get<int>();
    }
    if (auto it = value.find("value"); it != value.end()) {
        if (it->is_number_integer())
            return it->get<int>();
        // For a string with multiple gap values, stoi reads the first one.
        if (it->is_string())
            return std::stoi(it->get<std::string>());
    }
    return 0;
}

} // namespace

Geometry::InternalTerminalGeometry getInternalTerminalGeometry(const Geometry::WindowPos& pos) {
    winsize size{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == -1 || !size.ws_xpixel || !size.ws_ypixel ||
        !size.ws_col || !size.ws_row) {
        Utils::Logger::debug("TerminalGeometry", "Terminal window size is unavailable");
        return {};
    }

    const int w = size.ws_xpixel;
    const int h = size.ws_ypixel;
    const int cellW = w / size.ws_col;
    const int cellH = h / size.ws_row;
    if (!cellW || !cellH)
        return {};

    static const KittyPadding kittyPadding = readKittyPadding();
    static const int border = readNumericOption("general:border_size");
    static const int gap = readNumericOption("general:gaps_in");

    int padX;
    int padY;
    if (kittyPadding.complete()) {
        padX = border + gap + kittyPadding.left;
        padY = std::max(0, pos.size[1] - h - (border + gap + kittyPadding.bottom));
    } else {
        const int totalPadding = pos.size[1] - h;
        const int topPadding = totalPadding - totalPadding % cellH;
        padY = topPadding >= 0 ? topPadding : totalPadding;
        padX = (pos.size[0] - w) / 2;
    }

    return {w,     h,    size.ws_col, size.ws_row, padX, padY, pos.at[0] + padX, pos.at[1] + padY,
            cellW, cellH};
}

} // namespace HyprLarp::Terminal
