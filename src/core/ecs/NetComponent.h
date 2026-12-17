//
// Created by leoul on 2026-11-09.
//

#ifndef NETWORLD_NETCOMPONENT_H
#define NETWORLD_NETCOMPONENT_H

#pragma once
#include <array>
#include <cstring>
#include <span>
#include <type_traits>
#include <cmath>
#include <optional>
#include <string>
#include "net/INetTransport.h"

namespace networld {

    class NetWorldCore;
    class INetPhysics;
    /**
     * @brief Engine-agnostic 3D vector decoupled from host engine math types (e.g., Godot's Vector3).
     */
    struct Vec3 {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;

        Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
        Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
        Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
        Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }

        Vec3() = default;

        Vec3(float i, float i1, float i2) : x(i), y(i1), z(i2) {}

        /** @brief Computes the dot product with another vector. */
        float dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
        /** @brief Returns the squared Euclidean length of the vector. */
        float length_squared() const { return x * x + y * y + z * z; }
        /** @brief Returns the Euclidean length of the vector. */
        float length() const { return std::sqrt(length_squared()); }
        /** @brief Returns a unit-length copy of this vector, or the zero vector if length is near zero. */
        [[nodiscard]] Vec3 normalized() const {
            float len = length();
            if (len <= 1e-6f) return {};
            return {x / len, y / len, z / len};
        }

        /**
         * @brief Linearly interpolates between two vectors.
         * @param a Start vector.
         * @param b End vector.
         * @param t Interpolation factor in [0, 1].
         * @return Interpolated vector.
         */
        static Vec3 lerp(const Vec3& a, const Vec3& b, float t) {
            return a + (b - a) * t;
        }
    };

    /**
     * @brief Engine-agnostic unit quaternion representing a 3D orientation.
     */
    struct Quat {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        float w = 1.0f;

        Quat() = default;
        Quat(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}

        /** @brief Returns a normalized copy of this quaternion, or identity if length is zero. */
        [[nodiscard]] Quat normalized() const {
            float len = std::sqrt(x * x + y * y + z * z + w * w);
            if (len <= 0.0f) return {};
            return {x / len, y / len, z / len, w / len};
        }

        /** @brief Creates a rotation quaternion around the Y axis (yaw) in radians. */
        static Quat from_yaw(float radians) {
            float half = radians * 0.5f;
            return {0.0f, std::sin(half), 0.0f, std::cos(half)};
        }

        /** @brief Creates a rotation quaternion around the X axis (pitch) in radians. */
        static Quat from_pitch(float radians) {
            float half = radians * 0.5f;
            return {std::sin(half), 0.0f, 0.0f, std::cos(half)};
        }

        /** @brief Creates a rotation quaternion around the Z axis (roll) in radians. */
        static Quat from_roll(float radians) {
            float half = radians * 0.5f;
            return {0.0f, 0.0f, std::sin(half), std::cos(half)};
        }

        /**
         * @brief Performs normalized linear interpolation (nlerp) along the shortest arc between two quaternions.
         * @param a Start rotation.
         * @param b End rotation.
         * @param t Interpolation factor in [0, 1].
         * @return Normalized interpolated quaternion.
         */
        static Quat nlerp(const Quat& a, const Quat& b, float t) {
            float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
            Quat target = dot < 0.0f ? Quat{-b.x, -b.y, -b.z, -b.w} : b;
            Quat res {
                a.x + (target.x - a.x) * t,
                a.y + (target.y - a.y) * t,
                a.z + (target.z - a.z) * t,
                a.w + (target.w - a.w) * t
            };
            return res.normalized();
        }
    };

    // POD simulation components (SoA-serializable via std::memcpy)
    /** @brief World-space 3D position component. */
    struct Position3D { Vec3 value; };
    /** @brief World-space 3D rotation component. */
    struct Rotation3D { Quat value; };
    /** @brief Linear 3D velocity component. */
    struct Velocity3D { Vec3 value; };
    /** @brief Constant gravity acceleration vector applied to an entity. */
    struct Gravity    { Vec3 force; };
    /** @brief Replicated entity archetype identifier. */
    struct NetType { uint32_t type_id = 0; };
    /** @brief Network peer ID that owns/controls this entity. */
    struct NetOwnership { uint32_t owner_peer_id = PEER_NONE; };
    /** @brief Authoritative server-assigned entity ID (client-side mapping). */
    struct NetEntityID { uint64_t server_id = 0; };

    // ECS tag components
    /** @brief Tag marking an entity for network replication. */
    struct Networked {};
    /** @brief Tag marking a client entity controlled with local prediction and reconciliation. */
    struct LocalPredicted {};

    /**
     * @brief Stores an opaque host-engine handle (e.g., Godot ObjectID) instead of a raw node pointer.
     */
    struct ExternalView {
        uint64_t host_handle = 0;
    };

    /**
     * @brief Visual transform update emitted at the end of a visual step for the host engine.
     */
    struct ViewSyncEntry {
        uint64_t entity_id = 0;
        uint64_t host_handle = 0;
        Vec3 position;
        Quat rotation;
    };

    /**
     * @brief Event payload describing a newly spawned networked entity for host-side view instantiation.
     */
    struct EntitySpawnEntry {
        uint32_t type_id = 0;
        uint32_t owner_peer_id = 0;
        uint64_t entity_id = 0;
        Vec3 position;
        bool is_local = false;
        Quat rotation;
    };

    /**
     * @brief Client-side interpolation state for smoothing remote entity transforms between snapshots.
     */
    struct InterpolationState {
        // Position
        Vec3 prev_pos;
        Vec3 target_pos;
        Vec3 visual_pos;
        // Rotation
        Quat prev_rot;
        Quat target_rot;
        Quat visual_rot;
        
        float elapsed = 0.0f;
        float duration = 0.05f;
    };

    /**
     * @brief Parameters used to spawn a local or networked entity.
     */
    struct SpawnParams {
        uint32_t type_id = 0;
        uint32_t owner_peer_id = 0;
        Vec3 position;
        Quat rotation;
        bool predicted = false;
        uint64_t host_handle = 0;
        std::string debug_name;
    };

    /**
     * @brief Event payload emitted when a peer connects to the session.
     */
    struct PeerEvent {
        uint32_t peer_id = 0;
        bool is_local = false;
    };

    /**
     * @brief Component associating an ECS entity with a backend physics body handle.
     */
    struct PhysicsBody {
        uint64_t handle = 0;
    };

    /**
     * @brief Execution context passed to entity simulation callbacks during fixed ticks and replays.
     */
    struct SimContext {
        NetWorldCore& core;
        INetPhysics& physics;
        float dt = 0.0f;
        uint64_t input_seq = 0;
        bool is_replay = false;
    };

    /**
     * @brief Fixed-capacity opaque byte buffer carrying a trivially copyable player input struct.
     */
    struct InputPayload {
        static constexpr size_t MAX_SIZE = 64; ///< Maximum input payload size in bytes.
        uint8_t size = 0;
        std::array<uint8_t, MAX_SIZE> data{};

        /**
         * @brief Packs a trivially copyable input struct into an InputPayload.
         * @tparam T Trivially copyable input type with sizeof(T) <= MAX_SIZE.
         * @param value Input structure to serialize.
         * @return Populated InputPayload.
         */
        template <typename T>
        static InputPayload from(const T& value) {
            static_assert(std::is_trivially_copyable_v<T>);
            static_assert(sizeof(T) <= MAX_SIZE);

            InputPayload payload;
            payload.size = static_cast<uint8_t>(sizeof(T));
            std::memcpy(payload.data.data(), &value, payload.size);
            return payload;
        }

        // TODO: Consider using C++20 `requires` constraints instead of static_assert.
        /**
         * @brief Unpacks the payload into a trivially copyable input struct.
         * @tparam T Expected input type with sizeof(T) <= MAX_SIZE.
         * @param[out] value Destination struct populated on success.
         * @return True if payload size matches sizeof(T), false otherwise.
         */
        template <typename T>
        bool read_as(T& value) const{
            static_assert(std::is_trivially_copyable_v<T>);
            static_assert(sizeof(T) <= MAX_SIZE);

            if (size != sizeof(T)) return false;

            std::memcpy(&value, data.data(), sizeof(T));
            return true;
        }

        /** @brief Returns a read-only view of the active payload bytes. */
        [[nodiscard]] std::span<const uint8_t> bytes() const {
            return {data.data(), size};
        }

        /**
         * @brief Constructs an InputPayload from a raw byte span.
         * @param raw Source bytes (must not exceed MAX_SIZE).
         * @return Populated InputPayload, or std::nullopt if raw.size() > MAX_SIZE.
         */
        static std::optional<InputPayload> from_bytes(std::span<const uint8_t> raw) {
            if (raw.size() > MAX_SIZE ) return std::nullopt;
            InputPayload payload;
            payload.size = static_cast<uint8_t>(raw.size());
            if (!raw.empty()) std::memcpy(payload.data.data(), raw.data(), payload.size);
            return payload;
        }

        /** @brief Returns true if no input bytes are stored. */
        [[nodiscard]] bool empty() const { return size == 0; }
    };
} // namespace networld

#endif //NETWORLD_NETCOMPONENT_H
