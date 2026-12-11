#include "hyprland/WindowQuery.hpp"

#include <iostream>

int main() {
    using HyprLarp::Hyprland::WindowQuery::workspaceIdentity;
    using nlohmann::json;

    const auto clients = json::parse(R"([
        {"pid": 10, "workspace": {"address": "0x100", "id": 1, "name": "1", "type": "normal"}},
        {"pid": 11, "workspace": {"address": "0x200", "name": "special:tools", "type": "special"}},
        {"pid": 12, "workspace": {"address": "0x200", "name": "special:tools", "type": "special"}},
        {"pid": 13, "workspace": {"address": "0x300", "name": "special:other", "type": "special"}},
        {"pid": 14, "workspace": {"id": 1, "name": "1"}},
        {"pid": 15, "workspace": {"address": "0x400", "id": 1}},
        {"pid": 16},
        {"pid": 17, "workspace": {"address": "0x0", "id": "invalid"}},
        {"pid": 18, "workspace": {"id": 18446744073709551615}}
    ])");

    const auto normal = workspaceIdentity(clients[0]);
    const auto special = workspaceIdentity(clients[1]);
    if (!normal.id || *normal.id != 1 || !normal.matches(workspaceIdentity(clients[4])) ||
        normal.matches(special) || normal.matches(workspaceIdentity(clients[5])) || special.id ||
        !special.matches(workspaceIdentity(clients[2])) ||
        special.matches(workspaceIdentity(clients[3]))) {
        std::cerr << "Could not distinguish normal, legacy, and ID-less special workspaces\n";
        return 1;
    }

    const auto missing = workspaceIdentity(clients[6]);
    for (const auto index : {6, 7, 8}) {
        const auto invalid = workspaceIdentity(clients[index]);
        if (invalid.id || !invalid.address.empty() || invalid.matches(missing) ||
            invalid.matches(normal)) {
            std::cerr << "Invalid workspace metadata should never match\n";
            return 1;
        }
    }
}
