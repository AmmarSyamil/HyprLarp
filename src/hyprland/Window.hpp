#pragma once

#include "geometry/GeometryTypes.hpp"

#include <string>
#include <sys/types.h>

namespace HyprLarp::Hyprland {

class WindowData {
  public:
    WindowData(std::string windowID, const Geometry::WindowPos& pos, pid_t pid,
               const Geometry::VideoRect& rect, int videoWidth, int videoHeight);

    const Geometry::LayoutRender& getLayoutRender() const {
        return layout_;
    }
    const Geometry::ViewportState& getViewport() const {
        return viewport_;
    }
    const std::string& getWindowID() const {
        return windowID_;
    }
    pid_t getPid() const {
        return pid_;
    }

  private:
    Geometry::LayoutRender layout_{};
    Geometry::ViewportState viewport_;
    std::string windowID_;
    pid_t pid_;
};

} // namespace HyprLarp::Hyprland
