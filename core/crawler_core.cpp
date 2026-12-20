#include "crawler_core.hpp"
#include "crawler_constants.hpp"
#include "crawler_planner.hpp"
#include "crawler_pool.hpp"
#include "crawler_renderer.hpp"
#include "crawler_scanner.hpp"
#include "language_registry.hpp"

#include <algorithm>

namespace {

// A line range written after this file's name (a.py:L2-3) cuts lines from it and names nothing, so it never looks
// for call sites. The dash tells a range from a name such as l2 or L2, and a range past the file's end cut nothing.
bool is_cut_range(const std::string& needle, int total_lines) {
    int range_start = 0;
    int range_end = 0;
    bool has_line_mark = needle.starts_with('L') || needle.starts_with('l');
    bool is_written_range = has_line_mark && needle.find('-') != std::string::npos;

    return is_written_range && CrawlerScanner::parse_line_range(needle, total_lines, range_start, range_end);
}

// The search needles this file mentions, for its call sites.
std::vector<std::string> mentioned_names(
    const FileEntry& entry,
    const std::vector<std::string>& search_needles
) {
    std::vector<std::string> names;

    for (const std::string& needle : search_needles) {
        if (CrawlerScanner::contains_ci(entry.content, needle, true)) {
            names.push_back(needle);
        }
    }

    return names;
}

}

std::string CrawlerEngine::execute(const char* root_cstr, const char* queries_cstr) {
    fs::path root_path = fs::path(root_cstr ? root_cstr : ".");
    std::vector<std::string> queries = parse_queries(queries_cstr);
    std::error_code fs_err;

    bool is_missing_child = !fs::exists(root_path, fs_err) && root_path.has_parent_path()
                            && fs::is_directory(root_path.parent_path(), fs_err);

    if (is_missing_child) {
        queries.push_back(root_path.filename().string());
        root_path = root_path.parent_path();
    }

    std::vector<FileEntry*> entries = CrawlerIndexer::collect_requested(root_path, queries);
    std::ostringstream out_stream;
    ReplySize size;

    if (queries.empty()) {
        bool is_single_file = entries.size() == 1 && fs::is_regular_file(root_path, fs_err);
        size = is_single_file ? render_queries(entries, {"*"}, out_stream)
                              : CrawlerRenderer::render_structural_map(entries, out_stream);
    } else {
        size = render_queries(entries, queries, out_stream);
    }

    std::string result = out_stream.str();

    if (result.empty()) {
        return "No matches found.";
    }

    if (result.size() > CrawlerConfig::MAX_OUTPUT_CHARS) {
        result.resize(CrawlerConfig::MAX_OUTPUT_CHARS);
        result += "\n... [truncated]";
    }

    size.shown_chars = std::min(size.shown_chars, result.size());

    return result + CrawlerRenderer::savings_line(size);
}

std::vector<std::string> CrawlerEngine::parse_queries(const char* queries_cstr) {
    std::vector<std::string> queries;
    std::istringstream query_stream(queries_cstr ? queries_cstr : "");

    for (std::string query; std::getline(query_stream, query, '\n');) {
        if (query.empty()) {
            continue;
        }

        bool is_scoped = CrawlerPlanner::scope_colon(query) != std::string::npos;
        size_t sep = !is_scoped ? query.find("::") : std::string::npos;
        std::string norm_q = sep != std::string::npos ? query.substr(0, sep) + "." + query.substr(sep + 2) : query;
        queries.push_back(norm_q);
        size_t dot = !is_scoped ? norm_q.find('.') : std::string::npos;

        bool is_member_call = dot != std::string::npos && dot + 1 < norm_q.size()
                              && !LanguageRegistry::instance().is_supported(norm_q.substr(dot));

        if (is_member_call) {
            std::string sfx = norm_q.substr(dot + 1) + "(";
            queries.insert(queries.end(), {"." + sfx, "::" + sfx, "->" + sfx});
        }
    }

    return queries;
}

ReplySize CrawlerEngine::render_queries(
    const std::vector<FileEntry*>& entries,
    const std::vector<std::string>& queries,
    std::ostringstream& out_stream
) {
    std::vector<QueryScope> scopes = CrawlerPlanner::resolve_scopes(entries, queries);
    DefRanks best_ranks = CrawlerPlanner::best_def_ranks(entries, queries, scopes);
    std::vector<std::string> defs_parts(entries.size());
    std::vector<std::string> refs_parts(entries.size());
    std::vector<char> import_only(entries.size(), 0);
    std::vector<char> whole_file(entries.size(), 0);
    CrawlerPlanner::render_listed_scopes(scopes, out_stream);
    CrawlerPool::instance().parallel_for(entries.size(), [&](size_t idx) {
        std::ostringstream defs_stream;
        std::ostringstream refs_stream;
        FileHit hit = query_single_file(*entries[idx], {queries, scopes, best_ranks}, defs_stream, refs_stream);
        import_only[idx] = hit.is_import_only;
        whole_file[idx] = hit.is_whole_file;
        defs_parts[idx] = defs_stream.str();
        refs_parts[idx] = refs_stream.str();
    });

    bool has_full_file = std::ranges::find(whole_file, 1) != whole_file.end();
    ReplySize size;

    for (size_t idx = 0; idx < defs_parts.size(); ++idx) {
        const std::string& part = defs_parts[idx];
        size.whole_chars += part.empty() ? 0 : entries[idx]->content.size();
        size.shown_chars += part.size();
        out_stream << part;
    }

    if (!has_full_file || queries.size() > 1) {
        size.ref_chars = CrawlerRenderer::render_refs(entries, refs_parts, import_only, out_stream);
    }

    CrawlerPlanner::render_misses(entries, queries, scopes, out_stream);

    return size;
}

FileHit CrawlerEngine::query_single_file(
    const FileEntry& entry,
    const QueryPlan& plan,
    std::ostringstream& defs_stream,
    std::ostringstream& refs_stream
) {
    if (entry.content.empty()) {
        return {};
    }

    std::vector<std::string> eff_queries;
    std::vector<std::string> search_needles;
    RankFloors floors;
    bool is_full_file_hit = collect_file_queries(entry, plan, {eff_queries, search_needles, floors});

    if (is_full_file_hit && !entry.lines.empty()) {
        defs_stream << "=== " << entry.rel_path << " (" << entry.total_lines << "L) ===\n";
        CrawlerRenderer::render_def_body(
                {"file", entry.rel_path, entry.rel_path, entry.rel_path, 1, static_cast<int>(entry.lines.size())},
                entry.lines, defs_stream);
        return {.is_whole_file = true};
    }

    if (eff_queries.empty()) {
        return {};
    }

    auto emitted_ranges = CrawlerRenderer::render_matched_defs(entry, eff_queries, floors, defs_stream);
    std::vector<std::string> hit_queries = mentioned_names(entry, search_needles);

    bool is_import_only = !hit_queries.empty()
        && CrawlerRenderer::render_matched_refs(entry, entry.lines, hit_queries, emitted_ranges, refs_stream);

    return {.is_import_only = is_import_only};
}

bool CrawlerEngine::collect_file_queries(
    const FileEntry& entry,
    const QueryPlan& plan,
    const FileNeedles& out
) {
    bool is_full_file_hit = false;
    out.eff_queries.reserve(plan.queries.size() + 2);

    for (size_t idx = 0; idx < plan.queries.size(); ++idx) {
        const std::string& query = plan.queries[idx];
        bool is_scoped = CrawlerPlanner::scope_colon(query) != std::string::npos;
        bool is_in_scope = !plan.scopes[idx].is_listed && plan.scopes[idx].files.contains(&entry);

        if (is_scoped && !is_in_scope) {
            continue;
        }

        std::vector<std::string> needles = CrawlerPlanner::symbol_queries(query);
        bool is_whole_file = needles.front() == "*" || (!is_scoped && is_in_scope);
        is_full_file_hit = is_full_file_hit || is_whole_file;
        out.eff_queries.insert(out.eff_queries.end(), needles.begin(), needles.end());
        out.floors.insert(out.floors.end(), plan.best_ranks[idx].begin(), plan.best_ranks[idx].end());

        if (!is_scoped || !is_cut_range(needles.front(), entry.total_lines)) {
            out.search_needles.insert(out.search_needles.end(), needles.begin(), needles.end());
        }
    }

    return is_full_file_hit;
}
