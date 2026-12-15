//
// Created by leoul on 2026-12-15.
//

#ifndef NETWORLD_RINGBUFFERSINK_H
#define NETWORLD_RINGBUFFERSINK_H
#include <deque>
#include <mutex>
#include <vector>
#include <cstddef>
#include "NetLogger.h"

namespace networld {
    class RingBufferSink final : public ILogSink {
        size_t max_entries_ = 1024;
        std::deque<LogEntry> entries_;
        mutable std::mutex mutex_;
    public:

        explicit RingBufferSink(size_t max_entries = 1024) : max_entries_(max_entries) {}

        void write(const LogEntry &entry) override {
            if (max_entries_ == 0) return;
            std::lock_guard lock(mutex_);
            if (entries_.size() >= max_entries_) entries_.pop_front();
            entries_.push_back(entry);
        }

        [[nodiscard]] std::vector<LogEntry> snapshot() const {
            std::lock_guard lock(mutex_);
            return {entries_.begin(), entries_.end()};
        }

        void clear() {
            std::lock_guard lock(mutex_);
            entries_.clear();
        }
    };
} // networld

#endif //NETWORLD_RINGBUFFERSINK_H
