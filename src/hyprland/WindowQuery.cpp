#include "WindowQuery.hpp"

#include "HyprlandIPC.hpp"

#include <chrono>

#include <mutex>
#include <optional>
#include <utility>

namespace HyprLarp::Hyprland::WindowQuery {

bool WorkspaceIdentity::matches(const WorkspaceIdentity& other) const {
    if (!address.empty() && !other.address.empty())
        return address == other.address;
    return id && other.id && *id == *other.id;
}

WorkspaceIdentity workspaceIdentity(const nlohmann::json& client) {
    WorkspaceIdentity result;
    const auto workspace = client.find("workspace");
    if (workspace == client.end() || !workspace->is_object())
        return result;

    // Special workspaces on Hyprland 0.57 have an address but no numeric ID.
    if (const auto address = workspace->find("address"); address != workspace->end() &&
                                                         address->is_string() &&
                                                         *address != "0x0" && *address != "0") {
        result.address = address->get<std::string>();
    }
    if (const auto id = workspace->find("id"); id != workspace->end() && id->is_number_integer()) {
        if (id->is_number_unsigned()) {
            const auto number = id->get<nlohmann::json::number_unsigned_t>();
            if (std::in_range<int>(number))
                result.id = static_cast<int>(number);
        } else {
            const auto number = id->get<nlohmann::json::number_integer_t>();
            if (std::in_range<int>(number))
                result.id = static_cast<int>(number);
        }
    }
    return result;
}

bool fetchClients(nlohmann::json& output) {
    using Clock = std::chrono::steady_clock;
    constexpr auto cacheTtl = std::chrono::milliseconds(100);
    static std::optional<nlohmann::json> cachedClients;
    static Clock::time_point lastFetch;
    static std::mutex mutex;
    const std::lock_guard lock(mutex);

    const auto now = Clock::now();
    if (!cachedClients || now - lastFetch >= cacheTtl) {
        nlohmann::json fresh;
        if (HyprlandIPC::getClients(fresh)) {
            cachedClients = std::move(fresh);
            lastFetch = now;
        } else if (!cachedClients) {
            return false;
        }
        // Retain the last snapshot when a fresh IPC request fails.
    }
    output = *cachedClients;
    return true;
}

const nlohmann::json* findClientByPid(const nlohmann::json& clients, pid_t pid) {
    for (const auto& client : clients) {
        if (auto it = client.find("pid"); it != client.end() && *it == pid)
            return &client;
    }
    return nullptr;
}

Geometry::WindowPos windowPos(const nlohmann::json& client) {
    return {client.at("at").get<std::array<int, 2>>(), client.at("size").get<std::array<int, 2>>()};
}

} // namespace HyprLarp::Hyprland::WindowQuery
