#include "crawler_planner.hpp"
#include "crawler_constants.hpp"
#include "crawler_scanner.hpp"
#include "language_registry.hpp"

// Position of the "file:symbol" scope colon; npos for plain queries and "Class::member" ones.
size_t CrawlerPlanner::scope_colon(const std::string& query) {
    size_t colon = query.find(':');
    bool is_scoped = colon != std::string::npos && colon > 0 && colon + 1 < query.size() && query[colon + 1] != ':';

    return is_scoped ? colon : std::string::npos;
}

std::vector<QueryScope> CrawlerPlanner::resolve_scopes(
    const std::vector<FileEntry*>& entries,
    const std::vector<std::string>& queries
) {
    std::vector<QueryScope> scopes;
    scopes.reserve(queries.size());

    for (const auto& query : queries) {
        scopes.push_back(resolve_scope(entries, query));
    }

    return scopes;
}

bool CrawlerPlanner::looks_like_path(std::string_view query) {
    size_t dot = query.rfind('.');
    bool has_extension = dot != std::string_view::npos
                         && LanguageRegistry::instance().is_supported(std::string(query.substr(dot)));

    return has_extension || query.find('/') != std::string_view::npos;
}

// Only the best-ranked files count: an exact path tail beats a fuzzy match, which beats a bare file name.
QueryScope CrawlerPlanner::resolve_scope(const std::vector<FileEntry*>& entries, const std::string& query) {
    size_t colon = scope_colon(query);
    bool is_scoped = colon != std::string::npos;
    QueryScope scope;
    scope.path_query = is_scoped ? query.substr(0, colon) : query;
    CrawlerConfig::PathRank best_rank = CrawlerConfig::PathRank::NONE;

    for (const FileEntry* entry : entries) {
        if (!is_scoped && !allows_path_match(*entry, query)) {
            continue;
        }

        CrawlerConfig::PathRank rank = path_rank(is_scoped ? entry->full_path : entry->rel_path, scope.path_query);

        if (rank > best_rank) {
            scope.files.clear();
            best_rank = rank;
        }

        if (rank != CrawlerConfig::PathRank::NONE && rank == best_rank) {
            scope.files.insert(entry);
        }
    }

    bool is_whole_file = !is_scoped || query.substr(colon + 1) == "*";
    scope.is_listed = is_whole_file && scope.files.size() > 1;

    return scope;
}

// A query with a dot, slash or space is a path; a bare word names only a definition-less file with that exact stem.
bool CrawlerPlanner::allows_path_match(const FileEntry& entry, const std::string& query) {
    if (query.find_first_of("./ ") != std::string::npos) {
        return true;
    }

    std::string_view file_name = std::string_view(entry.rel_path).substr(entry.rel_path.rfind('/') + 1);
    std::string_view stem = file_name.substr(0, file_name.find('.'));
    bool is_same_stem = stem.size() == query.size() && CrawlerScanner::contains_ci(stem, query, false);

    return entry.definitions.empty() && is_same_stem;
}

CrawlerConfig::PathRank CrawlerPlanner::path_rank(std::string_view path_str, std::string_view query_str) {
    if (is_path_suffix(path_str, query_str)) {
        return CrawlerConfig::PathRank::SUFFIX;
    }

    std::string norm_query = normalize(query_str);
    bool is_fuzzy = CrawlerScanner::contains_ci(path_str, query_str)
                    || (!norm_query.empty() && normalize(path_str).find(norm_query) != std::string::npos);

    if (is_fuzzy) {
        return CrawlerConfig::PathRank::FUZZY;
    }

    size_t slash = query_str.rfind('/');
    bool is_basename = slash != std::string_view::npos && slash + 4 <= query_str.size()
                       && CrawlerScanner::contains_ci(path_str, query_str.substr(slash + 1));

    return is_basename ? CrawlerConfig::PathRank::BASENAME : CrawlerConfig::PathRank::NONE;
}

bool CrawlerPlanner::is_path_suffix(std::string_view path_str, std::string_view query_str) {
    if (query_str.empty() || !path_str.ends_with(query_str)) {
        return false;
    }

    size_t head = path_str.size() - query_str.size();

    return head == 0 || path_str[head - 1] == '/' || query_str.front() == '/';
}

std::string CrawlerPlanner::normalize(std::string_view text) {
    std::string out;
    out.reserve(text.size());

    for (unsigned char symbol : text) {
        bool is_kept = symbol != '_' && symbol != '-' && symbol != ' ';

        if (is_kept) {
            out.push_back(static_cast<char>((symbol >= 'A' && symbol <= 'Z') ? (symbol | 0x20) : symbol));
        }
    }

    return out;
}
