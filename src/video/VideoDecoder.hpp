#pragma once

#include "video/VideoTypes.hpp"

#include <filesystem>
#include <memory>
#include <string_view>

namespace HyprLarp::Video {

class VideoDecoder {
  public:
    VideoDecoder();
    ~VideoDecoder();
    VideoDecoder(VideoDecoder&&) noexcept;
    VideoDecoder& operator=(VideoDecoder&&) noexcept;

    // A failed open leaves the current source intact.
    bool open(const std::filesystem::path& path);
    void close() noexcept;
    bool rewind();

    // Returns false at EOF (empty error()) or on failure (nonempty error()).
    bool readNextFrame(VideoFrameData& output);
    const VideoData& data() const noexcept;
    std::int64_t frameCount() const noexcept; // 0 if unknown.
    std::string_view error() const noexcept;

  private:
    struct State;
    std::unique_ptr<State> state_;
    std::string error_;
};

} // namespace HyprLarp::Video
