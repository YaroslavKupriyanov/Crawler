#pragma once

#include "test_report.hpp"

#include <filesystem>

namespace fs = std::filesystem;

// Language slots as a user writes them: good ones read their files, broken ones name their fault.
class SlotTests {
public:
    static void install();
    static void run(TestReport& report);

private:
    static void check_errors(TestReport& report);
    static void check_maps(TestReport& report);
};
