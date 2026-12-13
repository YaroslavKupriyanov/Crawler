#include "crawler_core.hpp"
#include "crawler_request.hpp"

#include <cstdlib>
#include "ffi_string.hpp"

extern "C" {

const char* crawl_repo(const char* root_cstr, const char* queries_cstr) {
    return copy_to_c_string(CrawlerRequest::run(root_cstr, queries_cstr));
}

void free_result(void* ptr) {
    std::free(ptr);
}

void invalidate_cache() {
    CrawlerIndexer::invalidate_cache();
}

}
