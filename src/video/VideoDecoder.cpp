#include "video/VideoDecoder.hpp"

#include <cerrno>
#include <optional>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
}

namespace HyprLarp::Video {
namespace {

template <class T, void (*Free)(T**)> struct AvDeleter {
    void operator()(T* ptr) const noexcept {
        Free(&ptr);
    }
};

template <class T, void (*Free)(T**)> using AvPtr = std::unique_ptr<T, AvDeleter<T, Free>>;

std::string ffmpegError(std::string_view operation, int code) {
    char message[AV_ERROR_MAX_STRING_SIZE]{};
    av_strerror(code, message, sizeof(message));
    return std::string(operation) + ": " + message;
}

} // namespace

struct VideoDecoder::State {
    AvPtr<AVFormatContext, avformat_close_input> format;
    AvPtr<AVCodecContext, avcodec_free_context> codec;
    AvPtr<AVPacket, av_packet_free> packet{av_packet_alloc()};
    AvPtr<AVFrame, av_frame_free> frame{av_frame_alloc()};
    AvPtr<AVFrame, av_frame_free> rgba{av_frame_alloc()};
    std::unique_ptr<SwsContext, decltype(&sws_freeContext)> scaler{nullptr, sws_freeContext};
    AVStream* stream = nullptr;
    VideoData data;
    std::uint64_t frameIndex = 0;
    std::optional<double> lastTimestamp;
    bool draining = false;
};

VideoDecoder::VideoDecoder() = default;
VideoDecoder::~VideoDecoder() = default;
VideoDecoder::VideoDecoder(VideoDecoder&&) noexcept = default;
VideoDecoder& VideoDecoder::operator=(VideoDecoder&&) noexcept = default;

bool VideoDecoder::open(const std::filesystem::path& path) {
    error_.clear();
    auto fail = [this](std::string_view operation, int code) {
        error_ = ffmpegError(operation, code);
        return false;
    };

    auto next = std::make_unique<State>();
    if (!next->packet || !next->frame || !next->rgba)
        return fail("Allocate decoder buffers", AVERROR(ENOMEM));

    AVFormatContext* input = nullptr;
    int result = avformat_open_input(&input, path.c_str(), nullptr, nullptr);
    next->format.reset(input);
    if (result < 0)
        return fail("Open input", result);
    if ((result = avformat_find_stream_info(input, nullptr)) < 0)
        return fail("Find stream info", result);

    const AVCodec* codec = nullptr;
    for (unsigned int i = 0; i < input->nb_streams; ++i) {
        auto* stream = input->streams[i];
        if (stream->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            next->stream = stream;
            codec = avcodec_find_decoder(stream->codecpar->codec_id);
            break;
        }
    }
    if (!codec)
        return fail("Find video decoder", AVERROR_DECODER_NOT_FOUND);

    next->codec.reset(avcodec_alloc_context3(codec));
    if (!next->codec)
        return fail("Allocate codec context", AVERROR(ENOMEM));
    result = avcodec_parameters_to_context(next->codec.get(), next->stream->codecpar);
    if (result < 0)
        return fail("Load codec parameters", result);
    result = avcodec_open2(next->codec.get(), codec, nullptr);
    if (result < 0)
        return fail("Open codec", result);

    const int width = next->codec->width;
    const int height = next->codec->height;
    result = av_image_get_buffer_size(AV_PIX_FMT_RGBA, width, height, 1);
    if (result < 0)
        return fail("Validate RGBA dimensions", result);
    next->rgba->format = AV_PIX_FMT_RGBA;
    next->rgba->width = width;
    next->rgba->height = height;
    if ((result = av_frame_get_buffer(next->rgba.get(), 32)) < 0)
        return fail("Allocate RGBA buffer", result);

    const auto rate = av_guess_frame_rate(input, next->stream, nullptr);
    next->data = {width, height, rate.num > 0 && rate.den > 0 ? av_q2d(rate) : 0.0, path.string()};
    state_ = std::move(next);
    return true;
}

bool VideoDecoder::readNextFrame(VideoFrameData& output) {
    error_.clear();
    if (!state_) {
        error_ = "No video is open";
        return false;
    }
    auto& s = *state_;
    auto fail = [this](std::string_view operation, int code) {
        error_ = ffmpegError(operation, code);
        return false;
    };

    for (;;) {
        const int received = avcodec_receive_frame(s.codec.get(), s.frame.get());
        if (received == 0)
            break;
        if (received == AVERROR_EOF)
            return false;
        if (received != AVERROR(EAGAIN) || s.draining)
            return fail("Receive frame", received);

        int result;
        for (;;) {
            result = av_read_frame(s.format.get(), s.packet.get());
            if (result < 0 || s.packet->stream_index == s.stream->index)
                break;
            av_packet_unref(s.packet.get());
        }
        if (result == AVERROR_EOF) {
            s.draining = true;
            result = avcodec_send_packet(s.codec.get(), nullptr);
        } else if (result >= 0) {
            result = avcodec_send_packet(s.codec.get(), s.packet.get());
            av_packet_unref(s.packet.get());
        } else {
            return fail("Read packet", result);
        }
        if (result < 0)
            return fail("Send packet", result);
    }

    auto& frame = *s.frame;
    auto& rgba = *s.rgba;
    s.scaler.reset(sws_getCachedContext(
        s.scaler.release(), frame.width, frame.height, static_cast<AVPixelFormat>(frame.format),
        rgba.width, rgba.height, AV_PIX_FMT_RGBA, SWS_BILINEAR, nullptr, nullptr, nullptr));
    if (!s.scaler)
        return fail("Create RGBA scaler", AVERROR(EINVAL));
    const int rows = sws_scale(s.scaler.get(), frame.data, frame.linesize, 0, frame.height,
                               rgba.data, rgba.linesize);
    if (rows != rgba.height)
        return fail("Convert frame to RGBA", rows < 0 ? rows : AVERROR(EINVAL));

    const auto size = av_image_get_buffer_size(AV_PIX_FMT_RGBA, rgba.width, rgba.height, 1);
    output.rgba.resize(size);
    const int copied = av_image_copy_to_buffer(output.rgba.data(), size, rgba.data, rgba.linesize,
                                               AV_PIX_FMT_RGBA, rgba.width, rgba.height, 1);
    if (copied < 0)
        return fail("Pack RGBA frame", copied);

    const double timeBase = av_q2d(s.stream->time_base);
    const double nominalDuration = s.data.fps > 0 ? 1.0 / s.data.fps : 0.0;
#if LIBAVUTIL_VERSION_MAJOR >= 58
    const auto duration = frame.duration;
#else
    const auto duration = frame.pkt_duration;
#endif
    output.width = rgba.width;
    output.height = rgba.height;
    output.frameIndex = ++s.frameIndex;
    output.timestampSeconds = frame.best_effort_timestamp != AV_NOPTS_VALUE
                                  ? frame.best_effort_timestamp * timeBase
                                  : (s.lastTimestamp ? *s.lastTimestamp + nominalDuration : 0.0);
    output.durationSeconds = duration > 0 ? duration * timeBase : nominalDuration;
    s.lastTimestamp = output.timestampSeconds;
    return true;
}

bool VideoDecoder::rewind() {
    error_.clear();
    if (!state_) {
        error_ = "No video is open";
        return false;
    }
    auto& s = *state_;
    const auto start = s.stream->start_time == AV_NOPTS_VALUE ? 0 : s.stream->start_time;
    const int result = av_seek_frame(s.format.get(), s.stream->index, start, AVSEEK_FLAG_BACKWARD);
    if (result < 0) {
        error_ = ffmpegError("Seek to start", result);
        return false;
    }
    avcodec_flush_buffers(s.codec.get());
    av_frame_unref(s.frame.get());
    av_packet_unref(s.packet.get());
    s.draining = false;
    s.lastTimestamp.reset();
    return true;
}

void VideoDecoder::close() noexcept {
    state_.reset();
    error_.clear();
}

const VideoData& VideoDecoder::data() const noexcept {
    static const VideoData empty;
    return state_ ? state_->data : empty;
}

std::int64_t VideoDecoder::frameCount() const noexcept {
    return state_ ? state_->stream->nb_frames : 0;
}

std::string_view VideoDecoder::error() const noexcept {
    return error_;
}

} // namespace HyprLarp::Video
