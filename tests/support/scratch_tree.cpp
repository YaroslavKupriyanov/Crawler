#include "scratch_tree.hpp"

#include <fstream>
#include <unistd.h>

// The real path, so replies name files the way the crawler resolves them (/var is a link to /private/var).
ScratchTree::ScratchTree(const std::string& name) {
    fs::path temp_dir = fs::canonical(fs::temp_directory_path());
    root_ = temp_dir / (name + "_" + std::to_string(getpid()));
    fs::remove_all(root_);
    fs::create_directories(root_);
}

ScratchTree::~ScratchTree() {
    std::error_code error;
    fs::remove_all(root_, error);
}

const fs::path& ScratchTree::root() const { return root_; }

fs::path ScratchTree::write(const std::string& rel_path, std::string_view text) const {
    fs::path file_path = root_ / rel_path;
    fs::create_directories(file_path.parent_path());
    std::ofstream(file_path, std::ios::binary) << text;

    return file_path;
}

void ScratchTree::link(const std::string& rel_link, const std::string& target) const {
    fs::path link_path = root_ / rel_link;
    fs::create_directories(link_path.parent_path());
    fs::create_symlink(target, link_path);
}
