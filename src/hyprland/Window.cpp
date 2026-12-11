#include "Window.hpp"

#include "geometry/LayoutMath.hpp"
#include "terminal/TerminalGeometry.hpp"

#include <utility>

namespace HyprLarp::Hyprland {

WindowData::WindowData(std::string windowID, const Geometry::WindowPos& pos, pid_t pid,
                       const Geometry::VideoRect& rect, int videoWidth, int videoHeight)
    : windowID_(std::move(windowID)), pid_(pid) {
    const auto grid = Terminal::getInternalTerminalGeometry(pos);
    Geometry::calculateLayout(rect, videoWidth, videoHeight, grid, viewport_, layout_);
}

} // namespace HyprLarp::Hyprland
