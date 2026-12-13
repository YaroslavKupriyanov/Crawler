#include "crawler_renderer.hpp"
#include "crawler_constants.hpp"
#include "crawler_scanner.hpp"

#include <algorithm>
#include <iomanip>

// Shows what the reply saved against opening the same files whole, so the caller can weigh its next query.
std::string CrawlerRenderer::savings_line(const ReplySize& size) {
    if (size.whole_chars == 0 || size.shown_chars == 0) {
        return "";
    }

    double ratio = static_cast<double>(size.whole_chars) / static_cast<double>(size.shown_chars);
    std::ostringstream line;
    line << "\n[crawler] " << size.shown_chars << " chars instead of " << size.whole_chars << " in whole files: ";

    bool is_saving = ratio >= CrawlerConfig::MIN_SAVING_RATIO;
    bool is_wasteful = !is_saving && size.whole_chars >= CrawlerConfig::MIN_WASTE_CHARS;

    if (is_saving) {
        line << std::fixed << std::setprecision(1) << ratio << "x less";
    } else {
        line << (is_wasteful ? "no saving; query symbols or line ranges unless the whole file is needed"
                             : "small files, nothing to save");
    }

    if (size.ref_chars > 0) {
        line << "; +" << size.ref_chars << " chars of call sites";
    }

    return line.str();
}

void CrawlerRenderer::render_def_body(
    const SymDef& symbol,
    const std::vector<std::string_view>& lines,
    std::ostringstream& out_stream
) {
    out_stream << "  [DEF L" << symbol.start_line << "-" << symbol.end_line << "]\n";
    int start_line = symbol.start_line;
    int end_line = (symbol.kind == "slice" || symbol.kind == "file")
                           ? symbol.end_line
                           : std::min(symbol.end_line, start_line + CrawlerConfig::MAX_DEF_LINES);

    for (int line_num = start_line; line_num <= end_line && line_num <= static_cast<int>(lines.size()); ++line_num) {
        if (!CrawlerScanner::trim(lines[line_num - 1]).empty()) {
            out_stream << "  " << line_num << ": " << lines[line_num - 1] << "\n";
        }
    }

    if (symbol.end_line > end_line) {
        out_stream << "  ... (" << (symbol.end_line - end_line) << " more lines)\n";
    }
}

std::vector<std::pair<int, int>> CrawlerRenderer::render_matched_defs(
    const FileEntry& entry,
    const std::vector<std::string>& queries,
    const RankFloors& floors,
    std::ostringstream& defs_stream
) {
    int covered_until_line = 0;
    std::vector<std::pair<int, int>> emitted_ranges;
    bool def_header_shown = render_line_ranges(entry, entry.lines, queries, defs_stream, emitted_ranges);

    for (const auto& symbol : entry.definitions) {
        if (symbol.end_line <= covered_until_line || !CrawlerPlanner::is_def_hit(symbol, queries, floors)) {
            continue;
        }

        if (!def_header_shown) {
            defs_stream << "=== " << entry.rel_path << " (" << entry.total_lines << "L) ===\n";
            int hdr_end = std::min(entry.definitions.front().start_line - 1, CrawlerConfig::MAX_HDR_LINES);
            if (hdr_end >= 1) {
                defs_stream << "  [HDR L1-" << hdr_end << " skipped]\n";
                emitted_ranges.emplace_back(1, hdr_end);
            }
            def_header_shown = true;
        }

        int outline_end = render_class_outline(entry, symbol, defs_stream);
        bool is_outlined = outline_end > 0;
        int shown_end = is_outlined ? outline_end
                                    : std::min(symbol.end_line, symbol.start_line + CrawlerConfig::MAX_DEF_LINES);

        if (!is_outlined) {
            render_def_body(symbol, entry.lines, defs_stream);
            covered_until_line = std::max(covered_until_line, shown_end);
        }

        emitted_ranges.emplace_back(symbol.start_line, shown_end);
    }

    return emitted_ranges;
}

// Returns true when the file mentions the queries only in import lines, so it can be listed by name alone.
bool CrawlerRenderer::render_matched_refs(
    const FileEntry& entry,
    const std::vector<std::string_view>& lines,
    const std::vector<std::string>& queries,
    const std::vector<std::pair<int, int>>& emitted_ranges,
    std::ostringstream& refs_stream
) {
    int shown_refs = 0;
    bool has_import = false;
    bool in_import_block = false;

    for (size_t idx = 0; idx < lines.size() && shown_refs < CrawlerConfig::MAX_REF_LINES; ++idx) {
        int line_num = static_cast<int>(idx) + 1;
        bool in_emitted_def = std::any_of(emitted_ranges.begin(), emitted_ranges.end(), [&](const auto& range) {
            return line_num >= range.first && line_num <= range.second;
        });
        bool is_line_hit = !in_emitted_def && std::any_of(queries.begin(), queries.end(), [&](const auto& query) {
            return CrawlerScanner::contains_ci(lines[idx], query, true);
        });
        std::string_view trimmed = CrawlerScanner::trim(lines[idx]);
        bool is_import = CrawlerScanner::is_import_line(trimmed, in_import_block) && is_line_hit;
        has_import = has_import || is_import;

        if (!is_line_hit || is_import) {
            continue;
        }

        refs_stream << (shown_refs == 0 ? "=== " + entry.rel_path + " [REF] ===\n" : "") << "  " << line_num << ": "
                    << trimmed.substr(0, CrawlerConfig::MAX_REF_LINE_CHARS) << "\n";
        ++shown_refs;
    }

    return has_import && shown_refs == 0;
}

bool CrawlerRenderer::render_line_ranges(
    const FileEntry& entry,
    const std::vector<std::string_view>& lines,
    const std::vector<std::string>& queries,
    std::ostringstream& defs_stream,
    std::vector<std::pair<int, int>>& emitted_ranges
) {
    int range_start = 0;
    int range_end = 0;
    bool def_header_shown = false;

    for (const auto& query : queries) {
        if (CrawlerScanner::parse_line_range(query, entry.total_lines, range_start, range_end)) {
            if (!def_header_shown) {
                defs_stream << "=== " << entry.rel_path << " (" << entry.total_lines << "L) ===\n";
                def_header_shown = true;
            }
            render_def_body({"slice", "", "", "", range_start, range_end}, lines, defs_stream);
            emitted_ranges.emplace_back(range_start, range_end);
        }
    }

    return def_header_shown;
}
