#include "mcp_server.hpp"
#include "crawl_tool.hpp"
#include "json_make.hpp"
#include "json_reader.hpp"
#include "json_writer.hpp"
#include "mcp_handshake.hpp"

#include <istream>
#include <ostream>

namespace {

// JSON-RPC ids are strings or numbers; MCP never allows null.
bool is_valid_id(const JsonValue* request_id) {
    if (request_id == nullptr) {
        return false;
    }

    return request_id->type == JsonValue::Type::STRING || request_id->type == JsonValue::Type::NUMBER;
}

}

void McpServer::serve(std::istream& input, std::ostream& output) {
    for (std::string line; std::getline(input, line);) {
        std::optional<JsonValue> reply = answer_line(line);

        if (reply.has_value()) {
            output << JsonWriter::write(*reply) << '\n' << std::flush;
        }
    }
}

// Notifications (no id) get no reply, as JSON-RPC asks; a line that is not a request gets an error with a null id.
std::optional<JsonValue> McpServer::answer_line(const std::string& line) {
    JsonValue request;
    JsonReader reader(line);

    if (line.find_first_not_of(" \t\r") == std::string::npos) {
        return std::nullopt;
    }
    if (!reader.read(request)) {
        return envelope(JsonValue(), McpOutcome::failure(McpProtocol::PARSE_ERROR, "Parse error: " + reader.error()));
    }

    const JsonValue* request_id = JsonMake::field(&request, "id");
    const JsonValue* method = JsonMake::field(&request, "method");
    bool has_id = is_valid_id(request_id);
    bool has_method = method != nullptr && method->type == JsonValue::Type::STRING;
    bool is_notification = has_method && request_id == nullptr;

    if (is_notification) {
        return std::nullopt;
    }
    if (!has_id || !has_method) {
        McpOutcome invalid = McpOutcome::failure(McpProtocol::INVALID_REQUEST, "A request needs an id and a method");

        return envelope(has_id ? *request_id : JsonValue(), std::move(invalid));
    }

    return envelope(*request_id, answer(method->text, JsonMake::field(&request, "params")));
}

// A request that names its version in _meta is a stateless one: the version must be known, and the result says
// who answered.
McpOutcome McpServer::answer(const std::string& method, const JsonValue* params) {
    const JsonValue* version = JsonMake::field(JsonMake::field(params, "_meta"), McpProtocol::VERSION_KEY);
    bool is_modern = version != nullptr;

    if (is_modern && version->type != JsonValue::Type::STRING) {
        return McpOutcome::failure(McpProtocol::INVALID_PARAMS, "The protocol version in _meta must be a string");
    }
    if (is_modern && !McpHandshake::is_supported(version->text)) {
        return McpHandshake::unsupported_version(version->text);
    }

    McpOutcome outcome = route(method, params);

    if (is_modern && outcome.code == 0) {
        mark_modern(method, outcome.result);
    }

    return outcome;
}

McpOutcome McpServer::route(const std::string& method, const JsonValue* params) {
    McpOutcome outcome;

    if (method == "initialize") {
        return McpHandshake::initialize(params);
    }
    if (method == "server/discover") {
        return McpHandshake::discover();
    }
    if (method == "tools/call") {
        return CrawlTool::call(params);
    }
    if (method == "tools/list") {
        outcome.result = JsonMake::object({{"tools", JsonMake::array({CrawlTool::definition()})}});

        return outcome;
    }
    if (method == "ping") {
        outcome.result = JsonMake::object({});

        return outcome;
    }

    return McpOutcome::failure(McpProtocol::METHOD_NOT_FOUND, "Method not found: " + method);
}

void McpServer::mark_modern(const std::string& method, JsonValue& result) {
    bool has_type = JsonMake::field(&result, "resultType") != nullptr;

    if (!has_type) {
        result.fields.emplace_back("resultType", JsonMake::string("complete"));
    }
    if (method == "tools/list") {
        result.fields.emplace_back("ttlMs", JsonMake::number(McpProtocol::LIST_TTL_MS));
        result.fields.emplace_back("cacheScope", JsonMake::string("public"));
    }

    if (JsonMake::field(&result, "_meta") == nullptr) {
        result.fields.emplace_back("_meta", McpHandshake::server_meta());
    }
}

JsonValue McpServer::envelope(const JsonValue& request_id, McpOutcome outcome) {
    std::vector<std::pair<std::string, JsonValue>> fields = {{"jsonrpc", JsonMake::string("2.0")}, {"id", request_id}};

    if (outcome.code == 0) {
        fields.emplace_back("result", std::move(outcome.result));

        return JsonMake::object(std::move(fields));
    }

    std::vector<std::pair<std::string, JsonValue>> error = {
        {"code", JsonMake::number(outcome.code)},
        {"message", JsonMake::string(outcome.message)},
    };

    if (outcome.data.type != JsonValue::Type::NUL) {
        error.emplace_back("data", std::move(outcome.data));
    }

    fields.emplace_back("error", JsonMake::object(std::move(error)));

    return JsonMake::object(std::move(fields));
}
