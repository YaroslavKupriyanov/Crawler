#include "json_reader.hpp"
#include "unit_tests.hpp"

#include <utility>
#include <vector>

void JsonTests::run(TestReport& report) {
    check_numbers(report);
    check_document(report);
    check_broken(report);
    check_surrogates(report);
}

void JsonTests::check_numbers(TestReport& report) {
    const std::vector<std::pair<std::string, bool>> cases = {
        {"0", true}, {"-1", true}, {"1.5", true}, {"-0.25e+3", true}, {"2E7", true}, {"-", false},
        {"1..2", false}, {"01", false}, {"1.", false}, {"1e", false}, {"--1", false}, {"1e+", false},
    };

    for (const auto& [text, want_ok] : cases) {
        JsonValue value;
        JsonReader reader(text);
        bool is_ok = reader.read(value);
        report.expect(is_ok == want_ok, "json number " + text, reader.error());
    }
}

void JsonTests::check_document(TestReport& report) {
    JsonValue value;
    JsonReader reader(
        "{\"name\": \"py\\u00e9\\n\", \"ext\": [\".py\", \".pyi\"], \"on\": true, \"nil\": null, \"n\": -1.5e3}");
    bool is_ok = reader.read(value) && value.fields.size() == 5;
    report.expect(is_ok, "json document reads", reader.error());

    if (!is_ok) {
        return;
    }

    report.expect(value.fields[0].second.text == "py\xc3\xa9\n", "json escapes decode", value.fields[0].second.text);
    report.expect(value.fields[1].second.items.size() == 2, "json array items", "");
    report.expect(value.fields[2].second.flag, "json true", "");
    report.expect(value.fields[3].second.type == JsonValue::Type::NUL, "json null", "");
    report.expect(value.fields[4].second.text == "-1.5e3", "json number keeps its text", value.fields[4].second.text);
}

void JsonTests::check_surrogates(TestReport& report) {
    JsonValue value;
    bool is_read = JsonReader("\"\\ud83d\\ude00\"").read(value);
    report.expect(is_read && value.text == "\xF0\x9F\x98\x80", "json surrogate pair decodes", value.text);
}

// Each broken text must fail with a reason, never crash or pass.
void JsonTests::check_broken(TestReport& report) {
    const std::vector<std::string> cases = {
        "{", "{\"a\" 1}", "[1,]", "{\"a\":tru}", "\"abc", "{} x", std::string(40, '[') + "1" + std::string(40, ']'),
        "\"\\ud83d\"", "\"\\ude00\"", "\"\\ud83dx\"", "\"\\ud83d\\u0041\"",
    };

    for (const std::string& text : cases) {
        JsonValue value;
        JsonReader reader(text);
        bool is_rejected = !reader.read(value) && !reader.error().empty();
        report.expect(is_rejected, "json rejects " + text.substr(0, 12), "it was read");
    }
}
