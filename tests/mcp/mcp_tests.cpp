#include "mcp_tests.hpp"
#include "json_reader.hpp"
#include "mcp_server.hpp"

#include <filesystem>
#include <sstream>

namespace {

const std::string MODERN_META = "\"_meta\": {\"io.modelcontextprotocol/protocolVersion\": \"2026-07-28\"}";

std::string request(
    const std::string& request_id,
    const std::string& method,
    const std::string& params
) {
    std::string head = "{\"jsonrpc\": \"2.0\", \"id\": " + request_id;

    return head + ", \"method\": \"" + method + "\", \"params\": " + params + "}";
}

std::string crawl_call(const std::string& arguments) {
    return request("3", "tools/call", "{\"name\": \"crawl\", \"arguments\": " + arguments + "}");
}

}

void McpTests::run(TestReport& report) {
    for (const std::vector<McpCase>& cases : {handshake_cases(), tool_cases(), malformed_cases()}) {
        for (const McpCase& mcp_case : cases) {
            check(report, mcp_case);
        }
    }
}

std::vector<McpCase> McpTests::handshake_cases() {
    return {
        {"initialize echoes a known version", request("1", "initialize", "{\"protocolVersion\": \"2025-06-18\"}"),
         {"\"protocolVersion\":\"2025-06-18\"", "\"serverInfo\":{\"name\":\"crawler\"", "\"tools\":{}"}},
        {"initialize offers the newest handshake version", request("1", "initialize", "{\"protocolVersion\": \"1.0\"}"),
         {"\"protocolVersion\":\"2025-11-25\""}},
        {"notification gets no reply", "{\"jsonrpc\": \"2.0\", \"method\": \"notifications/initialized\"}", {}},
        {"ping keeps a string id", request("\"a1\"", "ping", "{}"), {"\"id\":\"a1\",\"result\":{}"}},
        {"discover lists both eras", request("2", "server/discover", "{" + MODERN_META + "}"),
         {"\"supportedVersions\":[\"2026-07-28\",\"2025-11-25\"", "\"2024-11-05\"]", "\"ttlMs\":3600000",
          "\"resultType\":\"complete\"", "\"io.modelcontextprotocol/serverInfo\""}},
        {"blind discover still names the server", request("2", "server/discover", "{}"),
         {"\"supportedVersions\"", "\"io.modelcontextprotocol/serverInfo\""}},
        {"non-string modern version",
         request("2", "tools/list", "{\"_meta\": {\"io.modelcontextprotocol/protocolVersion\": null}}"),
         {"\"code\":-32602", "must be a string"}},
        {"modern tools/list is cacheable", request("2", "tools/list", "{" + MODERN_META + "}"),
         {"\"cacheScope\":\"public\"", "\"resultType\":\"complete\""}},
        {"unknown modern version lists the supported ones",
         request("2", "tools/list", "{\"_meta\": {\"io.modelcontextprotocol/protocolVersion\": \"1900-01-01\"}}"),
         {"\"code\":-32022", "\"requested\":\"1900-01-01\"", "\"supported\":[\"2026-07-28\""}},
    };
}

std::vector<McpCase> McpTests::tool_cases() {
    std::string go_dir = (std::filesystem::path(CRAWLER_TESTS_DIR) / "langs/fixtures/go").string();

    return {
        {"tools/list offers crawl with the guide", request("7", "tools/list", "{}"),
         {"\"id\":7", "\"name\":\"crawl\"", "Cost ladder", "\"required\":[\"path\"]", "\"readOnlyHint\":true"}},
        {"crawl maps a folder", crawl_call("{\"path\": \"" + go_dir + "\"}"),
         {"server.go (35L)", "Server.Start[L20-25]", "\"isError\":false"}},
        {"crawl batches queries", crawl_call("{\"path\": \"" + go_dir + "\", \"queries\": [\"Server.Start\", \"\"]}"),
         {"func (s *Server) Start", "\"isError\":false"}},
        {"refused secret is a tool error", crawl_call("{\"path\": \"~/.ssh\"}"),
         {"Access to sensitive path blocked", "\"isError\":true"}},
        {"crawl without a path", crawl_call("{}"), {"\"code\":-32602", "\\\"path\\\""}},
        {"crawl with a number path", crawl_call("{\"path\": 5}"), {"\"code\":-32602"}},
        {"crawl with a NUL in the path", crawl_call("{\"path\": \"/tmp\\u0000x\"}"), {"\"code\":-32602"}},
        {"crawl with queries as a string", crawl_call("{\"path\": \"/tmp\", \"queries\": \"a\"}"),
         {"\"code\":-32602", "list of strings"}},
        {"crawl with a newline in a query", crawl_call("{\"path\": \"/tmp\", \"queries\": [\"a\\nb\"]}"),
         {"\"code\":-32602"}},
        {"unknown tool", request("3", "tools/call", "{\"name\": \"grep\"}"), {"\"code\":-32602", "only \\\"crawl\\\""}},
    };
}

std::vector<McpCase> McpTests::malformed_cases() {
    return {
        {"unknown method", request("4", "resources/list", "{}"), {"\"code\":-32601", "resources/list"}},
        {"broken JSON", "{\"jsonrpc\": ", {"\"id\":null", "\"code\":-32700"}},
        {"batch arrays are not requests", "[1, 2]", {"\"id\":null", "\"code\":-32600"}},
        {"object id is refused", "{\"id\": {}, \"method\": \"ping\"}", {"\"id\":null", "\"code\":-32600"}},
        {"request without a method", "{\"id\": 9}", {"\"id\":9", "\"code\":-32600"}},
        {"object without id or method", "{\"foo\": 1}", {"\"id\":null", "\"code\":-32600"}},
        {"blank line gets no reply", "  \r", {}},
    };
}

// The reply must be exactly one line of valid JSON, or nothing when no reply is due.
void McpTests::check(TestReport& report, const McpCase& mcp_case) {
    std::istringstream input(mcp_case.request + "\n");
    std::ostringstream output;
    McpServer::serve(input, output);
    std::string reply = output.str();
    bool is_silent = mcp_case.must_have.empty();
    bool is_one_line = !reply.empty() && reply.find('\n') == reply.size() - 1;
    JsonValue parsed;
    bool is_valid = is_one_line && JsonReader(reply.substr(0, reply.size() - 1)).read(parsed);
    std::string problems = is_silent == reply.empty() ? "" : " wrong reply count";
    problems += is_silent || is_valid ? "" : " not one line of valid JSON";

    for (const std::string& text : mcp_case.must_have) {
        problems += reply.find(text) == std::string::npos ? " missing [" + text + "]" : "";
    }

    report.expect(problems.empty(), "mcp " + mcp_case.name, problems + " | reply: " + reply.substr(0, 200));
}
