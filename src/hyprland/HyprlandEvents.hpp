#pragma once

#include "utils/FileDescriptor.hpp"

namespace HyprLarp::Hyprland {

class HyprlandEvents {
  public:
    HyprlandEvents() = default;

    // Nonblocking: any event bytes received mean the layout should be refreshed.
    bool poll();

  private:
    Utils::FileDescriptor socket_;
};

} // namespace HyprLarp::Hyprland
