//
// Created by leoul on 2026-11-02.
//

#ifndef NETWORLD_GODOTUDPTRANSPORT_H
#define NETWORLD_GODOTUDPTRANSPORT_H

#pragma once
#include "net/INetTransport.h"
#include <godot_cpp/classes/packet_peer_udp.hpp>
#include <queue>
#include <unordered_map>
#include <chrono>
#include <span>

using namespace godot;

constexpr uint64_t PEER_TIMEOUT = 5000; ///< Peer inactivity timeout in milliseconds before disconnecting.

/**
 * @brief Endpoint metadata tracked by GodotUdpTransport for each connected client.
 */
struct ClientInfo {
    uint32_t peer_id;
    String ip;
    uint16_t port;
    uint64_t last_seen_ms;
};

/**
 * @brief Lightweight UDP transport backend built on Godot's PacketPeerUDP.
 */
class GodotUdpTransport : public networld::INetTransport {

    Ref<PacketPeerUDP> udp;

    uint32_t next_peer_id = 2;
    std::unordered_map<uint32_t, ClientInfo> clients_by_id;
    std::unordered_map<std::string, uint32_t> clients_to_id;
    bool is_host = false;
    std::queue<networld::NetPacket> rx_queue;
    String target_ip;
    uint16_t target_port;

    std::string make_endpoint_key(const String& ip, uint16_t port);

    networld::NetLogger* logger_ = nullptr;

public:
    GodotUdpTransport();

    void set_logger(networld::NetLogger *logger) override;

    bool open_as_host(uint16_t port) override;
    bool open_as_client(const std::string& host_ip, uint16_t port) override;
    void close() override;

    void poll() override;
    bool send(uint32_t target_peer_id, networld::NetChannel channel, std::span<const uint8_t> data) override;
    bool recv(networld::NetPacket& out_packet) override;
};
#endif //NETWORLD_GODOTUDPTRANSPORT_H
