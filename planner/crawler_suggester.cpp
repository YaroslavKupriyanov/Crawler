#include "crawler_planner.hpp"
#include "crawler_constants.hpp"
#include "crawler_scanner.hpp"

#include <algorithm>
#include <climits>
#include <numeric>

void CrawlerPlanner::render_listed_scopes(const std::vector<QueryScope>& scopes, std::ostringstream& out_stream) {
    for (const auto& scope : scopes) {
        if (!scope.is_listed) {
            continue;
        }

        std::vector<std::string> paths;

        for (const FileEntry* entry : scope.files) {
            paths.push_back(entry->rel_path);
        }

        std::sort(paths.begin(), paths.end());
        out_stream << "=== '" << scope.path_query << "' names " << paths.size() << " files, narrow the path ===\n";

        for (const auto& path : paths) {
            out_stream << "  " << path << "\n";
        }
    }
}

void CrawlerPlanner::render_misses(
    const std::vector<FileEntry*>& entries,
    const std::vector<std::string>& queries,
    const std::vector<QueryScope>& scopes,
    std::ostringstream& out_stream
) {
    for (size_t idx = 0; idx < queries.size(); ++idx) {
        const std::string& query = queries[idx];
        bool is_derived = query.starts_with('.') || query.starts_with("::") || query.starts_with("->");

        if (is_derived || has_hit(entries, query, scopes[idx])) {
            continue;
        }

        size_t colon = scope_colon(query);
        bool names_file = colon != std::string::npos || looks_like_path(query);
        bool is_file_miss = names_file && scopes[idx].files.empty();
        bool is_path_needle = colon == std::string::npos || is_file_miss;
        std::string needle = is_path_needle ? scopes[idx].path_query : query.substr(colon + 1);
        bool is_scoped_symbol = colon != std::string::npos && !is_file_miss;
        std::vector<const FileEntry*> pool(entries.begin(), entries.end());

        if (is_scoped_symbol) {
            pool.assign(scopes[idx].files.begin(), scopes[idx].files.end());
        }

        std::vector<std::string> names = closest_names(pool, needle, is_file_miss);
        out_stream << "=== No match for '" << query << "'";

        for (size_t name_idx = 0; name_idx < names.size(); ++name_idx) {
            out_stream << (name_idx == 0 ? "; closest: " : ", ") << names[name_idx];
        }

        out_stream << " ===\n";
    }
}

bool CrawlerPlanner::has_hit(
    const std::vector<FileEntry*>& entries,
    const std::string& query,
    const QueryScope& scope
) {
    size_t colon = scope_colon(query);

    if (colon == std::string::npos) {
        bool is_named = !scope.files.empty() || query == "*";

        return is_named || std::any_of(entries.begin(), entries.end(), [&](const FileEntry* entry) {
            return mentions(*entry, query);
        });
    }

    std::string symbol = query.substr(colon + 1);
    int range_start = 0;
    int range_end = 0;
    bool is_whole_or_range = symbol == "*" || CrawlerScanner::parse_line_range(symbol, INT_MAX, range_start, range_end);

    if (is_whole_or_range) {
        return !scope.files.empty();
    }

    std::string tail = symbol.substr(symbol.find_last_of(".:") + 1);

    return std::any_of(scope.files.begin(), scope.files.end(), [&](const FileEntry* entry) {
        return mentions(*entry, tail);
    });
}

std::vector<std::string> CrawlerPlanner::closest_names(
    const std::vector<const FileEntry*>& pool,
    std::string_view needle,
    bool is_file
) {
    bool is_qualified = !is_file && needle.find('.') != std::string_view::npos;
    std::string key = normalize(is_file ? needle.substr(needle.rfind('/') + 1) : needle);
    std::vector<std::pair<size_t, std::string>> ranked;

    for (const FileEntry* entry : pool) {
        if (is_file) {
            std::string_view file_name = std::string_view(entry->rel_path).substr(entry->rel_path.rfind('/') + 1);
            ranked.emplace_back(edit_distance(key, normalize(file_name)), entry->rel_path);
            continue;
        }

        for (const auto& symbol : entry->definitions) {
            const std::string& name = is_qualified ? symbol.qualified_name : symbol.name;
            ranked.emplace_back(edit_distance(key, normalize(name)), symbol.qualified_name);
        }
    }

    return top_names(ranked, key.size() / 2 + 1);
}

bool CrawlerPlanner::mentions(const FileEntry& entry, std::string_view needle) {
    if (CrawlerScanner::contains_ci(entry.content, needle, true)) {
        return true;
    }

    return std::any_of(entry.definitions.begin(), entry.definitions.end(), [&](const SymDef& symbol) {
        return CrawlerScanner::contains_ci(symbol.name, needle, false)
            || CrawlerScanner::contains_ci(symbol.qualified_name, needle, true);
    });
}

std::vector<std::string> CrawlerPlanner::top_names(
    std::vector<std::pair<size_t, std::string>>& ranked,
    size_t max_distance
) {
    std::sort(ranked.begin(), ranked.end());
    std::vector<std::string> names;

    if (!ranked.empty()) {
        max_distance = std::min(max_distance, ranked.front().first + CrawlerConfig::SUGGESTION_SLACK);
    }

    for (const auto& [distance, name] : ranked) {
        if (distance > max_distance || names.size() >= CrawlerConfig::MAX_SUGGESTIONS) {
            break;
        }

        if (std::find(names.begin(), names.end(), name) == names.end()) {
            names.push_back(name);
        }
    }

    return names;
}

size_t CrawlerPlanner::edit_distance(std::string_view left, std::string_view right) {
    std::vector<size_t> previous(right.size() + 1);
    std::vector<size_t> current(right.size() + 1);
    std::iota(previous.begin(), previous.end(), 0);

    for (size_t row = 1; row <= left.size(); ++row) {
        current[0] = row;

        for (size_t col = 1; col <= right.size(); ++col) {
            size_t substitution = previous[col - 1] + (left[row - 1] == right[col - 1] ? 0 : 1);
            current[col] = std::min({previous[col] + 1, current[col - 1] + 1, substitution});
        }

        std::swap(previous, current);
    }

    return previous[right.size()];
}
