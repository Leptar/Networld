//
// Created by leoul on 2026-12-10.
//

#ifndef QUICNETTRANSPORT_H
#define QUICNETTRANSPORT_H
#ifdef NETWORLD_USE_QUIC
#include <memory>
#include <cstdint>
#include <string>
#include <queue>
#include <span>
#include "net/INetTransport.h"
#include "quicnet/QuicServerCore.h"
#include "quicnet/QuicClientCore.h"

/**
 * @brief TLS certificate and private key paths required to host a QUIC server.
 */
struct QuicConfig {
    std::string cert_path, key_path;
};

/**
 * @brief QUIC transport implementation wrapping QuicNet (reliable streams + unreliable datagrams).
 */
class QuicNetTransport : public networld::INetTransport {

    enum class NET_MODE : uint8_t {
        NONE, HOST, CLIENT
    };

    QuicConfig config_;

    NET_MODE current_net_mode_ = NET_MODE::NONE;

    std::unique_ptr<quicnet::QuicClientCore> client_core_;
    bool client_connected_ = false;
    std::unique_ptr<quicnet::QuicServerCore> server_core_;

    std::queue<networld::NetPacket> rx_queue;

    networld::NetLogger* logger_ = nullptr;

public:
    explicit QuicNetTransport(const QuicConfig& config = QuicConfig()) : config_(config) {};
    ~QuicNetTransport() override;

    void set_logger(networld::NetLogger *logger) override;

    size_t get_max_unreliable_payload(uint32_t peer_id) const override;

    bool open_as_host(uint16_t port) override;
    bool open_as_client(const std::string& host_ip, uint16_t port) override;
    void close() override;

    void poll() override;
    bool send(uint32_t target_peer_id, networld::NetChannel channel, std::span<const uint8_t> data) override;
    bool recv(networld::NetPacket& out_packet) override;
};

#endif // NETWORLD_USE_QUIC
#endif //QUICNETTRANSPORT_H
