#pragma once

#include "language_spec.hpp"

// Compiled languages with brace scopes. Longer keywords come first: "record struct " must win over "record ".
namespace BuiltinSpecs {

inline const LanguageSpec C_CPP = {
    .name = "c_cpp",
    .extensions = {".c", ".h", ".cpp", ".cc", ".cxx", ".hpp", ".hh", ".m", ".mm", ".metal", ".ino"},
    .scope = ScopeMode::BRACES,
    .line_comment = "//",
    .block_open = "/*",
    .block_close = "*/",
    .declarations = {{"class ", "class"}, {"struct ", "struct"}, {"enum ", "enum"}, {"protocol ", "protocol"}},
    .method_style = MethodStyle::C_TYPED,
};

inline const LanguageSpec SWIFT = {
    .name = "swift",
    .extensions = {".swift"},
    .scope = ScopeMode::BRACES,
    .line_comment = "//",
    .block_open = "/*",
    .block_close = "*/",
    .declarations = {
        {"class ", "class"}, {"struct ", "struct"}, {"enum ", "enum"}, {"protocol ", "protocol"},
        {"extension ", "ext"}, {"func ", "func"}, {"var ", "var"}, {"init(", "init"}, {"init?(", "init"},
    },
    .method_style = MethodStyle::C_TYPED,
};

inline const LanguageSpec JAVA = {
    .name = "java",
    .extensions = {".java"},
    .scope = ScopeMode::BRACES,
    .line_comment = "//",
    .block_open = "/*",
    .block_close = "*/",
    .declarations = {{"class ", "class"}, {"interface ", "protocol"}, {"enum ", "enum"}, {"record ", "class"}},
    .method_style = MethodStyle::C_TYPED,
};

inline const LanguageSpec KOTLIN = {
    .name = "kotlin",
    .extensions = {".kt", ".kts"},
    .scope = ScopeMode::BRACES,
    .line_comment = "//",
    .block_open = "/*",
    .block_close = "*/",
    .declarations = {
        {"enum class ", "enum"}, {"class ", "class"}, {"interface ", "protocol"}, {"object ", "class"},
        {"fun ", "func"},
    },
    .method_style = MethodStyle::NONE,
};

inline const LanguageSpec CSHARP = {
    .name = "csharp",
    .extensions = {".cs"},
    .scope = ScopeMode::BRACES,
    .line_comment = "//",
    .block_open = "/*",
    .block_close = "*/",
    .declarations = {
        {"record struct ", "struct"}, {"record class ", "class"}, {"record ", "class"}, {"class ", "class"},
        {"struct ", "struct"}, {"interface ", "protocol"}, {"enum ", "enum"},
    },
    .method_style = MethodStyle::C_TYPED,
};

inline const LanguageSpec GOLANG = {
    .name = "go",
    .extensions = {".go"},
    .scope = ScopeMode::BRACES,
    .line_comment = "//",
    .block_open = "/*",
    .block_close = "*/",
    .backtick_strings = true,
    .declarations = {{"func ", "func"}, {"type ", "type"}},
    .method_style = MethodStyle::GO_RECEIVER,
};

inline const LanguageSpec RUST = {
    .name = "rust",
    .extensions = {".rs"},
    .scope = ScopeMode::BRACES,
    .line_comment = "//",
    .block_open = "/*",
    .block_close = "*/",
    .declarations = {
        {"fn ", "fn"}, {"struct ", "struct"}, {"enum ", "enum"}, {"trait ", "protocol"}, {"impl ", "ext"},
        {"impl<", "ext"}, {"mod ", "mod"},
    },
    .method_style = MethodStyle::NONE,
};

}
