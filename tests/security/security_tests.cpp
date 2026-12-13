#include "security_tests.hpp"

#include <string>

namespace {

const std::string DECOY = "{\"DECOY_MARKER\": 1}";
const std::string BLOCKED = "Access to sensitive";

}

void SecurityTests::run(TestReport& report, const ScratchTree& scratch) {
    build_tree(scratch);
    fs::path tree = scratch.root() / "security";

    for (const ReplyCase& reply_case : walk_cases(tree)) {
        report.expect_reply(reply_case);
    }
    for (const ReplyCase& reply_case : named_file_cases(tree)) {
        report.expect_reply(reply_case);
    }
}

void SecurityTests::build_tree(const ScratchTree& scratch) {
    scratch.write("security/repo/.git/HEAD", "");
    scratch.write("security/outside/.ssh/config.json", DECOY);
    scratch.write("security/outside/notes.json", DECOY);
    scratch.write("security/repo_secret/leak.json", DECOY);
    scratch.write("security/repo/app.py", "SAFE_MARKER = 1\n\n\nclass Keychain:\n    pass\n");
    scratch.write("security/repo/data/ok.json", "{\"SAFE_MARKER\": 2}");
    scratch.write("security/repo/.env.production.json", DECOY);
    scratch.write("security/repo/keychain/vault.json", DECOY);
    scratch.write("security/repo/.env.example", "SAFE_TEMPLATE=1\n");
    scratch.write("security/repo/Dockerfile", "FROM alpine\nRUN echo DOCKER_MARKER\n");
    scratch.write("security/repo/Makefile", "all:\n\techo MAKE_MARKER\n");
    scratch.write("security/repo/build/gen.py", "GEN_MARKER = 1\n");
    scratch.write("security/repo/app_binary", std::string("ELF\0\0BIN_MARKER\n", 16));
    scratch.link("security/repo/link_out.json", "../outside/notes.json");
    scratch.link("security/repo/link_in.json", "data/ok.json");
    scratch.link("security/repo/link_env.json", ".env.production.json");
    scratch.link("security/repo/link_sibling.json", "../repo_secret/leak.json");
    scratch.link("security/notes", "outside/.ssh");
    scratch.link("security/ghost", "outside/.ssh/missing");
}

// The walk, the map and every kind of root or path a caller may type.
std::vector<ReplyCase> SecurityTests::walk_cases(const fs::path& tree) {
    fs::path repo = tree / "repo";
    std::vector<std::string> leaks = {"link_out", ".env.production", "keychain/", "link_env", "link_sibling", DECOY};
    std::string secret_file = (tree / "outside/.ssh/config.json").string();

    return {
        {"walk skips secrets and escaping links", repo, {"SAFE_MARKER", "DECOY_MARKER"}, {"app.py", "link_in.json"},
         leaks},
        {"map lists no secret files", repo, {}, {"app.py", "link_in.json"}, leaks},
        {"class named Keychain stays searchable", repo, {"Keychain"}, {"class Keychain"}, {BLOCKED}},
        {"root linked to a secret dir", tree / "notes", {}, {BLOCKED}, {}},
        {"dangling root link into a secret dir", tree / "ghost", {}, {BLOCKED}, {}},
        {"relative query climbing into a secret", repo, {"../outside/.ssh/config.json"}, {BLOCKED}, {}},
        {"absolute file query in a secret dir", repo, {secret_file + ":L1-3"}, {BLOCKED}, {}},
        {"absolute dir query of a secret dir", repo, {(tree / "outside/.ssh").string()}, {BLOCKED}, {}},
        {"secret file as root", secret_file, {}, {BLOCKED}, {}},
        {"upper-case secret dir as root", tree / "outside/.SSH", {}, {BLOCKED}, {}},
        {"env template stays readable", repo / ".env.example", {}, {"SAFE_TEMPLATE"}, {BLOCKED}},
    };
}

// A file named by its path is read even when the walk skips it, but never a secret, a binary or a link out.
std::vector<ReplyCase> SecurityTests::named_file_cases(const fs::path& tree) {
    fs::path repo = tree / "repo";

    return {
        {"named file of unknown type is read", repo, {"Dockerfile:L1-2"}, {"DOCKER_MARKER"}, {}},
        {"bare name of a root file is read", repo, {"Makefile"}, {"MAKE_MARKER"}, {}},
        {"named file in an ignored folder is read", repo, {"build/gen.py:*"}, {"GEN_MARKER"}, {}},
        {"unknown files stay out of the map", repo, {}, {"app.py"}, {"Dockerfile", "Makefile", "app_binary"}},
        {"named binary is not read", repo, {"app_binary:*"}, {}, {"BIN_MARKER"}},
        {"binary as root is not read", repo / "app_binary", {}, {}, {"BIN_MARKER"}},
        {"named link out of the root is not read", repo, {"link_out.json:*", "link_sibling.json"}, {}, {DECOY}},
        {"named secret is not read", repo, {".env.production.json:*", "link_env.json:*"}, {}, {DECOY}},
    };
}
