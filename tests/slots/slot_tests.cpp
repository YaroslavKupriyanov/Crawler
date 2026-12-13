#include "slot_tests.hpp"
#include "language_registry.hpp"

#include <cstdlib>
#include <utility>
#include <vector>

// The registry reads slots once per process, so the slot folder is set before any test touches it.
void SlotTests::install() {
    fs::path config_dir = fs::path(CRAWLER_TESTS_DIR) / "slots" / "config";
    setenv("XDG_CONFIG_HOME", config_dir.c_str(), 1);
}

void SlotTests::run(TestReport& report) {
    check_errors(report);
    check_maps(report);
}

void SlotTests::check_errors(TestReport& report) {
    const std::vector<std::pair<std::string, std::string>> cases = {
        {"bad_style.json", "method_style"}, {"bad_flag.json", "must be true or false"},
        {"no_openers.json", "needs \"block_openers\" or \"line_openers\""}, {"bad_word.json", "must list single words"},
        {"broken.json", "offset"},
    };
    const std::vector<std::string>& errors = LanguageRegistry::instance().errors();

    for (const auto& [file_name, fragment] : cases) {
        bool is_named = false;

        for (const std::string& error : errors) {
            is_named = is_named || (error.starts_with(file_name) && error.find(fragment) != std::string::npos);
        }

        report.expect(is_named, "slot error " + file_name, "no error with [" + fragment + "]");
    }

    report.expect(errors.size() == cases.size(), "only broken slots report errors", std::to_string(errors.size()));
}

void SlotTests::check_maps(TestReport& report) {
    fs::path repos = fs::path(CRAWLER_TESTS_DIR) / "slots" / "repos";
    report.expect_reply({"dart slot reads its file", repos / "dart", {},
                         {"main.dart (5L): class Widget[L1-5], build[L2-4]"}, {}});
    report.expect_reply({"elixir slot closes blocks by end", repos / "elixir", {},
                         {"greeter.ex (6L): module Greeter[L1-6], hello[L2-5]"}, {}});
}
