//
// Created by leoul on 2026-12-15.
//

#include "GodotSink.h"
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/core/error_macros.hpp>

namespace godot {
    void GodotSink::write(const networld::LogEntry &entry) {
        if (entry.level == networld::LogLevel::Off) return;
        const std::string line = networld::NetLogger::format_entry(entry);
        const String godot_str = String::utf8(line.c_str());
        switch (entry.level) {
            case networld::LogLevel::Error:
                ERR_PRINT(godot_str);
                break;
            case networld::LogLevel::Warning:
                WARN_PRINT(godot_str);
                break;
            case networld::LogLevel::Info:
            case networld::LogLevel::Debug:
            case networld::LogLevel::Trace:
                UtilityFunctions::print(godot_str);
                break;
            default:
                WARN_PRINT("GodotSink::write : entry level not found");
                break;
        }
    }
} // godot