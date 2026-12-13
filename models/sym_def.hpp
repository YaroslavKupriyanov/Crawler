#pragma once

#include <string>

struct SymDef {
    std::string kind;
    std::string name;
    std::string qualified_name;
    std::string signature;
    int start_line;
    int end_line;
};
