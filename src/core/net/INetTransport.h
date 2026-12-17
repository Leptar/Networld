//
// Created by leoul on 2026-11-02.
//

#ifndef NETWORLD_INETTRANSPORT_H
#define NETWORLD_INETTRANSPORT_H

#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include <span>


namespace networld {
    inline constexpr uint32_t PEER_NONE = 0; ///< Sentinel representing no peer / unassigned ownership.
    inline constexpr uint32_t PEER_BROADCAST = 0; ///< Target peer ID used to broadcast a packet to all connected peers.
    inline constexpr uint32_t PEER_SERVER = 1; ///< Reserved peer ID identifying the authoritative server.
    inline constexpr  size_t MAX_UNRELIABLE_PAYLOAD = 1150; ///< Default safe MTU payload limit (in bytes) for unreliable datagrams.

    /**
     * @brief Logical delivery channel used when transmitting packets over a transport.
     */
    enum class NetChannel : uint8_t {
        UNRELIABLE_STATE = 0, ///< Unreliable, unordered channel intended for frequent state snapshots.
        RELIABLE_EVENTS = 1   ///< Reliable channel intended for lifecycle events, spawns, and control messages.
    };

    /**
     * @brief Event classification attached to packets popped from a transport's receive queue.
     */
    enum class NetEvent : uint8_t {
        CONNECTED = 0,    ///< A remote peer has connected.
        DISCONNECTED = 1, ///< A remote peer has disconnected or timed out.
        DATA = 2          ///< Incoming application payload from a peer.
    };

    /**
     * @brief Inbound network packet or connection lifecycle event produced by an INetTransport.
     */
    struct NetPacket {
        uint32_t sender_peer_id;
        NetChannel channel;
        std::vector<uint8_t> payload;
        NetEvent event = NetEvent::DATA;
    };

    class NetLogger;

    /**
     * @brief Abstract network transport interface decoupling NetWorldCore from concrete protocols (UDP, QUIC, etc.).
     */
    class INetTransport {
    public:
        virtual ~INetTransport() = default;

        /**
         * @brief Injects the core logger into the transport for diagnostic output.
         * @param logger Non-owning pointer to the active NetLogger (may be null).
         */
        virtual void set_logger([[maybe_unused]] NetLogger* logger) {}

        /**
         * @brief Returns the maximum safe payload size (in bytes) for unreliable packets to a peer.
         * @param peer_id Target peer ID (or PEER_BROADCAST).
         * @return Maximum payload size in bytes.
         */
        [[nodiscard]] virtual size_t get_max_unreliable_payload([[maybe_unused]] uint32_t peer_id) const { return MAX_UNRELIABLE_PAYLOAD; }

        /**
         * @brief Opens the transport in server/host listening mode.
         * @param port Local UDP/network port to bind.
         * @return True on success, false otherwise.
         */
        virtual bool open_as_host(uint16_t port) = 0;

        /**
         * @brief Opens the transport in client mode and initiates a connection to the host.
         * @param host_ip Remote server IP address or hostname.
         * @param port Remote server port.
         * @return True on success, false otherwise.
         */
        virtual bool open_as_client(const std::string& host_ip, uint16_t port) = 0;

        /** @brief Closes all active sockets/sessions and resets internal transport state. */
        virtual void close() = 0;

        /** @brief Pumps the underlying network stack and enqueues incoming events/packets. */
        virtual void poll() = 0;

        /**
         * @brief Sends a serialized payload to a specific peer or broadcasts to all peers.
         * @param target_peer_id Destination peer ID, or PEER_BROADCAST.
         * @param channel Delivery channel (reliable or unreliable).
         * @param data Raw payload bytes to transmit.
         * @return True if the packet was accepted for transmission, false otherwise.
         */
        virtual bool send(uint32_t target_peer_id, NetChannel channel, std::span<const uint8_t> data) = 0;

        /**
         * @brief Pops the next received packet or lifecycle event from the inbound queue.
         * @param[out] out_packet Populated with the next inbound NetPacket if available.
         * @return True if a packet was dequeued, false if the queue is empty.
         */
        virtual bool recv(NetPacket& out_packet) = 0;
    };
} // namespace networld

#endif //NETWORLD_INETTRANSPORT_H
