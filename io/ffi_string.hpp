#pragma once

#include <cstdlib>
#include <cstring>
#include <string>

// Hands a result string across the C ABI: the caller releases it with the library's free function.
inline const char* copy_to_c_string(const std::string& text) {
    char* buffer = static_cast<char*>(std::malloc(text.size() + 1));

    if (buffer != nullptr) {
        std::memcpy(buffer, text.c_str(), text.size() + 1);
    }

    return buffer;
}
