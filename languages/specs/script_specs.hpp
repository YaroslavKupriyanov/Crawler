#pragma once

#include "language_spec.hpp"

// Scripting languages.
namespace BuiltinSpecs {

inline const LanguageSpec PYTHON = {
    .name = "python",
    .extensions = {".py", ".pyi"},
    .scope = ScopeMode::INDENT,
    .line_comment = "#",
    .triple_quotes = true,
    .declarations = {{"class ", "class"}, {"def ", "def"}, {"async def ", "def"}},
    .method_style = MethodStyle::NONE,
};

inline const LanguageSpec JAVASCRIPT = {
    .name = "javascript",
    .extensions = {".js", ".mjs", ".cjs", ".jsx"},
    .scope = ScopeMode::BRACES,
    .line_comment = "//",
    .block_open = "/*",
    .block_close = "*/",
    .backtick_strings = true,
    .declarations = {{"class ", "class"}, {"function* ", "func"}, {"function ", "func"}},
    .method_style = MethodStyle::BARE_BRACE,
    .arrow_assigns = true,
};

inline const LanguageSpec TYPESCRIPT = {
    .name = "typescript",
    .extensions = {".ts", ".tsx", ".mts"},
    .scope = ScopeMode::BRACES,
    .line_comment = "//",
    .block_open = "/*",
    .block_close = "*/",
    .backtick_strings = true,
    .declarations = {
        {"class ", "class"}, {"interface ", "protocol"}, {"enum ", "enum"}, {"type ", "type"}, {"function* ", "func"},
        {"function ", "func"},
    },
    .method_style = MethodStyle::BARE_BRACE,
    .arrow_assigns = true,
};

inline const LanguageSpec PHP = {
    .name = "php",
    .extensions = {".php"},
    .scope = ScopeMode::BRACES,
    .line_comment = "//",
    .block_open = "/*",
    .block_close = "*/",
    .declarations = {
        {"class ", "class"}, {"interface ", "protocol"}, {"trait ", "protocol"}, {"enum ", "enum"},
        {"function ", "func"},
    },
    .method_style = MethodStyle::NONE,
};

inline const LanguageSpec RUBY = {
    .name = "ruby",
    .extensions = {".rb", ".rake"},
    .scope = ScopeMode::END_KEYWORD,
    // Only the words Ruby also uses as trailing modifiers ("x if y") must start a line or follow '=' to open.
    .block_openers = {"class", "module", "def", "case", "begin", "do"},
    .line_openers = {"if", "unless", "while", "until", "for"},
    .line_comment = "#",
    .declarations = {{"class ", "class"}, {"module ", "module"}, {"def ", "def"}},
    .method_style = MethodStyle::NONE,
};

inline const LanguageSpec LUA = {
    .name = "lua",
    .extensions = {".lua"},
    .scope = ScopeMode::END_KEYWORD,
    .block_openers = {"function", "if", "do"},
    .line_comment = "--",
    .block_open = "--[[",
    .block_close = "]]",
    .declarations = {{"function ", "func"}},
    .method_style = MethodStyle::NONE,
    .colon_methods = true,
};

inline const LanguageSpec SHELL = {
    .name = "shell",
    .extensions = {".sh", ".bash", ".zsh"},
    .scope = ScopeMode::BRACES,
    .line_comment = "#",
    .declarations = {{"function ", "func"}},
    .method_style = MethodStyle::BARE_BRACE,
};

}
