#include "Viewport.hpp"

#include "LayoutMath.hpp"
#include "config/Config.hpp"
#include "hyprland/WindowQuery.hpp"
#include "terminal/TerminalGeometry.hpp"

namespace HyprLarp::Geometry {

bool computeConsumerLayout(pid_t terminalPid, int videoWidth, int videoHeight,
                           LayoutRender& layoutRender, ViewportState& viewPort,
                           InternalTerminalGeometry& geo) {
    nlohmann::json clients;
    if (!Hyprland::WindowQuery::fetchClients(clients))
        return false;
    const auto* client = Hyprland::WindowQuery::findClientByPid(clients, terminalPid);
    if (!client)
        return false;

    geo = Terminal::getInternalTerminalGeometry(Hyprland::WindowQuery::windowPos(*client));
    calculateLayout(Config::loadConfig().videoRect(), videoWidth, videoHeight, geo, viewPort,
                    layoutRender);
    return true;
}

} // namespace HyprLarp::Geometry
