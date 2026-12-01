//
// Created by leoul on 2026-12-01.
//

#ifndef NETWORLD_INETPHYSICS_H
#define NETWORLD_INETPHYSICS_H

#include <cstdint>
#include "../ecs/NetComponent.h"

namespace networld {

    enum class PhysicsShapeType : uint8_t {
        SPHERE = 0,
        BOX = 1,
        CAPSULE = 2
    };

    struct PhysicsShapeDesc {
        PhysicsShapeType type = PhysicsShapeType::BOX;
        // TODO : est ce qu'on peut pas les separer d'une maniere ou d'une autre pour ajouter ou retirer certain element du struct ?
        Vec3 half_extents{0.5f, 0.5f, 0.5f}; // pour box
        float radius = 0.5f; // pour sphere et capsule
        float height = 2.0f; // pour capsule
    };

    struct MotionResult {
        bool collided = false;
        Vec3 travel{};
        Vec3 remainder{};
        Vec3 collision_point{};
        Vec3 collision_normal{};
        float safe_fraction = 1.0f;
        float depth = 0.0f;
    };

    struct RaycastHit {
        bool hit = false;
        Vec3 point{};
        Vec3 normal{};
        uint64_t collider_id = 0;
    };

    class INetPhysics {
        public:
        virtual ~INetPhysics() = default;

        /**
         * create the body in the networld physics
         * @param shape form of shape to create
         * @param collision_layer layer where it needs to collide
         * @param collision_mask mask to filter collision
         * @return body_handle : id return by the world after created
         */
        virtual uint64_t create_body(
            const PhysicsShapeDesc& shape, uint32_t collision_layer = 0, uint32_t collision_mask = 0xFFFFFFFFu) = 0;

        /**
         * destroy the body(body_handle) in the networld physics
         * @param body_handle body's id to destroy
         */
        virtual void destroyBody(uint64_t body_handle) = 0;

        virtual bool test_motion(
            uint64_t body_handle,
            const Vec3& from_pos,
            const Quat& from_rot,
            const Vec3& motion,
            MotionResult& out_result,
            float margin = 0.001f) = 0;

        virtual bool raycast(const Vec3& from, const Vec3& to, uint32_t collision_mask, RaycastHit& hit) = 0;

        virtual bool shapecast(
            const PhysicsShapeDesc& shape,
            const Vec3& from_pos,
            const Quat& from_rot,
            const Vec3& motion,
            uint32_t collision_mask,
            MotionResult& out_result,
            float margin = 0.001f) = 0;
    };
}

#endif //NETWORLD_INETPHYSICS_H
