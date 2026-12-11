#include "config/Config.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {

class TemporaryDirectory {
  public:
    TemporaryDirectory() {
        char pattern[] = "/tmp/hyprlarp-config-test-XXXXXX";
        const auto* directory = mkdtemp(pattern);
        if (!directory)
            throw std::runtime_error("Could not create config test directory");
        path = directory;
    }
    ~TemporaryDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path, error);
    }

    std::filesystem::path path;
};

} // namespace

int main() {
    namespace Config = HyprLarp::Config;
    const TemporaryDirectory test;
    const auto path = test.path / "nested/HyprLarp.json";
    const Config::Config saved{"video with spaces.mp4",
                               {{{-100, -20}, {200, -20}, {-100, 80}, {200, 80}}}};
    Config::saveConfig(saved, path);
    const auto loaded = Config::loadConfig(path);
    const auto rect = loaded.videoRect();
    if (loaded.videoPath != saved.videoPath || loaded.corners != saved.corners ||
        rect.left != -100 || rect.top != -20 || rect.right != 200 || rect.bottom != 80) {
        std::cerr << "Configuration did not survive a save and load\n";
        return 1;
    }

    auto updated = saved;
    updated.videoPath = "replacement.mp4";
    Config::saveConfig(updated, path);
    if (Config::loadConfig(path).videoPath != updated.videoPath)
        return 1;

    setenv("XDG_CONFIG_HOME", test.path.c_str(), 1);
    if (Config::configPath() != test.path / "HyprLarp.json")
        return 1;
    setenv("XDG_CONFIG_HOME", "relative", 1);
    setenv("HOME", test.path.c_str(), 1);
    if (Config::configPath() != test.path / ".config/HyprLarp.json")
        return 1;

    for (const auto* invalid :
         {"{}", "not JSON", R"({"videoPath":"", "cornerLocation":[[0,0],[1,0],[0,1],[1,1]]})",
          R"({"videoPath":"a", "cornerLocation":[[0,0],[1,0],[0,1]]})",
          R"({"videoPath":"a", "cornerLocation":[[0,0],[1,0],[0,1],[2147483648,1]]})"}) {
        std::ofstream(path) << invalid;
        try {
            Config::loadConfig(path);
            std::cerr << "Invalid configuration was accepted: " << invalid << '\n';
            return 1;
        } catch (const std::runtime_error&) {
        }
    }
}
