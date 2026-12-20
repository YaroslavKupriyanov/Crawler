#pragma once

#include "scratch_tree.hpp"
#include "test_report.hpp"

#include <string>

// The strict JSON reader that language slots go through.
class JsonTests {
public:
    static void run(TestReport& report);

private:
    static void check_numbers(TestReport& report);
    static void check_document(TestReport& report);
    static void check_broken(TestReport& report);
    static void check_surrogates(TestReport& report);
};

// Secret names and the inside-the-root test every walk and named file relies on.
class GuardTests {
public:
    static void run(TestReport& report);

private:
    static void check_inside(TestReport& report);
    static void check_secret_names(TestReport& report);
};

// Built-in languages, the slots on top and the plain-text fallback.
class RegistryTests {
public:
    static void run(TestReport& report);

private:
    static void check_spec(
        TestReport& report,
        const std::string& extension,
        const std::string& want_name
    );
};

// The shared thread pool: an exception on any item reaches the caller, and the pool keeps working after it.
class PoolTests {
public:
    static void run(TestReport& report);

private:
    static void check_rethrow(TestReport& report);
    static void check_reuse(TestReport& report);
};

// Call sites stay in the reply when the one asked symbol starts on a file's first line; a file's line range has none.
class RefsTests {
public:
    static void run(TestReport& report, const ScratchTree& scratch);
};
