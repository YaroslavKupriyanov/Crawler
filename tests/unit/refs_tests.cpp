#include "unit_tests.hpp"

void RefsTests::run(TestReport& report, const ScratchTree& scratch) {
    scratch.write("refs/first_line.py", "def first_line_def():\n    return 1\n");
    scratch.write("refs/caller.py", "import os\n\n\ndef caller():\n    return first_line_def() + 2\n");
    scratch.write("refs/slice.py", "a = 1\nb = 2\nc = 3\n# see L1-3 above\nw = \"L2-3\"\n");
    scratch.write("refs/norms.py", "def l2(x):\n    return x\n\n\nloss = l2(3) + 1  # see L2-3\n");
    std::string long_file;

    for (int line = 1; line <= 500; ++line) {
        long_file += line == 450 ? "return 404\n" : "pass\n";
    }

    scratch.write("refs/long.py", long_file);
    report.expect_reply({"symbol on line 1 keeps its call sites", scratch.root() / "refs", {"first_line_def"},
                         {"def first_line_def():", "caller.py", "return first_line_def() + 2"}, {}});

    report.expect_reply({"a line range never lists its own text as call sites", scratch.root() / "refs",
                         {"slice.py:L1-3", "slice.py:L2-3"}, {"a = 1", "c = 3"}, {"[REF]", "see L1-3"}});
    report.expect_reply({"a number asked on its own is still a search", scratch.root() / "refs", {"404"},
                         {"=== long.py [REF] ===", "450: return 404"}, {}});
    report.expect_reply({"a number after a file name cuts a line and still searches", scratch.root() / "refs",
                         {"long.py:404"}, {"[DEF L404-404]", "450: return 404"}, {}});
    report.expect_reply({"a name that reads like a line keeps its call sites", scratch.root() / "refs",
                         {"norms.py:l2"}, {"def l2(x):", "loss = l2(3) + 1"}, {}});
    report.expect_reply({"a file's range leaves the same text asked on its own a search", scratch.root() / "refs",
                         {"slice.py:L2-3", "L2-3"}, {"loss = l2(3) + 1  # see L2-3", "w = \"L2-3\""}, {}});
}
