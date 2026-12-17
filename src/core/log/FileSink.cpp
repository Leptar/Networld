//
// Created by leoul on 2026-12-15.
//

#include "FileSink.h"
#include <chrono>
// Local cross-platform helper for retrieving the current process ID
#ifdef _WIN32
#include <process.h>
    static int current_pid() { return _getpid(); }
#else
#include <unistd.h>
static int current_pid() { return static_cast<int>(getpid()); }
#endif

namespace networld {


    FileSink::FileSink(const std::filesystem::path &directory, std::string_view prefix) {
        std::error_code ec;
        if (!directory.empty()) {
            std::filesystem::create_directories(directory, ec);
        }

        auto now =
            std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
        std::string filename =
            std::format("{}_{:%Y-%m-%d_%H-%M-%S}_pid{}.log",prefix, now, current_pid());

        file_path_ = directory / filename;
        file_.open(file_path_, std::ios::out | std::ios::app);
    }

    void FileSink::write(const LogEntry &entry) {
        if (!is_open()) return;

        file_ << NetLogger::format_entry(entry) << "\n";
        if (entry.level >= LogLevel::Info) {
            file_.flush();
        }
    }

    void FileSink::flush() {
        if (is_open()) file_.flush();
    }

    FileSink::~FileSink() {
        if (is_open()) file_.flush();
    }
} // networld