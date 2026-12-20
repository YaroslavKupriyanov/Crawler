#pragma once

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

class CrawlerPool {
private:
    CrawlerPool();
    ~CrawlerPool();

public:
    CrawlerPool(const CrawlerPool&) = delete;
    CrawlerPool& operator=(const CrawlerPool&) = delete;

    static CrawlerPool& instance();
    void parallel_for(size_t total_items, const std::function<void(size_t)>& task);

private:
    void worker_loop();
    void run_batch_items(size_t total_items, const std::function<void(size_t)>* task);
    void keep_first_error(size_t total_items);

    std::mutex dispatch_mutex_;
    std::mutex mutex_;
    std::condition_variable cv_work_;
    std::condition_variable cv_done_;
    std::vector<std::thread> workers_;
    const std::function<void(size_t)>* current_task_ = nullptr;
    size_t total_items_ = 0;
    std::atomic<size_t> next_index_{0};
    size_t active_workers_ = 0;
    uint64_t generation_ = 0;
    bool stop_ = false;
    std::exception_ptr first_error_;
};
