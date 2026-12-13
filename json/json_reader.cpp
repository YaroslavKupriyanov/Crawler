#include "json_reader.hpp"

#include <cctype>

namespace {
// A spec is a shallow object: deeper nesting can only be a mistake, and unbounded recursion could crash the host.
constexpr int MAX_DEPTH = 32;
}

JsonReader::JsonReader(std::string_view source) : source_(source) {}

const std::string& JsonReader::error() const { return error_; }

bool JsonReader::read(JsonValue& out_value) {
    if (!read_value(out_value)) {
        return false;
    }

    skip_space();

    return pos_ == source_.size() || fail("unexpected text after the value");
}

bool JsonReader::read_value(JsonValue& out_value) {
    skip_space();

    if (pos_ >= source_.size()) {
        return fail("unexpected end of text");
    }

    char symbol = source_[pos_];

    if (symbol == '{') {
        return read_object(out_value);
    }

    if (symbol == '[') {
        return read_array(out_value);
    }

    if (symbol == '"') {
        out_value.type = JsonValue::Type::STRING;

        return read_string(out_value.text);
    }

    bool is_number = symbol == '-' || std::isdigit(static_cast<unsigned char>(symbol));

    return is_number ? read_number(out_value) : read_literal(out_value);
}

bool JsonReader::read_object(JsonValue& out_value) {
    out_value.type = JsonValue::Type::OBJECT;

    if (!enter_nesting() || !expect('{')) {
        return false;
    }

    bool is_empty = consume('}');

    while (!is_empty) {
        std::string key;
        JsonValue value;

        bool is_field = read_string(key) && expect(':') && read_value(value);

        if (!is_field) {
            return false;
        }

        out_value.fields.emplace_back(std::move(key), std::move(value));

        if (!consume(',')) {
            break;
        }
    }

    --depth_;

    return is_empty || expect('}');
}

bool JsonReader::read_array(JsonValue& out_value) {
    out_value.type = JsonValue::Type::ARRAY;

    if (!enter_nesting() || !expect('[')) {
        return false;
    }

    bool is_empty = consume(']');

    while (!is_empty) {
        JsonValue item;

        if (!read_value(item)) {
            return false;
        }

        out_value.items.push_back(std::move(item));

        if (!consume(',')) {
            break;
        }
    }

    --depth_;

    return is_empty || expect(']');
}

bool JsonReader::enter_nesting() {
    return ++depth_ <= MAX_DEPTH || fail("nesting too deep");
}

bool JsonReader::consume(char symbol) {
    skip_space();
    bool is_match = pos_ < source_.size() && source_[pos_] == symbol;
    pos_ += is_match;

    return is_match;
}

bool JsonReader::expect(char symbol) {
    return consume(symbol) || fail(std::string("expected '") + symbol + "'");
}

void JsonReader::skip_space() {
    while (pos_ < source_.size() && std::isspace(static_cast<unsigned char>(source_[pos_]))) {
        ++pos_;
    }
}

bool JsonReader::fail(const std::string& message) {
    error_ = error_.empty() ? message + " at offset " + std::to_string(pos_) : error_;

    return false;
}
