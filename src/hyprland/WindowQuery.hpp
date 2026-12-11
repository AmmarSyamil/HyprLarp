#pragma once

#include "geometry/GeometryTypes.hpp"

#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <sys/types.h>

namespace HyprLarp::Hyprland::WindowQuery {

struct WorkspaceIdentity {
    std::string address;
    std::optional<int> id;

    [[nodiscard]] bool matches(const WorkspaceIdentity& other) const;
};

WorkspaceIdentity workspaceIdentity(const nlohmann::json& client);
bool fetchClients(nlohmann::json& output);
const nlohmann::json* findClientByPid(const nlohmann::json& clients, pid_t pid);
Geometry::WindowPos windowPos(const nlohmann::json& client);

} // namespace HyprLarp::Hyprland::WindowQuery
