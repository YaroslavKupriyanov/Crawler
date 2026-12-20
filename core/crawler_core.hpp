#pragma once

#include "crawler_indexer.hpp"
#include "crawler_planner.hpp"
#include "crawler_renderer.hpp"

#include <sstream>
#include <string>
#include <vector>

// What one file gave the queries: shown whole, and whether it only imports the names.
struct FileHit {
    bool is_whole_file = false;
    bool is_import_only = false;
};

// What one file looks for: every needle for its definitions, the ones that also search for call sites (a range cut
// from this file is not one), and the rank floors; the vectors are filled by collect_file_queries.
struct FileNeedles {
    std::vector<std::string>& eff_queries;
    std::vector<std::string>& search_needles;
    RankFloors& floors;
};

class CrawlerEngine {
public:
    static std::string execute(const char* root_cstr, const char* queries_cstr);

private:
    static std::vector<std::string> parse_queries(const char* queries_cstr);
    static ReplySize render_queries(
        const std::vector<FileEntry*>& entries,
        const std::vector<std::string>& queries,
        std::ostringstream& out_stream
    );
    static FileHit query_single_file(
        const FileEntry& entry,
        const QueryPlan& plan,
        std::ostringstream& defs_stream,
        std::ostringstream& refs_stream
    );
    static bool collect_file_queries(
        const FileEntry& entry,
        const QueryPlan& plan,
        const FileNeedles& out
    );
};
