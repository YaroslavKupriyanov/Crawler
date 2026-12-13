#include "json_make.hpp"
#include "json_reader.hpp"
#include "json_writer.hpp"
#include "mcp_tests.hpp"

#include <utility>
#include <vector>

namespace {

const std::string REPLACEMENT = "\xEF\xBF\xBD";

std::string in_quotes(const std::string& text) {
    return "\"" + text + "\"";
}

}

void JsonWriterTests::run(TestReport& report) {
    check_escapes(report);
    check_broken_utf8(report);
    check_structure(report);
}

void JsonWriterTests::check_escapes(TestReport& report) {
    std::string written = JsonWriter::write(JsonMake::string("a\x01\"\\\n\t"));
    report.expect(written == in_quotes("a\\u0001\\\"\\\\\\n\\t"), "writer escapes controls and quotes", written);

    std::string unicode = JsonWriter::write(JsonMake::string("caf\xC3\xA9 \xF0\x9F\x98\x80"));
    report.expect(unicode == in_quotes("caf\xC3\xA9 \xF0\x9F\x98\x80"), "writer keeps valid UTF-8 as is", unicode);
}

// Each byte that does not start a well-formed character becomes one U+FFFD.
void JsonWriterTests::check_broken_utf8(TestReport& report) {
    const std::vector<std::pair<std::string, int>> cases = {
        {"\xFF", 1}, {"\xC0\xAF", 2}, {"\xED\xA0\x80", 3}, {"\xF4\x90\x80\x80", 4}, {"\xE2\x82", 2},
    };

    for (const auto& [bytes, replacements] : cases) {
        std::string want;

        for (int idx = 0; idx < replacements; ++idx) {
            want += REPLACEMENT;
        }

        std::string written = JsonWriter::write(JsonMake::string(bytes));
        JsonValue parsed;
        bool is_readable = JsonReader(written).read(parsed);
        bool is_replaced = written == in_quotes(want);
        report.expect(is_readable && is_replaced, "writer replaces broken UTF-8 #" + std::to_string(bytes.size()), "");
    }
}

void JsonWriterTests::check_structure(TestReport& report) {
    JsonValue value = JsonMake::object({
        {"a", JsonMake::array({JsonMake::number(-7), JsonMake::boolean(true), JsonValue()})},
        {"b", JsonMake::object({})},
    });
    std::string written = JsonWriter::write(value);
    report.expect(written == "{\"a\":[-7,true,null],\"b\":{}}", "writer lays out objects and arrays", written);
}
