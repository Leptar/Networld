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

    class NetWorld : public Node {
        GDCLASS(NetWorld, Node);

    protected:
        static void _bind_methods();

    public:
        // singleton
        static NetWorld *get_networld();
        NetWorld();
        ~NetWorld();

        //register transport
        using TransportFactory = std::function<std::unique_ptr<networld::INetTransport>()>;
        static void register_transport(const String& name, TransportFactory factory);

        bool host_listen(int port);
        bool host_dedicated(int port);
        bool join(const String& ip, int port);
        void stop_session();
        [[nodiscard]] uint32_t get_local_peer_id() const;

        uint64_t spawn_entity(uint32_t type_id, uint32_t owner_peer_id, const Vector3& pos, const Quaternion& rot, bool predicted);
        void despawn_entity(uint64_t entity_id);
        void destroy_entities_owned_by(uint32_t peer_id);

        void set_entity_velocity(uint64_t entity_id, const Vector3& velocity);
        void set_entity_position(uint64_t entity_id, const Vector3& pos);
        void bind_entity_view(uint64_t id, Node3D* visual_node);


        void _physics_process(double p_delta) override;
        void _process(double delta) override;

        void _notification(int p_what);
        void set_local_move_input(uint64_t entity_id, const Vector2& dir, bool jump = false);



    private:
        // singleton et core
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
        std::unique_ptr<networld::INetTransport> create_transport() const;

        void _configure_logging();
#if NETWORLD_ENABLE_LOGGING
        networld::RingBufferSink* ring_buffer_sink_ = nullptr;
#endif
    };

} // namespace godot

#endif //NETWORLD_NETWORLD_H
