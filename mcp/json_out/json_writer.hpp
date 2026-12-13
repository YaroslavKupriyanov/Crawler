#pragma once

#include "json_value.hpp"

#include <cstddef>
#include <string>
#include <string_view>

// Writes a JSON value as one line. File text may hold any bytes, so broken UTF-8 becomes U+FFFD and the reply
// always parses.
class JsonWriter {
public:
    static std::string write(const JsonValue& value);

private:
    static void append_value(const JsonValue& value, std::string& out);
    static void append_items(const JsonValue& value, std::string& out);
    static void append_fields(const JsonValue& value, std::string& out);
    static void append_string(std::string_view text, std::string& out);
    static bool append_escape(unsigned char symbol, std::string& out);
    static size_t utf8_length(std::string_view text, size_t pos);
};
