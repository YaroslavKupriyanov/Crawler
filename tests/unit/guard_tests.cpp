#include "path_guard.hpp"
#include "unit_tests.hpp"

#include <tuple>
#include <utility>
#include <vector>

void GuardTests::run(TestReport& report) {
    check_inside(report);
    check_secret_names(report);
}

void GuardTests::check_inside(TestReport& report) {
    const std::vector<std::tuple<std::string, std::string, bool>> cases = {
        {"/repo/a.py", "/repo", true}, {"/repo/a.py", "/repo/", true}, {"/repo_secret/a.py", "/repo", false},
        {"/repo_secret/a.py", "/repo/", false}, {"/a.py", "/", true}, {"/other/a.py", "/repo", false},
    };

    for (const auto& [path, root, want_inside] : cases) {
        bool is_inside = PathGuard::is_inside(path, root);
        report.expect(is_inside == want_inside, "is_inside(" + path + ", " + root + ")", "wrong answer");
    }
}

// Names are matched case-insensitively; env templates are published on purpose and stay readable.
void GuardTests::check_secret_names(TestReport& report) {
    const std::vector<std::pair<std::string, bool>> cases = {
        {".env", true}, {".env.production", true}, {".env.example", false}, {"id_rsa", true}, {"cert.PEM", true},
        {"Keychain", true}, {".SSH", true}, {"app.py", false}, {"environment.py", false},
    };

    for (const auto& [name, want_secret] : cases) {
        bool is_secret = PathGuard::is_forbidden_name(name);
        report.expect(is_secret == want_secret, "secret name " + name, "wrong answer");
    }
}
