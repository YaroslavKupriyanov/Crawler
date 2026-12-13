#include "crawler_indexer.hpp"
#include "crawler_scanner.hpp"

#include <algorithm>
#include <unordered_map>

void CrawlerIndexer::compute_dependency_scores(std::vector<FileEntry*>& entries) {
    std::vector<std::string> stems(entries.size());
    std::unordered_map<std::string_view, int> inbound_refs;
    inbound_refs.reserve(entries.size());

    for (size_t idx = 0; idx < entries.size(); ++idx) {
        stems[idx] = fs::path(entries[idx]->rel_path).stem().string();

        if (!stems[idx].empty() && stems[idx] != "__init__") {
            inbound_refs.emplace(stems[idx], 0);
        }
    }

    for (const FileEntry* entry : entries) {
        std::string_view imp_view;
        for (const auto& imp : entry->imports) {
            imp_view = imp;
            for (size_t pos = 0; pos < imp_view.size();) {
                if (!CrawlerScanner::is_ident_char(imp_view[pos])) {
                    ++pos;
                    continue;
                }
                size_t start = pos;
                while (pos < imp_view.size() && CrawlerScanner::is_ident_char(imp_view[pos])) {
                    ++pos;
                }
                if (auto found = inbound_refs.find(imp_view.substr(start, pos - start)); found != inbound_refs.end()) {
                    ++found->second;
                }
            }
        }
    }

    for (size_t idx = 0; idx < entries.size(); ++idx) {
        auto found = inbound_refs.find(stems[idx]);
        int bonus = (found != inbound_refs.end()) ? found->second * 3 : 0;
        entries[idx]->score = static_cast<int>(entries[idx]->definitions.size()) * 3
                              + static_cast<int>(entries[idx]->imports.size()) + bonus;
    }
}
