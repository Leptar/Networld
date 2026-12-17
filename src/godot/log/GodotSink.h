//
// Created by leoul on 2026-12-15.
//

#ifndef NETWORLD_GODOTSINK_H
#define NETWORLD_GODOTSINK_H
#include "core/log/NetLogger.h"

namespace godot {
    /**
     * @brief Log sink forwarding NetLogger entries to Godot's console and Debugger (print, WARN_PRINT, ERR_PRINT).
     */
    class GodotSink final : public networld::ILogSink {

    public:
        /** @brief Routes a formatted log entry to Godot's corresponding output macro based on severity. */
        void write(const networld::LogEntry& entry) override;
    };
} // namespace godot

#endif //NETWORLD_GODOTSINK_H
