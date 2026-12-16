//
// Created by leoul on 2026-12-15.
//

#include "NetLogger.h"

namespace networld {
    void NetLogger::add_sink(std::unique_ptr<ILogSink> sink) {
        if (!sink) return;

        std::lock_guard lock(mtx_);
        sinks_.push_back(std::move(sink));
    }

    void NetLogger::clear_sinks() {
        std::lock_guard lock(mtx_);
        sinks_.clear();
    }

    void NetLogger::set_min_level(LogLevel level) {
        min_level_ = level;
    }

    void NetLogger::set_categories(LogCategory category) {
        enabled_categories_ = category;
    }

    bool NetLogger::should_log(LogLevel level, LogCategory category) const {
        const LogLevel min_level = min_level_.load(std::memory_order_relaxed);
        const LogCategory enabled = enabled_categories_.load(std::memory_order_relaxed);

        if (min_level == LogLevel::Off || level == LogLevel::Off) return false;

        if (static_cast<uint8_t>(level) < static_cast<uint32_t>(min_level)) return false;

        if ((enabled & category) == LogCategory::None) return false;

        return true;
    }

    void NetLogger::log_raw(LogLevel level, LogCategory category, std::string_view msg) {
        if (!should_log(level, category)) return;
        const uint32_t tick = current_tick_.load(std::memory_order_relaxed);
        LogEntry entry{ level, category, tick, std::string(msg) };
        std::lock_guard lock(mtx_);
        for (const auto& sink : sinks_) {
            sink->write(entry);
        }
    }

    void NetLogger::flush() {
        std::lock_guard lock(mtx_);
        for (const auto& sink : sinks_) {
            sink->flush();
        }
    }

    std::string NetLogger::format_entry(const LogEntry &entry) {
        return std::format("[T:{:05}][{}][{}] {}",
            entry.tick,
            level_to_string(entry.level),
            category_to_string(entry.category),
            entry.message);
    }
}
