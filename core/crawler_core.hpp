#pragma once

#include "crawler_indexer.hpp"
#include "crawler_planner.hpp"
#include "crawler_renderer.hpp"

#include <sstream>
#include <string>
#include <vector>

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
    static bool query_single_file(
        const FileEntry& entry,
        const QueryPlan& plan,
        std::ostringstream& defs_stream,
        std::ostringstream& refs_stream
    );
    static bool collect_file_queries(
        const FileEntry& entry,
        const QueryPlan& plan,
        std::vector<std::string>& eff_queries,
        RankFloors& floors
    );
};
