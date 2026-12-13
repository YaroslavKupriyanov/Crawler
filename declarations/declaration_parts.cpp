#include "declaration_styles.hpp"
#include "crawler_scanner.hpp"

#include <array>

namespace {

constexpr std::array<std::string_view, 9> MODIFIERS = {
    "async", "static", "get", "set", "public", "private", "protected", "override", "readonly",
};
constexpr std::array<std::string_view, 9> CONTROL_WORDS = {
    "if", "for", "while", "switch", "catch", "with", "return", "function", "elif",
};

int bracket_step(
    char symbol,
    char open_mark,
    char close_mark
) {
    if (symbol == open_mark) {
        return 1;
    }

    return symbol == close_mark ? -1 : 0;
}

bool is_one_of(std::string_view word, const std::array<std::string_view, 9>& words) {
    for (std::string_view known : words) {
        if (word == known) {
            return true;
        }
    }

    return false;
}

}

// "<K, V> rest" -> "rest"; the '>' of "->" closes nothing. Text without a leading '<' comes back unchanged.
std::string_view DeclarationStyles::skip_generics(std::string_view text) {
    int depth = 0;

    for (size_t idx = 0; idx < text.size() && text.starts_with('<'); ++idx) {
        bool is_arrow = idx > 0 && text[idx - 1] == '-';
        depth += is_arrow ? 0 : bracket_step(text[idx], '<', '>');

        if (depth == 0) {
            return text.substr(idx + 1);
        }
    }

    return text;
}

// "Circle.scaled(" -> "Circle.scaled", "Point {" -> "Point"; with colon_methods "obj:method(" -> "obj.method".
std::string DeclarationStyles::dotted_ident(std::string_view text, bool colon_methods) {
    std::string name = CrawlerScanner::extract_ident(text);
    std::string_view rest = text.substr(std::min(name.size(), text.size()));

    while (!name.empty()) {
        bool is_separator = rest.starts_with('.') || (colon_methods && rest.starts_with(':'));
        bool is_glued = is_separator && rest.size() > 1 && CrawlerScanner::is_ident_char(rest[1]);

        if (!is_glued) {
            break;
        }

        std::string part = CrawlerScanner::extract_ident(rest.substr(1));
        name += "." + part;
        rest = rest.substr(part.size() + 1);
    }

    return name;
}

size_t DeclarationStyles::closing_paren(std::string_view text, size_t open_pos) {
    int depth = 0;

    for (size_t idx = open_pos; idx < text.size(); ++idx) {
        depth += bracket_step(text[idx], '(', ')');

        if (depth == 0) {
            return idx;
        }
    }

    return std::string_view::npos;
}

// "public async handle" -> "handle"; "get size" -> "size", but a lone "get" is the method's own name.
bool DeclarationStyles::is_bare_head(std::string_view head, std::string& out_name) {
    std::string_view rest = head;
    out_name.clear();

    while (!rest.empty()) {
        std::string word = CrawlerScanner::extract_ident(rest);
        std::string_view after = rest.substr(word.size());
        bool is_word = !word.empty() && (after.empty() || after.front() == ' ');
        bool is_modifier = out_name.empty() || is_one_of(out_name, MODIFIERS);

        if (!is_word || !is_modifier) {
            return false;
        }

        out_name = word;
        rest = CrawlerScanner::trim(after);
    }

    return !out_name.empty() && !is_one_of(out_name, CONTROL_WORDS);
}

// "export const x" -> "const x"; text not starting with the word comes back unchanged.
std::string_view DeclarationStyles::drop_word(std::string_view text, std::string_view word) {
    bool has_word = text.starts_with(word) && text.size() > word.size() && text[word.size()] == ' ';

    return has_word ? CrawlerScanner::trim(text.substr(word.size())) : text;
}
