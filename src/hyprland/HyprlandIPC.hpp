#pragma once

#include <nlohmann/json_fwd.hpp>
#include <string_view>

namespace HyprLarp::Hyprland {

class HyprlandIPC {
  public:
    static bool getClients(nlohmann::json& output);
    static bool getOption(std::string_view option, nlohmann::json& output);
};

} // namespace HyprLarp::Hyprland
