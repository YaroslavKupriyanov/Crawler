#pragma once

#include "mcp_protocol.hpp"

#include <string>

// The one tool this server offers: the same request the library and the command line answer, described by
// crawler_guide.md.
class CrawlTool {
public:
    static JsonValue definition();
    static McpOutcome call(const JsonValue* params);

private:
    static JsonValue input_schema();
    static bool join_queries(const JsonValue* queries, std::string& out_joined);
    static bool is_clean_text(const JsonValue& value);
};
