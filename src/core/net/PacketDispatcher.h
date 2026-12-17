//
// Created by leoul on 2026-11-14.
//

#ifndef NETWORLD_PACKETDISPATCHER_H
#define NETWORLD_PACKETDISPATCHER_H
#include <array>
#include <concepts>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "serialization/NetStream.h"
#include "serialization/StreamReader.h"
#include "serialization/StreamWriter.h"

namespace networld {

    /**
     * @brief Concept constraining types that can be serialized/deserialized and mapped to a uint8_t PacketId.
     */
    template <typename T>
    concept NetMessage = NetSerializable<T, StreamReader, StreamWriter> && requires {
            { static_cast<uint8_t>(T::PACKET_ID) } -> std::same_as<uint8_t>;
    };

    /**
     * @brief Encodes a NetMessage into a byte buffer prefixed with its 1-byte PacketId.
     * @tparam T Message type satisfying NetMessage.
     * @param msg Message instance to serialize.
     * @return Wire-ready byte buffer.
     */
    template <NetMessage T>
    std::vector<uint8_t> encode_packet(const T& msg) {
        StreamWriter writer;
        writer.write<uint8_t>(static_cast<uint8_t>(T::PACKET_ID));
        msg.serialize(writer);
        return writer.finish();
    }

    /**
     * @brief O(1) lookup table routing incoming raw packets to typed message handlers by PacketId.
     */
    class PacketDispatcher {
        using RawHandler = std::function<void(uint32_t peer_id, StreamReader& reader)>;
        std::array<RawHandler, 256> _handlers{};

    public:
        /**
         * @brief Registers a typed callback invoked whenever a packet matching T::PACKET_ID is received.
         * @tparam T Message type satisfying NetMessage.
         * @tparam Callback Invocable with signature `void(uint32_t peer_id, const T&)`.
         * @param cb Handler callback to register.
         */
        template <NetMessage T, typename Callback>
        requires std::invocable<Callback, uint32_t, const T&>
        void register_handler(Callback&& cb) {
            constexpr auto id = static_cast<uint8_t>(T::PACKET_ID);

            _handlers[id] = [func = std::forward<Callback>(cb)](uint32_t peer_id, StreamReader& reader) {
                std::optional<T> msg = T::deserialize(reader);
                if (msg.has_value()) {
                    func(peer_id, *msg);
                }
                // Malformed or truncated packets are silently ignored.
            };
        }

        /**
         * @brief Checks whether a handler is currently registered for message type T.
         * @tparam T Message type satisfying NetMessage.
         * @return True if a handler is registered.
         */
        template <NetMessage T>
        [[nodiscard]] bool has_handler() const {
            return _handlers[static_cast<uint8_t>(T::PACKET_ID)] != nullptr;
        }

        /**
         * @brief Decodes the leading PacketId byte and dispatches the payload to its registered handler.
         * @param peer_id Sender peer ID.
         * @param raw_packet Complete raw packet bytes including the 1-byte PacketId header.
         * @return True if a handler was found and invoked, false if empty or unregistered.
         */
        [[nodiscard]] bool dispatch(uint32_t peer_id, std::span<const uint8_t> raw_packet) const;
    };
} // namespace networld

#endif //NETWORLD_PACKETDISPATCHER_H
