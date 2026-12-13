#include "crawler_scanner.hpp"
#include "declaration_styles.hpp"
#include <algorithm>
#include <arm_neon.h>
#include <cctype>
#include "neon_lanes.hpp"

bool CrawlerScanner::parse_line_range(
    std::string_view query_str,
    int total_lines,
    int& out_start,
    int& out_end
) {
    bool has_line_prefix = query_str.size() >= 2 && (query_str[0] == 'L' || query_str[0] == 'l')
                           && std::isdigit(static_cast<unsigned char>(query_str[1]));

    if (has_line_prefix) {
        query_str.remove_prefix(1);
    }

    size_t dash = query_str.find('-');
    std::string_view first_part = dash != std::string_view::npos ? query_str.substr(0, dash) : query_str;
    std::string_view second_part = dash != std::string_view::npos ? query_str.substr(dash + 1) : first_part;

    bool has_end_prefix = !second_part.empty() && (second_part[0] == 'L' || second_part[0] == 'l');

    if (has_end_prefix) {
        second_part.remove_prefix(1);
    }

    auto is_digits = [](std::string_view text) {
        return !text.empty() && std::all_of(text.begin(), text.end(), [](unsigned char digit) {
            return std::isdigit(digit);
        });
    };

    if (!is_digits(first_part) || !is_digits(second_part)) {
        return false;
    }

    out_start = std::max(1, std::atoi(std::string(first_part).c_str()));
    out_end = std::min(total_lines, std::max(out_start, std::atoi(std::string(second_part).c_str())));
    return out_start <= total_lines;
}

std::string CrawlerScanner::extract_closing_ident(std::string_view closing_line) {
    size_t brace_pos = closing_line.rfind('}');
    if (brace_pos == std::string_view::npos) {
        return {};
    }

    return extract_ident(closing_line.substr(brace_pos + 1));
}

void CrawlerScanner::split_lines_neon(
    const char* buffer,
    size_t length,
    std::vector<std::string_view>& out_lines
) {
    size_t line_start = 0;
    size_t offset = 0;
    const uint8x16_t newline_vec = vdupq_n_u8('\n');

    for (; offset + 16 <= length; offset += 16) {
        uint8x16_t chunk = vld1q_u8(reinterpret_cast<const uint8_t*>(buffer + offset));
        uint8x16_t cmp = vceqq_u8(chunk, newline_vec);
        uint64_t mask = neon_match_mask(cmp);

        while (mask != 0) {
            size_t hit = offset + pop_match_lane(mask);
            out_lines.emplace_back(buffer + line_start, hit - line_start);
            line_start = hit + 1;
        }
    }

    for (; offset < length; ++offset) {
        if (buffer[offset] == '\n') {
            out_lines.emplace_back(buffer + line_start, offset - line_start);
            line_start = offset + 1;
        }
    }

    if (line_start < length) {
        out_lines.emplace_back(buffer + line_start, length - line_start);
    }
}

std::string CrawlerScanner::extract_ident(std::string_view text) {
    std::string_view cleaned = trim(text);
    size_t length = 0;
    while (length < cleaned.size() && is_ident_char(cleaned[length])) {
        ++length;
    }
    return std::string(cleaned.substr(0, length));
}

bool CrawlerScanner::match_kw(
    std::string_view trimmed_line,
    std::string_view keyword,
    bool colon_methods,
    std::string& out_name
) {
    size_t pos = trimmed_line.find(keyword);

    bool is_inside_word = pos != std::string_view::npos && pos > 0 && is_ident_char(trimmed_line[pos - 1]);

    if (pos == std::string_view::npos || is_inside_word) {
        return false;
    }

    std::string_view prefix = trimmed_line.substr(0, pos);
    bool bad_prefix = prefix.find_first_of("=({;") != std::string_view::npos;
    bool bad_var = keyword == "var "
                   && (trimmed_line.back() != '{' || trimmed_line.substr(pos).find('=') != std::string_view::npos);

    if (bad_prefix || bad_var) {
        return false;
    }

    // A keyword ending in '<' ("impl<") hands its generics on, so the name reader can skip them.
    size_t name_pos = pos + keyword.size() - (keyword.ends_with('<') ? 1 : 0);
    std::string_view after_keyword = trimmed_line.substr(name_pos);
    out_name = keyword.substr(0, 4) == "init" ? "init" : DeclarationStyles::decl_name(after_keyword, colon_methods);
    return !out_name.empty();
}

size_t CrawlerScanner::skip_in_literal(
    std::string_view line,
    size_t idx,
    const LanguageSpec& spec,
    CrawlerConfig::LexState& state
) {
    using CrawlerConfig::LexState;
    char symbol = line[idx];

    if (state == LexState::BLOCK_COMMENT) {
        bool closes_comment = is_mark_at(line, idx, spec.block_close);
        state = closes_comment ? LexState::NORMAL : state;

        return closes_comment ? spec.block_close.size() - 1 : 0;
    }
    if (symbol == '\\') {
        return 1;
    }

    bool is_single = symbol == '\'';

    if (state == LexState::TRIPLE_SINGLE || state == LexState::TRIPLE_DOUBLE) {
        bool closes_triple = is_triple_at(line, idx) && is_single == (state == LexState::TRIPLE_SINGLE);
        state = closes_triple ? LexState::NORMAL : state;
        return closes_triple ? 2 : 0;
    }

    bool is_quote = is_single || symbol == '"' || symbol == '`';
    bool closes_quote = is_quote && quote_state(symbol) == state;
    state = closes_quote ? LexState::NORMAL : state;
    return 0;
}

size_t CrawlerScanner::open_literal(
    std::string_view line,
    size_t idx,
    const LanguageSpec& spec,
    CrawlerConfig::LexState& state
) {
    using CrawlerConfig::LexState;
    bool is_single = line[idx] == '\'';
    bool opens_triple = spec.triple_quotes && is_triple_at(line, idx);

    if (opens_triple) {
        state = is_single ? LexState::TRIPLE_SINGLE : LexState::TRIPLE_DOUBLE;

        return 2;
    }

    state = quote_state(line[idx]);

    return 0;
}

CrawlerConfig::LexState CrawlerScanner::quote_state(char quote) {
    using CrawlerConfig::LexState;

    if (quote == '\'') {
        return LexState::SINGLE_QUOTE;
    }

    return quote == '`' ? LexState::BACKTICK : LexState::DOUBLE_QUOTE;
}

bool CrawlerScanner::is_triple_at(std::string_view line, size_t idx) {
    char symbol = line[idx];
    bool is_quote = symbol == '\'' || symbol == '"';

    return idx + 2 < line.size() && is_quote && line[idx + 1] == symbol && line[idx + 2] == symbol;
}
