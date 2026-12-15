//
// Created by leoul on 2026-12-15.
//

#ifndef FILESINK_H
#define FILESINK_H
#include <filesystem>
#include <fstream>
#include "NetLogger.h"

namespace networld {
    class FileSink final : public ILogSink {

        std::filesystem::path file_path_;
        std::ofstream file_;

    public:

        const std::filesystem::path& file_path() const { return file_path_; }
        bool is_open() const { return file_.is_open(); }

        explicit FileSink(const std::filesystem::path& directory, std::string_view prefix = "networld");

        void write(const LogEntry &entry) override;

        void flush() override;

        ~FileSink() override;
    };
} // networld

#endif //FILESINK_H
