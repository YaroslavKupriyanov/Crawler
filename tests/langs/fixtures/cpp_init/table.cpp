#include <string>
#include <vector>

struct Row {
    std::string name;
    int size;
};

std::vector<Row> Catalog::rows() {
    return {
        {"alpha", Catalog::size("alpha")},
        {"beta", Catalog::size("beta")},
    };
}

int Catalog::size(const std::string& name) {
    return static_cast<int>(name.size());
}
