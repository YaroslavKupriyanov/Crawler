#include "language_registry.hpp"
#include "builtin_specs.hpp"
#include "spec_reader.hpp"
#include "user_paths.hpp"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <sstream>

namespace {
// A spec is a few hundred bytes; anything far larger in the slots folder is not one.
constexpr uintmax_t MAX_SLOT_BYTES = 64 * 1024;
}

LanguageRegistry::LanguageRegistry() {
    add_builtin_specs();
    add_user_specs(UserPaths::language_slots_dir());
    index_extensions();
}

const LanguageRegistry& LanguageRegistry::instance() {
    static const LanguageRegistry registry;

    return registry;
}

const std::vector<std::string>& LanguageRegistry::errors() const { return errors_; }

const LanguageSpec& LanguageRegistry::spec_for(const std::string& extension) const {
    auto found = by_extension_.find(extension);

    return specs_[found != by_extension_.end() ? found->second : fallback_index_];
}

bool LanguageRegistry::is_supported(const std::string& extension) const {
    return by_extension_.contains(extension);
}

void LanguageRegistry::add_builtin_specs() {
    for (const LanguageSpec* spec : BuiltinSpecs::ALL) {
        add_spec(*spec);
    }
}

// Files starting with "_" are templates and notes, not languages.
void LanguageRegistry::add_user_specs(const fs::path& slots_dir) {
    std::error_code error;
    std::vector<fs::path> slot_paths;

    for (const auto& entry : fs::directory_iterator(slots_dir, error)) {
        std::string filename = entry.path().filename().string();
        bool is_slot = entry.path().extension() == ".json" && !filename.starts_with("_");

        if (is_slot) {
            slot_paths.push_back(entry.path());
        }
    }

    std::sort(slot_paths.begin(), slot_paths.end());

    for (const fs::path& slot_path : slot_paths) {
        add_slot_file(slot_path);
    }
}

void LanguageRegistry::add_slot_file(const fs::path& slot_path) {
    std::error_code error;
    std::string label = slot_path.filename().string() + ": ";
    bool is_small_file = fs::is_regular_file(slot_path, error) && fs::file_size(slot_path, error) <= MAX_SLOT_BYTES;

    if (!is_small_file) {
        errors_.push_back(label + "not a regular file under 64 KB");

        return;
    }

    std::ifstream slot_stream(slot_path);

    if (!slot_stream.is_open()) {
        errors_.push_back(label + "cannot be opened");

        return;
    }

    std::ostringstream slot_text;
    slot_text << slot_stream.rdbuf();
    SpecReader reader;
    LanguageSpec spec;

    if (!reader.read(slot_text.str(), spec)) {
        errors_.push_back(label + reader.error());

        return;
    }

    add_spec(std::move(spec));
}

void LanguageRegistry::add_spec(LanguageSpec spec) {
    auto same_name = [&](const LanguageSpec& known) { return known.name == spec.name; };
    std::erase_if(specs_, same_name);
    specs_.push_back(std::move(spec));
}

void LanguageRegistry::index_extensions() {
    for (size_t index = 0; index < specs_.size(); ++index) {
        for (const std::string& extension : specs_[index].extensions) {
            by_extension_[extension] = index;
        }

        if (specs_[index].name == BuiltinSpecs::FALLBACK_NAME) {
            fallback_index_ = index;
        }
    }
}
