#pragma once

#include "GeometryTypes.hpp"

namespace HyprLarp::Geometry {

void calculateLayout(const VideoRect& rect, int videoWidth, int videoHeight,
                     const InternalTerminalGeometry& grid, ViewportState& viewport,
                     LayoutRender& layout);

} // namespace HyprLarp::Geometry
