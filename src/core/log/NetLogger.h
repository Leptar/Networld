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
    #define NW_LOG(logger, level, cat, tick, fmt, ...) \
        (logger).log((level), (cat), (tick), (fmt) __VA_OPT__(,) __VA_ARGS__)
    #define NW_LOG_RAW(logger, level, cat, tick, msg) \
        (logger).log_raw((level), (cat), (tick), (msg))
#else
    #define NW_LOG(logger, level, cat, tick, fmt, ...) ((void)0)
    #define NW_LOG_RAW(logger, level, cat, tick, msg)  ((void)0)
#endif

#define NW_LOG_INFO(core, cat, fmt, ...) NW_LOG((core).get_logger(), networld::LogLevel::Info, (cat), (core).get_current_tick(), (fmt) __VA_OPT__(,) __VA_ARGS__)
#define NW_LOG_TRACE(core, cat, fmt, ...) NW_LOG((core).get_logger(), networld::LogLevel::Trace, (cat), (core).get_current_tick(), (fmt) __VA_OPT__(,) __VA_ARGS__)
#define NW_LOG_DEBUG(core, cat, fmt, ...) NW_LOG((core).get_logger(), networld::LogLevel::Debug, (cat), (core).get_current_tick(), (fmt) __VA_OPT__(,) __VA_ARGS__)
#define NW_LOG_WARN(core, cat, fmt, ...) NW_LOG((core).get_logger(), networld::LogLevel::Warning, (cat), (core).get_current_tick(), (fmt) __VA_OPT__(,) __VA_ARGS__)
#define NW_LOG_ERROR(core, cat, fmt, ...) NW_LOG((core).get_logger(), networld::LogLevel::Error, (cat), (core).get_current_tick(), (fmt) __VA_OPT__(,) __VA_ARGS__)


namespace networld {
    enum class LogLevel : uint8_t {
        Trace, Debug, Info, Warning, Error, Off
    };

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

    constexpr LogCategory operator|(LogCategory a, LogCategory b) noexcept {
        return static_cast<LogCategory>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
    }

    constexpr LogCategory operator&(LogCategory a, LogCategory b) noexcept {
        return static_cast<LogCategory>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
    }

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

    struct LogEntry {
        LogLevel level = LogLevel::Info;
        LogCategory category = LogCategory::Core;
        uint32_t tick = 0;
        std::string message;
    };

    class ILogSink {
    public:
        virtual ~ILogSink() = default;
        virtual void write(const LogEntry& entry) = 0;
        virtual void flush() {}
    };

    class NetLogger {

        std::atomic<LogLevel> min_level_ = LogLevel::Info;
        std::atomic<LogCategory> enabled_categories_ = LogCategory::All;
        std::vector<std::unique_ptr<ILogSink>> sinks_;
        mutable std::mutex mtx_;

    public:
        void add_sink(std::unique_ptr<ILogSink> sink);
        void clear_sinks();

        void set_min_level(LogLevel level);
        void set_categories(LogCategory category);
        bool should_log(LogLevel level, LogCategory category) const;

        template <typename... Args>
        void log(LogLevel level, LogCategory category, uint32_t tick,std::format_string<Args...> fmt, Args&&... args) {
            if (!should_log(level, category)) {
                return;
            }
            std::string formatted = std::format(fmt, std::forward<Args>(args)...);
            log_raw(level, category, tick, formatted);
        }

        void log_raw(LogLevel level, LogCategory category, uint32_t tick, std::string_view msg);

        void flush();

        static std::string format_entry(const LogEntry& entry);
    };
}


#endif //NETLOGGER_H
