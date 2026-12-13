#pragma once

#include "block_words.hpp"
#include "crawler_constants.hpp"
#include "language_spec.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

class CrawlerScanner {
public:
    static bool is_ident_char(char symbol);
    static bool contains_ci(
        std::string_view haystack,
        std::string_view needle,
        bool word_boundary = false
    );
    static std::string_view trim(std::string_view text);
    static bool is_import_line(std::string_view trimmed, bool& in_import_block);
    static void split_lines_neon(
        const char* buffer,
        size_t length,
        std::vector<std::string_view>& out_lines
    );
    static bool match_decl(
        std::string_view trimmed_line,
        const LanguageSpec& spec,
        std::string& out_kind,
        std::string& out_name
    );
    static int find_scope_end(
        const std::vector<std::string_view>& lines,
        size_t start_index,
        const LanguageSpec& spec
    );
    static bool parse_line_range(
        std::string_view query_str,
        int total_lines,
        int& out_start,
        int& out_end
    );
    static std::string extract_closing_ident(std::string_view closing_line);
    static bool advance_line_state(
        std::string_view trimmed_line,
        const LanguageSpec& spec,
        CrawlerConfig::LexState& state
    );
    static std::string extract_ident(std::string_view text);

private:
    static bool scan_line_state(
        std::string_view line,
        const LanguageSpec& spec,
        CrawlerConfig::LexState& state,
        int& depth,
        bool& brace_opened
    );
    static int find_end_scope_end(
        const std::vector<std::string_view>& lines,
        size_t start_index,
        const LanguageSpec& spec
    );
    static BlockWords count_block_words(
        std::string_view line,
        const LanguageSpec& spec,
        CrawlerConfig::LexState& state
    );
    static void add_block_word(
        std::string_view line,
        size_t idx,
        const std::string& word,
        const LanguageSpec& spec,
        BlockWords& words
    );
    static void close_plain_quote(CrawlerConfig::LexState& state);
    static int find_indent_scope_end(
        const std::vector<std::string_view>& lines,
        size_t start_index,
        const LanguageSpec& spec
    );
    static bool enter_non_code(
        std::string_view line,
        size_t& idx,
        const LanguageSpec& spec,
        CrawlerConfig::LexState& state
    );
    static size_t skip_in_literal(
        std::string_view line,
        size_t idx,
        const LanguageSpec& spec,
        CrawlerConfig::LexState& state
    );
    static size_t open_literal(
        std::string_view line,
        size_t idx,
        const LanguageSpec& spec,
        CrawlerConfig::LexState& state
    );
    static bool is_triple_at(std::string_view line, size_t idx);
    static bool is_mark_at(
        std::string_view line,
        size_t idx,
        const std::string& mark
    );
    static CrawlerConfig::LexState quote_state(char quote);
    static int bracket_delta(char symbol, ScopeMode scope);
    static int indent_of(std::string_view line);
    static bool match_kw(
        std::string_view trimmed_line,
        std::string_view keyword,
        bool colon_methods,
        std::string& out_name
    );
    static bool match_typedef(
        std::string_view trimmed_line,
        std::string& out_kind,
        std::string& out_name
    );
};
