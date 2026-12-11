#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace HyprLarp::Video {

struct VideoData {
    int videoWidth = 0;
    int videoHeight = 0;
    double fps = 0.0;
    std::string videoPath;
};

struct VideoFrameData {
    int width = 0;
    int height = 0;
    std::uint64_t frameIndex = 0;
    double timestampSeconds = 0.0;
    double durationSeconds = 0.0;
    std::vector<std::uint8_t> rgba; // Packed RGBA, width * 4 bytes per row.
};

} // namespace HyprLarp::Video
