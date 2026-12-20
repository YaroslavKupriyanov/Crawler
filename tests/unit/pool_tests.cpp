#include "crawler_pool.hpp"
#include "unit_tests.hpp"

#include <atomic>
#include <chrono>
#include <stdexcept>
#include <thread>

namespace {
constexpr size_t ITEMS = 64;
}

void PoolTests::run(TestReport& report) {
    check_rethrow(report);
    check_reuse(report);
}

// Items on worker threads throw while the caller's own items wait, so the throw happens off the caller's thread.
void PoolTests::check_rethrow(TestReport& report) {
    std::thread::id caller = std::this_thread::get_id();
    std::string caught;

    try {
        CrawlerPool::instance().parallel_for(ITEMS, [caller](size_t) {
            if (std::this_thread::get_id() != caller) {
                throw std::runtime_error("worker item failed");
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        });
    } catch (const std::runtime_error& error) {
        caught = error.what();
    }

    bool is_caught = caught == "worker item failed";
    report.expect(is_caught, "pool hands a worker's exception to the caller", "caught [" + caught + "]");
}

void PoolTests::check_reuse(TestReport& report) {
    std::atomic<size_t> done{0};
    CrawlerPool::instance().parallel_for(ITEMS, [&done](size_t) {
        done.fetch_add(1, std::memory_order_relaxed);
    });
    size_t done_items = done.load();
    std::string detail = std::to_string(done_items) + " items";
    report.expect(done_items == ITEMS, "pool runs every item after an exception", detail);
}
