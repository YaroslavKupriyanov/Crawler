#include "crawler_scanner.hpp"
#include <algorithm>

int CrawlerScanner::find_scope_end(
    const std::vector<std::string_view>& lines,
    size_t start_index,
    const LanguageSpec& spec
) {
    int end_line = static_cast<int>(start_index) + 1;
    int depth = 0;
    bool brace_opened = false;
    CrawlerConfig::LexState state = CrawlerConfig::LexState::NORMAL;

    if (spec.scope == ScopeMode::INDENT) {
        return find_indent_scope_end(lines, start_index, spec);
    }
    if (spec.scope == ScopeMode::END_KEYWORD) {
        return find_end_scope_end(lines, start_index, spec);
    }

    size_t limit_index = std::min(lines.size(), start_index + CrawlerConfig::MAX_SCOPE_LOOKAHEAD);
    for (size_t idx = start_index; idx < limit_index; ++idx) {
        bool hit_semicolon = scan_line_state(lines[idx], spec, state, depth, brace_opened);
        end_line = static_cast<int>(idx) + 1;
        bool is_past_signature = depth < 0 || idx - start_index >= CrawlerConfig::MAX_SIG_LINES;
        bool is_prototype = hit_semicolon || (!brace_opened && is_past_signature);

        if (is_prototype) {
            return static_cast<int>(start_index) + 1;
        }
        if (brace_opened && depth <= 0) {
            break;
        }
    }

    return brace_opened ? end_line : static_cast<int>(start_index) + 1;
}

// True when the line starts in code: not inside a comment or string left open above, nor opening one itself.
// Carries state to the line's end, so a "/*" inside a string opens nothing.
bool CrawlerScanner::advance_line_state(
    std::string_view trimmed_line,
    const LanguageSpec& spec,
    CrawlerConfig::LexState& state
) {
    CrawlerConfig::LexState probe = state;
    size_t first_idx = 0;
    bool opens_literal = !trimmed_line.empty() && enter_non_code(trimmed_line, first_idx, spec, probe);
    bool is_code_start = state == CrawlerConfig::LexState::NORMAL && !opens_literal;
    int depth = 0;
    bool brace_opened = true;
    scan_line_state(trimmed_line, spec, state, depth, brace_opened);

    return is_code_start;
}

bool CrawlerScanner::scan_line_state(
    std::string_view line,
    const LanguageSpec& spec,
    CrawlerConfig::LexState& state,
    int& depth,
    bool& brace_opened
) {
    using CrawlerConfig::LexState;
    bool is_braces = spec.scope == ScopeMode::BRACES;

    for (size_t idx = 0; idx < line.size(); ++idx) {
        if (state != LexState::NORMAL) {
            idx += skip_in_literal(line, idx, spec, state);
            continue;
        }

        char symbol = line[idx];

        // Block marks go first: Lua's "--[[" opens a block although it starts with the line mark "--".
        if (enter_non_code(line, idx, spec, state)) {
            continue;
        }
        if (is_mark_at(line, idx, spec.line_comment)) {
            break;
        }

        depth += bracket_delta(symbol, spec.scope);
        brace_opened = brace_opened || (is_braces && symbol == '{');
        bool ends_declaration = is_braces && !brace_opened && symbol == ';';

        if (ends_declaration) {
            return true;
        }
    }

    close_plain_quote(state);
    return false;
}

// A plain quote never runs past its line; block comments, triple quotes and backticks may.
void CrawlerScanner::close_plain_quote(CrawlerConfig::LexState& state) {
    using CrawlerConfig::LexState;
    bool in_plain_quote = state == LexState::SINGLE_QUOTE || state == LexState::DOUBLE_QUOTE;
    state = in_plain_quote ? LexState::NORMAL : state;
}

int CrawlerScanner::indent_of(std::string_view line) {
    int indent = 0;
    for (char symbol : line) {
        if (symbol != ' ' && symbol != '\t') {
            break;
        }
        indent += (symbol == '\t') ? 4 : 1;
    }
    return indent;
}

int CrawlerScanner::find_indent_scope_end(
    const std::vector<std::string_view>& lines,
    size_t start_index,
    const LanguageSpec& spec
) {
    int base_indent = indent_of(lines[start_index]);
    int end_line = static_cast<int>(start_index) + 1;
    int depth = 0;
    bool brace_opened = false;
    CrawlerConfig::LexState state = CrawlerConfig::LexState::NORMAL;

    scan_line_state(lines[start_index], spec, state, depth, brace_opened);
    for (size_t idx = start_index + 1; idx < lines.size(); ++idx) {
        std::string_view trimmed = trim(lines[idx]);
        bool in_multiline = (state != CrawlerConfig::LexState::NORMAL) || (depth > 0);
        bool is_blank_or_comment = trimmed.empty() || is_mark_at(trimmed, 0, spec.line_comment);

        if (!in_multiline && is_blank_or_comment) {
            continue;
        }
        if (!in_multiline && indent_of(lines[idx]) <= base_indent) {
            break;
        }
        scan_line_state(lines[idx], spec, state, depth, brace_opened);
        end_line = static_cast<int>(idx) + 1;
    }
    return end_line;
}

bool CrawlerScanner::enter_non_code(
    std::string_view line,
    size_t& idx,
    const LanguageSpec& spec,
    CrawlerConfig::LexState& state
) {
    char symbol = line[idx];
    bool is_quote = symbol == '\'' || symbol == '"' || (spec.backtick_strings && symbol == '`');

    if (is_mark_at(line, idx, spec.block_open)) {
        state = CrawlerConfig::LexState::BLOCK_COMMENT;
        idx += spec.block_open.size() - 1;

        return true;
    }
    if (is_quote) {
        idx += open_literal(line, idx, spec, state);

        return true;
    }
    return false;
}

// A mark such as "//" or "*/" starting at idx; the first-char test keeps this cheap on every character.
bool CrawlerScanner::is_mark_at(
    std::string_view line,
    size_t idx,
    const std::string& mark
) {
    bool has_first = idx < line.size() && !mark.empty() && line[idx] == mark[0];

    return has_first && line.substr(idx).starts_with(mark);
}

// An indent scope only tracks brackets to see whether a line continues; a brace scope counts only its braces.
int CrawlerScanner::bracket_delta(char symbol, ScopeMode scope) {
    if (scope == ScopeMode::BRACES) {
        return (symbol == '{') - (symbol == '}');
    }

    bool opens = symbol == '(' || symbol == '[' || symbol == '{';
    bool closes = symbol == ')' || symbol == ']' || symbol == '}';
    return opens - closes;
}
