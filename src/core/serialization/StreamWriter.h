//
// Created by leoul on 2026-11-14.
//

#ifndef NETWORLD_STREAMWRITER_H
#define NETWORLD_STREAMWRITER_H
#include <cstdint>
#include <span>
#include <vector>
#include <cstring>
#include <type_traits>
#include "ecs/NetComponent.h"
#include "NetStream.h"

namespace networld {
    /**
     * @brief Growable binary serializer for encoding network packets into a byte vector.
     */
    class StreamWriter {
        std::vector<uint8_t> _buffer;
    public:
        /**
         * @brief Appends an integral value to the output buffer.
         * @tparam T Integral type (excluding bool).
         * @param value Value to write.
         */
        template <NetIntegral T>
        void write(T value){
            const size_t offset = _buffer.size();
            _buffer.resize(offset + sizeof(T));
            std::memcpy(_buffer.data() + offset, &value, sizeof(T));
        }

        /** @brief Writes a boolean as a single byte (0 or 1). */
        void write_bool(bool value);
        /** @brief Writes an IEEE-754 32-bit float. */
        void write_float(float value);
        /** @brief Writes a Vec3 as three consecutive 32-bit floats. */
        void write_vec3(const Vec3& value);
        /** @brief Writes a Quat as four consecutive 32-bit floats. */
        void write_quat(const Quat& value);

        /**
         * @brief Writes an enum value using its underlying integral type.
         * @tparam T Enum type.
         * @param value Enum value to write.
         */
        template <NetEnum T>
        void write_enum(T value) {
            write(static_cast<std::underlying_type_t<T>>(value));
        }

        /** @brief Appends raw bytes without a length prefix. */
        void write_raw_bytes(std::span<const uint8_t> bytes);
        /** @brief Writes a uint32_t byte length followed by the raw payload bytes. */
        void write_bytes(std::span<const uint8_t> bytes);

        /**
         * @brief Serializes a custom NetWritable struct into the stream.
         * @tparam T Struct type satisfying NetWritable<T, StreamWriter>.
         * @param s Struct instance to serialize.
         */
        template <typename T>
        requires NetWritable<T, StreamWriter>
        void write_struct(const T& s) {
            s.serialize(*this);
        }

        /**
         * @brief Moves out the accumulated byte buffer and resets the writer for reuse.
         * @return Serialized byte vector.
         */
        std::vector<uint8_t> finish();
    };
} // namespace networld

#endif //NETWORLD_STREAMWRITER_H
