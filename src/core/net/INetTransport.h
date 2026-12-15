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
    inline constexpr uint32_t PEER_NONE = 0;
    inline constexpr uint32_t PEER_BROADCAST = 0;
    inline constexpr uint32_t PEER_SERVER = 1;
    inline constexpr  size_t MAX_UNRELIABLE_PAYLOAD = 1150;

    enum class NetChannel : uint8_t {
        UNRELIABLE_STATE = 0,
        RELIABLE_EVENTS = 1
    };

    enum class NetEvent : uint8_t {
        CONNECTED = 0,
        DISCONNECTED = 1,
        DATA = 2
    };

    struct NetPacket {
        uint32_t sender_peer_id;
        NetChannel channel;
        std::vector<uint8_t> payload;
        NetEvent event = NetEvent::DATA;
    };

    class NetLogger;

    class INetTransport {
    public:
        virtual ~INetTransport() = default;

        virtual void set_logger([[maybe_unused]] NetLogger* logger) {}

        [[nodiscard]] virtual size_t get_max_unreliable_payload([[maybe_unused]] uint32_t peer_id) const { return MAX_UNRELIABLE_PAYLOAD; }

        virtual bool open_as_host(uint16_t port) = 0;
        virtual bool open_as_client(const std::string& host_ip, uint16_t port) = 0;
        virtual void close() = 0;

        virtual void poll() = 0;

        virtual bool send(uint32_t target_peer_id, NetChannel channel, std::span<const uint8_t> data) = 0;
        virtual bool recv(NetPacket& out_packet) = 0;
    };
} //namespace networld

#endif //NETWORLD_INETTRANSPORT_H
