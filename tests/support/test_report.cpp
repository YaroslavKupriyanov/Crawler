#include "test_report.hpp"
#include "crawler_request.hpp"

#include <iostream>

void TestReport::expect(
    bool is_passed,
    const std::string& name,
    const std::string& detail
) {
    if (is_passed) {
        ++passed_;

        return;
    }

    ++failed_;
    std::cout << "FAIL " << name << ": " << detail << '\n';
}

// The reply comes from the same entry point the library and the command line use.
void TestReport::expect_reply(const ReplyCase& reply_case) {
    std::string joined_queries;

    for (const std::string& query : reply_case.queries) {
        joined_queries += joined_queries.empty() ? query : "\n" + query;
    }

    std::string reply = CrawlerRequest::run(reply_case.root.c_str(), joined_queries.c_str());
    std::string problems;

    for (const std::string& text : reply_case.must_have) {
        problems += reply.find(text) == std::string::npos ? " missing [" + text + "]" : "";
    }
    for (const std::string& text : reply_case.must_miss) {
        problems += reply.find(text) != std::string::npos ? " leaked [" + text + "]" : "";
    }

    expect(problems.empty(), reply_case.name, problems + " | reply: " + reply.substr(0, 160));
}

int TestReport::failures() const { return failed_; }

void TestReport::print_summary() const {
    std::cout << passed_ << " passed, " << failed_ << " failed\n";
}
