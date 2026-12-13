#pragma once

#include "test_report.hpp"

#include <string>
#include <vector>

// One line sent to the MCP server and what its reply line must hold; an empty must_have list means no reply.
struct McpCase {
    std::string name;
    std::string request;
    std::vector<std::string> must_have;
};

// The stdio server end to end: both protocol eras, the crawl tool, and every malformed request.
class McpTests {
public:
    static void run(TestReport& report);

private:
    static std::vector<McpCase> handshake_cases();
    static std::vector<McpCase> tool_cases();
    static std::vector<McpCase> malformed_cases();
    static void check(TestReport& report, const McpCase& mcp_case);
};

// Replies carry file text, so every byte sequence must come out as JSON a client can parse.
class JsonWriterTests {
public:
    static void run(TestReport& report);

private:
    static void check_escapes(TestReport& report);
    static void check_broken_utf8(TestReport& report);
    static void check_structure(TestReport& report);
};
