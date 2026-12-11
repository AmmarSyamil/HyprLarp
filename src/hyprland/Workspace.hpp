#pragma once

#include "Window.hpp"
#include "WindowQuery.hpp"
#include <vector>

namespace HyprLarp::Hyprland {

class WorkspaceData {
  public:
    WorkspaceData(Geometry::VideoRect rect, int videoWidth, int videoHeight);

    int fetchWindowIds();
    const std::vector<WindowData>& getWindowData() const {
        return windows_;
    }

  private:
    WindowQuery::WorkspaceIdentity workspace_;
    Geometry::VideoRect videoRect_;
    int videoWidth_;
    int videoHeight_;
    std::vector<WindowData> windows_;
};

} // namespace HyprLarp::Hyprland
