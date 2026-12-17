//
// Created by leoul on 2026-11-02.
//

#ifndef NETWORLD_NETWORLD_H
#define NETWORLD_NETWORLD_H

#pragma once
#include <functional>
#include <godot_cpp/classes/node.hpp>
#include <memory>
#include "flecs.h"
#include "NetworldCore.h"
#include "net/INetTransport.h"
#include "godot_cpp/classes/node3d.hpp"
#include "log/RingBufferSink.h"
#include "physics/GodotPhysicsBridge.h"

namespace godot {

    /**
     * @brief Godot GDExtension singleton node exposing NetWorldCore to GDScript and the Godot scene tree.
     *
     * Bridges Godot's lifecycle (_physics_process, _process, _notification), ProjectSettings,
     * signals, physics space, and logging sinks to the engine-agnostic NetWorldCore.
     */
    class NetWorld : public Node {
        GDCLASS(NetWorld, Node);

    protected:
        /** @brief Binds methods and signals exposed to GDScript via ClassDB. */
        static void _bind_methods();

    public:
        /** @brief Returns the active NetWorld singleton instance. */
        static NetWorld *get_networld();
        NetWorld();
        ~NetWorld();

        /** @brief Factory callback type creating a concrete INetTransport instance. */
        using TransportFactory = std::function<std::unique_ptr<networld::INetTransport>()>;
        /**
         * @brief Registers a named transport backend selectable via ProjectSettings.
         * @param name Display name shown in the `network/networld/default_transport` enum setting.
         * @param factory Factory callback instantiating the transport.
         */
        static void register_transport(const String& name, TransportFactory factory);

        /** @brief Starts an authoritative listen-server (host + local player) on the given port. */
        bool host_listen(int port);
        /** @brief Starts an authoritative headless dedicated server on the given port. */
        bool host_dedicated(int port);
        /** @brief Connects as a client to a remote NetWorld host. */
        bool join(const String& ip, int port);
        /** @brief Stops the active network session and clears pending event queues. */
        void stop_session();
        /** @brief Returns the local peer ID for the active session, or PEER_NONE if disconnected. */
        [[nodiscard]] uint32_t get_local_peer_id() const;

        /**
         * @brief Spawns a replicated entity on the host and broadcasts it to connected peers.
         * @param type_id Application-defined entity archetype ID.
         * @param owner_peer_id Owning peer ID.
         * @param pos Initial world-space position.
         * @param rot Initial world-space orientation.
         * @param predicted Whether the owning client should run local prediction for this entity.
         * @return Newly created ECS entity ID.
         */
        uint64_t spawn_entity(uint32_t type_id, uint32_t owner_peer_id, const Vector3& pos, const Quaternion& rot, bool predicted);
        /** @brief Despawns a replicated entity by ID and notifies connected peers. */
        void despawn_entity(uint64_t entity_id);
        /** @brief Despawns all networked entities owned by the specified peer ID. */
        void destroy_entities_owned_by(uint32_t peer_id);

        /** @brief Sets an entity's linear velocity directly. */
        void set_entity_velocity(uint64_t entity_id, const Vector3& velocity);
        /** @brief Sets an entity's world-space position directly. */
        void set_entity_position(uint64_t entity_id, const Vector3& pos);
        /**
         * @brief Associates a Godot Node3D visual representation with an ECS entity ID.
         * @param id ECS entity ID.
         * @param visual_node Non-null Node3D whose transform will be synchronized every visual frame.
         */
        void bind_entity_view(uint64_t id, Node3D* visual_node);

        /** @brief Steps the fixed network simulation and emits lifecycle signals to Godot. */
        void _physics_process(double p_delta) override;
        /** @brief Advances visual interpolation and applies synchronized transforms to bound Node3D views. */
        void _process(double delta) override;

        /** @brief Handles Godot tree enter/exit notifications to attach or detach the 3D physics space. */
        void _notification(int p_what);
        /** @brief Stages a demo movement input (2D direction + jump flag) for a locally controlled entity. */
        void set_local_move_input(uint64_t entity_id, const Vector2& dir, bool jump = false);



    private:
        // Singleton & core
        GodotPhysicsBridge* physics_bridge_ = nullptr;
        static NetWorld *networld_;
        networld::NetWorldCore core_;

        // Transport settings setup
        struct TransportEntry {
            String name;
            TransportFactory factory;
        };

        static std::vector<TransportEntry> transport_registry_;
        String current_transport_name_ = "Godot UDP";
        void _on_settings_changed();
        std::unique_ptr<networld::INetTransport> create_transport();

        void _configure_logging();
#if NETWORLD_ENABLE_LOGGING
        networld::RingBufferSink* ring_buffer_sink_ = nullptr;
#endif
    };

} // namespace godot

#endif //NETWORLD_NETWORLD_H
