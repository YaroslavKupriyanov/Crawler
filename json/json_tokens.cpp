#include "json_reader.hpp"

#include <cctype>
#include <cstdint>

namespace {
constexpr std::string_view NUMBER_CHARS = "+-.0123456789eE";

bool skip_digits(std::string_view text, size_t& pos) {
    size_t start = pos;

    while (pos < text.size() && std::isdigit(static_cast<unsigned char>(text[pos]))) {
        ++pos;
    }

    return pos > start;
}

// JSON's own grammar: -?(0|[1-9]digits)(.digits)?([eE][+-]?digits)?
bool is_number_text(std::string_view text) {
    size_t pos = text.starts_with('-') ? 1 : 0;
    size_t int_start = pos;

    if (!skip_digits(text, pos)) {
        return false;
    }

    bool has_leading_zero = text[int_start] == '0' && pos - int_start > 1;
    bool has_fraction = pos < text.size() && text[pos] == '.';

    if (has_leading_zero) {
        return false;
    }

    if (has_fraction && !skip_digits(text, ++pos)) {
        return false;
    }

    bool has_exponent = pos < text.size() && (text[pos] == 'e' || text[pos] == 'E');

    if (has_exponent) {
        ++pos;
        bool has_sign = pos < text.size() && (text[pos] == '+' || text[pos] == '-');
        pos += has_sign;

        return skip_digits(text, pos) && pos == text.size();
    }

    return pos == text.size();
}
}

bool JsonReader::read_string(std::string& out_text) {
    if (!consume('"')) {
        return fail("expected a string");
    }

    while (pos_ < source_.size()) {
        char symbol = source_[pos_++];

        if (symbol == '"') {
            return true;
        }

        bool is_plain = symbol != '\\';

        if (is_plain) {
            out_text += symbol;
        }

        if (!is_plain && !read_escape(out_text)) {
            return false;
        }
    }

    return fail("unterminated string");
}

bool JsonReader::read_number(JsonValue& out_value) {
    size_t end = source_.find_first_not_of(NUMBER_CHARS, pos_);
    end = end == std::string_view::npos ? source_.size() : end;
    out_value.type = JsonValue::Type::NUMBER;
    out_value.text = std::string(source_.substr(pos_, end - pos_));

    if (!is_number_text(out_value.text)) {
        return fail("bad number");
    }

    pos_ = end;

    return true;
}

bool JsonReader::read_literal(JsonValue& out_value) {
    std::string_view rest = source_.substr(pos_);

    if (rest.starts_with("true") || rest.starts_with("false")) {
        out_value.type = JsonValue::Type::BOOL;
        out_value.flag = rest.starts_with("true");
        pos_ += out_value.flag ? 4 : 5;

        return true;
    }

    if (rest.starts_with("null")) {
        pos_ += 4;

        return true;
    }

    return fail("unknown value");
}
