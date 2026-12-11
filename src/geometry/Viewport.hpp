#pragma once

#include "GeometryTypes.hpp"

#include <sys/types.h>

namespace HyprLarp::Geometry {

bool computeConsumerLayout(pid_t terminalPid, int videoWidth, int videoHeight,
                           LayoutRender& layoutRender, ViewportState& viewPort,
                           InternalTerminalGeometry& geo);

} // namespace HyprLarp::Geometry
