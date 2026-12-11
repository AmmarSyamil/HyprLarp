#include "video/VideoDecoder.hpp"

#include <cmath>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc != 2)
        return 1;
    HyprLarp::Video::VideoDecoder decoder;
    HyprLarp::Video::VideoFrameData frame;
    if (!decoder.open(argv[1])) {
        std::cerr << decoder.error() << '\n';
        return 1;
    }
    if (!decoder.readNextFrame(frame))
        return 1;
    const auto firstFrame = frame;
    if (firstFrame.width <= 0 || firstFrame.height <= 0 ||
        firstFrame.width != decoder.data().videoWidth ||
        firstFrame.height != decoder.data().videoHeight ||
        firstFrame.rgba.size() !=
            static_cast<std::size_t>(firstFrame.width) * firstFrame.height * 4) {
        std::cerr << "Invalid packed RGBA frame\n";
        return 1;
    }
    auto last = firstFrame.frameIndex;
    while (decoder.readNextFrame(frame)) {
        if (!std::isfinite(frame.timestampSeconds) || frame.frameIndex != ++last)
            return 1;
    }
    if (last == firstFrame.frameIndex || !decoder.error().empty() || !decoder.rewind() ||
        !decoder.readNextFrame(frame) || frame.frameIndex != last + 1 ||
        frame.rgba != firstFrame.rgba) {
        std::cerr << "Decode, EOF, or rewind did not behave as expected\n";
        return 1;
    }
}
