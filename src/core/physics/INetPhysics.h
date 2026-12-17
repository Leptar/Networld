//
// Created by leoul on 2026-12-01.
//

#ifndef NETWORLD_INETPHYSICS_H
#define NETWORLD_INETPHYSICS_H

#include <cstdint>
#include <variant>
#include "ecs/NetComponent.h"

namespace networld {

    /** @brief Axis-aligned box collision shape defined by its half-extents. */
    struct BoxShape { Vec3 half_extents{0.5f, 0.5f, 0.5f}; };
    /** @brief Sphere collision shape defined by its radius. */
    struct SphereShape { float radius = 0.5f; };
    /** @brief Capsule collision shape defined by its radius and total height. */
    struct CapsuleShape { float radius = 0.5f; float height = 2.0f; };

    /** @brief Variant holding any supported collision shape descriptor. */
    using PhysicsShapeDesc = std::variant<BoxShape, SphereShape, CapsuleShape>;

    /**
     * @brief Result of a swept motion test or shape cast query.
     */
    struct MotionResult {
        bool collided = false;
        Vec3 travel{};
        Vec3 remainder{};
        Vec3 collision_point{};
        Vec3 collision_normal{};
        float safe_fraction = 1.0f;
        float depth = 0.0f;
    };

    /**
     * @brief Result of a world-space raycast query.
     */
    struct RaycastHit {
        bool hit = false;
        Vec3 point{};
        Vec3 normal{};
        uint64_t collider_id = 0;
    };

    /**
     * @brief Abstract physics backend interface decoupling simulation queries from the host engine.
     */
    class INetPhysics {
        public:
        virtual ~INetPhysics() = default;

        /**
         * @brief Creates a kinematic collision body in the physics world.
         * @param shape Collision shape descriptor.
         * @param collision_layer Bitmask of collision layers this body belongs to.
         * @param collision_mask Bitmask of collision layers this body collides against.
         * @return Opaque non-zero handle identifying the created body, or 0 on failure.
         */
        virtual uint64_t create_body(
            const PhysicsShapeDesc& shape, uint32_t collision_layer = 0, uint32_t collision_mask = 0xFFFFFFFFu) = 0;

        /**
         * @brief Destroys a previously created physics body.
         * @param body_handle Handle returned by create_body().
         */
        virtual void destroy_body(uint64_t body_handle) = 0;

        /**
         * @brief Sweeps a body along a motion vector and reports the first collision encountered.
         * @param body_handle Handle of the body to test.
         * @param from_pos Starting world-space position.
         * @param from_rot Starting world-space orientation.
         * @param motion Desired displacement vector.
         * @param[out] out_result Populated with travel, remainder, and collision contact details.
         * @param margin Recovery/collision margin in meters.
         * @return True if a collision occurred, false otherwise.
         */
        virtual bool test_motion(
            uint64_t body_handle,
            const Vec3& from_pos,
            const Quat& from_rot,
            const Vec3& motion,
            MotionResult& out_result,
            float margin = 0.001f) = 0;

        /**
         * @brief Casts a ray between two world-space points.
         * @param from Ray origin.
         * @param to Ray destination.
         * @param collision_mask Bitmask filtering which collision layers can be hit.
         * @param[out] hit Populated with impact point, normal, and collider ID on hit.
         * @return True if the ray hit a collider, false otherwise.
         */
        virtual bool raycast(const Vec3& from, const Vec3& to, uint32_t collision_mask, RaycastHit& hit) = 0;

        /**
         * @brief Sweeps an arbitrary collision shape along a motion vector without requiring a persistent body.
         * @param shape Collision shape descriptor to sweep.
         * @param from_pos Starting world-space position.
         * @param from_rot Starting world-space orientation.
         * @param motion Desired displacement vector.
         * @param collision_mask Bitmask filtering which collision layers can be hit.
         * @param[out] out_result Populated with travel, remainder, and collision details.
         * @param margin Collision margin in meters.
         * @return True if a collision occurred, false otherwise.
         */
        virtual bool shapecast(
            const PhysicsShapeDesc& shape,
            const Vec3& from_pos,
            const Quat& from_rot,
            const Vec3& motion,
            uint32_t collision_mask,
            MotionResult& out_result,
            float margin = 0.001f) = 0;
    };
} // namespace networld

#endif //NETWORLD_INETPHYSICS_H
