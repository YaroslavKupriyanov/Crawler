#pragma once

#include "language_spec.hpp"

// Docs, data and markup declare nothing, so their map line is just name and size.
namespace BuiltinSpecs {

inline const LanguageSpec TEXT = {
    .name = "text",
    .extensions = {
        ".md", ".txt", ".json", ".yaml", ".yml", ".toml", ".xml", ".plist", ".entitlements", ".html", ".css", ".sql",
        ".ini", ".cfg", ".conf",
    },
    .scope = ScopeMode::BRACES,
    .method_style = MethodStyle::NONE,
};

}
