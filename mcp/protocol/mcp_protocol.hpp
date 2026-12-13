#pragma once

#include "json_value.hpp"

#include <array>
#include <string>
#include <string_view>
#include <utility>

// MCP over stdio. The newest revision is stateless: every request names its version in _meta and there is no
// handshake. The older revisions open with initialize; this server speaks both, as the spec's dual-era server.
namespace McpProtocol {

inline constexpr std::string_view MODERN_VERSION = "2026-07-28";
inline constexpr std::array<std::string_view, 4> HANDSHAKE_VERSIONS = {
    "2025-11-25",
    "2025-06-18",
    "2025-03-26",
    "2024-11-05",
};
inline constexpr std::string_view VERSION_KEY = "io.modelcontextprotocol/protocolVersion";
inline constexpr std::string_view SERVER_INFO_KEY = "io.modelcontextprotocol/serverInfo";
inline constexpr std::string_view SERVER_NAME = "crawler";
inline constexpr std::string_view SERVER_VERSION = CRAWLER_VERSION;
// The tool list never changes while the server runs, so clients may cache it for an hour.
inline constexpr long long LIST_TTL_MS = 3600000;

inline constexpr int PARSE_ERROR = -32700;
inline constexpr int INVALID_REQUEST = -32600;
inline constexpr int METHOD_NOT_FOUND = -32601;
inline constexpr int INVALID_PARAMS = -32602;
inline constexpr int UNSUPPORTED_VERSION = -32022;

}

// What a method answers: a result, or an error code with its message and optional data.
struct McpOutcome {
    JsonValue result;
    int code = 0;
    std::string message;
    JsonValue data;

    static McpOutcome failure(int code, std::string message) {
        McpOutcome outcome;
        outcome.code = code;
        outcome.message = std::move(message);

        return outcome;
    }
};
