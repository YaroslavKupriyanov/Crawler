#include "crawler_request.hpp"
#include "crawler_core.hpp"
#include "path_guard.hpp"
#include "user_paths.hpp"

#include <algorithm>
#include <exception>
#include <sstream>

namespace {
constexpr const char* WHITESPACE = " \t\r\n\f\v";
}

// A crawl that throws (out of memory, say) answers with an error reply instead of ending the host process.
std::string CrawlerRequest::run(const char* root_cstr, const char* queries_cstr) {
    try {
        return run_groups(root_cstr, queries_cstr);
    } catch (const std::exception& error) {
        return std::string(FAILED_PREFIX) + error.what();
    }
}

std::string CrawlerRequest::run_groups(const char* root_cstr, const char* queries_cstr) {
    bool has_root = root_cstr != nullptr && *root_cstr != '\0';
    std::string raw_root = has_root ? root_cstr : ".";
    std::vector<std::string> queries = split_queries(queries_cstr);
    std::string base_root = absolute_path(raw_root);
    std::string blocked = blocked_reply(raw_root, base_root, queries);

    if (!blocked.empty()) {
        return blocked;
    }

    std::string reply;

    for (const TargetGroup& group : group_targets(base_root, queries)) {
        std::string joined_queries;

        for (const std::string& query : group.queries) {
            joined_queries += joined_queries.empty() ? query : "\n" + query;
        }

        std::string group_reply = CrawlerEngine::execute(group.root.c_str(), joined_queries.c_str());
        reply += reply.empty() ? group_reply : "\n" + group_reply;
    }

    return reply;
}

std::vector<std::string> CrawlerRequest::split_queries(const char* queries_cstr) {
    std::vector<std::string> queries;
    std::istringstream query_stream(queries_cstr != nullptr ? queries_cstr : "");

    for (std::string line; std::getline(query_stream, line, '\n');) {
        size_t first = line.find_first_not_of(WHITESPACE);

        if (first == std::string::npos) {
            continue;
        }

        size_t last = line.find_last_not_of(WHITESPACE);
        queries.push_back(line.substr(first, last - first + 1));
    }

    return queries;
}

std::string CrawlerRequest::blocked_reply(
    const std::string& raw_root,
    const std::string& base_root,
    const std::vector<std::string>& queries
) {
    if (PathGuard::is_forbidden(base_root)) {
        return "Access to sensitive path blocked: " + raw_root;
    }

    for (const std::string& item : queries) {
        if (is_blocked_query(base_root, item)) {
            return "Access to sensitive target blocked: " + item;
        }
    }

    return "";
}

// A bare name matches files the walk indexed or a file of that name at the root, and neither is ever a secret, so
// only paths are checked here: a class named "Keychain" stays searchable.
bool CrawlerRequest::is_blocked_query(const std::string& base_root, const std::string& item) {
    std::string target = item.substr(0, item.find(':'));

    if (is_absolute_target(item)) {
        return PathGuard::is_forbidden(absolute_path(target));
    }

    return target.find('/') != std::string::npos && PathGuard::is_forbidden(fs::path(base_root) / target);
}

std::vector<TargetGroup> CrawlerRequest::group_targets(
    const std::string& base_root,
    const std::vector<std::string>& queries
) {
    if (queries.empty()) {
        std::error_code error;
        bool is_file = fs::is_regular_file(base_root, error);

        return {{base_root, is_file ? std::vector<std::string>{"*"} : std::vector<std::string>{}}};
    }

    std::vector<TargetGroup> groups;

    for (const std::string& item : queries) {
        if (is_absolute_target(item)) {
            add_absolute_target(item, groups);
            continue;
        }

        group_for(base_root, groups).push_back(item);
    }

    return groups;
}

// The first colon splits, as Python's partition(":") did: "~/dir:Sym" asks Sym in ~/dir, while "~/file.py:L1-9"
// asks the range in the file's own folder.
void CrawlerRequest::add_absolute_target(const std::string& item, std::vector<TargetGroup>& groups) {
    std::error_code error;
    size_t colon = item.find(':');
    std::string symbol = colon == std::string::npos ? "" : item.substr(colon + 1);
    fs::path target = absolute_path(item.substr(0, colon));
    bool is_file = fs::is_regular_file(target, error);
    bool is_file_symbol = is_file && !symbol.empty();
    std::string root = is_file_symbol ? target.parent_path().string() : target.string();
    std::vector<std::string>& group = group_for(root, groups);

    if (is_file_symbol) {
        group.push_back(target.filename().string() + ":" + symbol);
    } else if (!symbol.empty()) {
        group.push_back(symbol);
    } else if (is_file) {
        group.push_back("*");
    }
}

std::vector<std::string>& CrawlerRequest::group_for(const std::string& root, std::vector<TargetGroup>& groups) {
    auto is_same_root = [&](const TargetGroup& group) { return group.root == root; };
    auto found = std::find_if(groups.begin(), groups.end(), is_same_root);

    if (found != groups.end()) {
        return found->queries;
    }

    groups.push_back({root, {}});

    return groups.back().queries;
}

bool CrawlerRequest::is_absolute_target(const std::string& item) {
    return item.starts_with('~') || item.starts_with('/');
}

// Same result as Python's abspath(expanduser(path)): "~" expanded, made absolute, ".." folded, no trailing slash.
std::string CrawlerRequest::absolute_path(const std::string& path) {
    bool is_home_path = path == "~" || path.starts_with("~/");
    std::string expanded = is_home_path ? UserPaths::home_dir() + path.substr(1) : path;
    std::error_code error;
    std::string normal = fs::absolute(expanded, error).lexically_normal().string();

    while (normal.size() > 1 && normal.ends_with('/')) {
        normal.pop_back();
    }

    return normal;
}
