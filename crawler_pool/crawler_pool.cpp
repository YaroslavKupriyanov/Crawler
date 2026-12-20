#include "crawler_pool.hpp"

#include <algorithm>
#include <system_error>
#include <utility>

CrawlerPool::CrawlerPool() {
    unsigned int hw_threads = std::thread::hardware_concurrency();
    size_t count = std::clamp<size_t>(hw_threads > 1 ? hw_threads - 1 : 1, 2, 12);
    workers_.reserve(count);

    for (size_t idx = 0; idx < count; ++idx) {
        try {
            workers_.emplace_back(&CrawlerPool::worker_loop, this);
        } catch (const std::system_error&) {
            // The host is at its thread limit: go on with the workers that did start (none means serial).
            break;
        }
    }
}

CrawlerPool::~CrawlerPool() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stop_ = true;
    }
    cv_work_.notify_all();

    for (auto& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

CrawlerPool& CrawlerPool::instance() {
    static CrawlerPool pool;

    return pool;
}

void CrawlerPool::parallel_for(size_t total_items, const std::function<void(size_t)>& task) {
    if (total_items == 0) {
        return;
    }

    if (total_items < 8 || workers_.empty()) {
        for (size_t idx = 0; idx < total_items; ++idx) {
            task(idx);
        }

        return;
    }

    std::lock_guard<std::mutex> dispatch_lock(dispatch_mutex_);
    std::unique_lock<std::mutex> lock(mutex_);
    current_task_ = &task;
    total_items_ = total_items;
    next_index_.store(0, std::memory_order_relaxed);
    active_workers_ = workers_.size();
    ++generation_;
    lock.unlock();

    cv_work_.notify_all();
    run_batch_items(total_items, &task);

    lock.lock();
    cv_done_.wait(lock, [this]() {
        return active_workers_ == 0 && next_index_.load(std::memory_order_relaxed) >= total_items_;
    });
    current_task_ = nullptr;
    std::exception_ptr error = std::exchange(first_error_, nullptr);

    if (error) {
        std::rethrow_exception(error);
    }
}

void CrawlerPool::run_batch_items(size_t total_items, const std::function<void(size_t)>* task) {
    while (true) {
        size_t item_idx = next_index_.fetch_add(1, std::memory_order_relaxed);

        if (item_idx >= total_items) {
            return;
        }

        try {
            (*task)(item_idx);
        } catch (...) {
            keep_first_error(total_items);
        }
    }
}

// An exception must not leave a worker thread (that ends the process): the first one is kept for the caller,
// and the items nobody has taken yet are skipped.
void CrawlerPool::keep_first_error(size_t total_items) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!first_error_) {
        first_error_ = std::current_exception();
    }

    next_index_.store(total_items, std::memory_order_relaxed);
}

void CrawlerPool::worker_loop() {
    uint64_t seen_gen = 0;

    while (true) {
        const std::function<void(size_t)>* task = nullptr;
        size_t total = 0;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            cv_work_.wait(lock, [this, seen_gen]() {
                return stop_ || generation_ != seen_gen;
            });

            if (stop_) {
                return;
            }
            seen_gen = generation_;
            task = current_task_;
            total = total_items_;
        }

        if (task != nullptr) {
            run_batch_items(total, task);
        }

        {
            std::lock_guard<std::mutex> lock(mutex_);
            --active_workers_;

            if (active_workers_ == 0) {
                cv_done_.notify_all();
            }
        }
    }
}
