//
// Created by leoul on 2026-12-01.
//

#ifndef NETWORLD_DEFAULTKINEMATICSPHYSICS_H
#define NETWORLD_DEFAULTKINEMATICSPHYSICS_H
#include "INetPhysics.h"

namespace networld {
    /**
     * @brief No-op fallback physics backend that never reports collisions and applies full unrestricted motion.
     *
     * Used by default in headless/pure-C++ environments until a real engine physics bridge is attached.
     */
    class DefaultKinematicsPhysics final : public INetPhysics {
        uint64_t next_handle_ = 1;
    public:
        uint64_t create_body(const PhysicsShapeDesc &shape, uint32_t collision_layer, uint32_t collision_mask) override;

        void destroy_body(uint64_t body_handle) override;

        bool test_motion(uint64_t body_handle, const Vec3 &from_pos, const Quat &from_rot, const Vec3 &motion,
            MotionResult &out_result, float margin) override;

        bool raycast(const Vec3 &from, const Vec3 &to, uint32_t collision_mask, RaycastHit &hit) override;

        bool shapecast(const PhysicsShapeDesc &shape, const Vec3 &from_pos, const Quat &from_rot, const Vec3 &motion,
            uint32_t collision_mask, MotionResult &out_result, float margin) override;
    };
} // networld

#endif //NETWORLD_DEFAULTKINEMATICSPHYSICS_H
