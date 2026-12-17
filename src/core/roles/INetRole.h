//
// Created by leoul on 2026-11-18.
//

#ifndef NETWORLD_INETROLE_H
#define NETWORLD_INETROLE_H
#include <cstdint>
#include "ecs/NetComponent.h"

namespace networld {

    class NetWorldCore;

    inline constexpr float FIXED_DT = 1.0f / 60.0f;          ///< Fixed simulation timestep in seconds (60 Hz).
    inline constexpr float NET_SYNC_INTERVAL = 1.0f / 20.0f; ///< State snapshot broadcast interval in seconds (20 Hz).

    /**
     * @brief Server hosting mode.
     */
    enum class HostMode : uint8_t {
        DEDICATED, ///< Headless authoritative server with no local player.
        LISTEN     ///< Authoritative host that also runs a local player (PEER_SERVER).
    };

    /**
     * @brief Strategy interface separating client and server networking behavior inside NetWorldCore.
     */
    class INetRole {
        public:
        virtual ~INetRole() = default;

        /** @brief Called when the role starts to register packet handlers and initialize queries/state. */
        virtual void on_start(NetWorldCore& core) = 0;
        /** @brief Called when the session stops to clean up replicated entities and role state. */
        virtual void on_stop(NetWorldCore& core) {}
        /** @brief Called when a remote peer connects to the transport. */
        virtual void on_peer_connected(NetWorldCore& core, uint32_t peer_id) {}
        /** @brief Called when a remote peer disconnects from the transport. */
        virtual void on_peer_disconnected(NetWorldCore& core, uint32_t peer_id) {}
        /** @brief Called at the end of each simulation step to transmit outbound network packets. */
        virtual void on_egress(NetWorldCore& core, float delta_time) = 0;

        /** @brief Called once per fixed simulation tick to process queued inputs and run prediction/simulation. */
        virtual void on_fixed_tick(NetWorldCore& core, float fixed_dt) = 0;
        /** @brief Called when a networked entity is spawned on the host. */
        virtual void on_entity_spawned(NetWorldCore& core, uint64_t entity_id, const SpawnParams& params){}
        /** @brief Called when a networked entity is despawned on the host. */
        virtual void on_entity_despawned(NetWorldCore& core, uint64_t entity_id){}
        /** @brief Stages a local player input payload for consumption on the next fixed tick. */
        virtual void set_local_input(uint64_t target_local_entity_id, const InputPayload& payload) {}
        /** @brief Returns the local peer ID (PEER_SERVER for listen host, assigned ID for client, or PEER_NONE). */
        [[nodiscard]] virtual uint32_t get_local_peer_id() const { return 0; }
    };
} // namespace networld

#endif //NETWORLD_INETROLE_H
