#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// One request, and the text its reply must hold and must never hold.
struct ReplyCase {
    std::string name;
    fs::path root;
    std::vector<std::string> queries;
    std::vector<std::string> must_have;
    std::vector<std::string> must_miss;
};

// Prints every failure and counts the passes; the test binary fails when any check did.
class TestReport {
public:
    void expect(
        bool is_passed,
        const std::string& name,
        const std::string& detail
    );
    void expect_reply(const ReplyCase& reply_case);
    int failures() const;
    void print_summary() const;

private:
    int passed_ = 0;
    int failed_ = 0;
};
