#include "declaration_styles.hpp"
#include "crawler_scanner.hpp"

#include <algorithm>

namespace {

bool is_decl_separator(char symbol) {
    return symbol == ' ' || symbol == '\t' || symbol == '*' || symbol == '&';
}

}

// "Type name(...)" with a return type before the name, and "Class::method(...)".
bool DeclarationStyles::match_cpp_method(
    std::string_view trimmed_line,
    std::string& out_kind,
    std::string& out_name
) {
    size_t paren_pos = trimmed_line.find('(');
    std::string_view prefix = paren_pos != std::string_view::npos
                                      ? CrawlerScanner::trim(trimmed_line.substr(0, paren_pos))
                                      : std::string_view{};

    if (prefix.empty() || prefix.find('=') != std::string_view::npos) return false;

    size_t scope_pos = prefix.rfind("::");
    size_t start_pos = (scope_pos != std::string_view::npos) ? scope_pos : prefix.size();

    while (start_pos > 0 && CrawlerScanner::is_ident_char(prefix[start_pos - 1])) {
        --start_pos;
    }

    if (scope_pos != std::string_view::npos) {
        out_kind = "fn";
        return match_scoped_method(prefix, start_pos, scope_pos, out_name);
    }

    bool valid_sep = start_pos > 0 && is_decl_separator(prefix[start_pos - 1]);
    std::string fn_name = CrawlerScanner::extract_ident(prefix.substr(start_pos));
    std::string_view ret_prefix = CrawlerScanner::trim(prefix.substr(0, start_pos));
    bool has_ret_ident = std::any_of(ret_prefix.begin(), ret_prefix.end(), CrawlerScanner::is_ident_char);
    bool bad_kw = ret_prefix == "else" || ret_prefix == "if" || ret_prefix == "while" || ret_prefix == "for"
                  || ret_prefix == "guard" || ret_prefix.starts_with("return") || ret_prefix.starts_with("else ")
                  || ret_prefix.starts_with("if ");
    bool valid_ret = valid_sep && has_ret_ident && !bad_kw
                     && ret_prefix.find_first_of(".|!+-/%?,;():") == std::string_view::npos;
    bool is_ctrl = fn_name == "if" || fn_name == "for" || fn_name == "while" || fn_name == "switch"
                   || fn_name == "catch" || fn_name == "return" || fn_name == "sizeof";
    out_kind = "fn";
    out_name = fn_name;

    return !fn_name.empty() && !is_ctrl && valid_ret;
}

bool DeclarationStyles::match_scoped_method(
    std::string_view prefix,
    size_t start_pos,
    size_t scope_pos,
    std::string& out_name
) {
    std::string class_name = CrawlerScanner::extract_ident(prefix.substr(start_pos, scope_pos - start_pos));
    std::string_view method_part = prefix.substr(scope_pos + 2);
    bool is_destructor = !method_part.empty() && method_part[0] == '~';
    std::string method_name = CrawlerScanner::extract_ident(is_destructor ? method_part.substr(1) : method_part);
    std::string_view ret_prefix = prefix.substr(0, start_pos);
    bool valid_sep = start_pos == 0 || is_decl_separator(prefix[start_pos - 1]);
    // A brace, quote or parenthesis before the name means a call inside an initializer list, not a definition.
    bool valid_ret = ret_prefix.find_first_of("|{\"(") == std::string_view::npos && ret_prefix.find('&') != 0
                     && ret_prefix.substr(0, 6) != "return";
    bool valid_id = !class_name.empty() && !method_name.empty() && class_name != "std" && class_name != "fs"
                    && (start_pos > 0 || method_name == class_name);
    out_name = class_name + "." + method_name;

    return valid_sep && valid_ret && valid_id;
}
