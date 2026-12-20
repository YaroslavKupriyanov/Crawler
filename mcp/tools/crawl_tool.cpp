#include "crawl_tool.hpp"
#include "crawl_guide.hpp"
#include "crawler_request.hpp"
#include "json_make.hpp"

namespace {

constexpr std::string_view TOOL_NAME = "crawl";
constexpr std::string_view BLOCKED_PREFIX = "Access to sensitive";
constexpr std::string_view PATH_HELP = "Repository or folder root, or one file; ~ is expanded.";
constexpr std::string_view QUERIES_HELP =
    "Every target of a step in one list: 'file:symbol', 'file:L10-50', 'file:*', 'Class.method' or a bare "
    "filename. Leave it out to get the folder map.";

}

JsonValue CrawlTool::definition() {
    return JsonMake::object({
        {"name", JsonMake::string(TOOL_NAME)},
        {"title", JsonMake::string("Crawler")},
        {"description", JsonMake::string(CRAWL_GUIDE)},
        {"inputSchema", input_schema()},
        {"annotations", JsonMake::object({
            {"readOnlyHint", JsonMake::boolean(true)},
            {"openWorldHint", JsonMake::boolean(false)},
        })},
    });
}

// A refused secret or a failed crawl is the tool's answer, not a protocol fault, so it comes back as a result
// marked as an error.
McpOutcome CrawlTool::call(const JsonValue* params) {
    const JsonValue* name = JsonMake::field(params, "name");
    const JsonValue* arguments = JsonMake::field(params, "arguments");
    const JsonValue* path = JsonMake::field(arguments, "path");
    std::string joined_queries;

    if (name == nullptr || name->text != TOOL_NAME) {
        return McpOutcome::failure(McpProtocol::INVALID_PARAMS, "Unknown tool; this server has only \"crawl\"");
    }
    if (path == nullptr || !is_clean_text(*path)) {
        return McpOutcome::failure(McpProtocol::INVALID_PARAMS, "\"path\" must be a non-empty string");
    }
    if (!join_queries(JsonMake::field(arguments, "queries"), joined_queries)) {
        return McpOutcome::failure(McpProtocol::INVALID_PARAMS, "\"queries\" must be a list of strings");
    }

    std::string reply = CrawlerRequest::run(path->text.c_str(), joined_queries.c_str());
    bool is_error = reply.starts_with(BLOCKED_PREFIX) || reply.starts_with(CrawlerRequest::FAILED_PREFIX);
    JsonValue text_block = JsonMake::object({{"type", JsonMake::string("text")}, {"text", JsonMake::string(reply)}});
    McpOutcome outcome;
    outcome.result = JsonMake::object({
        {"content", JsonMake::array({std::move(text_block)})},
        {"isError", JsonMake::boolean(is_error)},
    });

    return outcome;
}

JsonValue CrawlTool::input_schema() {
    JsonValue path_schema = JsonMake::object({
        {"type", JsonMake::string("string")},
        {"description", JsonMake::string(PATH_HELP)},
    });
    JsonValue queries_schema = JsonMake::object({
        {"type", JsonMake::string("array")},
        {"items", JsonMake::object({{"type", JsonMake::string("string")}})},
        {"description", JsonMake::string(QUERIES_HELP)},
    });

    return JsonMake::object({
        {"type", JsonMake::string("object")},
        {"properties", JsonMake::object({{"path", path_schema}, {"queries", queries_schema}})},
        {"required", JsonMake::array({JsonMake::string("path")})},
        {"additionalProperties", JsonMake::boolean(false)},
    });
}

// The request takes queries as one newline-joined C string, so a query may not hold a newline or a NUL; empty
// queries are skipped.
bool CrawlTool::join_queries(const JsonValue* queries, std::string& out_joined) {
    if (queries == nullptr) {
        return true;
    }
    if (queries->type != JsonValue::Type::ARRAY) {
        return false;
    }

    for (const JsonValue& query : queries->items) {
        bool is_string = query.type == JsonValue::Type::STRING;
        bool is_single_line = query.text.find_first_of(std::string_view("\n\0", 2)) == std::string::npos;

        if (!is_string || !is_single_line) {
            return false;
        }
        if (!query.text.empty()) {
            out_joined += out_joined.empty() ? query.text : "\n" + query.text;
        }
    }

    return true;
}

// The request reads a C string, so a NUL would silently cut the path short.
bool CrawlTool::is_clean_text(const JsonValue& value) {
    bool is_string = value.type == JsonValue::Type::STRING;

    return is_string && !value.text.empty() && value.text.find('\0') == std::string::npos;
}
