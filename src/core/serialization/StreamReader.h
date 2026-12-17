//
// Created by leoul on 2026-11-14.
//

#ifndef NETWORLD_STREAMREADER_H
#define NETWORLD_STREAMREADER_H
#include <cstdint>
#include <span>
#include <cstring>
#include <optional>
#include <type_traits>
#include "ecs/NetComponent.h"
#include "NetStream.h"

namespace networld {

    /**
     * @brief Bounds-checked binary cursor for decoding network packets from a non-owning byte span.
     */
    class StreamReader {
        std::span<const uint8_t> _cursor;
    public:
        /** @brief Constructs a reader positioned at the beginning of the given byte span. */
        explicit StreamReader(std::span<const uint8_t> data) : _cursor(data) {}

        /**
         * @brief Reads a trivially copyable integral value and advances the cursor.
         * @tparam T Integral type (excluding bool).
         * @return Decoded value, or std::nullopt if insufficient bytes remain.
         */
        template <NetIntegral T>
        std::optional<T> read(){
            if (_cursor.size() < sizeof(T)) {
                return std::nullopt;
            }

            T value{};
            std::memcpy(&value, _cursor.data(), sizeof(T));
            _cursor = _cursor.subspan(sizeof(T));
            return value;
        }

        /** @brief Reads a 1-byte boolean flag. */
        std::optional<bool> read_bool();
        /** @brief Reads an IEEE-754 32-bit float. */
        std::optional<float> read_float();
        /** @brief Reads three 32-bit floats into a Vec3. */
        std::optional<Vec3> read_vec3();
        /** @brief Reads four 32-bit floats into a Quat. */
        std::optional<Quat> read_quat();

        /**
         * @brief Reads an enum value using its underlying integral representation.
         * @tparam T Enum type.
         * @return Decoded enum value, or std::nullopt if truncated.
         */
        template <NetEnum T>
        std::optional<T> read_enum() {
            auto raw = read<std::underlying_type_t<T>>();
            if (!raw.has_value()) {
                return std::nullopt;
            }
            return static_cast<T>(*raw);
        }

        /**
         * @brief Reads a fixed number of raw bytes without a length prefix.
         * @param count Number of bytes to read.
         * @return Subspan of the requested bytes, or std::nullopt if truncated.
         */
        std::optional<std::span<const uint8_t>> read_raw_bytes(size_t count);

        /**
         * @brief Reads a uint32_t length-prefixed byte slice.
         * @return Subspan of the payload bytes, or std::nullopt if truncated.
         */
        std::optional<std::span<const uint8_t>> read_bytes();

        /** @brief Returns the unread tail of the buffer. */
        std::span<const uint8_t> remaining() const { return _cursor; }
        /** @brief Returns true if no unread bytes remain. */
        bool empty() const;

        /**
         * @brief Deserializes a custom NetReadable struct from the stream.
         * @tparam T Struct type satisfying NetReadable<T, StreamReader>.
         * @return Decoded struct, or std::nullopt on failure.
         */
        template <typename T>
        requires NetReadable<T, StreamReader>
        std::optional<T> read_struct() {
            return T::deserialize(*this);
        }

    };
} // namespace networld

#endif //NETWORLD_STREAMREADER_H
