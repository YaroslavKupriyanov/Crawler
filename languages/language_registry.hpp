#pragma once

#include "language_spec.hpp"

#include <cstddef>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace fs = std::filesystem;

// Every language the crawler reads: the built-in specs, then the user's slots on top. Loaded once per process; a
// slot with the name of an earlier spec replaces it, and an extension belongs to the last spec that lists it.
// A broken slot is skipped and kept in errors(), so it never takes the built-in languages down with it.
class LanguageRegistry {
private:
    // Built once, on first use, by instance().
    LanguageRegistry();

public:
    static const LanguageRegistry& instance();

    const std::vector<std::string>& errors() const;
    const LanguageSpec& spec_for(const std::string& extension) const;
    bool is_supported(const std::string& extension) const;

private:
    void add_builtin_specs();
    void add_user_specs(const fs::path& slots_dir);
    void add_slot_file(const fs::path& slot_path);
    void add_spec(LanguageSpec spec);
    void index_extensions();

    std::vector<LanguageSpec> specs_;
    std::unordered_map<std::string, size_t> by_extension_;
    size_t fallback_index_ = 0;
    std::vector<std::string> errors_;
};
