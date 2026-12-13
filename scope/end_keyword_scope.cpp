#include "crawler_scanner.hpp"

#include <algorithm>

namespace {

constexpr std::string_view END_WORD = "end";

bool contains_word(const std::vector<std::string>& words, std::string_view word) {
    return std::find(words.begin(), words.end(), word) != words.end();
}

}

// The scope ends where the "end" count catches up with the openers. The definition's own line opens at least
// one block, so "private def x" still counts, and "def x; end" closes on its own line.
int CrawlerScanner::find_end_scope_end(
    const std::vector<std::string_view>& lines,
    size_t start_index,
    const LanguageSpec& spec
) {
    CrawlerConfig::LexState state = CrawlerConfig::LexState::NORMAL;
    int depth = 0;
    size_t limit_index = std::min(lines.size(), start_index + CrawlerConfig::MAX_SCOPE_LOOKAHEAD);

    for (size_t idx = start_index; idx < limit_index; ++idx) {
        BlockWords words = count_block_words(trim(lines[idx]), spec, state);
        int opens = idx == start_index ? std::max(words.opens, 1) : words.opens;
        depth += opens - words.ends;

        if (depth <= 0) {
            return static_cast<int>(idx) + 1;
        }
    }

    return static_cast<int>(start_index) + 1;
}

// Words in code only: strings and comments are skipped by the same lexer the other scopes use.
BlockWords CrawlerScanner::count_block_words(
    std::string_view line,
    const LanguageSpec& spec,
    CrawlerConfig::LexState& state
) {
    BlockWords words;

    for (size_t idx = 0; idx < line.size(); ++idx) {
        if (state != CrawlerConfig::LexState::NORMAL) {
            idx += skip_in_literal(line, idx, spec, state);
            continue;
        }
        if (enter_non_code(line, idx, spec, state)) {
            words.is_first_word = false;
            words.last_symbol = '"';
            continue;
        }
        if (is_mark_at(line, idx, spec.line_comment)) {
            break;
        }
        if (is_ident_char(line[idx])) {
            std::string word = extract_ident(line.substr(idx));
            add_block_word(line, idx, word, spec, words);
            idx += word.size() - 1;
            continue;
        }

        bool is_space = line[idx] == ' ' || line[idx] == '\t';
        words.is_first_word = words.is_first_word && is_space;
        words.last_symbol = is_space ? words.last_symbol : line[idx];
    }

    close_plain_quote(state);

    return words;
}

// ".end", ":if" and the hash key "do:" are names, not block words. The first block opener on a line a line opener
// began belongs to it: Ruby's "while x do" opens one block.
void CrawlerScanner::add_block_word(
    std::string_view line,
    size_t idx,
    const std::string& word,
    const LanguageSpec& spec,
    BlockWords& words
) {
    size_t after_idx = idx + word.size();
    bool is_member = idx > 0 && (line[idx - 1] == '.' || line[idx - 1] == ':');
    bool has_colon_after = after_idx < line.size() && line[after_idx] == ':';
    bool is_hash_key = has_colon_after && !line.substr(after_idx).starts_with("::");
    bool opens_line = words.is_first_word || words.last_symbol == '=';
    words.is_first_word = false;
    words.last_symbol = 'a';

    if (is_member || is_hash_key) {
        return;
    }

    bool is_line_opener = opens_line && contains_word(spec.line_openers, word);
    bool is_block_opener = !is_line_opener && contains_word(spec.block_openers, word);
    bool joins_line_opener = is_block_opener && words.has_line_opener && !words.is_merged;
    bool opens_block = (is_line_opener || is_block_opener) && !joins_line_opener;
    words.ends += word == END_WORD ? 1 : 0;
    words.opens += opens_block ? 1 : 0;
    words.has_line_opener = words.has_line_opener || is_line_opener;
    words.is_merged = words.is_merged || joins_line_opener;
}
