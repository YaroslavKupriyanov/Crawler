#include "user_paths.hpp"

#include <cstdlib>
#include <pwd.h>
#include <unistd.h>

std::string UserPaths::home_dir() {
    const char* home = std::getenv("HOME");

    if (home != nullptr && *home != '\0') {
        return home;
    }

    const passwd* user = getpwuid(getuid());

    return user != nullptr ? user->pw_dir : "";
}

// $XDG_CONFIG_HOME/crawler/languages when set, else ~/.config/crawler/languages.
fs::path UserPaths::language_slots_dir() {
    const char* config_home = std::getenv("XDG_CONFIG_HOME");
    bool has_config_home = config_home != nullptr && *config_home != '\0';
    fs::path config_dir = has_config_home ? fs::path(config_home) : fs::path(home_dir()) / ".config";

    return config_dir / "crawler" / "languages";
}
