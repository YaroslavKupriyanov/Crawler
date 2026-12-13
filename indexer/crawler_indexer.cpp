#include "crawler_indexer.hpp"
#include "crawler_constants.hpp"
#include "crawler_pool.hpp"
#include "crawler_scanner.hpp"
#include "fs_watcher.hpp"
#include "language_registry.hpp"
#include "mapped_file.hpp"
#include "path_guard.hpp"

#include <algorithm>
#include <mutex>
#include <shared_mutex>
#include <sys/stat.h>
#include <unordered_map>

namespace {
std::shared_mutex g_cache_mutex;
std::unordered_map<std::string, FileEntry> g_ast_cache;
std::unordered_map<std::string, std::vector<FileEntry*>> g_repo_cache;
}

std::vector<FileEntry*> CrawlerIndexer::collect(const fs::path& root_path) {
    std::error_code fs_err;
    fs::path base_root = fs::is_regular_file(root_path, fs_err) ? root_path.parent_path() : root_path;
    std::string root_key = root_path.string();
    std::string watch_key = base_root.string();
    FsWatcher::watch_root(watch_key);
    bool is_dirty = FsWatcher::consume_dirty(watch_key);

    {
        std::unique_lock<std::shared_mutex> cache_lock(g_cache_mutex);
        if (is_dirty) g_repo_cache.clear();

        if (auto found = g_repo_cache.find(root_key); found != g_repo_cache.end()) {
            return found->second;
        }
    }

    std::vector<fs::path> candidate_files = gather_candidates(root_path);
    {
        std::unique_lock<std::shared_mutex> reserve_lock(g_cache_mutex);
        g_ast_cache.reserve(g_ast_cache.size() + candidate_files.size());
    }
    std::vector<FileEntry*> results(candidate_files.size(), nullptr);
    CrawlerPool::instance().parallel_for(candidate_files.size(), [&](size_t idx) {
        results[idx] = build_entry(base_root, candidate_files[idx]);
    });
    std::erase_if(results, [](const FileEntry* entry) { return entry == nullptr; });
    compute_dependency_scores(results);
    std::sort(results.begin(), results.end(), [](const FileEntry* left, const FileEntry* right) {
        return left->score != right->score ? left->score > right->score : left->rel_path < right->rel_path;
    });
    std::unique_lock<std::shared_mutex> lock(g_cache_mutex);
    g_repo_cache[root_key] = results;

    return results;
}

void CrawlerIndexer::invalidate_cache() { FsWatcher::mark_all_dirty(); }

std::vector<fs::path> CrawlerIndexer::gather_candidates(const fs::path& root_path) {
    std::error_code error;

    if (fs::is_regular_file(root_path, error)) {
        return {root_path};
    }

    bool root_is_repo = fs::exists(root_path / ".git", error);
    fs::path real_root = fs::weakly_canonical(root_path, error);
    std::vector<fs::path> candidates;
    auto dir_it = fs::recursive_directory_iterator(root_path, fs::directory_options::skip_permission_denied, error);

    for (auto end_it = fs::recursive_directory_iterator(); dir_it != end_it; dir_it.increment(error)) {
        if (is_skipped_dir(*dir_it, root_is_repo)) {
            dir_it.disable_recursion_pending();
            continue;
        }

        if (is_indexable_file(*dir_it, real_root)) {
            candidates.push_back(dir_it->path());
        }
    }

    return candidates;
}

bool CrawlerIndexer::is_skipped_dir(const fs::directory_entry& entry, bool root_is_repo) {
    std::error_code error;

    if (!entry.is_directory(error)) {
        return false;
    }

    std::string filename = entry.path().filename().string();
    bool is_hidden = !filename.empty() && filename[0] == '.';
    bool is_excluded = is_ignored_dir(filename) || is_hidden || PathGuard::is_forbidden_name(filename);

    return is_excluded || (!root_is_repo && is_nested_repo(entry.path()));
}

bool CrawlerIndexer::is_nested_repo(const fs::path& dir_path) {
    std::error_code error;
    bool is_versioned = fs::exists(dir_path / ".git", error) || fs::exists(dir_path / "Package.swift", error);
    bool is_package = fs::exists(dir_path / "package.json", error) || fs::exists(dir_path / "Podfile", error);

    return is_versioned || is_package;
}

bool CrawlerIndexer::is_indexable_file(const fs::directory_entry& entry, const fs::path& real_root) {
    std::error_code error;
    std::string extension = entry.path().extension().string();
    bool is_code_file = entry.is_regular_file(error) && LanguageRegistry::instance().is_supported(extension);

    if (!is_code_file || PathGuard::is_forbidden_name(entry.path().filename().string())) {
        return false;
    }

    if (!entry.is_symlink(error)) {
        return true;
    }

    // A link may point anywhere: it is read only when its target stays inside the repo and is no secret.
    fs::path real_path = fs::canonical(entry.path(), error);
    bool is_safe_link = !error && PathGuard::is_inside(real_path, real_root) && !PathGuard::is_forbidden(real_path);

    return is_safe_link;
}

bool CrawlerIndexer::is_ignored_dir(const std::string& dir) {
    return CrawlerConfig::IGNORED_DIRECTORIES.count(dir) > 0 || dir.ends_with(".xcframework")
           || dir.ends_with(".framework") || dir.ends_with(".app") || dir.ends_with(".dSYM")
           || dir.ends_with(".xcodeproj") || dir.ends_with(".xcworkspace");
}

int64_t CrawlerIndexer::get_mtime_ns(const fs::path& file_path) {
    struct stat file_stat{};
    return stat(file_path.c_str(), &file_stat) == 0
                   ? static_cast<int64_t>(file_stat.st_mtimespec.tv_sec) * 1000000000LL + file_stat.st_mtimespec.tv_nsec
                   : 0;
}

FileEntry* CrawlerIndexer::build_entry(const fs::path& root_path, const fs::path& file_path) {
    std::string full_str = file_path.string();
    std::string rel_str = file_path.lexically_relative(root_path).string();
    int64_t current_mtime = get_mtime_ns(file_path);

    FileEntry* cached = find_fresh_entry(full_str, rel_str, current_mtime);

    if (cached != nullptr) {
        return cached;
    }

    MappedFile mapped(full_str);

    if (!is_text(mapped, file_path)) {
        return nullptr;
    }

    std::string_view view = mapped.view();
    FileEntry entry{
        rel_str,
        full_str,
        std::move(mapped),
        view,
        {},
        current_mtime,
        0,
        0,
        {},
        {}
    };
    entry.lines.reserve(view.size() / 32 + 16);
    CrawlerScanner::split_lines_neon(view.data(), view.size(), entry.lines);
    entry.total_lines = static_cast<int>(entry.lines.size());
    parse_lines(entry.lines, LanguageRegistry::instance().spec_for(file_path.extension().string()), entry);
    std::unique_lock<std::shared_mutex> write_lock(g_cache_mutex);
    FileEntry& slot = g_ast_cache[full_str];
    slot = std::move(entry);

    return &slot;
}

FileEntry* CrawlerIndexer::find_fresh_entry(
    const std::string& full_path,
    const std::string& rel_path,
    int64_t current_mtime
) {
    std::shared_lock<std::shared_mutex> read_lock(g_cache_mutex);
    auto cache_it = g_ast_cache.find(full_path);

    bool is_fresh = cache_it != g_ast_cache.end() && cache_it->second.mtime_ns == current_mtime
                    && current_mtime != 0 && cache_it->second.rel_path == rel_path;

    return is_fresh ? &cache_it->second : nullptr;
}
