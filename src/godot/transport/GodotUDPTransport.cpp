//
// Created by leoul on 2026-11-02.
//

#include "GodotUDPTransport.h"
#include "log/NetLogger.h"
#include "godot_cpp/classes/time.hpp"

std::string GodotUdpTransport::make_endpoint_key(const String &ip, uint16_t port) {
    return std::string(ip.utf8().get_data()) + ":" + std::to_string(port);
}

GodotUdpTransport::GodotUdpTransport() {
    udp.instantiate();
}

void GodotUdpTransport::set_logger(networld::NetLogger *logger) {
    logger_ = logger;
}

bool GodotUdpTransport::open_as_host(uint16_t port) {
    is_host = true;
    next_peer_id = 2;
    clients_by_id.clear();
    clients_to_id.clear();

    Error err = udp->bind(port);
    if (err == OK && logger_) {
        NW_LOG(*logger_, networld::LogLevel::Info, networld::LogCategory::Transport,
               "[UDP] Host demarre sur le port {}", port);
    }
    return err == OK;
}

bool GodotUdpTransport::open_as_client(const std::string& host_ip, uint16_t port) {
    is_host = false;
    target_ip = String(host_ip.c_str());
    target_port = port;

    // Bind client to an ephemeral port and target the host
    udp->bind(0);
    udp->set_dest_address(target_ip, target_port);
    if (logger_) {
        NW_LOG(*logger_, networld::LogLevel::Info, networld::LogCategory::Transport,
               "[UDP] Client connecte a {}:{}", host_ip, port);
    }
    return true;
}

void GodotUdpTransport::close() {
    clients_by_id.clear();
    clients_to_id.clear();
    udp->close();
}

void GodotUdpTransport::poll() {
    if (!udp.is_valid()) return;

    while (udp->get_available_packet_count() > 0) {
        PackedByteArray pkt = udp->get_packet();
        networld::NetPacket p;
        String ip = udp->get_packet_ip();
        uint16_t port = udp->get_packet_port();

        if (is_host) {
            std::string key = make_endpoint_key(ip, port);
            uint64_t timestamp = Time::get_singleton()->get_ticks_msec();
            auto it = clients_to_id.find(key);

            if (it == clients_to_id.end()) {

                // New client connected
                uint32_t assigned_id = next_peer_id++;
                ClientInfo client_info;
                client_info.peer_id = assigned_id;
                client_info.ip = ip;
                client_info.port = port;
                client_info.last_seen_ms = timestamp;

                // Connection event packet
                networld::NetPacket conn_pkt;
                conn_pkt.sender_peer_id = assigned_id;
                conn_pkt.event = networld::NetEvent::CONNECTED;
                conn_pkt.channel = networld::NetChannel::RELIABLE_EVENTS;
                rx_queue.push(conn_pkt);
                if (logger_) {
                    NW_LOG(*logger_, networld::LogLevel::Info, networld::LogCategory::Transport,
                           "[UDP] Nouveau client {} depuis {}", assigned_id, key);
                }

                // Register client in lookup maps
                clients_by_id[assigned_id] = client_info;
                clients_to_id[key] = assigned_id;
                p.sender_peer_id = assigned_id;
            } else {
                uint32_t client_id = it->second;
                clients_by_id[client_id].last_seen_ms = timestamp;
                p.sender_peer_id = client_id;
            }
        } else {
            p.sender_peer_id = networld::PEER_SERVER;
        }

        p.channel = networld::NetChannel::UNRELIABLE_STATE;
        p.payload.assign(pkt.ptr(), pkt.ptr() + pkt.size());

        rx_queue.push(p);
    }

    // Handle peer timeouts
    if (is_host) {
        uint64_t timestamp = Time::get_singleton()->get_ticks_msec();
        std::vector<uint32_t> to_disconnect;

        for (auto & pair: clients_by_id) {
            if (timestamp - clients_by_id[pair.first].last_seen_ms > PEER_TIMEOUT) {
                to_disconnect.push_back(pair.first);
            }
        }

        for (auto id: to_disconnect) {
            String ip = clients_by_id[id].ip;
            uint32_t port = clients_by_id[id].port;
            std::string key = make_endpoint_key(ip, port);

            clients_to_id.erase(key);
            clients_by_id.erase(id);

            networld::NetPacket disc_pkt;
            disc_pkt.sender_peer_id = id;
            disc_pkt.event = networld::NetEvent::DISCONNECTED;
            disc_pkt.channel = networld::NetChannel::RELIABLE_EVENTS;
            rx_queue.push(disc_pkt);
        }
    }
}

bool GodotUdpTransport::send(uint32_t target_peer_id, networld::NetChannel channel, std::span<const uint8_t> data) {
    if (data.size() == 0) return false;

    // Prepare the Godot PackedByteArray once
    PackedByteArray godot_array;
    godot_array.resize(data.size());
    std::memcpy(godot_array.ptrw(), data.data(), data.size());

    // Client: always send to the host
    if (!is_host) {
        udp->set_dest_address(target_ip, target_port);
        return udp->put_packet(godot_array) == OK;
    }
    // Server broadcast
    if (target_peer_id == networld::PEER_BROADCAST) {
        bool all_ok = true;
        for (const auto& pair : clients_by_id) {
            const ClientInfo& client = pair.second;
            udp->set_dest_address(client.ip, client.port);
            if (udp->put_packet(godot_array) != OK) {
                all_ok = false;
            }
        }
        return all_ok;
    }
    // Server unicast to a specific client (target_peer_id > 1)
    auto it = clients_by_id.find(target_peer_id);
    if (it != clients_by_id.end()) {
        const ClientInfo& client = it->second;
        udp->set_dest_address(client.ip, client.port);
        return udp->put_packet(godot_array) == OK;
    }

    // Target client not found
    return false;
}

bool GodotUdpTransport::recv(networld::NetPacket& out_packet) {
    if (rx_queue.empty()) return false;
    out_packet = rx_queue.front();
    rx_queue.pop();
    return true;
}