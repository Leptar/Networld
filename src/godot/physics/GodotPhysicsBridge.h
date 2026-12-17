//
// Created by leoul on 2026-12-01.
//

#ifndef NETWORLD_GODOTPHYSICSBRIDGE_H
#define NETWORLD_GODOTPHYSICSBRIDGE_H
#include <unordered_map>
#include "ecs/NetComponent.h"
#include "physics/INetPhysics.h"
#include "godot_cpp/classes/physics_ray_query_parameters3d.hpp"
#include "godot_cpp/classes/physics_shape_query_parameters3d.hpp"
#include "godot_cpp/classes/physics_test_motion_parameters3d.hpp"
#include "godot_cpp/classes/physics_test_motion_result3d.hpp"
#include "godot_cpp/variant/rid.hpp"

namespace godot {

    /**
     * @brief Godot PhysicsServer3D implementation of INetPhysics for kinematic motion tests, raycasts, and shape casts.
     */
    class GodotPhysicsBridge : public networld::INetPhysics {
        struct BodyEntry {
            RID body_rid;
            RID shape_rid;
        };

        RID space_rid_;
        uint64_t next_handle_ = 1;
        std::unordered_map<uint64_t, BodyEntry> bodies_;

        Ref<PhysicsTestMotionParameters3D> motion_params_;
        Ref<PhysicsTestMotionResult3D> motion_result_;
        Ref<PhysicsRayQueryParameters3D> ray_params_;
        Ref<PhysicsShapeQueryParameters3D> shape_params_;

        static Vector3 to_godot(const networld::Vec3& v) { return {v.x, v.y, v.z}; }
        static Quaternion to_godot(const networld::Quat& q) { return Quaternion(q.x, q.y, q.z, q.w).normalized(); }
        static networld::Vec3 to_net(const Vector3& v) { return {v.x, v.y, v.z}; }

        static RID create_shape_rid(const networld::PhysicsShapeDesc& desc);

    public:
        GodotPhysicsBridge();
        ~GodotPhysicsBridge() override;

        /**
         * @brief Binds the bridge and all tracked bodies to a Godot 3D physics space RID.
         * @param space_rid Valid World3D space RID, or an invalid RID to detach.
         */
        void set_space(const RID& space_rid);
        /** @brief Returns the currently bound Godot 3D physics space RID. */
        [[nodiscard]] RID get_space() const {return space_rid_;}

        uint64_t create_body(const networld::PhysicsShapeDesc &shape, uint32_t collision_layer, uint32_t collision_mask) override;

        void destroy_body(uint64_t body_handle) override;

        bool test_motion(uint64_t body_handle, const networld::Vec3 &from_pos, const networld::Quat &from_rot, const networld::Vec3 &motion, networld::MotionResult &out_result, float margin) override;

        bool raycast(const networld::Vec3 &from, const networld::Vec3 &to, uint32_t collision_mask, networld::RaycastHit &hit) override;

        bool shapecast(const networld::PhysicsShapeDesc &shape, const networld::Vec3 &from_pos, const networld::Quat &from_rot, const networld::Vec3 &motion, uint32_t collision_mask, networld::MotionResult &out_result, float margin) override;
    };

} // godot

#endif //NETWORLD_GODOTPHYSICSBRIDGE_H
