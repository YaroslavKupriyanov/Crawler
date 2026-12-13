#include "crawler_scanner.hpp"
#include "declaration_styles.hpp"
#include <algorithm>
#include <arm_neon.h>
#include <cctype>
#include "neon_lanes.hpp"

bool CrawlerScanner::is_ident_char(char symbol) {
    return std::isalnum(static_cast<unsigned char>(symbol)) || symbol == '_';
}

bool CrawlerScanner::contains_ci(
    std::string_view haystack,
    std::string_view needle,
    bool word_boundary
) {
    if (needle.empty() || haystack.size() < needle.size()) return false;

    auto to_low = [](unsigned char symbol) { return (symbol >= 'A' && symbol <= 'Z') ? (symbol | 0x20) : symbol; };
    auto ascii_eq = [&](unsigned char left, unsigned char right) { return to_low(left) == to_low(right); };
    auto match_at = [&](size_t hit) {
        bool left_ok =
                !word_boundary || hit == 0 || !is_ident_char(needle.front()) || !is_ident_char(haystack[hit - 1]);
        bool right_ok = !word_boundary || hit + needle.size() == haystack.size() || !is_ident_char(needle.back())
                        || !is_ident_char(haystack[hit + needle.size()]);
        return left_ok && right_ok && std::equal(needle.begin(), needle.end(), haystack.begin() + hit, ascii_eq);
    };
    uint8x16_t first_vec = vdupq_n_u8(static_cast<uint8_t>(needle.front()) | 0x20);
    uint8x16_t last_vec = vdupq_n_u8(static_cast<uint8_t>(needle.back()) | 0x20);
    uint8x16_t mask_vec = vdupq_n_u8(0x20);
    size_t last_off = needle.size() - 1, limit = haystack.size() - needle.size(), pos = 0;

    for (; pos + 16 <= limit + 1; pos += 16) {
        uint8x16_t chunk_first = vld1q_u8(reinterpret_cast<const uint8_t*>(haystack.data() + pos));
        uint8x16_t chunk_last = vld1q_u8(reinterpret_cast<const uint8_t*>(haystack.data() + pos + last_off));
        uint8x16_t cmp = vandq_u8(vceqq_u8(vorrq_u8(chunk_first, mask_vec), first_vec),
                                  vceqq_u8(vorrq_u8(chunk_last, mask_vec), last_vec));
        uint64_t mask = neon_match_mask(cmp);

        while (mask != 0) {
            if (match_at(pos + pop_match_lane(mask))) return true;
        }
    }

    for (; pos <= limit; ++pos) {
        if (match_at(pos)) return true;
    }

    return false;
}

// An import statement or a line inside the bracket one leaves open ("from x import (" ... ")"); called on every
// line in order, since in_import_block carries that bracket from line to line.
bool CrawlerScanner::is_import_line(std::string_view trimmed, bool& in_import_block) {
    bool is_using_import = trimmed.starts_with("using ") && trimmed.find('=') == std::string_view::npos;
    bool has_prefix = is_using_import || std::any_of(
        std::begin(CrawlerConfig::IMPORT_PREFIXES),
        std::end(CrawlerConfig::IMPORT_PREFIXES),
        [&](std::string_view prefix) { return trimmed.starts_with(prefix); }
    );
    bool is_import = has_prefix || in_import_block;
    bool opens_block = has_prefix && trimmed.find_first_of("({") != std::string_view::npos;
    bool closes_block = trimmed.find_first_of(")}") != std::string_view::npos;
    in_import_block = (opens_block || in_import_block) && !closes_block;

    return is_import;
}

std::string_view CrawlerScanner::trim(std::string_view text) {
    size_t first = text.find_first_not_of(" \t\r\n");

    return first == std::string_view::npos ? std::string_view{}
                                           : text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

bool CrawlerScanner::match_decl(
    std::string_view trimmed_line,
    const LanguageSpec& spec,
    std::string& out_kind,
    std::string& out_name
) {
    bool is_c_typed = spec.method_style == MethodStyle::C_TYPED;
    bool is_statement = spec.scope == ScopeMode::BRACES && (trimmed_line.empty() || trimmed_line.back() == ';');

    if (is_statement) {
        return false;
    }

    if (is_c_typed && match_typedef(trimmed_line, out_kind, out_name)) {
        return true;
    }

    if (spec.arrow_assigns && DeclarationStyles::match_arrow_assign(trimmed_line, out_name)) {
        out_kind = "func";

        return true;
    }

    for (const auto& [keyword, kind_label] : spec.declarations) {
        if (match_kw(trimmed_line, keyword, spec.colon_methods, out_name)) {
            out_kind = kind_label;

            return true;
        }
    }

    return DeclarationStyles::match_style(trimmed_line, spec.method_style, out_kind, out_name);
}

// "typedef struct {...} Name;" counts even when the name comes only after the body: the caller then reads it there.
bool CrawlerScanner::match_typedef(
    std::string_view trimmed_line,
    std::string& out_kind,
    std::string& out_name
) {
    bool is_typedef_enum = trimmed_line.starts_with("typedef enum");
    bool is_typedef = is_typedef_enum || trimmed_line.starts_with("typedef struct");

    if (!is_typedef) {
        return false;
    }

    out_kind = is_typedef_enum ? "enum" : "struct";
    match_kw(trimmed_line, is_typedef_enum ? "enum " : "struct ", false, out_name);

    return true;
}
