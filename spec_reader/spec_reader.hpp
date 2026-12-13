#pragma once

#include "json_value.hpp"
#include "language_spec.hpp"

#include <string>
#include <string_view>
#include <vector>

// Reads one language spec from JSON, strictly: an unknown key, a wrong type or a missing required key is an error
// that names itself, so a broken slot is reported instead of read half right.
class SpecReader {
public:
    const std::string& error() const;
    bool read(std::string_view json_text, LanguageSpec& out_spec);

private:
    bool read_field(
        const std::string& key,
        const JsonValue& value,
        LanguageSpec& out_spec
    );
    bool read_name(const JsonValue& value, LanguageSpec& out_spec);
    bool read_extensions(const JsonValue& value, LanguageSpec& out_spec);
    bool read_scope(const JsonValue& value, LanguageSpec& out_spec);
    bool read_line_comment(const JsonValue& value, LanguageSpec& out_spec);
    bool read_block_comment(const JsonValue& value, LanguageSpec& out_spec);
    bool read_triple_quotes(const JsonValue& value, LanguageSpec& out_spec);
    bool read_backtick_strings(const JsonValue& value, LanguageSpec& out_spec);
    bool read_declarations(const JsonValue& value, LanguageSpec& out_spec);
    bool read_method_style(const JsonValue& value, LanguageSpec& out_spec);
    bool read_arrow_assigns(const JsonValue& value, LanguageSpec& out_spec);
    bool read_colon_methods(const JsonValue& value, LanguageSpec& out_spec);
    bool read_block_openers(const JsonValue& value, LanguageSpec& out_spec);
    bool read_line_openers(const JsonValue& value, LanguageSpec& out_spec);
    bool read_words(
        const JsonValue& value,
        const std::string& key,
        std::vector<std::string>& out_words
    );
    bool read_texts(
        const JsonValue& value,
        const std::string& key,
        std::vector<std::string>& out_texts
    );
    bool read_flag(
        const JsonValue& value,
        const std::string& key,
        bool& out_flag
    );
    bool fail(const std::string& message);

    std::string error_;
};
