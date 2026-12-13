#pragma once

#include "json_value.hpp"

#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Builds the JSON values a reply is made of, and looks up the fields a request carries.
class JsonMake {
public:
    static JsonValue string(std::string_view text);
    static JsonValue number(long long value);
    static JsonValue boolean(bool flag);
    static JsonValue array(std::vector<JsonValue> items);
    static JsonValue object(std::vector<std::pair<std::string, JsonValue>> fields);
    static const JsonValue* field(const JsonValue* object, std::string_view name);
};
