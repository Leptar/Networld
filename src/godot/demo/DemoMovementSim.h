//
// Created by leoul on 2026-11-25.
//

#ifndef NETWORLD_DEMOMOVEMENTSIM_H
#define NETWORLD_DEMOMOVEMENTSIM_H
#include <algorithm>
#include <cmath>

#include "flecs.h"
#include "ecs/NetComponent.h"
#include "physics/INetPhysics.h"

namespace networld {

    /** @brief Trivially copyable demo movement input payload (2D horizontal direction + jump flag). */
    struct DemoMoveInput {
        float dir_x = 0.0f;
        float dir_z = 0.0f;
        uint8_t jump = 0;
    };

    inline constexpr float PLAYER_MOVE_SPEED = 5.0f;    ///< Horizontal movement speed in m/s.
    inline constexpr float PLAYER_TURN_SPEED = 12.0f;   ///< Yaw interpolation responsiveness.
    inline constexpr float PLAYER_GRAVITY = 9.8f;       ///< Downward gravity acceleration in m/s^2.
    inline constexpr float PLAYER_JUMP_SPEED = 5.0f;    ///< Initial upward jump velocity in m/s.
    inline constexpr float FLOOR_NORMAL_Y = 0.7f;       ///< Minimum collision normal Y component considered walkable floor.
    inline constexpr int MAX_SLIDE_ITERATIONS = 4;      ///< Maximum move-and-slide collision iterations per tick.

    /**
     * @brief Demo entity simulation callback performing kinematic move-and-slide with gravity and jumping.
     * @param e Flecs entity being simulated.
     * @param input Sequenced player input payload containing a DemoMoveInput.
     * @param sim Execution context providing timestep and physics backend access.
     */
    inline void simulate_demo_player (flecs::entity e, const InputPayload& input, const SimContext& sim) {
        DemoMoveInput move{};
        if (!input.read_as(move)) return;

        // PhysicsBody
        const auto* body = e.try_get<PhysicsBody>();
        uint64_t body_handle = (body && body->handle != 0) ? body->handle
            : sim.physics.create_body(BoxShape{{0.5f, 0.5f, 0.5f}});
        if (!body || body->handle == 0) {
            e.set<PhysicsBody>({body_handle});
        }

        auto* pos = e.try_get_mut<Position3D>();
        auto* rot = e.try_get_mut<Rotation3D>();
        auto* vel = e.try_get_mut<Velocity3D>();
        if (!pos || !rot || !vel) return;



        // Horizontal velocity & yaw rotation
        Vec3 dir{};
        if (std::isfinite(move.dir_x) && std::isfinite(move.dir_z)) {
            float norm = std::sqrt(move.dir_x * move.dir_x + move.dir_z * move.dir_z);
            if (norm > 0.001f) {
                dir.x = (norm > 1.0f) ? (move.dir_x / norm) : move.dir_x;
                dir.z = (norm > 1.0f) ? (move.dir_z / norm) : move.dir_z;
                float yaw = std::atan2(dir.x, dir.z);
                float rot_t = std::min(1.0f, PLAYER_TURN_SPEED * sim.dt);
                rot->value = Quat::nlerp(rot->value, Quat::from_yaw(yaw), rot_t);
            }
        }
        vel->value.x = dir.x * PLAYER_MOVE_SPEED;
        vel->value.z = dir.z * PLAYER_MOVE_SPEED;

        // Apply gravity
        vel->value.y -= PLAYER_GRAVITY * sim.dt;

        Vec3 remaining = vel->value * sim.dt;
        bool on_floor = false;
        for (int i = 0; i < MAX_SLIDE_ITERATIONS; ++i) {
            if (remaining.length_squared() < 1e-8f) break;

            MotionResult res{};
            if (!sim.physics.test_motion(body_handle, pos->value, rot->value, remaining, res)) {
                pos->value += remaining;
                break;
            }

            pos->value += res.travel;
            if (res.collision_normal.y >= FLOOR_NORMAL_Y) {
                on_floor = true;
            }

            float vn = vel->value.dot(res.collision_normal);
            if (vn < 0.0f) {
                vel->value = vel->value - res.collision_normal * vn;
            }

            float rn = res.remainder.dot(res.collision_normal);
            remaining = res.remainder - res.collision_normal * rn;
        }

        // Jump when grounded
        if (move.jump != 0 && on_floor) {
            vel->value.y = PLAYER_JUMP_SPEED;
        }
        // simulate_player_step(pos->value, rot->value, Vec3{move.dir_x, 0.0f, move.dir_z}, sim.dt);
    }

} // networld


#endif // NETWORLD_DEMOMOVEMENTSIM_H
