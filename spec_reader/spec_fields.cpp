#include "spec_reader.hpp"

#include <algorithm>
#include <cctype>
#include <unordered_map>

// Declarations are [keyword, kind] pairs tried in order; the first keyword found on a line names its kind.
bool SpecReader::read_declarations(const JsonValue& value, LanguageSpec& out_spec) {
    if (value.type != JsonValue::Type::ARRAY) {
        return fail("\"declarations\" must be a list of [keyword, kind] pairs");
    }

    for (const JsonValue& pair : value.items) {
        std::vector<std::string> parts;
        bool is_pair = read_texts(pair, "declarations", parts) && parts.size() == 2;
        bool is_valid = is_pair && !parts[0].empty() && !parts[1].empty();

        if (!is_valid) {
            return fail("each declaration must be [\"keyword \", \"kind\"]");
        }

        out_spec.declarations.emplace_back(parts[0], parts[1]);
    }

    return true;
}

bool SpecReader::read_method_style(const JsonValue& value, LanguageSpec& out_spec) {
    static const std::unordered_map<std::string, MethodStyle> STYLES = {
        {"none", MethodStyle::NONE},
        {"c_typed", MethodStyle::C_TYPED},
        {"bare_brace", MethodStyle::BARE_BRACE},
        {"go_receiver", MethodStyle::GO_RECEIVER},
    };
    auto found = STYLES.find(value.text);
    bool is_known = value.type == JsonValue::Type::STRING && found != STYLES.end();

    if (!is_known) {
        return fail("\"method_style\" must be \"none\", \"c_typed\", \"bare_brace\" or \"go_receiver\"");
    }

    out_spec.method_style = found->second;

    return true;
}

bool SpecReader::read_arrow_assigns(const JsonValue& value, LanguageSpec& out_spec) {
    return read_flag(value, "arrow_assigns", out_spec.arrow_assigns);
}

bool SpecReader::read_colon_methods(const JsonValue& value, LanguageSpec& out_spec) {
    return read_flag(value, "colon_methods", out_spec.colon_methods);
}

bool SpecReader::read_block_openers(const JsonValue& value, LanguageSpec& out_spec) {
    return read_words(value, "block_openers", out_spec.block_openers);
}

bool SpecReader::read_line_openers(const JsonValue& value, LanguageSpec& out_spec) {
    return read_words(value, "line_openers", out_spec.line_openers);
}

// Opener words are matched as whole identifiers, so each must be one: "do", not "do |x|".
bool SpecReader::read_words(
    const JsonValue& value,
    const std::string& key,
    std::vector<std::string>& out_words
) {
    auto is_word_char = [](char symbol) { return std::isalnum(static_cast<unsigned char>(symbol)) || symbol == '_'; };
    auto is_word = [&](const std::string& word) {
        return !word.empty() && std::all_of(word.begin(), word.end(), is_word_char);
    };
    bool is_list = read_texts(value, key, out_words);

    bool is_all_words = std::all_of(out_words.begin(), out_words.end(), is_word);

    return is_list && (is_all_words || fail("\"" + key + "\" must list single words"));
}

bool SpecReader::read_texts(
    const JsonValue& value,
    const std::string& key,
    std::vector<std::string>& out_texts
) {
    if (value.type != JsonValue::Type::ARRAY) {
        return fail("\"" + key + "\" must be a list of strings");
    }

    for (const JsonValue& item : value.items) {
        if (item.type != JsonValue::Type::STRING) {
            return fail("\"" + key + "\" must be a list of strings");
        }

        out_texts.push_back(item.text);
    }

    return true;
}

bool SpecReader::read_flag(
    const JsonValue& value,
    const std::string& key,
    bool& out_flag
) {
    out_flag = value.flag;

    return value.type == JsonValue::Type::BOOL || fail("\"" + key + "\" must be true or false");
}

bool SpecReader::fail(const std::string& message) {
    error_ = error_.empty() ? message : error_;

    return false;
}
