#pragma once

#include <string>
#include <vector>

// One crawl root and the queries asked against it: a request naming targets in several roots becomes several groups.
struct TargetGroup {
    std::string root;
    std::vector<std::string> queries;
};
