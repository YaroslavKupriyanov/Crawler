#include "mcp_handshake.hpp"
#include "json_make.hpp"

#include <algorithm>

namespace {

bool is_handshake_version(const std::string& version) {
    const auto& versions = McpProtocol::HANDSHAKE_VERSIONS;

    return std::ranges::find(versions, version) != versions.end();
}

}

// The client's version is echoed when this server speaks it; otherwise the newest handshake version is offered
// and the client decides whether to go on.
McpOutcome McpHandshake::initialize(const JsonValue* params) {
    const JsonValue* asked = JsonMake::field(params, "protocolVersion");
    bool is_known = asked != nullptr && is_handshake_version(asked->text);
    std::string_view version = is_known ? std::string_view(asked->text) : McpProtocol::HANDSHAKE_VERSIONS.front();
    McpOutcome outcome;
    outcome.result = JsonMake::object({
        {"protocolVersion", JsonMake::string(version)},
        {"capabilities", capabilities()},
        {"serverInfo", server_info()},
    });

    return outcome;
}

McpOutcome McpHandshake::discover() {
    McpOutcome outcome;
    outcome.result = JsonMake::object({
        {"resultType", JsonMake::string("complete")},
        {"supportedVersions", supported_versions()},
        {"capabilities", capabilities()},
        {"ttlMs", JsonMake::number(McpProtocol::LIST_TTL_MS)},
        {"cacheScope", JsonMake::string("public")},
        {"_meta", server_meta()},
    });

    return outcome;
}

McpOutcome McpHandshake::unsupported_version(const std::string& requested) {
    McpOutcome outcome = McpOutcome::failure(McpProtocol::UNSUPPORTED_VERSION, "Unsupported protocol version");
    outcome.data = JsonMake::object({
        {"supported", supported_versions()},
        {"requested", JsonMake::string(requested)},
    });

    return outcome;
}

bool McpHandshake::is_supported(const std::string& version) {
    bool is_modern = version == McpProtocol::MODERN_VERSION;

    return is_modern || is_handshake_version(version);
}

JsonValue McpHandshake::server_info() {
    return JsonMake::object({
        {"name", JsonMake::string(McpProtocol::SERVER_NAME)},
        {"version", JsonMake::string(McpProtocol::SERVER_VERSION)},
    });
}

// Discovery may come before the client picks a version, so it names the server even without _meta in the request.
JsonValue McpHandshake::server_meta() {
    return JsonMake::object({{std::string(McpProtocol::SERVER_INFO_KEY), server_info()}});
}

JsonValue McpHandshake::supported_versions() {
    std::vector<JsonValue> versions = {JsonMake::string(McpProtocol::MODERN_VERSION)};

    for (std::string_view version : McpProtocol::HANDSHAKE_VERSIONS) {
        versions.push_back(JsonMake::string(version));
    }

    return JsonMake::array(std::move(versions));
}

JsonValue McpHandshake::capabilities() {
    return JsonMake::object({{"tools", JsonMake::object({})}});
}
