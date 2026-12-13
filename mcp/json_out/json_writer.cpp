#include "json_writer.hpp"

#include <array>
#include <cstdio>

namespace {

constexpr std::string_view REPLACEMENT_CHAR = "\xEF\xBF\xBD";
constexpr std::string_view SHORT_ESCAPES = "\"\\\b\f\n\r\t";
constexpr std::string_view SHORT_CODES = "\"\\bfnrt";

// Well-formed UTF-8 by lead byte (Unicode table 3-7): the sequence length and the range of its second byte.
struct Utf8Lead {
    unsigned char first;
    unsigned char last;
    size_t length;
    unsigned char second_min;
    unsigned char second_max;
};

constexpr std::array<Utf8Lead, 8> UTF8_LEADS = {{
    {0xC2, 0xDF, 2, 0x80, 0xBF},
    {0xE0, 0xE0, 3, 0xA0, 0xBF},
    {0xE1, 0xEC, 3, 0x80, 0xBF},
    {0xED, 0xED, 3, 0x80, 0x9F},
    {0xEE, 0xEF, 3, 0x80, 0xBF},
    {0xF0, 0xF0, 4, 0x90, 0xBF},
    {0xF1, 0xF3, 4, 0x80, 0xBF},
    {0xF4, 0xF4, 4, 0x80, 0x8F},
}};

bool has_tail(
    std::string_view text,
    size_t pos,
    const Utf8Lead& lead
) {
    if (pos + lead.length > text.size()) {
        return false;
    }

    for (size_t idx = 1; idx < lead.length; ++idx) {
        unsigned char next = static_cast<unsigned char>(text[pos + idx]);
        unsigned char min_byte = idx == 1 ? lead.second_min : 0x80;
        unsigned char max_byte = idx == 1 ? lead.second_max : 0xBF;

        if (next < min_byte || next > max_byte) {
            return false;
        }
    }

    return true;
}

}

std::string JsonWriter::write(const JsonValue& value) {
    std::string out;
    append_value(value, out);

    return out;
}

void JsonWriter::append_value(const JsonValue& value, std::string& out) {
    switch (value.type) {
        case JsonValue::Type::NUL:
            out += "null";
            break;
        case JsonValue::Type::BOOL:
            out += value.flag ? "true" : "false";
            break;
        case JsonValue::Type::NUMBER:
            out += value.text;
            break;
        case JsonValue::Type::STRING:
            append_string(value.text, out);
            break;
        case JsonValue::Type::ARRAY:
            append_items(value, out);
            break;
        case JsonValue::Type::OBJECT:
            append_fields(value, out);
            break;
    }
}

void JsonWriter::append_items(const JsonValue& value, std::string& out) {
    out += '[';

    for (size_t idx = 0; idx < value.items.size(); ++idx) {
        out += idx == 0 ? "" : ",";
        append_value(value.items[idx], out);
    }

    out += ']';
}

void JsonWriter::append_fields(const JsonValue& value, std::string& out) {
    out += '{';

    for (size_t idx = 0; idx < value.fields.size(); ++idx) {
        out += idx == 0 ? "" : ",";
        append_string(value.fields[idx].first, out);
        out += ':';
        append_value(value.fields[idx].second, out);
    }

    out += '}';
}

void JsonWriter::append_string(std::string_view text, std::string& out) {
    out += '"';
    size_t pos = 0;

    while (pos < text.size()) {
        unsigned char symbol = static_cast<unsigned char>(text[pos]);

        if (append_escape(symbol, out)) {
            ++pos;
            continue;
        }

        size_t length = utf8_length(text, pos);
        out += length == 0 ? REPLACEMENT_CHAR : text.substr(pos, length);
        pos += length == 0 ? 1 : length;
    }

    out += '"';
}

// Quotes, backslashes and control characters are escaped; everything else is copied as UTF-8.
bool JsonWriter::append_escape(unsigned char symbol, std::string& out) {
    size_t short_index = SHORT_ESCAPES.find(static_cast<char>(symbol));

    if (short_index != std::string_view::npos) {
        out += '\\';
        out += SHORT_CODES[short_index];

        return true;
    }
    if (symbol >= 0x20) {
        return false;
    }

    char code[7];
    std::snprintf(code, sizeof(code), "\\u%04x", symbol);
    out += code;

    return true;
}

// The byte length of the well-formed UTF-8 character at pos, or 0 when the bytes there are not one.
size_t JsonWriter::utf8_length(std::string_view text, size_t pos) {
    unsigned char lead_byte = static_cast<unsigned char>(text[pos]);

    if (lead_byte < 0x80) {
        return 1;
    }

    for (const Utf8Lead& lead : UTF8_LEADS) {
        bool is_match = lead_byte >= lead.first && lead_byte <= lead.last;

        if (is_match) {
            return has_tail(text, pos, lead) ? lead.length : 0;
        }
    }

    return 0;
}
