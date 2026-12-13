#pragma once

#include "file_entry.hpp"

#include <string>
#include <unordered_set>

// The files a query's path part names; a whole-file query naming several is listed instead of dumped.
struct QueryScope {
    std::string path_query;
    std::unordered_set<const FileEntry*> files;
    bool is_listed = false;
};
