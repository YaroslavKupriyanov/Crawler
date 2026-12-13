#include "json_make.hpp"

JsonValue JsonMake::string(std::string_view text) {
    JsonValue value;
    value.type = JsonValue::Type::STRING;
    value.text = text;

    return value;
}

JsonValue JsonMake::number(long long value) {
    JsonValue number_value;
    number_value.type = JsonValue::Type::NUMBER;
    number_value.text = std::to_string(value);

    return number_value;
}

JsonValue JsonMake::boolean(bool flag) {
    JsonValue value;
    value.type = JsonValue::Type::BOOL;
    value.flag = flag;

    return value;
}

JsonValue JsonMake::array(std::vector<JsonValue> items) {
    JsonValue value;
    value.type = JsonValue::Type::ARRAY;
    value.items = std::move(items);

    return value;
}

JsonValue JsonMake::object(std::vector<std::pair<std::string, JsonValue>> fields) {
    JsonValue value;
    value.type = JsonValue::Type::OBJECT;
    value.fields = std::move(fields);

    return value;
}

// A missing object, a value that is not an object and an absent field all read as nullptr.
const JsonValue* JsonMake::field(const JsonValue* object, std::string_view name) {
    bool is_object = object != nullptr && object->type == JsonValue::Type::OBJECT;

    if (!is_object) {
        return nullptr;
    }

    for (const auto& [key, value] : object->fields) {
        if (key == name) {
            return &value;
        }
    }

    return nullptr;
}
