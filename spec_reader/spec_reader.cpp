#include "spec_reader.hpp"
#include "json_reader.hpp"

#include <algorithm>
#include <unordered_map>
#include <unordered_set>

namespace {
constexpr std::string_view REQUIRED_KEYS[] = {"name", "extensions", "scope"};
}

const std::string& SpecReader::error() const { return error_; }

bool SpecReader::read(std::string_view json_text, LanguageSpec& out_spec) {
    JsonValue root;
    JsonReader reader(json_text);

    if (!reader.read(root)) {
        return fail("bad JSON: " + reader.error());
    }

    if (root.type != JsonValue::Type::OBJECT) {
        return fail("a spec must be a JSON object");
    }

    std::unordered_set<std::string> seen_keys;

    for (const auto& [key, value] : root.fields) {
        if (!seen_keys.insert(key).second) {
            return fail("key \"" + key + "\" is given twice");
        }

        if (!read_field(key, value, out_spec)) {
            return false;
        }
    }

    for (std::string_view key : REQUIRED_KEYS) {
        if (!seen_keys.contains(std::string(key))) {
            return fail("missing required key \"" + std::string(key) + "\"");
        }
    }

    bool has_openers = !out_spec.block_openers.empty() || !out_spec.line_openers.empty();

    return out_spec.scope != ScopeMode::END_KEYWORD || has_openers
           || fail("scope \"end_keyword\" needs \"block_openers\" or \"line_openers\"");
}

bool SpecReader::read_field(
    const std::string& key,
    const JsonValue& value,
    LanguageSpec& out_spec
) {
    using Handler = bool (SpecReader::*)(const JsonValue&, LanguageSpec&);
    static const std::unordered_map<std::string, Handler> HANDLERS = {
        {"name", &SpecReader::read_name},
        {"extensions", &SpecReader::read_extensions},
        {"scope", &SpecReader::read_scope},
        {"line_comment", &SpecReader::read_line_comment},
        {"block_comment", &SpecReader::read_block_comment},
        {"triple_quotes", &SpecReader::read_triple_quotes},
        {"backtick_strings", &SpecReader::read_backtick_strings},
        {"declarations", &SpecReader::read_declarations},
        {"method_style", &SpecReader::read_method_style},
        {"arrow_assigns", &SpecReader::read_arrow_assigns},
        {"colon_methods", &SpecReader::read_colon_methods},
        {"block_openers", &SpecReader::read_block_openers},
        {"line_openers", &SpecReader::read_line_openers},
    };
    auto found = HANDLERS.find(key);

    if (found == HANDLERS.end()) {
        return fail("unknown key \"" + key + "\"");
    }

    return (this->*found->second)(value, out_spec);
}

bool SpecReader::read_name(const JsonValue& value, LanguageSpec& out_spec) {
    bool is_name = value.type == JsonValue::Type::STRING && !value.text.empty();
    out_spec.name = value.text;

    return is_name || fail("\"name\" must be a non-empty string");
}

bool SpecReader::read_extensions(const JsonValue& value, LanguageSpec& out_spec) {
    if (!read_texts(value, "extensions", out_spec.extensions)) {
        return false;
    }

    auto is_bad = [](const std::string& extension) { return extension.size() < 2 || extension[0] != '.'; };
    bool is_valid = !out_spec.extensions.empty() && std::none_of(
        out_spec.extensions.begin(), out_spec.extensions.end(), is_bad);

    return is_valid || fail("\"extensions\" must list names like \".py\"");
}

bool SpecReader::read_scope(const JsonValue& value, LanguageSpec& out_spec) {
    static const std::unordered_map<std::string, ScopeMode> SCOPES = {
        {"braces", ScopeMode::BRACES},
        {"indent", ScopeMode::INDENT},
        {"end_keyword", ScopeMode::END_KEYWORD},
    };
    auto found = SCOPES.find(value.text);
    bool is_known = value.type == JsonValue::Type::STRING && found != SCOPES.end();

    if (!is_known) {
        return fail("\"scope\" must be \"braces\", \"indent\" or \"end_keyword\"");
    }

    out_spec.scope = found->second;

    return true;
}

bool SpecReader::read_line_comment(const JsonValue& value, LanguageSpec& out_spec) {
    out_spec.line_comment = value.text;

    return value.type == JsonValue::Type::STRING || fail("\"line_comment\" must be a string");
}

bool SpecReader::read_block_comment(const JsonValue& value, LanguageSpec& out_spec) {
    std::vector<std::string> marks;
    bool is_pair = read_texts(value, "block_comment", marks) && (marks.empty() || marks.size() == 2);
    bool has_empty_mark = std::any_of(marks.begin(), marks.end(), [](const std::string& mark) { return mark.empty(); });

    if (!is_pair || has_empty_mark) {
        return fail("\"block_comment\" must be [] or [\"open\", \"close\"]");
    }

    out_spec.block_open = marks.empty() ? "" : marks[0];
    out_spec.block_close = marks.empty() ? "" : marks[1];

    return true;
}

bool SpecReader::read_triple_quotes(const JsonValue& value, LanguageSpec& out_spec) {
    return read_flag(value, "triple_quotes", out_spec.triple_quotes);
}

bool SpecReader::read_backtick_strings(const JsonValue& value, LanguageSpec& out_spec) {
    return read_flag(value, "backtick_strings", out_spec.backtick_strings);
}
