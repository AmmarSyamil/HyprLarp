#pragma once

#include "geometry/GeometryTypes.hpp"

#include <array>
#include <filesystem>

namespace HyprLarp::Config {

struct Config {
    std::filesystem::path videoPath;
    std::array<std::array<int, 2>, 4> corners{}; // TL, TR, BL, BR in desktop pixels

    [[nodiscard]] Geometry::VideoRect videoRect() const noexcept;
};

std::filesystem::path configPath();
Config loadConfig(const std::filesystem::path& path = configPath());
void saveConfig(const Config& config, const std::filesystem::path& path = configPath());

} // namespace HyprLarp::Config
