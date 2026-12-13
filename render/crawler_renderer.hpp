#pragma once

#include "crawler_indexer.hpp"
#include "crawler_planner.hpp"

#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// What a reply printed: definitions are weighed against their whole files;
// call sites are only counted, since grep would print them too.
struct ReplySize {
    size_t shown_chars = 0;
    size_t whole_chars = 0;
    size_t ref_chars = 0;
};

class CrawlerRenderer {
public:
    static ReplySize render_structural_map(
        std::vector<FileEntry*>& entries,
        std::ostringstream& out_stream
    );
    static std::string savings_line(const ReplySize& size);
    static void render_def_body(
        const SymDef& symbol,
        const std::vector<std::string_view>& lines,
        std::ostringstream& out_stream
    );
    static std::vector<std::pair<int, int>> render_matched_defs(
        const FileEntry& entry,
        const std::vector<std::string>& queries,
        const RankFloors& floors,
        std::ostringstream& defs_stream
    );
    static bool render_matched_refs(
        const FileEntry& entry,
        const std::vector<std::string_view>& lines,
        const std::vector<std::string>& queries,
        const std::vector<std::pair<int, int>>& emitted_ranges,
        std::ostringstream& refs_stream
    );

    static size_t render_refs(
        const std::vector<FileEntry*>& entries,
        const std::vector<std::string>& refs_parts,
        const std::vector<char>& import_only,
        std::ostringstream& out_stream
    );

private:
    static void render_map_line(const FileEntry& entry, std::ostringstream& out_stream);
    static int render_class_outline(
        const FileEntry& entry,
        const SymDef& symbol,
        std::ostringstream& defs_stream
    );
    static std::vector<const SymDef*> direct_members(const FileEntry& entry, const SymDef& symbol);
    static std::string member_signature(const FileEntry& entry, const SymDef& member);
    static bool render_line_ranges(
        const FileEntry& entry,
        const std::vector<std::string_view>& lines,
        const std::vector<std::string>& queries,
        std::ostringstream& defs_stream,
        std::vector<std::pair<int, int>>& emitted_ranges
    );
};
