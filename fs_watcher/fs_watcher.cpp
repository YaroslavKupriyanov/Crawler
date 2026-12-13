#include "fs_watcher.hpp"
#include "crawler_constants.hpp"

#include <dispatch/dispatch.h>
#include <mutex>
#include <unordered_map>
#include <unordered_set>

namespace {

struct WatcherState {
    std::mutex mutex;
    std::unordered_map<std::string, FSEventStreamRef> streams;
    std::unordered_set<std::string> dirty_roots;
    dispatch_queue_t dispatch_queue = dispatch_queue_create("com.akira.crawler.fsevents", DISPATCH_QUEUE_SERIAL);
    bool all_dirty = false;
};

WatcherState& state() {
    static WatcherState instance;

    return instance;
}

}  // namespace

void FsWatcher::watch_root(const std::string& root_path) {
    if (root_path.empty()) {
        return;
    }

    auto& watcher = state();
    std::lock_guard<std::mutex> lock(watcher.mutex);

    if (watcher.streams.find(root_path) != watcher.streams.end()) {
        return;
    }

    FSEventStreamRef stream = create_stream(root_path);

    if (stream == nullptr) {
        return;
    }

    FSEventStreamSetDispatchQueue(stream, watcher.dispatch_queue);
    FSEventStreamStart(stream);
    watcher.streams.emplace(root_path, stream);
}

bool FsWatcher::consume_dirty(const std::string& root_path) {
    auto& watcher = state();
    std::lock_guard<std::mutex> lock(watcher.mutex);

    if (watcher.all_dirty) {
        for (const auto& pair : watcher.streams) {
            if (pair.first != root_path) {
                watcher.dirty_roots.insert(pair.first);
            }
        }
        watcher.all_dirty = false;
        watcher.dirty_roots.erase(root_path);

        return true;
    }

    return watcher.dirty_roots.erase(root_path) > 0;
}

void FsWatcher::mark_all_dirty() {
    auto& watcher = state();
    std::lock_guard<std::mutex> lock(watcher.mutex);
    watcher.all_dirty = true;

    for (const auto& pair : watcher.streams) {
        watcher.dirty_roots.insert(pair.first);
    }
}

FSEventStreamRef FsWatcher::create_stream(const std::string& root_path) {
    CFStringRef cf_path = CFStringCreateWithCString(
        kCFAllocatorDefault,
        root_path.c_str(),
        kCFStringEncodingUTF8
    );

    if (cf_path == nullptr) {
        return nullptr;
    }

    const void* values[] = {cf_path};
    CFArrayRef paths_to_watch = CFArrayCreate(
        kCFAllocatorDefault,
        values,
        1,
        &kCFTypeArrayCallBacks
    );
    FSEventStreamRef stream = open_stream(paths_to_watch, root_path);
    CFRelease(paths_to_watch);
    CFRelease(cf_path);

    return stream;
}

FSEventStreamRef FsWatcher::open_stream(CFArrayRef paths_to_watch, const std::string& root_path) {
    auto* root_copy = new std::string(root_path);
    FSEventStreamContext context{
        0,
        root_copy,
        nullptr,
        nullptr,
        nullptr
    };
    FSEventStreamCreateFlags flags = kFSEventStreamCreateFlagFileEvents | kFSEventStreamCreateFlagNoDefer;
    FSEventStreamRef stream = FSEventStreamCreate(
        kCFAllocatorDefault,
        &FsWatcher::on_fs_events,
        &context,
        paths_to_watch,
        kFSEventStreamEventIdSinceNow,
        0.02,
        flags
    );

    if (stream == nullptr) {
        delete root_copy;
    }

    return stream;
}

bool FsWatcher::is_ignored_event_path(const std::string& path) {
    for (const auto& ignored : CrawlerConfig::IGNORED_DIRECTORIES) {
        std::string needle = "/" + ignored + "/";

        if (path.find(needle) != std::string::npos) {
            return true;
        }
    }

    return path.ends_with(".DS_Store") || path.ends_with(".tmp");
}

void FsWatcher::on_fs_events(
    ConstFSEventStreamRef,
    void* client_info,
    size_t num_events,
    void* event_paths,
    const FSEventStreamEventFlags[],
    const FSEventStreamEventId[]
) {
    if (client_info == nullptr || event_paths == nullptr) {
        return;
    }

    const auto* watched_root = static_cast<const std::string*>(client_info);
    char** paths = static_cast<char**>(event_paths);
    bool has_relevant_change = false;

    for (size_t idx = 0; idx < num_events; ++idx) {
        if (paths[idx] != nullptr && !is_ignored_event_path(paths[idx])) {
            has_relevant_change = true;
            break;
        }
    }

    if (!has_relevant_change) {
        return;
    }

    auto& watcher = state();
    std::lock_guard<std::mutex> lock(watcher.mutex);
    watcher.dirty_roots.insert(*watched_root);
}
