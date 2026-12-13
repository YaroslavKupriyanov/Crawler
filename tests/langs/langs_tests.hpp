#pragma once

#include "test_report.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// Every built-in language against a fixture whose expected map was written by hand from what it declares.
class LangsTests {
public:
    static void run(TestReport& report);

private:
    static std::vector<std::string> map_lines(const fs::path& root);
    static std::vector<std::string> read_lines(const fs::path& file_path);
};
