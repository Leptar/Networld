//
// Created by leoul on 2026-12-10.
//
#ifdef NETWORLD_USE_QUIC
#include "godot_cpp/variant/utility_functions.hpp"
#include "QuicNetTransport.h"

using namespace godot;

QuicNetTransport::~QuicNetTransport() {
}

size_t QuicNetTransport::get_max_unreliable_payload(uint32_t peer_id) const {
    return INetTransport::get_max_unreliable_payload(peer_id);
}

void QuicNetTransport::close() {
}

void QuicNetTransport::poll() {
}

bool QuicNetTransport::send(uint32_t target_peer_id, networld::NetChannel channel, std::span<const uint8_t> data) {
}

bool QuicNetTransport::recv(networld::NetPacket &out_packet) {
}

bool QuicNetTransport::open_as_host(uint16_t port) {
    close();
    if (config_.cert_path.empty() || config_.key_path.empty()) {
        UtilityFunctions::printerr("[QuicNetTransport::open_as_host] cert_path or key_path is empty");
        return false;
    }

    server_core_ = std::make_unique<quicnet::QuicServerCore>();

    quicnet::QuicServerCallbacks cb;

    cb.peer_connected = [this](int peer_id) {
        networld::NetPacket packet;

        packet.sender_peer_id = peer_id;
        packet.channel = networld::NetChannel::RELIABLE_EVENTS;
        packet.event = networld::NetEvent::CONNECTED;

        rx_queue.push(packet);
    };

    cb.peer_disconnected = [this](int peer_id) {
        networld::NetPacket packet;

        packet.sender_peer_id = peer_id;
        packet.channel = networld::NetChannel::RELIABLE_EVENTS;
        packet.event = networld::NetEvent::DISCONNECTED;

        rx_queue.push(packet);
    };

    cb.on_packet_received = [this](int peer_id, int channel_id, const uint8_t *data, size_t len, bool reliable) {
        networld::NetPacket packet;

        packet.sender_peer_id = peer_id;
        packet.channel = reliable ? networld::NetChannel::RELIABLE_EVENTS : networld::NetChannel::UNRELIABLE_STATE;
        packet.payload = std::vector<uint8_t>(data, data + len);

        rx_queue.push(std::move(packet));
    };

    cb.on_log = [](bool is_error, const std::string &msg) {
        if (is_error) {
            UtilityFunctions::printerr(String(msg.c_str()));
        } else {
            UtilityFunctions::print(String(msg.c_str()));
        }
    };

    server_core_->set_callbacks(std::move(cb));

    if (!server_core_->start(port, config_.cert_path, config_.key_path)) {
        close();
        return false;
    }

    current_net_mode_ = NET_MODE::HOST;
    return true;
}

bool QuicNetTransport::open_as_client(const std::string& host_ip, uint16_t port) {
    close();

    client_core_ = std::make_unique<quicnet::QuicClientCore>();

    quicnet::QuicClientCallbacks cb;

    cb.on_connected = [this]() {
        networld::NetPacket packet;

        packet.sender_peer_id = networld::PEER_SERVER;
        packet.channel = networld::NetChannel::RELIABLE_EVENTS;
        packet.event = networld::NetEvent::CONNECTED;

        rx_queue.push(packet);
    };

    cb.on_disconnected = [this]() {
        networld::NetPacket packet;

        packet.sender_peer_id = networld::PEER_SERVER;
        packet.channel = networld::NetChannel::RELIABLE_EVENTS;
        packet.event = networld::NetEvent::DISCONNECTED;

        rx_queue.push(packet);
    };

    cb.on_packet_received = [this](int channel_id, const uint8_t *data, size_t len, bool reliable) {
        networld::NetPacket packet;

        packet.sender_peer_id = networld::PEER_SERVER;
        packet.channel = reliable ? networld::NetChannel::RELIABLE_EVENTS : networld::NetChannel::UNRELIABLE_STATE;
        packet.payload = std::vector<uint8_t>(data, data + len);

        rx_queue.push(std::move(packet));
    };

    cb.on_log = [](bool is_error, const std::string &msg) {
        if (is_error) {
            UtilityFunctions::printerr(String(msg.c_str()));
        } else {
            UtilityFunctions::print(String(msg.c_str()));
        }
    };

    client_core_->set_callbacks(std::move(cb));

    if (!client_core_->connect(host_ip, port)) {
        close();
        return false;
    }

    current_net_mode_ = NET_MODE::CLIENT;
    return true;
}

#endif // NETWORLD_USE_QUIC