#include "json_reader.hpp"

#include <cctype>
#include <cstdint>

namespace {

constexpr std::string_view ESCAPE_CODES = "\"\\/bfnrt";
constexpr std::string_view ESCAPE_CHARS = "\"\\/\b\f\n\r\t";

void append_utf8(uint32_t code_point, std::string& out_text) {
    if (code_point < 0x80) {
        out_text += static_cast<char>(code_point);
    } else if (code_point < 0x800) {
        out_text += static_cast<char>(0xC0 | (code_point >> 6));
        out_text += static_cast<char>(0x80 | (code_point & 0x3F));
    } else if (code_point < 0x10000) {
        out_text += static_cast<char>(0xE0 | (code_point >> 12));
        out_text += static_cast<char>(0x80 | ((code_point >> 6) & 0x3F));
        out_text += static_cast<char>(0x80 | (code_point & 0x3F));
    } else {
        out_text += static_cast<char>(0xF0 | (code_point >> 18));
        out_text += static_cast<char>(0x80 | ((code_point >> 12) & 0x3F));
        out_text += static_cast<char>(0x80 | ((code_point >> 6) & 0x3F));
        out_text += static_cast<char>(0x80 | (code_point & 0x3F));
    }
}

}

bool JsonReader::read_escape(std::string& out_text) {
    if (pos_ >= source_.size()) {
        return fail("unterminated escape");
    }

    char code = source_[pos_++];
    size_t code_index = ESCAPE_CODES.find(code);

    if (code_index != std::string_view::npos) {
        out_text += ESCAPE_CHARS[code_index];

        return true;
    }

    return code == 'u' ? read_unicode(out_text) : fail("unknown escape");
}

bool JsonReader::read_unicode(std::string& out_text) {
    uint32_t code_point = 0;

    if (!read_hex4(code_point)) {
        return false;
    }

    bool is_high = code_point >= 0xD800 && code_point <= 0xDBFF;
    bool is_low = code_point >= 0xDC00 && code_point <= 0xDFFF;

    if (is_high) {
        return read_low_surrogate(code_point, out_text);
    }
    if (is_low) {
        return fail("lone low surrogate");
    }

    append_utf8(code_point, out_text);

    return true;
}

// A character outside the basic plane comes as two escapes, high then low (\ud83d\ude00).
bool JsonReader::read_low_surrogate(uint32_t high, std::string& out_text) {
    uint32_t low = 0;

    if (source_.substr(pos_, 2) != "\\u") {
        return fail("high surrogate without a low one");
    }

    pos_ += 2;

    if (!read_hex4(low)) {
        return false;
    }
    if (low < 0xDC00 || low > 0xDFFF) {
        return fail("high surrogate without a low one");
    }

    append_utf8(0x10000 + ((high - 0xD800) << 10) + (low - 0xDC00), out_text);

    return true;
}

bool JsonReader::read_hex4(uint32_t& out_code) {
    for (int digit = 0; digit < 4; ++digit) {
        char symbol = pos_ < source_.size() ? source_[pos_++] : '\0';

        if (!std::isxdigit(static_cast<unsigned char>(symbol))) {
            return fail("bad \\u escape");
        }

        int nibble = std::isdigit(static_cast<unsigned char>(symbol)) ? symbol - '0' : (symbol | 0x20) - 'a' + 10;
        out_code = out_code * 16 + static_cast<uint32_t>(nibble);
    }

    return true;
}
