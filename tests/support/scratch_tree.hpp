#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace fs = std::filesystem;

// A throwaway folder for the files a test needs, removed when the tests end.
class ScratchTree {
public:
    explicit ScratchTree(const std::string& name);
    ~ScratchTree();
    ScratchTree(const ScratchTree&) = delete;
    ScratchTree& operator=(const ScratchTree&) = delete;

    const fs::path& root() const;

    fs::path write(const std::string& rel_path, std::string_view text) const;
    void link(const std::string& rel_link, const std::string& target) const;

private:
    fs::path root_;
};
