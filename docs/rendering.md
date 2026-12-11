# Rendering

1. `VideoDecoder` converts each decoded frame into packed RGBA using FFmpeg. Frame numbers increase across rewinds of the same video.
2. `FrameRingBuffer` stores 16 frames in `/Hyprlarp-Producer`. A slot's odd sequence marks a completed frame; an even sequence marks a write in progress. Linux open-file-description locks protect each slot during a copy. On a video switch a new mapping replaces the public name without changing existing readers' mappings.
3. Each `Consumer` reads the next available sequence. A consumer that falls behind by a full ring catches up near the newest frame. `geometry/LayoutMath.cpp` intersects the configured video rectangle with the terminal text grid, then calculates source crop, cursor position, cell count, and sub-cell offsets.
4. `KittyRenderer` writes the RGBA frame to a short-lived shared-memory file and sends Kitty an escape sequence naming that file and describing the crop. The current file remains available until the next successful transmission or cleanup. When a terminal moves out of the video rectangle, the renderer clears the image.

The video rectangle and grid use desktop pixels. Source crops use video pixels, while cursor positions and display extents use terminal cells. Keep those coordinate systems separate when debugging alignment. A frame ring holds `16 × width × height × 4` bytes plus its header; a source switch may briefly require space for both rings in `/dev/shm`.
