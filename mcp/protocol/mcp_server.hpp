#pragma once

#include "mcp_protocol.hpp"

#include <iosfwd>
#include <optional>
#include <string>

// Reads one JSON-RPC message per line from stdin and writes each reply as one line to stdout; nothing else is
// ever written there, so the stream stays valid JSON-RPC.
class McpServer {
public:
    static void serve(std::istream& input, std::ostream& output);

private:
    static std::optional<JsonValue> answer_line(const std::string& line);
    static McpOutcome answer(const std::string& method, const JsonValue* params);
    static McpOutcome route(const std::string& method, const JsonValue* params);
    static void mark_modern(const std::string& method, JsonValue& result);
    static JsonValue envelope(const JsonValue& request_id, McpOutcome outcome);
};
