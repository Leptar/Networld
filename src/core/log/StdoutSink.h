//
// Created by leoul on 2026-12-15.
//

#ifndef STDOUTSINK_H
#define STDOUTSINK_H
#include "NetLogger.h"

namespace networld {

    /**
     * @brief Fallback pure-C++ log sink writing Info/Debug/Trace to stdout and Warning/Error to stderr.
     */
    class StdoutSink final : public ILogSink {
    public:
        /** @brief Writes a formatted log entry to std::cout or std::cerr based on severity. */
        void write(const LogEntry &entry) override;
        /** @brief Flushes both std::cout and std::cerr. */
        void flush() override;
    };

} // namespace networld

#endif //STDOUTSINK_H
