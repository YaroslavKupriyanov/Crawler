#pragma once

#include "language_spec.hpp"

#include <cstddef>
#include <string>
#include <string_view>

// Declarations that no keyword announces, one reader per method style, and the name after a keyword.
class DeclarationStyles {
public:
    static std::string decl_name(std::string_view after_keyword, bool colon_methods);
    static bool match_style(
        std::string_view trimmed_line,
        MethodStyle style,
        std::string& out_kind,
        std::string& out_name
    );
    static bool match_arrow_assign(std::string_view trimmed_line, std::string& out_name);

private:
    static bool match_bare_brace(std::string_view trimmed_line, std::string& out_name);
    static bool match_go_receiver(std::string_view trimmed_line, std::string& out_name);
    static bool match_cpp_method(
        std::string_view trimmed_line,
        std::string& out_kind,
        std::string& out_name
    );
    static bool match_scoped_method(
        std::string_view prefix,
        size_t start_pos,
        size_t scope_pos,
        std::string& out_name
    );
    static std::string_view skip_generics(std::string_view text);
    static std::string dotted_ident(std::string_view text, bool colon_methods);
    static size_t closing_paren(std::string_view text, size_t open_pos);
    static bool is_bare_head(std::string_view head, std::string& out_name);
    static std::string_view drop_word(std::string_view text, std::string_view word);
};
