#include "langs_tests.hpp"
#include "crawler_request.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>

void LangsTests::run(TestReport& report) {
    fs::path langs_dir = fs::path(CRAWLER_TESTS_DIR) / "langs";
    std::vector<fs::path> fixtures;

    for (const auto& entry : fs::directory_iterator(langs_dir / "fixtures")) {
        fixtures.push_back(entry.path());
    }

    std::sort(fixtures.begin(), fixtures.end());

    for (const fs::path& fixture : fixtures) {
        std::string lang = fixture.filename().string();
        std::vector<std::string> actual = map_lines(fixture);
        std::vector<std::string> expected = read_lines(langs_dir / "expected" / (lang + ".txt"));
        std::string got = actual.empty() ? "nothing" : actual.front();
        report.expect(!expected.empty() && actual == expected, "language map " + lang, "got " + got);
    }
}

// Only the map's file lines: the header and the savings line say nothing about the language.
std::vector<std::string> LangsTests::map_lines(const fs::path& root) {
    std::istringstream reply(CrawlerRequest::run(root.c_str(), ""));
    std::vector<std::string> lines;

    for (std::string line; std::getline(reply, line);) {
        bool is_file_line = line.find("L)") != std::string::npos && !line.starts_with("===");

        if (is_file_line) {
            lines.push_back(line);
        }
    }

    return lines;
}

std::vector<std::string> LangsTests::read_lines(const fs::path& file_path) {
    std::ifstream file(file_path);
    std::vector<std::string> lines;

    for (std::string line; std::getline(file, line);) {
        lines.push_back(line);
    }

    return lines;
}
