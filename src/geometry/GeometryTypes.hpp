#pragma once

#include <array>

namespace HyprLarp::Geometry {

struct WindowPos {
    std::array<int, 2> at;   // x, y
    std::array<int, 2> size; // width, height
};

struct InternalTerminalGeometry {
    int w, h; // Text grid size in pixels
    int cols, rows;
    int padX, padY;               // Pixel offset from the window to the grid
    int gridScreenX, gridScreenY; // Absolute position of the grid
    int cellWidth, cellHeight;    // Cell size in pixels
};

struct VideoRect {
    int left;
    int right;
    int top;
    int bottom;
};

struct ViewportState {
    bool isRender = false;
    int overlapX = 0;
    int overlapY = 0;
    int overlapWidth = 0;
    int overlapHeight = 0;
};

struct LayoutRender {
    int x;
    int y;
    int w;
    int h;

    int cursorColumn;
    int cursorRow;
    int displayColumns;
    int displayRows;
    int subOffsetX;
    int subOffsetY;
};

} // namespace HyprLarp::Geometry
