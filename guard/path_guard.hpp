#pragma once

#include <filesystem>
#include <string_view>

namespace fs = std::filesystem;

// Keeps secrets out of replies: a path is refused when any part of it, as written, as linked or as resolved, is a
// secret store.
class PathGuard {
public:
    static bool is_forbidden(const fs::path& path);
    static bool is_forbidden_name(std::string_view name);
    static bool is_inside(const fs::path& real_path, const fs::path& real_root);

private:
    static bool has_forbidden_part(const fs::path& path);
    static bool is_secret_env_file(const std::string& lower_name);
};
