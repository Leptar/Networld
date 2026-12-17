//
// Created by leoul on 2026-12-15.
//

#ifndef FILESINK_H
#define FILESINK_H
#include <filesystem>
#include <fstream>
#include "NetLogger.h"

namespace networld {
    /**
     * @brief Log sink that writes timestamped, PID-scoped log files into a target directory.
     */
    class FileSink final : public ILogSink {

        std::filesystem::path file_path_;
        std::ofstream file_;

    public:
        /** @brief Returns the full path of the opened log file. */
        const std::filesystem::path& file_path() const { return file_path_; }
        /** @brief Returns true if the underlying output file stream is open. */
        bool is_open() const { return file_.is_open(); }

        /**
         * @brief Creates the target directory if needed and opens a new timestamped log file.
         * @param directory Destination directory for log files.
         * @param prefix Filename prefix prepended before timestamp and PID.
         */
        explicit FileSink(const std::filesystem::path& directory, std::string_view prefix = "networld");

        /** @brief Writes a formatted log entry to the file, flushing at Info level and above. */
        void write(const LogEntry &entry) override;

        /** @brief Flushes the file stream to disk. */
        void flush() override;

        ~FileSink() override;
    };
} // namespace networld

#endif //FILESINK_H
