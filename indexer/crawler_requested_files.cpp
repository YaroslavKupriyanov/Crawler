#include "crawler_constants.hpp"
#include "crawler_indexer.hpp"
#include "crawler_planner.hpp"
#include "language_registry.hpp"
#include "path_guard.hpp"

#include <algorithm>

// The map's files plus any file a query names by its exact path under the root. The walk skips unknown extensions
// and ignored folders, but a named file is still read; it never joins the map.
std::vector<FileEntry*> CrawlerIndexer::collect_requested(
    const fs::path& root_path,
    const std::vector<std::string>& queries
) {
    std::vector<FileEntry*> entries = collect(root_path);

    for (const std::string& query : queries) {
        fs::path file_path = requested_path(root_path, query);
        bool is_new = !file_path.empty() && !has_entry(entries, file_path.string());
        FileEntry* entry = is_new ? build_entry(root_path, file_path) : nullptr;

        if (entry != nullptr) {
            entries.push_back(entry);
        }
    }

    return entries;
}

// The file a query's path part names, or an empty path: a secret or a link out of the root is never read, even
// when named.
fs::path CrawlerIndexer::requested_path(const fs::path& root_path, const std::string& query) {
    size_t colon = CrawlerPlanner::scope_colon(query);
    fs::path file_path = (root_path / query.substr(0, colon)).lexically_normal();
    std::error_code error;

    if (!fs::is_regular_file(file_path, error)) {
        return {};
    }

    std::error_code root_error;
    fs::path real_path = fs::canonical(file_path, error);
    fs::path real_root = fs::canonical(root_path, root_error);
    bool is_inside = !error && !root_error && PathGuard::is_inside(real_path, real_root);

    return is_inside && !PathGuard::is_forbidden(file_path) ? file_path : fs::path();
}

bool CrawlerIndexer::has_entry(const std::vector<FileEntry*>& entries, const std::string& full_path) {
    auto is_same_file = [&](const FileEntry* entry) { return entry->full_path == full_path; };

    return std::any_of(entries.begin(), entries.end(), is_same_file);
}

// A known language is text by its extension; any other file is read only when its head holds no NUL byte.
bool CrawlerIndexer::is_text(const MappedFile& mapped, const fs::path& file_path) {
    bool is_known = LanguageRegistry::instance().is_supported(file_path.extension().string());
    std::string_view head = mapped.view().substr(0, CrawlerConfig::BINARY_PROBE_BYTES);

    return mapped.is_valid() && (is_known || head.find('\0') == std::string_view::npos);
}
