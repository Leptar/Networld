//
// Created by leoul on 2026-12-15.
//

#include "StdoutSink.h"

#include <iostream>

namespace networld {

    void StdoutSink::write(const LogEntry &entry) {
        if (entry.level >= LogLevel::Warning) {
            std::cerr << NetLogger::format_entry(entry) << "\n";
        } else {
            std::cout << NetLogger::format_entry(entry) << "\n";
        }
    }

    void StdoutSink::flush() {
        std::cout.flush();
        std::cerr.flush();
    }
} // networld