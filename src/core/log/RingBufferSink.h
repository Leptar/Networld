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
    /**
     * @brief Thread-safe bounded circular buffer sink retaining the most recent log entries in memory.
     */
    class RingBufferSink final : public ILogSink {
        size_t max_entries_ = 1024;
        std::deque<LogEntry> entries_;
        mutable std::mutex mutex_;
    public:
        /**
         * @brief Constructs a ring buffer sink with a fixed maximum entry capacity.
         * @param max_entries Maximum number of log entries retained before evicting the oldest.
         */
        explicit RingBufferSink(size_t max_entries = 1024) : max_entries_(max_entries) {}

        /** @brief Appends a log entry, evicting the oldest entry if capacity is reached. */
        void write(const LogEntry &entry) override {
            if (max_entries_ == 0) return;
            std::lock_guard lock(mutex_);
            if (entries_.size() >= max_entries_) entries_.pop_front();
            entries_.push_back(entry);
        }

        /** @brief Returns a thread-safe copy of all currently buffered log entries. */
        [[nodiscard]] std::vector<LogEntry> snapshot() const {
            std::lock_guard lock(mutex_);
            return {entries_.begin(), entries_.end()};
        }

        /** @brief Clears all buffered log entries. */
        void clear() {
            std::lock_guard lock(mutex_);
            entries_.clear();
        }
    };
} // namespace networld

#endif //NETWORLD_RINGBUFFERSINK_H
