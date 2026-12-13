#pragma once

#include "mapped_file.hpp"
#include "sym_def.hpp"
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

struct FileEntry {
    std::string rel_path;
    std::string full_path;
    MappedFile mapped;
    std::string_view content;
    std::vector<std::string_view> lines;
    int64_t mtime_ns = 0;
    int total_lines = 0;
    int score = 0;
    std::vector<SymDef> definitions;
    std::vector<std::string> imports;
};
