#pragma once

#include <atomic>
#include <cstdint>

namespace HyprLarp::IPC {

inline constexpr char LAYOUT_SHM_NAME[] = "/HyprLarp_layout";
inline constexpr std::uint32_t MAX_WINDOWS = 32;

struct WindowLayoutEntry {
    char windowAddress[24];
    std::uint32_t pid;
    std::uint32_t valid;

    std::int32_t x, y, w, h;
    std::int32_t cursorColumn, cursorRow;
    std::int32_t displayColumns, displayRows;
    std::int32_t subOffsetX, subOffsetY;

    std::uint32_t isRender;
    std::int32_t overlapX, overlapY, overlapWidth, overlapHeight;
};

struct alignas(64) LayoutHeader {
    std::atomic<std::uint64_t> version;
    std::atomic<std::uint32_t> count;
    std::uint32_t _pad[14];
    WindowLayoutEntry entries[MAX_WINDOWS];
};

} // namespace HyprLarp::IPC
