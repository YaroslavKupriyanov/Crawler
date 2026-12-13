#include "crawler_indexer.hpp"
#include "crawler_scanner.hpp"

void CrawlerIndexer::parse_lines(
    const std::vector<std::string_view>& lines,
    const LanguageSpec& spec,
    FileEntry& out_entry
) {
    CrawlerConfig::LexState state = CrawlerConfig::LexState::NORMAL;

    for (size_t line_idx = 0; line_idx < lines.size(); ++line_idx) {
        std::string_view trimmed = CrawlerScanner::trim(lines[line_idx]);
        bool is_code_start = CrawlerScanner::advance_line_state(trimmed, spec, state);

        if (!is_code_start || !is_code_line(trimmed, spec, out_entry)) {
            continue;
        }

        std::string kind, symbol_name;
        if (!CrawlerScanner::match_decl(trimmed, spec, kind, symbol_name)) {
            continue;
        }

        int start_line = static_cast<int>(line_idx) + 1;
        int end_line = CrawlerScanner::find_scope_end(lines, line_idx, spec);
        bool has_no_body = end_line == start_line && trimmed.find('{') == std::string_view::npos;
        bool is_bodiless = spec.scope == ScopeMode::BRACES && has_no_body;

        if (is_bodiless) continue;
        if (symbol_name.empty()) symbol_name = CrawlerScanner::extract_closing_ident(lines[end_line - 1]);
        if (symbol_name.empty()) continue;
        std::string qualified_name = qualify_name(out_entry, start_line, symbol_name);

        out_entry.definitions.push_back(
                {kind, symbol_name, qualified_name, std::string(trimmed), start_line, end_line});
    }
}

// Records an import line; true only for a line that may declare something.
bool CrawlerIndexer::is_code_line(
    std::string_view trimmed,
    const LanguageSpec& spec,
    FileEntry& out_entry
) {
    bool is_imp = trimmed.substr(0, 8) == "#include" || trimmed.substr(0, 7) == "import "
                  || trimmed.substr(0, 5) == "from ";

    if (is_imp) {
        out_entry.imports.emplace_back(trimmed);
    }

    // '#' and "//" lines stay skipped for every language, as before specs: they hide preprocessor lines too.
    bool is_own_comment = !spec.line_comment.empty() && trimmed.starts_with(spec.line_comment);
    bool is_comment = trimmed.starts_with('#') || trimmed.starts_with("//") || is_own_comment;
    bool is_skipped = trimmed.empty() || is_imp || is_comment;

    return !is_skipped;
}

std::string CrawlerIndexer::qualify_name(
    const FileEntry& entry,
    int start_line,
    const std::string& symbol_name
) {
    for (auto owner_it = entry.definitions.rbegin(); owner_it != entry.definitions.rend(); ++owner_it) {
        bool is_container = CrawlerConfig::CONTAINER_KINDS.contains(owner_it->kind);

        if (is_container && start_line <= owner_it->end_line) {
            return owner_it->name + "." + symbol_name;
        }
    }

    return symbol_name;
}
