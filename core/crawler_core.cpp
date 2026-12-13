#include "crawler_core.hpp"
#include "crawler_constants.hpp"
#include "crawler_planner.hpp"
#include "crawler_pool.hpp"
#include "crawler_renderer.hpp"
#include "crawler_scanner.hpp"
#include "language_registry.hpp"

#include <algorithm>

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
    CrawlerPlanner::render_listed_scopes(scopes, out_stream);
    CrawlerPool::instance().parallel_for(entries.size(), [&](size_t idx) {
        std::ostringstream defs_stream;
        std::ostringstream refs_stream;
        import_only[idx] = query_single_file(*entries[idx], {queries, scopes, best_ranks}, defs_stream, refs_stream);
        defs_parts[idx] = defs_stream.str();
        refs_parts[idx] = refs_stream.str();
    });

    bool has_full_file = false;
    ReplySize size;

    for (size_t idx = 0; idx < defs_parts.size(); ++idx) {
        const std::string& part = defs_parts[idx];
        has_full_file = has_full_file || (part.find("[DEF L1-") != std::string::npos && part.starts_with("=== "));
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

bool CrawlerEngine::query_single_file(
    const FileEntry& entry,
    const QueryPlan& plan,
    std::ostringstream& defs_stream,
    std::ostringstream& refs_stream
) {
    if (entry.content.empty()) {
        return false;
    }

    std::vector<std::string> eff_queries;
    RankFloors floors;
    bool is_full_file_hit = collect_file_queries(entry, plan, eff_queries, floors);

    if (is_full_file_hit && !entry.lines.empty()) {
        defs_stream << "=== " << entry.rel_path << " (" << entry.total_lines << "L) ===\n";
        CrawlerRenderer::render_def_body(
                {"file", entry.rel_path, entry.rel_path, entry.rel_path, 1, static_cast<int>(entry.lines.size())},
                entry.lines, defs_stream);
        return false;
    }

    if (eff_queries.empty()) {
        return false;
    }

    auto emitted_ranges = CrawlerRenderer::render_matched_defs(entry, eff_queries, floors, defs_stream);
    std::vector<std::string> hit_queries;

    for (const auto& eff_query : eff_queries) {
        if (CrawlerScanner::contains_ci(entry.content, eff_query, true)) {
            hit_queries.push_back(eff_query);
        }
    }

    return !hit_queries.empty()
        && CrawlerRenderer::render_matched_refs(entry, entry.lines, hit_queries, emitted_ranges, refs_stream);
}

bool CrawlerEngine::collect_file_queries(
    const FileEntry& entry,
    const QueryPlan& plan,
    std::vector<std::string>& eff_queries,
    RankFloors& floors
) {
    bool is_full_file_hit = false;
    eff_queries.reserve(plan.queries.size() + 2);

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
        eff_queries.insert(eff_queries.end(), needles.begin(), needles.end());
        floors.insert(floors.end(), plan.best_ranks[idx].begin(), plan.best_ranks[idx].end());
    }

    return is_full_file_hit;
}
