#pragma once

#include <CoreServices/CoreServices.h>
#include <string>

class FsWatcher {
public:
    static void watch_root(const std::string& root_path);
    static bool consume_dirty(const std::string& root_path);
    static void mark_all_dirty();

private:
    static FSEventStreamRef create_stream(const std::string& root_path);
    static FSEventStreamRef open_stream(CFArrayRef paths_to_watch, const std::string& root_path);
    static void on_fs_events(
        ConstFSEventStreamRef stream_ref,
        void* client_info,
        size_t num_events,
        void* event_paths,
        const FSEventStreamEventFlags event_flags[],
        const FSEventStreamEventId event_ids[]
    );
    static bool is_ignored_event_path(const std::string& path);
};
