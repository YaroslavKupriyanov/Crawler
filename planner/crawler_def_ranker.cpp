#include "crawler_planner.hpp"
#include "crawler_scanner.hpp"

#include <algorithm>

// The symbol strings one query looks for: "file:Class.method" also looks for "method"; "*" and paths stay as given.
std::vector<std::string> CrawlerPlanner::symbol_queries(const std::string& query) {
    size_t colon = scope_colon(query);

    if (colon == std::string::npos) {
        return {query};
    }

    std::string symbol = query.substr(colon + 1);
    size_t dot = symbol.find_last_of(".:");
    bool has_tail = dot != std::string::npos && dot + 1 < symbol.size();

    return has_tail ? std::vector<std::string>{symbol, symbol.substr(dot + 1)} : std::vector<std::string>{symbol};
}

// An exact name in the searched files hides the names that only contain the query or mention it in a signature.
DefRanks CrawlerPlanner::best_def_ranks(
    const std::vector<FileEntry*>& entries,
    const std::vector<std::string>& queries,
    const std::vector<QueryScope>& scopes
) {
    DefRanks best_ranks(queries.size());

    for (size_t idx = 0; idx < queries.size(); ++idx) {
        bool is_scoped = scope_colon(queries[idx]) != std::string::npos;

        for (const auto& needle : symbol_queries(queries[idx])) {
            CrawlerConfig::DefRank& best = best_ranks[idx].emplace_back(CrawlerConfig::DefRank::NONE);

            for (const FileEntry* entry : entries) {
                if (is_scoped && !scopes[idx].files.contains(entry)) {
                    continue;
                }

                for (const auto& symbol : entry->definitions) {
                    best = std::max(best, def_rank(symbol, needle));
                }
            }
        }
    }

    return best_ranks;
}

bool CrawlerPlanner::is_def_hit(
    const SymDef& symbol,
    const std::vector<std::string>& queries,
    const RankFloors& floors
) {
    for (size_t idx = 0; idx < queries.size(); ++idx) {
        CrawlerConfig::DefRank rank = def_rank(symbol, queries[idx]);

        if (rank != CrawlerConfig::DefRank::NONE && rank >= floors[idx]) {
            return true;
        }
    }

    return false;
}

CrawlerConfig::DefRank CrawlerPlanner::def_rank(const SymDef& symbol, std::string_view query) {
    auto is_same = [&](std::string_view name) {
        return name.size() == query.size() && CrawlerScanner::contains_ci(name, query, false);
    };

    if (is_same(symbol.name) || is_same(symbol.qualified_name)) {
        return CrawlerConfig::DefRank::EXACT;
    }

    bool is_contained = CrawlerScanner::contains_ci(symbol.name, query, false)
                        || CrawlerScanner::contains_ci(symbol.qualified_name, query, true);

    if (is_contained) {
        return CrawlerConfig::DefRank::CONTAINS;
    }

    bool is_mentioned = CrawlerScanner::contains_ci(symbol.signature, query, true);

    return is_mentioned ? CrawlerConfig::DefRank::SIGNATURE : CrawlerConfig::DefRank::NONE;
}
