#include "crawler_renderer.hpp"
#include "crawler_constants.hpp"
#include "crawler_scanner.hpp"

#include <algorithm>

// Files come ranked by dependency score, so a capped map keeps the most connected ones and says what it left out.
ReplySize CrawlerRenderer::render_structural_map(std::vector<FileEntry*>& entries, std::ostringstream& out_stream) {
    ReplySize size;
    auto map_start = out_stream.tellp();
    size_t file_limit = std::min(entries.size(), CrawlerConfig::MAX_MAP_FILES);
    size_t shown_files = 0;
    out_stream << "=== REPOSITORY AST MAP (" << entries.size() << " files; bare names are functions) ===\n";

    for (size_t idx = 0; idx < file_limit; ++idx) {
        const FileEntry* entry = entries[idx];

        if (entry->definitions.empty() && entry->rel_path.ends_with("__init__.py")) {
            continue;
        }

        size.whole_chars += entry->content.size();
        render_map_line(*entry, out_stream);
        ++shown_files;
    }

    if (file_limit < entries.size()) {
        out_stream << "... " << shown_files << " of " << entries.size()
                   << " files shown, most connected first; map a subfolder for the rest\n";
    }

    size.shown_chars = static_cast<size_t>(out_stream.tellp() - map_start);

    return size;
}

// Prints each file's call sites, then one line naming the files that only import the queried names.
size_t CrawlerRenderer::render_refs(
    const std::vector<FileEntry*>& entries,
    const std::vector<std::string>& refs_parts,
    const std::vector<char>& import_only,
    std::ostringstream& out_stream
) {
    auto refs_start = out_stream.tellp();
    std::string importers;

    for (size_t idx = 0; idx < refs_parts.size(); ++idx) {
        out_stream << refs_parts[idx];

        if (import_only[idx]) {
            importers += (importers.empty() ? "" : ", ") + entries[idx]->rel_path;
        }
    }

    if (!importers.empty()) {
        out_stream << "=== Only imported in: " << importers << " ===\n";
    }

    return static_cast<size_t>(out_stream.tellp() - refs_start);
}

// A long class comes back as its head plus one signature line per member, so a class query stays cheap.
// Returns the last body line printed (0 when the class is printed whole), so call sites in hidden bodies stay listed.
int CrawlerRenderer::render_class_outline(
    const FileEntry& entry,
    const SymDef& symbol,
    std::ostringstream& defs_stream
) {
    bool is_type = symbol.kind == "class" || symbol.kind == "struct";
    bool is_long = symbol.end_line - symbol.start_line > CrawlerConfig::MAX_CLASS_BODY_LINES;
    std::vector<const SymDef*> members = (is_type && is_long) ? direct_members(entry, symbol)
                                                              : std::vector<const SymDef*>{};

    if (members.empty()) {
        return 0;
    }

    int head_end = std::min(members.front()->start_line - 1, symbol.start_line + CrawlerConfig::MAX_HDR_LINES);
    render_def_body({"slice", "", "", "", symbol.start_line, head_end}, entry.lines, defs_stream);
    defs_stream << "  [OUTLINE to L" << symbol.end_line << "; query Class.method for a body]\n";

    for (const SymDef* member : members) {
        defs_stream << "  L" << member->start_line << "-" << member->end_line << ": "
                    << member_signature(entry, *member) << "\n";
    }

    return head_end;
}

// Members nested in another member, such as a closure inside a method, stay inside that member's line range.
std::vector<const SymDef*> CrawlerRenderer::direct_members(const FileEntry& entry, const SymDef& symbol) {
    std::vector<const SymDef*> members;
    int last_end = symbol.start_line;

    for (const auto& member : entry.definitions) {
        bool is_direct = member.start_line > last_end && member.end_line <= symbol.end_line;

        if (is_direct) {
            members.push_back(&member);
            last_end = member.end_line;
        }
    }

    return members;
}

// The member's declaration joined into one line, following open brackets for at most MAX_SIG_LINES lines.
std::string CrawlerRenderer::member_signature(const FileEntry& entry, const SymDef& member) {
    std::string out;
    int depth = 0;
    int last_line = std::min(member.start_line + static_cast<int>(CrawlerConfig::MAX_SIG_LINES) - 1, member.end_line);

    for (int line_num = member.start_line; line_num <= last_line; ++line_num) {
        std::string_view text = CrawlerScanner::trim(entry.lines[line_num - 1]);
        bool is_glued = out.empty() || out.back() == '(' || text.starts_with(')');
        out.append(is_glued ? "" : " ").append(text);
        depth += static_cast<int>(std::count(text.begin(), text.end(), '('));
        depth -= static_cast<int>(std::count(text.begin(), text.end(), ')'));

        if (depth <= 0) {
            break;
        }
    }

    return out;
}

void CrawlerRenderer::render_map_line(const FileEntry& entry, std::ostringstream& out_stream) {
    out_stream << entry.rel_path << " (" << entry.total_lines << "L)";
    size_t def_limit = std::min(entry.definitions.size(), CrawlerConfig::MAX_MAP_DEFS);

    for (size_t def_idx = 0; def_idx < def_limit; ++def_idx) {
        const auto& symbol = entry.definitions[def_idx];
        bool is_function = CrawlerConfig::FUNCTION_KINDS.contains(symbol.kind);
        out_stream << (def_idx == 0 ? ": " : ", ") << (is_function ? "" : symbol.kind + " ") << symbol.name
                   << "[L" << symbol.start_line << "-" << symbol.end_line << "]";
    }

    if (def_limit < entry.definitions.size()) {
        out_stream << ", ... +" << entry.definitions.size() - def_limit << " more (ask file:symbol or file:L10-50)";
    }

    out_stream << "\n";
}
