#include "HyprlandIPC.hpp"

#include "SocketTransport.hpp"
#include "utils/Logger.hpp"

#include <nlohmann/json.hpp>
#include <simdjson.h>
#include <string>

namespace HyprLarp::Hyprland {
namespace {

nlohmann::json toJson(const simdjson::dom::element& element) {
    if (element.is_object()) {
        auto object = nlohmann::json::object();
        for (auto [key, value] : element.get_object())
            object[std::string(key)] = toJson(value);
        return object;
    }
    if (element.is_array()) {
        auto array = nlohmann::json::array();
        for (auto value : element.get_array())
            array.push_back(toJson(value));
        return array;
    }
    if (element.is_string())
        return std::string(element.get_string().value());
    if (element.is_int64())
        return element.get_int64().value();
    if (element.is_uint64())
        return element.get_uint64().value();
    if (element.is_double())
        return element.get_double().value();
    if (element.is_bool())
        return element.get_bool().value();
    return nullptr;
}

bool query(std::string_view command, nlohmann::json& output) {
    constexpr int timeoutMs = 200;
    const auto path = SocketTransport::socketPath(".socket.sock");
    if (path.empty()) {
        Utils::Logger::error("HyprlandIPC",
                             "XDG_RUNTIME_DIR or HYPRLAND_INSTANCE_SIGNATURE is not set");
        return false;
    }

    std::string response;
    for (int attempt = 0; attempt < 2; ++attempt) {
        const auto fd = SocketTransport::connectSocket(path, timeoutMs);
        if (!fd) {
            Utils::Logger::error("HyprlandIPC", "Could not connect to " + path);
            return false;
        }
        if (!SocketTransport::exchange(fd.get(), command, response, timeoutMs))
            continue;

        // Return owned JSON; simdjson DOM elements borrow from the parser.
        thread_local simdjson::dom::parser parser;
        auto parsed = parser.parse(response);
        if (parsed.error()) {
            Utils::Logger::error("HyprlandIPC", simdjson::error_message(parsed.error()));
            return false;
        }
        output = toJson(parsed.value());
        return true;
    }
    Utils::Logger::error("HyprlandIPC", "Request failed: " + std::string(command));
    return false;
}

} // namespace

bool HyprlandIPC::getClients(nlohmann::json& output) {
    return query("j/clients", output);
}

bool HyprlandIPC::getOption(std::string_view option, nlohmann::json& output) {
    return query(std::string("j/getoption ").append(option), output);
}

} // namespace HyprLarp::Hyprland
