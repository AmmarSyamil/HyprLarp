#include "geometry/LayoutMath.hpp"

#include <iostream>

int main() {
    namespace Geometry = HyprLarp::Geometry;
    Geometry::ViewportState viewport;
    Geometry::LayoutRender layout{};
    const Geometry::VideoRect video{5, 205, 7, 107};
    Geometry::InternalTerminalGeometry grid{100, 100, 10, 10, 0, 0, 0, 0, 10, 10};

    Geometry::calculateLayout(video, 400, 200, grid, viewport, layout);
    if (!viewport.isRender || viewport.overlapX != 5 || viewport.overlapY != 7 ||
        viewport.overlapWidth != 95 || viewport.overlapHeight != 93 || layout.x != 0 ||
        layout.y != 0 || layout.w != 190 || layout.h != 186 || layout.cursorColumn != 1 ||
        layout.cursorRow != 1 || layout.subOffsetX != 5 || layout.subOffsetY != 7 ||
        layout.displayColumns != 10 || layout.displayRows != 10) {
        std::cerr << "Incorrect crop or Kitty placement for a partially overlapping grid\n";
        return 1;
    }

    grid.gridScreenX = 105;
    Geometry::calculateLayout(video, 400, 200, grid, viewport, layout);
    if (!viewport.isRender || layout.x != 200 || layout.w != 200) {
        std::cerr << "Incorrect video crop for the adjacent terminal\n";
        return 1;
    }

    grid.gridScreenX = 205;
    Geometry::calculateLayout(video, 400, 200, grid, viewport, layout);
    if (viewport.isRender || viewport.overlapWidth != 0) {
        std::cerr << "Edge-only contact should not render\n";
        return 1;
    }

    grid.gridScreenX = 0;
    grid.cellWidth = 0;
    Geometry::calculateLayout(video, 400, 200, grid, viewport, layout);
    if (viewport.isRender) {
        std::cerr << "Invalid cell geometry should not render\n";
        return 1;
    }
}
