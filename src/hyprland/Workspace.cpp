#include "Workspace.hpp"

#include "terminal/TerminalProcess.hpp"
#include "utils/Logger.hpp"

#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

namespace HyprLarp::Hyprland {

WorkspaceData::WorkspaceData(Geometry::VideoRect rect, int videoWidth, int videoHeight)
    : videoRect_(rect), videoWidth_(videoWidth), videoHeight_(videoHeight) {
    nlohmann::json clients;
    if (!WindowQuery::fetchClients(clients)) {
        throw std::runtime_error("Failed to get window properties from Hyprland");
    }

    const auto terminalPid = Terminal::findTerminalPid();
    const auto* startupClient =
        terminalPid != -1 ? WindowQuery::findClientByPid(clients, terminalPid) : nullptr;

    if (!startupClient) {
        Utils::Logger::debug("Workspace", "No Hyprland client for the startup terminal");
        return;
    }

    const auto address = startupClient->at("address").get<std::string>();
    const auto* latest = startupClient;
    for (const auto& client : clients) {
        const auto it = client.find("address");
        if (it != client.end() && *it == address)
            latest = &client;
    }
    workspace_ = WindowQuery::workspaceIdentity(*latest);
    windows_.emplace_back(address, WindowQuery::windowPos(*latest), latest->value("pid", pid_t{0}),
                          videoRect_, videoWidth_, videoHeight_);
}

int WorkspaceData::fetchWindowIds() {
    nlohmann::json clients;
    if ((workspace_.address.empty() && !workspace_.id) || !WindowQuery::fetchClients(clients))
        return 0;

    std::unordered_set<std::string> current;
    for (const auto& window : windows_)
        current.insert(window.getWindowID());

    // Keep the last qualifying client per address, without replacing existing windows.
    std::unordered_map<std::string, const nlohmann::json*> workspaceClients;
    for (const auto& client : clients) {
        if (!workspace_.matches(WindowQuery::workspaceIdentity(client)))
            continue;
        if (!Terminal::isPidTerminal(client.at("pid").get<pid_t>()))
            continue;
        workspaceClients[client.at("address").get<std::string>()] = &client;
    }

    for (const auto& [address, client] : workspaceClients) {
        if (current.contains(address))
            continue;
        windows_.emplace_back(address, WindowQuery::windowPos(*client),
                              client->at("pid").get<pid_t>(), videoRect_, videoWidth_,
                              videoHeight_);
    }
    return 1;
}

} // namespace HyprLarp::Hyprland
