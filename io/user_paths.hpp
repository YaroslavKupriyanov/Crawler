#pragma once

#include <filesystem>
#include <string>

namespace fs = std::filesystem;

// Where the user's own things live: the home folder for "~", and the folder of language slots.
class UserPaths {
public:
    static std::string home_dir();
    static fs::path language_slots_dir();
};
