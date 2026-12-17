//
// Created by leoul on 2026-12-15.
//

#ifndef NETLOGGER_H
#define NETLOGGER_H
#include <atomic>
#include <cstdint>
#include <format>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include <utility>
#include <string_view>

#ifndef NETWORLD_ENABLE_LOGGING
    #define NETWORLD_ENABLE_LOGGING 1
#endif
#if NETWORLD_ENABLE_LOGGING
    #define NW_LOG(logger, level, cat, ...) \
        (logger).log((level), (cat), __VA_ARGS__)
    #define NW_LOG_RAW(logger, level, cat, msg) \
        (logger).log_raw((level), (cat), (msg))
#else
    #define NW_LOG(logger, level, cat, ...) ((void)0)
    #define NW_LOG_RAW(logger, level, cat, msg) ((void)0)
#endif

#define NW_LOG_INFO(core, cat, ...)  NW_LOG((core).get_logger(), networld::LogLevel::Info,    (cat), __VA_ARGS__)
#define NW_LOG_TRACE(core, cat, ...) NW_LOG((core).get_logger(), networld::LogLevel::Trace,   (cat), __VA_ARGS__)
#define NW_LOG_DEBUG(core, cat, ...) NW_LOG((core).get_logger(), networld::LogLevel::Debug,   (cat), __VA_ARGS__)
#define NW_LOG_WARN(core, cat, ...)  NW_LOG((core).get_logger(), networld::LogLevel::Warning, (cat), __VA_ARGS__)
#define NW_LOG_ERROR(core, cat, ...) NW_LOG((core).get_logger(), networld::LogLevel::Error,   (cat), __VA_ARGS__)

namespace networld {
    /**
     * @brief Severity levels for log entries, ordered from most verbose to disabled.
     */
    enum class LogLevel : uint8_t {
        Trace, Debug, Info, Warning, Error, Off
    };

    /**
     * @brief Bitmask categories used to filter log output by subsystem.
     */
    enum class LogCategory : uint32_t {
        None = 0,
        Core = 1u << 0,
        Transport = 1u << 1,
        Quic = 1u << 2,
        Sim = 1u << 3,
        Physics = 1u << 4,
        Reconcile = 1u << 5,
        Rpc = 1u << 6,
        All = 0xFFFFFFFFu
      };

    /** @brief Bitwise OR operator for combining LogCategory flags. */
    constexpr LogCategory operator|(LogCategory a, LogCategory b) noexcept {
        return static_cast<LogCategory>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
    }

    /** @brief Bitwise AND operator for testing LogCategory flags. */
    constexpr LogCategory operator&(LogCategory a, LogCategory b) noexcept {
        return static_cast<LogCategory>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
    }

    /** @brief Converts a LogLevel value to its uppercase string label. */
    constexpr std::string_view level_to_string(LogLevel level) noexcept {
        switch (level) {
            case LogLevel::Trace: return "TRACE";
            case LogLevel::Debug: return "DEBUG";
            case LogLevel::Info: return "INFO";
            case LogLevel::Warning: return "WARN";
            case LogLevel::Error: return "ERROR";
            case LogLevel::Off: return "OFF";
        }
        return "UNKNOWN";
    }

    /** @brief Converts a LogCategory value to its human-readable string label. */
    constexpr std::string_view category_to_string(LogCategory cat) noexcept {
          switch (cat) {
              case LogCategory::None: return "None";
              case LogCategory::Core: return "Core";
              case LogCategory::Transport: return "Transport";
              case LogCategory::Quic: return "Quic";
              case LogCategory::Sim: return "Sim";
              case LogCategory::Physics: return "Physics";
              case LogCategory::Reconcile: return "Reconcile";
              case LogCategory::Rpc: return "Rpc";
              case LogCategory::All: return "All";
          }
          return "Unknown";
    }

    /**
     * @brief Structured log record dispatched to registered ILogSink instances.
     */
    struct LogEntry {
        LogLevel level = LogLevel::Info;
        LogCategory category = LogCategory::Core;
        uint32_t tick = 0;
        std::string message;
    };

    /**
     * @brief Abstract output destination for log entries (console, file, ring buffer, engine UI, etc.).
     */
    class ILogSink {
    public:
        virtual ~ILogSink() = default;
        /** @brief Writes a single formatted or structured log entry to the sink. */
        virtual void write(const LogEntry& entry) = 0;
        /** @brief Flushes any buffered output to the underlying medium. */
        virtual void flush() {}
    };

    /**
     * @brief Thread-safe multi-sink logger with lock-free level/category filtering and automatic tick tagging.
     */
    class NetLogger {
        std::atomic<uint32_t> current_tick_= 0;
        std::atomic<LogLevel> min_level_ = LogLevel::Info;
        std::atomic<LogCategory> enabled_categories_ = LogCategory::All;
        std::vector<std::unique_ptr<ILogSink>> sinks_;
        mutable std::mutex mtx_;

    public:
        /** @brief Registers an output sink. Null pointers are ignored. */
        void add_sink(std::unique_ptr<ILogSink> sink);
        /** @brief Removes all registered output sinks. */
        void clear_sinks();

        /** @brief Sets the minimum severity level required for log entries to be emitted. */
        void set_min_level(LogLevel level);
        /** @brief Sets the bitmask of enabled log categories. */
        void set_categories(LogCategory category);
        /** @brief Updates the simulation tick attached to subsequent log entries. */
        void set_tick(uint32_t tick) {
            current_tick_.store(tick, std::memory_order_relaxed);
        }
        /**
         * @brief Lock-free check determining whether an entry passes current level and category filters.
         * @param level Entry severity level.
         * @param category Entry subsystem category.
         * @return True if the entry should be formatted and dispatched.
         */
        bool should_log(LogLevel level, LogCategory category) const;

        /**
         * @brief Formats and dispatches a log message if it passes filtering.
         * @tparam Args Format argument types.
         * @param level Entry severity level.
         * @param category Entry subsystem category.
         * @param fmt C++20 compile-time checked format string.
         * @param args Format arguments.
         */
        template <typename... Args>
        void log(LogLevel level, LogCategory category, std::format_string<Args...> fmt, Args&&... args) {
            if (!should_log(level, category)) {
                return;
            }
            std::string formatted = std::format(fmt, std::forward<Args>(args)...);
            log_raw(level, category, formatted);
        }

        /**
         * @brief Dispatches a pre-formatted log message to all registered sinks.
         * @param level Entry severity level.
         * @param category Entry subsystem category.
         * @param msg Pre-formatted message text.
         */
        void log_raw(LogLevel level, LogCategory category, std::string_view msg);

        /** @brief Flushes all registered sinks. */
        void flush();

        /**
         * @brief Formats a LogEntry into the standard `[T:00000][LEVEL][Category] message` string.
         * @param entry Log entry to format.
         * @return Formatted single-line string.
         */
        static std::string format_entry(const LogEntry& entry);
    };
}


#endif //NETLOGGER_H
