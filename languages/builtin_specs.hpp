#pragma once

#include "compiled_specs.hpp"
#include "script_specs.hpp"
#include "text_specs.hpp"

#include <string_view>

// The languages compiled into the crawler; a user slot writes the same fields as JSON.
namespace BuiltinSpecs {

inline const LanguageSpec* const ALL[] = {
    &PYTHON, &C_CPP, &SWIFT, &JAVA, &KOTLIN, &CSHARP, &GOLANG, &RUST, &JAVASCRIPT, &TYPESCRIPT, &PHP, &RUBY, &LUA,
    &SHELL, &TEXT,
};
// A file of no known language is read as plain text: guessing its definitions finds words in prose.
inline constexpr std::string_view FALLBACK_NAME = "text";

}
