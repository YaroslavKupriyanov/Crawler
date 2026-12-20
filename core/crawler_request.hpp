#pragma once

#include "target_group.hpp"

#include <string>
#include <string_view>
#include <vector>

// Turns what a caller typed (~/paths, absolute targets, path:symbol) into per-root groups, refuses secrets and runs
// every group, so each front end (FFI, CLI, MCP) gets the same reply for the same request.
class CrawlerRequest {
public:
    static constexpr std::string_view FAILED_PREFIX = "Crawl failed: ";

    static std::string run(const char* root_cstr, const char* queries_cstr);

private:
    static std::string run_groups(const char* root_cstr, const char* queries_cstr);
    static std::vector<std::string> split_queries(const char* queries_cstr);
    static std::string blocked_reply(
        const std::string& raw_root,
        const std::string& base_root,
        const std::vector<std::string>& queries
    );
    static bool is_blocked_query(const std::string& base_root, const std::string& item);
    static std::vector<TargetGroup> group_targets(
        const std::string& base_root,
        const std::vector<std::string>& queries
    );
    static void add_absolute_target(const std::string& item, std::vector<TargetGroup>& groups);
    static std::vector<std::string>& group_for(const std::string& root, std::vector<TargetGroup>& groups);
    static bool is_absolute_target(const std::string& item);
    static std::string absolute_path(const std::string& path);
};
