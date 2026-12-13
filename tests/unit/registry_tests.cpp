#include "language_registry.hpp"
#include "unit_tests.hpp"

void RegistryTests::run(TestReport& report) {
    const LanguageRegistry& registry = LanguageRegistry::instance();
    check_spec(report, ".py", "python");
    check_spec(report, ".pyi", "python");
    check_spec(report, ".mm", "c_cpp");
    check_spec(report, ".swift", "swift");
    check_spec(report, ".lua", "lua");
    check_spec(report, ".rake", "ruby");
    check_spec(report, ".dart", "dart");
    check_spec(report, ".zzz", "text");
    check_spec(report, "", "text");
    report.expect(!registry.is_supported(".zzz"), "unknown extension is not supported", "");
    report.expect(registry.spec_for(".py").scope == ScopeMode::INDENT, "python scope is indent", "");
    report.expect(registry.spec_for(".rb").scope == ScopeMode::END_KEYWORD, "ruby scope is end keyword", "");
    report.expect(registry.spec_for(".lua").block_open == "--[[", "lua block comment", "");
}

void RegistryTests::check_spec(
    TestReport& report,
    const std::string& extension,
    const std::string& want_name
) {
    const std::string& name = LanguageRegistry::instance().spec_for(extension).name;
    report.expect(name == want_name, "spec for \"" + extension + "\" is " + want_name, "got " + name);
}
