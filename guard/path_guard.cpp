#include "path_guard.hpp"
#include "crawler_constants.hpp"

#include <algorithm>
#include <cctype>
#include <string>

bool PathGuard::is_forbidden(const fs::path& path) {
    std::error_code error;

    if (has_forbidden_part(path)) {
        return true;
    }

    // A dangling link still names its target: read the link itself, since resolving it would stop at the gap.
    if (fs::is_symlink(fs::symlink_status(path, error))) {
        fs::path link_target = fs::read_symlink(path, error);

        if (!error && has_forbidden_part(path.parent_path() / link_target)) {
            return true;
        }
    }

    fs::path real_path = fs::weakly_canonical(path, error);

    return !error && has_forbidden_part(real_path);
}

bool PathGuard::is_forbidden_name(std::string_view name) {
    std::string lower_name(name);
    std::transform(lower_name.begin(), lower_name.end(), lower_name.begin(), [](unsigned char letter) {
        return static_cast<char>(std::tolower(letter));
    });
    bool has_secret_suffix = std::any_of(
            std::begin(CrawlerConfig::FORBIDDEN_SUFFIXES), std::end(CrawlerConfig::FORBIDDEN_SUFFIXES),
            [&](std::string_view suffix) { return lower_name.ends_with(suffix); });
    bool is_secret = CrawlerConfig::FORBIDDEN_NAMES.contains(lower_name) || has_secret_suffix
                     || is_secret_env_file(lower_name);

    return is_secret;
}

// Compared part by part, so "/repo" does not count "/repo_secret" as inside. "/repo/" ends in an empty part, which
// would hide every file inside it, so that part is dropped first.
bool PathGuard::is_inside(const fs::path& real_path, const fs::path& real_root) {
    fs::path root = real_root.has_filename() ? real_root : real_root.parent_path();
    auto [root_it, path_it] = std::mismatch(root.begin(), root.end(), real_path.begin(), real_path.end());

    return root_it == root.end();
}

bool PathGuard::has_forbidden_part(const fs::path& path) {
    return std::any_of(path.begin(), path.end(), [](const fs::path& part) { return is_forbidden_name(part.string()); });
}

bool PathGuard::is_secret_env_file(const std::string& lower_name) {
    return lower_name.starts_with(CrawlerConfig::ENV_FILE_PREFIX) && !CrawlerConfig::ENV_TEMPLATES.contains(lower_name);
}
