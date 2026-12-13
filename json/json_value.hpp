#pragma once

#include <string>
#include <utility>
#include <vector>

// A parsed JSON value, just what language specs need: numbers are kept as their text.
struct JsonValue {
    enum class Type {
        NUL,
        BOOL,
        NUMBER,
        STRING,
        ARRAY,
        OBJECT
    };

    Type type = Type::NUL;
    bool flag = false;
    std::string text;
    std::vector<JsonValue> items;
    std::vector<std::pair<std::string, JsonValue>> fields;
};
