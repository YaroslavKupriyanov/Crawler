#pragma once

#include "file_entry.hpp"
#include "language_spec.hpp"

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace fs = std::filesystem;

class CrawlerIndexer {
public:
    static std::vector<FileEntry*> collect(const fs::path& root_path);
    static std::vector<FileEntry*> collect_requested(
        const fs::path& root_path,
        const std::vector<std::string>& queries
    );
    static void invalidate_cache();
    static void compute_dependency_scores(std::vector<FileEntry*>& entries);

private:
    static std::vector<fs::path> gather_candidates(const fs::path& root_path);
    static bool is_skipped_dir(const fs::directory_entry& entry, bool root_is_repo);
    static bool is_nested_repo(const fs::path& dir_path);
    static bool is_indexable_file(const fs::directory_entry& entry, const fs::path& real_root);
    static bool is_ignored_dir(const std::string& dir_name);
    static int64_t get_mtime_ns(const fs::path& file_path);
    static void parse_lines(
        const std::vector<std::string_view>& lines,
        const LanguageSpec& spec,
        FileEntry& out_entry
    );
    static bool is_code_line(
        std::string_view trimmed,
        const LanguageSpec& spec,
        FileEntry& out_entry
    );
    static std::string qualify_name(
        const FileEntry& entry,
        int start_line,
        const std::string& symbol_name
    );
    static FileEntry* build_entry(
        const fs::path& root_path,
        const fs::path& file_path
    );
    static FileEntry* find_fresh_entry(
        const std::string& full_path,
        const std::string& rel_path,
        int64_t current_mtime
    );
    static fs::path requested_path(const fs::path& root_path, const std::string& query);
    static bool has_entry(const std::vector<FileEntry*>& entries, const std::string& full_path);
    static bool is_text(const MappedFile& mapped, const fs::path& file_path);
};
