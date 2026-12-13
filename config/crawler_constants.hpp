#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>

namespace CrawlerConfig {

inline constexpr size_t MAX_FILE_BYTES = 2 << 20;
// A NUL byte this close to the start marks a file of no known language as binary; git looks at 8000 bytes too.
inline constexpr size_t BINARY_PROBE_BYTES = 8000;
inline constexpr size_t MAX_SCOPE_LOOKAHEAD = 1000;
inline constexpr size_t MAX_SIG_LINES = 8;

enum class LexState : int {
    NORMAL = 0,
    SINGLE_QUOTE = 1,
    DOUBLE_QUOTE = 2,
    TRIPLE_SINGLE = 3,
    TRIPLE_DOUBLE = 4,
    BLOCK_COMMENT = 5,
    // A backtick string may span lines (JS template literals), so unlike a plain quote it survives the line end.
    BACKTICK = 6
};
inline constexpr size_t MAX_MAP_FILES = 250;
inline constexpr size_t MAX_MAP_DEFS = 64;
inline constexpr int MAX_DEF_LINES = 200;
inline constexpr int MAX_HDR_LINES = 40;
inline constexpr int MAX_REF_LINES = 10;
inline constexpr size_t MAX_REF_LINE_CHARS = 300;
inline constexpr size_t MAX_OUTPUT_CHARS = 120000;
inline constexpr size_t MAX_SUGGESTIONS = 5;
inline constexpr size_t SUGGESTION_SLACK = 2;
// Below this ratio over whole files a reply says it saved nothing, so cheaper query shapes get picked next time.
inline constexpr double MIN_SAVING_RATIO = 1.5;
// Files this small cost little whole, so a reply about them is not told to save more.
inline constexpr size_t MIN_WASTE_CHARS = 2000;
// Longer classes come back as an outline of member signatures; their bodies are asked for one by one.
inline constexpr int MAX_CLASS_BODY_LINES = 40;

// How closely a definition matches a symbol query; only the best rank found in the searched files is printed.
enum class DefRank : int {
    NONE = 0,
    SIGNATURE = 1,
    CONTAINS = 2,
    EXACT = 3
};

// How closely a file path matches a query's path part; only the best rank found in the repo is used.
enum class PathRank : int {
    NONE = 0,
    BASENAME = 1,
    FUZZY = 2,
    SUFFIX = 3
};

// Lines that only bring a name in; as call sites they say nothing a real use would not.
// "using" counts only without '=', since "using Alias = Type;" defines a name instead of importing one.
inline constexpr std::string_view IMPORT_PREFIXES[] = {"import ", "from ", "#include ", "#import ", "@import "};

// Definition kinds the map leaves unnamed: a bare name in the map is a function.
inline const std::unordered_set<std::string> FUNCTION_KINDS = {"def", "fn", "func", "init"};
// Kinds whose members are named Owner.member.
inline const std::unordered_set<std::string> CONTAINER_KINDS = {
    "class", "struct", "ext", "enum", "protocol", "module", "mod",
};

inline const std::unordered_set<std::string> IGNORED_DIRECTORIES = {
    ".git", "venv", ".venv", "__pycache__", "node_modules", "build", "Carthage",
    "DerivedData", ".idea", ".vscode", "Pods", ".build"
};

// Secret stores, matched case-insensitively against every part of a path: such a path is never indexed or read.
inline const std::unordered_set<std::string> FORBIDDEN_NAMES = {
    ".ssh", ".aws", ".gnupg", ".appstoreconnect", ".android", ".docker", ".kube", ".netrc", ".git-credentials",
    ".npmrc", ".pypirc", "keys.env", ".env", "id_rsa", "id_ed25519", "keychain"
};
inline constexpr std::string_view FORBIDDEN_SUFFIXES[] = {".p8", ".keystore", ".jks", ".pem", ".p12", ".pfx", ".kdbx"};
// Every ".env.*" file holds secrets except the templates projects publish on purpose.
inline constexpr std::string_view ENV_FILE_PREFIX = ".env.";
inline const std::unordered_set<std::string> ENV_TEMPLATES = {".env.example", ".env.sample", ".env.template"};

}
