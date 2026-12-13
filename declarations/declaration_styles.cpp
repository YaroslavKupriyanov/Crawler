#include "declaration_styles.hpp"
#include "crawler_scanner.hpp"

// "<T> Name<T>.method" -> "Name.method"; "fmt::Display for Point" -> "Point" (Rust names the type after "for").
std::string DeclarationStyles::decl_name(std::string_view after_keyword, bool colon_methods) {
    std::string_view rest = CrawlerScanner::trim(skip_generics(CrawlerScanner::trim(after_keyword)));
    size_t body_pos = rest.find_first_of("({");
    std::string_view head = rest.substr(0, body_pos);
    size_t for_pos = head.find(" for ");

    if (for_pos != std::string_view::npos) {
        return dotted_ident(CrawlerScanner::trim(head.substr(for_pos + 5)), colon_methods);
    }

    return dotted_ident(rest, colon_methods);
}

// Declarations no keyword announces, read the way the language's method style says.
bool DeclarationStyles::match_style(
    std::string_view trimmed_line,
    MethodStyle style,
    std::string& out_kind,
    std::string& out_name
) {
    out_kind = "func";

    switch (style) {
        case MethodStyle::C_TYPED: return match_cpp_method(trimmed_line, out_kind, out_name);
        case MethodStyle::BARE_BRACE: return match_bare_brace(trimmed_line, out_name);
        case MethodStyle::GO_RECEIVER: return match_go_receiver(trimmed_line, out_name);
        case MethodStyle::NONE: return false;
    }

    return false;
}

// "export const name = async (args) => {": a function stored in a variable.
bool DeclarationStyles::match_arrow_assign(std::string_view trimmed_line, std::string& out_name) {
    std::string_view rest = drop_word(drop_word(trimmed_line, "export"), "default");
    std::string_view after_word = drop_word(drop_word(drop_word(rest, "const"), "let"), "var");
    bool has_word = after_word.size() < rest.size();
    bool is_arrow_body = trimmed_line.ends_with('{') && trimmed_line.find("=>") != std::string_view::npos;
    out_name = CrawlerScanner::extract_ident(after_word);
    std::string_view after_name = CrawlerScanner::trim(after_word.substr(out_name.size()));
    bool is_assign = after_name.starts_with('=') && !after_name.starts_with("==");

    return has_word && is_arrow_body && is_assign && !out_name.empty();
}

// "async name(args) {" and "name() {": a head of modifiers and one name, its parens closed on the line.
bool DeclarationStyles::match_bare_brace(std::string_view trimmed_line, std::string& out_name) {
    size_t open_pos = trimmed_line.find('(');
    bool ends_with_body = !trimmed_line.empty() && trimmed_line.back() == '{';

    if (open_pos == std::string_view::npos || !ends_with_body) {
        return false;
    }

    size_t close_pos = closing_paren(trimmed_line, open_pos);
    std::string_view tail = close_pos == std::string_view::npos
                                    ? std::string_view{}
                                    : CrawlerScanner::trim(trimmed_line.substr(close_pos + 1));
    bool is_plain_tail = tail == "{" || (tail.starts_with(':') && tail.find("=>") == std::string_view::npos);

    return is_plain_tail && is_bare_head(CrawlerScanner::trim(trimmed_line.substr(0, open_pos)), out_name);
}

// "func (s *Server) Start() error {" -> "Server.Start"; generics go: "(c *Cache[K, V])" -> "Cache".
bool DeclarationStyles::match_go_receiver(std::string_view trimmed_line, std::string& out_name) {
    if (!trimmed_line.starts_with("func (")) {
        return false;
    }

    size_t close_pos = closing_paren(trimmed_line, 5);

    if (close_pos == std::string_view::npos) {
        return false;
    }

    std::string_view receiver = trimmed_line.substr(6, close_pos - 6);
    receiver = receiver.substr(0, receiver.find('['));
    size_t type_pos = receiver.find_last_of(" *");
    size_t type_start = type_pos == std::string_view::npos ? 0 : type_pos + 1;
    std::string type_name = CrawlerScanner::extract_ident(receiver.substr(type_start));
    std::string method_name = CrawlerScanner::extract_ident(trimmed_line.substr(close_pos + 1));
    out_name = type_name + "." + method_name;

    return !type_name.empty() && !method_name.empty();
}
