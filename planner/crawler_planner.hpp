#pragma once

#include "crawler_constants.hpp"
#include "file_entry.hpp"
#include "query_scope.hpp"

#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using RankFloors = std::vector<CrawlerConfig::DefRank>;
// The rank each query's symbol strings must reach, per query: one file's exact name never hides another query's.
using DefRanks = std::vector<RankFloors>;

// Everything a file needs to answer its part of one crawl: the queries, the files they name, the rank to beat.
struct QueryPlan {
    const std::vector<std::string>& queries;
    const std::vector<QueryScope>& scopes;
    const DefRanks& best_ranks;
};

// Decides, before any file is rendered, which files each query names and what a missed query was close to.
class CrawlerPlanner {
public:
    static size_t scope_colon(const std::string& query);
    static std::vector<QueryScope> resolve_scopes(
        const std::vector<FileEntry*>& entries,
        const std::vector<std::string>& queries
    );
    static std::vector<std::string> symbol_queries(const std::string& query);
    static DefRanks best_def_ranks(
        const std::vector<FileEntry*>& entries,
        const std::vector<std::string>& queries,
        const std::vector<QueryScope>& scopes
    );
    static bool is_def_hit(
        const SymDef& symbol,
        const std::vector<std::string>& queries,
        const RankFloors& floors
    );
    static void render_listed_scopes(const std::vector<QueryScope>& scopes, std::ostringstream& out_stream);
    static void render_misses(
        const std::vector<FileEntry*>& entries,
        const std::vector<std::string>& queries,
        const std::vector<QueryScope>& scopes,
        std::ostringstream& out_stream
    );

private:
    static bool looks_like_path(std::string_view query);
    static bool has_hit(
        const std::vector<FileEntry*>& entries,
        const std::string& query,
        const QueryScope& scope
    );
    static std::vector<std::string> closest_names(
        const std::vector<const FileEntry*>& pool,
        std::string_view needle,
        bool is_file
    );
    static QueryScope resolve_scope(const std::vector<FileEntry*>& entries, const std::string& query);
    static bool allows_path_match(const FileEntry& entry, const std::string& query);
    static CrawlerConfig::PathRank path_rank(std::string_view path_str, std::string_view query_str);
    static bool is_path_suffix(std::string_view path_str, std::string_view query_str);
    static std::string normalize(std::string_view text);
    static bool mentions(const FileEntry& entry, std::string_view needle);
    static std::vector<std::string> top_names(
        std::vector<std::pair<size_t, std::string>>& ranked,
        size_t max_distance
    );
    static size_t edit_distance(std::string_view left, std::string_view right);
    static CrawlerConfig::DefRank def_rank(const SymDef& symbol, std::string_view query);
};
