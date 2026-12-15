//
// Created by leoul on 2026-12-10.
//
#ifdef NETWORLD_USE_QUIC
#include "log/NetLogger.h"
#include "QuicNetTransport.h"

QuicNetTransport::~QuicNetTransport() {
    QuicNetTransport::close();
}

void QuicNetTransport::set_logger(networld::NetLogger *logger) {
    logger_ = logger;
}

size_t QuicNetTransport::get_max_unreliable_payload(uint32_t peer_id) const {
    if (current_net_mode_ == NET_MODE::HOST && server_core_) {
        return server_core_->get_max_datagram_payload();
    }
    if (current_net_mode_ == NET_MODE::CLIENT && client_core_) {
        return client_core_->get_max_datagram_payload();
    }

    return INetTransport::get_max_unreliable_payload(peer_id);
}

void QuicNetTransport::close() {
    if (server_core_) {
        server_core_->stop();
        server_core_.reset();
    }

    if (client_core_) {
        client_core_->disconnect();
        client_core_.reset();
    }

    while (!rx_queue.empty()) {
        rx_queue.pop();
    }

    current_net_mode_ = NET_MODE::NONE;
    client_connected_ = false;
}

void QuicNetTransport::poll() {
    if (current_net_mode_ == NET_MODE::HOST && server_core_) {
        server_core_->poll();
    }
    if (current_net_mode_ == NET_MODE::CLIENT && client_core_) {
        client_core_->poll();
    }

}

bool QuicNetTransport::send(uint32_t target_peer_id, networld::NetChannel channel, std::span<const uint8_t> data) {
    if (current_net_mode_ == NET_MODE::NONE || data.empty()) return false;

    bool reliable = channel == networld::NetChannel::RELIABLE_EVENTS;
    int channel_id = static_cast<int>(channel);

    if (current_net_mode_ == NET_MODE::CLIENT) {
        if (!client_core_ || !client_connected_) return false;
        client_core_->send_packet(channel_id, data.data(), data.size(), reliable);
        return true;
    }

    if (current_net_mode_ == NET_MODE::HOST) {
        if (!server_core_) return false;

        if (target_peer_id == networld::PEER_BROADCAST) {
            server_core_->broadcast_packet(channel_id, data.data(), data.size(), reliable);
        }
        else {
            server_core_->send_packet(static_cast<int>(target_peer_id), channel_id, data.data(), data.size(), reliable);
        }
        return true;
    }
    return false;
}

bool QuicNetTransport::recv(networld::NetPacket &out_packet) {
    if (rx_queue.empty()) return false;
    out_packet = std::move(rx_queue.front());
    rx_queue.pop();
    return true;
}

bool QuicNetTransport::open_as_host(uint16_t port) {
    close();
    if (config_.cert_path.empty() || config_.key_path.empty()) {
        if (logger_) {
            NW_LOG(*logger_, networld::LogLevel::Error, networld::LogCategory::Quic, 0,
                   "open_as_host: cert_path or key_path is empty");
        }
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

#if NETWORLD_ENABLE_LOGGING
    cb.on_log = [this](bool is_error, const std::string& msg) {
        if (!logger_) return;
        const auto level = is_error ? networld::LogLevel::Error : networld::LogLevel::Info;
        NW_LOG_RAW(*logger_, level, networld::LogCategory::Quic, 0, msg);
    };
#endif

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
        client_connected_ = true;
    };

    cb.on_disconnected = [this]() {
        networld::NetPacket packet;

        packet.sender_peer_id = networld::PEER_SERVER;
        packet.channel = networld::NetChannel::RELIABLE_EVENTS;
        packet.event = networld::NetEvent::DISCONNECTED;

        rx_queue.push(packet);
        client_connected_ = false;
    };

    cb.on_packet_received = [this](int channel_id, const uint8_t *data, size_t len, bool reliable) {
        networld::NetPacket packet;

        packet.sender_peer_id = networld::PEER_SERVER;
        packet.channel = reliable ? networld::NetChannel::RELIABLE_EVENTS : networld::NetChannel::UNRELIABLE_STATE;
        packet.payload = std::vector<uint8_t>(data, data + len);

        rx_queue.push(std::move(packet));
    };

#if NETWORLD_ENABLE_LOGGING
    cb.on_log = [this](bool is_error, const std::string& msg) {
        if (!logger_) return;
        const auto level = is_error ? networld::LogLevel::Error : networld::LogLevel::Info;
        NW_LOG_RAW(*logger_, level, networld::LogCategory::Quic, 0, msg);
    };
#endif

    client_core_->set_callbacks(std::move(cb));

    if (!client_core_->connect(host_ip, port)) {
        close();
        return false;
    }

    current_net_mode_ = NET_MODE::CLIENT;
    return true;
}

#endif // NETWORLD_USE_QUIC