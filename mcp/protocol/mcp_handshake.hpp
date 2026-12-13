#pragma once

#include "mcp_protocol.hpp"

#include <string>

// How a client learns what this server speaks: initialize for the older revisions, server/discover for the
// stateless one, and the error that lists the versions when a request names one this server lacks.
class McpHandshake {
public:
    static McpOutcome initialize(const JsonValue* params);
    static McpOutcome discover();
    static McpOutcome unsupported_version(const std::string& requested);
    static bool is_supported(const std::string& version);
    static JsonValue server_info();
    static JsonValue server_meta();

private:
    static JsonValue supported_versions();
    static JsonValue capabilities();
};
