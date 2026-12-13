#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// The command line: the same reply the library gives, plus a self-check for whoever writes a language slot.
class CrawlerCli {
public:
    static int run(const std::vector<std::string>& args);

private:
    static int run_flag(const std::string& flag);
    static int crawl(const std::vector<std::string>& args);
    static int check_lang(const std::string& raw_path);
    static void print_language(const fs::path& file_path);
    static int usage_error();
};
