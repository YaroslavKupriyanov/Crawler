#include "langs_tests.hpp"
#include "mcp_tests.hpp"
#include "scratch_tree.hpp"
#include "security_tests.hpp"
#include "slot_tests.hpp"
#include "test_report.hpp"
#include "unit_tests.hpp"

// Prints only failures and a summary; exits non-zero when any check failed, so ctest reports it.
int main() {
    SlotTests::install();
    ScratchTree scratch("crawler_tests");
    TestReport report;
    JsonTests::run(report);
    GuardTests::run(report);
    RegistryTests::run(report);
    PoolTests::run(report);
    RefsTests::run(report, scratch);
    SlotTests::run(report);
    LangsTests::run(report);
    SecurityTests::run(report, scratch);
    JsonWriterTests::run(report);
    McpTests::run(report);
    report.print_summary();

    return report.failures() == 0 ? 0 : 1;
}
