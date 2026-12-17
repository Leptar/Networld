//
// Created by leoul on 2026-11-09.
//

#ifndef NETWORLD_NETWORLDCORE_H
#define NETWORLD_NETWORLDCORE_H
#pragma once
#include <memory>
#include <string>
#include <vector>
#include <functional>
#include <unordered_map>
#include "flecs.h"
#include "ecs/NetComponent.h"
#include "ecs/NetRegistry.h"
#include "roles/INetRole.h"
#include "net/INetTransport.h"
#include "net/PacketDispatcher.h"
#include "log/NetLogger.h"

namespace networld {

    /** @brief Callback signature invoked to simulate a predicted or server-authoritative entity for a single input. */
    using EntitySimCallback = std::function<void(flecs::entity entity, const InputPayload& input, const SimContext& sim)>;

    /**
     * @brief Engine-agnostic networking and ECS simulation core.
     *
     * Owns the Flecs ECS world, component network registry, packet dispatcher, active role
     * (ClientRole / ServerRole), transport, physics backend, and logger.
     */
    class NetWorldCore {
        std::unique_ptr<INetPhysics> physics_;
        flecs::world ecs_;
        NetRegistry registry_;
        std::unique_ptr<INetTransport> transport_;
        std::unique_ptr<INetRole> role_;

        std::vector<EntitySpawnEntry> spawned_entities_;
        std::vector<uint64_t> despawned_entities_;

        // Current simulation tick counter
        uint32_t current_tick_ = 0;
        PacketDispatcher packet_dispatcher_;

        // Output buffer holding transforms to apply to host-engine visual nodes
        std::vector<ViewSyncEntry> view_updates_;

        flecs::entity sim_pipeline_;
        flecs::entity fixed_sim_phase_;
        std::unordered_map<uint32_t, EntitySimCallback> entity_simulators_;

        std::vector<PeerEvent> connected_peers_;
        std::vector<uint32_t> disconnected_peers_;

        NetLogger net_logger_;
    public:
        NetWorldCore();
        ~NetWorldCore();

        // Transport & session lifecycle
        /** @brief Assigns the active network transport and wires the core logger into it. */
        void set_transport(std::unique_ptr<INetTransport> transport);
        /**
         * @brief Starts an authoritative host session (listen or dedicated) on the given port.
         * @param port Local network port to bind.
         * @param mode Hosting mode (HostMode::LISTEN or HostMode::DEDICATED).
         * @return True if the transport opened and the server role started successfully.
         */
        bool start_host(uint16_t port, HostMode mode = HostMode::LISTEN);
        /**
         * @brief Starts a client session and initiates a connection to a remote host.
         * @param host_ip Remote server IP address or hostname.
         * @param port Remote server port.
         * @return True if the transport opened and the client role started successfully.
         */
        bool start_client(const std::string& host_ip, uint16_t port);
        /** @brief Stops the active role, closes the transport, and clears session queues. */
        void stop();

        // Main simulation & visual loops
        /**
         * @brief Executes one fixed simulation step: Network Ingress -> Role Tick & ECS Sim Pipeline -> Network Egress.
         * @param delta_time Fixed simulation timestep in seconds.
         */
        void step_simulation(float delta_time);
        /**
         * @brief Advances visual interpolation systems and refreshes the view_updates_ buffer.
         * @param delta_time Frame render delta time in seconds.
         */
        void step_visual(float delta_time);

        /**
         * @brief Registers a C++ component type in Flecs and optionally binds it to a network ID.
         * @tparam T Component type.
         * @param net_id Optional stable network ID (0 = local-only component).
         * @return Flecs component ID.
         */
        template <typename T>
        uint64_t register_component(uint16_t net_id = 0) {
            flecs::id_t comp_id = ecs_.component<T>().id();
            if (net_id != 0) {
                registry_.register_component(comp_id, net_id);
            }
            return comp_id;
        }

        // Entity lifecycle
        /** @brief Creates a local ECS entity initialized with networked transform and metadata components. */
        uint64_t create_local_entity(const SpawnParams& params);
        /** @brief Spawns a replicated entity, notifies the active role, and enqueues an EntitySpawnEntry for the host. */
        uint64_t spawn_networked_entity(const SpawnParams& params);
        /** @brief Despawns a replicated entity, notifies the active role, and enqueues its ID for host-side cleanup. */
        void despawn_networked_entity(uint64_t entity_id);
        /** @brief Immediately destroys an ECS entity without broadcasting a network despawn. */
        void destroy_entity(uint64_t entity_id);
        /** @brief Despawns all networked entities owned by the specified peer ID. */
        void destroy_entities_owned_by(uint32_t peer_id);
        /** @brief Looks up an ECS entity ID by its debug name. */
        uint64_t find_entity(const char* name) const;

        /** @brief Registers a simulation callback for entities matching the given type_id. */
        void register_entity_simulator(uint32_t type_id, EntitySimCallback cb);
        /** @brief Executes the registered simulator callback for an entity with the given input and context. */
        void run_entity_simulator(uint64_t entity_id, const InputPayload& input, const SimContext& ctx);
        /** @brief Forwards a local player input payload to the active role. */
        void set_local_input(uint64_t target_local_entity_id, const InputPayload& payload);

        /** @brief Attaches an opaque host-engine visual handle (ExternalView) to an ECS entity. */
        void bind_entity_view(uint64_t entity_id, uint64_t host_handle);

        /** @brief Directly sets an entity's Position3D component if alive. */
        void set_entity_position(uint64_t entity_id, const Vec3& pos);
        /** @brief Directly sets an entity's Velocity3D component if alive. */
        void set_entity_velocity(uint64_t entity_id, const Vec3& vel);
        /** @brief Directly sets an entity's normalized Rotation3D component if alive. */
        void set_entity_rotation(uint64_t entity_id, const Quat& rot);
        /** @brief Enables or disables a named Flecs system. Returns false if not found. */
        bool set_system_enabled(const char* name, bool enabled);
        /** @brief Replaces the physics backend (falls back to DefaultKinematicsPhysics if null). */
        void set_physics(std::unique_ptr<INetPhysics> physics);


        // State accessors
        /** @brief Returns a reference to the active physics backend. */
        [[nodiscard]] INetPhysics& get_physics() const { return *physics_; }
        /** @brief Returns the visual transform updates collected during the last step_visual(). */
        [[nodiscard]] const std::vector<ViewSyncEntry>& get_view_updates() const { return view_updates_; }
        /** @brief Returns pending entity spawn events awaiting host-engine consumption. */
        [[nodiscard]] const std::vector<EntitySpawnEntry>& get_spawned_entities() const { return spawned_entities_; }
        /** @brief Returns pending entity despawn IDs awaiting host-engine consumption. */
        [[nodiscard]] const std::vector<uint64_t>& get_despawned_entities() const { return despawned_entities_; }
        /** @brief Returns a non-owning pointer to the active transport (may be null). */
        INetTransport* get_transport() const { return transport_.get(); }
        /** @brief Returns the packet dispatcher used to register and invoke packet handlers. */
        PacketDispatcher& get_dispatcher() { return packet_dispatcher_; }
        /** @brief Returns the bidirectional Flecs-to-network component ID registry. */
        const NetRegistry& get_registry() const { return registry_; }
        /** @brief Returns the current fixed simulation tick number. */
        uint32_t get_current_tick() const { return current_tick_; }
        /** @brief Returns the local peer ID from the active role, or PEER_NONE if stopped. */
        uint32_t get_local_peer_id() const;
        /** @brief Returns pending disconnected peer IDs awaiting host-engine consumption. */
        const std::vector<uint32_t>& get_disconnected_peers() const { return disconnected_peers_; }
        /** @brief Returns pending connected peer events awaiting host-engine consumption. */
        const std::vector<PeerEvent>& get_connected_peers() const { return connected_peers_; }
        /** @brief Returns the Flecs phase entity used for fixed simulation systems. */
        flecs::entity get_fixed_sim_phase() const { return fixed_sim_phase_; }
        /** @brief Returns a mutable reference to the core NetLogger. */
        NetLogger& get_logger() { return net_logger_; }
        /** @brief Returns a const reference to the core NetLogger. */
        const NetLogger& get_logger() const { return net_logger_; }

        /** @brief Enqueues a spawned entity event for host-side consumption. */
        void push_spawned_entity(const EntitySpawnEntry& entry) {spawned_entities_.push_back(entry);}
        /** @brief Enqueues a despawned entity ID for host-side consumption. */
        void push_despawned_entity(uint64_t entity_id) { despawned_entities_.push_back(entity_id); }
        /** @brief Enqueues a peer connected event for host-side consumption. */
        void push_connected_peers(const PeerEvent& peers) {connected_peers_.push_back(peers);}
        /** @brief Enqueues a peer disconnected event for host-side consumption. */
        void push_disconnected_peers(uint32_t peer_id) { disconnected_peers_.push_back(peer_id); }

        /** @brief Clears the pending despawned entity queue. */
        void clear_despawned_entities() { despawned_entities_.clear(); }
        /** @brief Clears the pending spawned entity queue. */
        void clear_spawned_entities() { spawned_entities_.clear(); }
        /** @brief Clears the pending connected peer queue. */
        void clear_connected_peers() { connected_peers_.clear(); }
        /** @brief Clears the pending disconnected peer queue. */
        void clear_disconnected_peers() { disconnected_peers_.clear(); }

        /** @brief Returns direct access to the underlying Flecs world for advanced systems and testing. */
        flecs::world& get_ecs() { return ecs_; }
    };

} // namespace networld

#endif //NETWORLD_NETWORLDCORE_H
