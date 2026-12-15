//
// Created by leoul on 2026-12-15.
//

#ifndef STDOUTSINK_H
#define STDOUTSINK_H
#include "NetLogger.h"

namespace networld {

    class StdoutSink final : public ILogSink {
    public:
        void write(const LogEntry &entry) override;
        void flush() override;
    };

} // networld

#endif //STDOUTSINK_H
