#include "config/Config.hpp"

#include "utils/FileDescriptor.hpp"

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <system_error>

namespace HyprLarp::Config {
namespace {

int coordinate(const nlohmann::json& value) {
    if (!value.is_number_integer())
        throw std::runtime_error("corner coordinates must be integers");
    if (value.is_number_unsigned()) {
        const auto number = value.get<nlohmann::json::number_unsigned_t>();
        if (number <= static_cast<unsigned>(std::numeric_limits<int>::max()))
            return static_cast<int>(number);
    } else {
        const auto number = value.get<nlohmann::json::number_integer_t>();
        if (number >= std::numeric_limits<int>::min() &&
            number <= std::numeric_limits<int>::max()) {
            return static_cast<int>(number);
        }
    }
    throw std::runtime_error("corner coordinate is outside the supported range");
}

void validate(const Config& config) {
    if (config.videoPath.empty())
        throw std::runtime_error("videoPath is empty");
    const auto rect = config.videoRect();
    const auto width = static_cast<std::int64_t>(rect.right) - rect.left;
    const auto height = static_cast<std::int64_t>(rect.bottom) - rect.top;
    if (width <= 0 || height <= 0 || width > std::numeric_limits<int>::max() ||
        height > std::numeric_limits<int>::max()) {
        throw std::runtime_error("cornerLocation must describe a nonempty video rectangle");
    }
}

class TemporaryConfig {
  public:
    explicit TemporaryConfig(const std::filesystem::path& target)
        : name_((target.parent_path() / ".HyprLarp-XXXXXX").string()), fd_(mkstemp(name_.data())) {
        if (!fd_)
            fail("create a temporary configuration");
    }

    ~TemporaryConfig() {
        if (!name_.empty())
            std::remove(name_.c_str());
    }

    void install(const std::string& content, const std::filesystem::path& target) {
        if (!Utils::writeAll(fd_.get(), content.data(), content.size()) || fsync(fd_.get()) == -1) {
            fail("write the configuration");
        }
        if (std::rename(name_.c_str(), target.c_str()) == -1)
            fail("replace the configuration");
        name_.clear();
    }

  private:
    [[noreturn]] static void fail(const char* operation) {
        throw std::system_error(errno, std::generic_category(), operation);
    }

    std::string name_;
    Utils::FileDescriptor fd_;
};

} // namespace

Geometry::VideoRect Config::videoRect() const noexcept {
    return {corners[0][0], corners[3][0], corners[0][1], corners[3][1]};
}

std::filesystem::path configPath() {
    if (const auto* xdg = std::getenv("XDG_CONFIG_HOME");
        xdg && std::filesystem::path(xdg).is_absolute()) {
        return std::filesystem::path(xdg) / "HyprLarp.json";
    }
    if (const auto* home = std::getenv("HOME"); home && *home) {
        return std::filesystem::path(home) / ".config/HyprLarp.json";
    }
    return "HyprLarp.json";
}

Config loadConfig(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input)
        throw std::runtime_error("Cannot open " + path.string() +
                                 "; configure with hyprlarp --setting");
    try {
        const auto document = nlohmann::json::parse(input);
        const auto videoPath = document.at("videoPath").get<std::string>();

        Config config{videoPath};
        const auto& corners = document.at("cornerLocation");
        if (!corners.is_array() || corners.size() != config.corners.size()) {
            throw std::runtime_error("cornerLocation must contain four points");
        }
        for (std::size_t index = 0; index < config.corners.size(); ++index) {
            const auto& point = corners[index];
            if (!point.is_array() || point.size() != 2)
                throw std::runtime_error("expected an [x, y] point");
            config.corners[index] = {coordinate(point[0]), coordinate(point[1])};
        }
        validate(config);
        return config;
    } catch (const std::exception& error) {
        throw std::runtime_error("Invalid configuration " + path.string() + ": " + error.what());
    }
}

void saveConfig(const Config& config, const std::filesystem::path& path) {
    validate(config);
    const nlohmann::json document{{"videoPath", config.videoPath.string()},
                                  {"cornerLocation", config.corners}};
    if (path.has_parent_path())
        std::filesystem::create_directories(path.parent_path());

    // A producer reloading the file sees either the old configuration or the complete new one.
    TemporaryConfig temporary(path);
    temporary.install(document.dump(4) + '\n', path);
}

} // namespace HyprLarp::Config
