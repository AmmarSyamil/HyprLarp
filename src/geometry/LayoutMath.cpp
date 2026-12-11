#include "LayoutMath.hpp"

#include <algorithm>

namespace HyprLarp::Geometry {

void calculateLayout(const VideoRect& rect, int videoWidth, int videoHeight,
                     const InternalTerminalGeometry& grid, ViewportState& viewport,
                     LayoutRender& layout) {
    const int left = std::max(grid.gridScreenX, rect.left);
    const int top = std::max(grid.gridScreenY, rect.top);
    const int right = std::min(grid.gridScreenX + grid.w, rect.right);
    const int bottom = std::min(grid.gridScreenY + grid.h, rect.bottom);
    if (right <= left || bottom <= top || grid.cellWidth <= 0 || grid.cellHeight <= 0) {
        viewport = {};
        return;
    }
    viewport = {true, left, top, right - left, bottom - top};

    const double scaleX = static_cast<double>(videoWidth) / (rect.right - rect.left);
    const double scaleY = static_cast<double>(videoHeight) / (rect.bottom - rect.top);
    layout.x = static_cast<int>((left - rect.left) * scaleX);
    layout.y = static_cast<int>((top - rect.top) * scaleY);
    layout.w = static_cast<int>(viewport.overlapWidth * scaleX);
    layout.h = static_cast<int>(viewport.overlapHeight * scaleY);
    if (layout.w == 0)
        layout.w = 1;
    if (layout.h == 0)
        layout.h = 1;

    const int localX = left - grid.gridScreenX;
    const int localY = top - grid.gridScreenY;
    layout.cursorColumn = localX / grid.cellWidth + 1;
    layout.cursorRow = localY / grid.cellHeight + 1;
    layout.subOffsetX = localX % grid.cellWidth;
    layout.subOffsetY = localY % grid.cellHeight;
    layout.displayColumns =
        std::max(1, (viewport.overlapWidth + grid.cellWidth - 1) / grid.cellWidth);
    layout.displayRows =
        std::max(1, (viewport.overlapHeight + grid.cellHeight - 1) / grid.cellHeight);
}

} // namespace HyprLarp::Geometry
