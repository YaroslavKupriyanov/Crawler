#pragma once

#include <string>
#include <utility>
#include <vector>

// Where a definition's body ends: at the matching closing brace, where the indent drops back, or at its "end".
enum class ScopeMode {
    BRACES,
    INDENT,
    END_KEYWORD
};

// Declarations no keyword announces: "c_typed" reads "Type name(...)", "Class::method(...)" and typedefs,
// "bare_brace" reads "name(args) {" after modifiers like async/static, "go_receiver" reads "func (r *T) Name(".
enum class MethodStyle {
    NONE,
    C_TYPED,
    BARE_BRACE,
    GO_RECEIVER
};

// How the scanner reads one language. Built-in specs and user slots are the same JSON, read into this.
struct LanguageSpec {
    std::string name;
    std::vector<std::string> extensions;
    ScopeMode scope = ScopeMode::BRACES;
    // For END_KEYWORD: words that open a block anywhere, and words that open one only as a line's first word
    // or right after '=' (Ruby's "x if y" opens nothing, "x = if y" does).
    std::vector<std::string> block_openers;
    std::vector<std::string> line_openers;
    std::string line_comment;
    std::string block_open;
    std::string block_close;
    bool triple_quotes = false;
    bool backtick_strings = false;
    std::vector<std::pair<std::string, std::string>> declarations;
    MethodStyle method_style = MethodStyle::NONE;
    bool arrow_assigns = false;
    // Lua's "function obj:method()" names obj.method; elsewhere ':' after a name starts a base type.
    bool colon_methods = false;
};
