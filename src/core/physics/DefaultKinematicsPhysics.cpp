//
// Created by leoul on 2026-12-01.
//

#include "DefaultKinematicsPhysics.h"

namespace networld {
    uint64_t DefaultKinematicsPhysics::create_body(const PhysicsShapeDesc &shape, uint32_t collision_layer,
        uint32_t collision_mask) {
        return next_handle_++;
    }

    void DefaultKinematicsPhysics::destroy_body(uint64_t body_handle) {}

    bool DefaultKinematicsPhysics::test_motion(uint64_t body_handle, const Vec3 &from_pos, const Quat &from_rot,
        const Vec3 &motion, MotionResult &out_result, float margin) {
        out_result = MotionResult();
        out_result.collided = false;
        out_result.travel = motion;
        out_result.remainder = Vec3{};
        out_result.safe_fraction = 1.0f;
        return false;
    }

    bool DefaultKinematicsPhysics::raycast(const Vec3 &from, const Vec3 &to, uint32_t collision_mask, RaycastHit &hit) {
        hit = RaycastHit{};
        return false;
    }

    bool DefaultKinematicsPhysics::shapecast(const PhysicsShapeDesc &shape, const Vec3 &from_pos, const Quat &from_rot,
        const Vec3 &motion, uint32_t collision_mask, MotionResult &out_result, float margin) {
        out_result = MotionResult();
        out_result.collided = false;
        out_result.travel = motion;
        out_result.remainder = Vec3{};
        out_result.safe_fraction = 1.0f;
        return false;
    }
} // networld