#pragma once

#include "scratch_tree.hpp"
#include "test_report.hpp"

#include <filesystem>
#include <vector>

namespace fs = std::filesystem;

// Decoy secrets, links out of the repo and binaries in a scratch tree: no reply may carry their content.
class SecurityTests {
public:
    static void run(TestReport& report, const ScratchTree& scratch);

private:
    static void build_tree(const ScratchTree& scratch);
    static std::vector<ReplyCase> walk_cases(const fs::path& tree);
    static std::vector<ReplyCase> named_file_cases(const fs::path& tree);
};
