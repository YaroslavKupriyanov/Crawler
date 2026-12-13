#pragma once

#include "json_value.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

// A small strict JSON reader with no dependencies: language specs are the only JSON the crawler reads, and a bad
// spec must name its fault and position instead of crashing the crawler.
class JsonReader {
public:
    explicit JsonReader(std::string_view source);

    const std::string& error() const;
    bool read(JsonValue& out_value);

private:
    bool read_value(JsonValue& out_value);
    bool read_object(JsonValue& out_value);
    bool read_array(JsonValue& out_value);
    bool read_string(std::string& out_text);
    bool read_escape(std::string& out_text);
    bool read_unicode(std::string& out_text);
    bool read_low_surrogate(uint32_t high, std::string& out_text);
    bool read_hex4(uint32_t& out_code);
    bool read_number(JsonValue& out_value);
    bool read_literal(JsonValue& out_value);
    bool enter_nesting();
    bool consume(char symbol);
    bool expect(char symbol);
    void skip_space();
    bool fail(const std::string& message);

    std::string_view source_;
    size_t pos_ = 0;
    int depth_ = 0;
    std::string error_;
};
