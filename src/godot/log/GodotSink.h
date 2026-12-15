//
// Created by leoul on 2026-12-15.
//

#ifndef NETWORLD_GODOTSINK_H
#define NETWORLD_GODOTSINK_H
#include "core/log/NetLogger.h"

namespace godot {
    class GodotSink final : public networld::ILogSink {

    public:
        void write(const networld::LogEntry& entry) override;
    };
} // godot

#endif //NETWORLD_GODOTSINK_H
