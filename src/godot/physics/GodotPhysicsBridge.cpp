//
// Created by leoul on 2026-12-01.
//

#include "GodotPhysicsBridge.h"
#include <ranges>

#include "godot_cpp/classes/physics_direct_space_state3d.hpp"
#include "godot_cpp/classes/physics_server3d.hpp"

template <class... Ts>
struct overloaded : Ts... { using Ts::operator()...; };
template <class... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

namespace godot {
    RID GodotPhysicsBridge::create_shape_rid(const networld::PhysicsShapeDesc &desc) {
        PhysicsServer3D* ps = PhysicsServer3D::get_singleton();
        if (!ps) return {};

        return std::visit(overloaded{
            [&](const networld::BoxShape& box) -> RID {
                RID shape = ps->box_shape_create();
                ps->shape_set_data(shape, to_godot(box.half_extents));
                return shape;
            },
            [&](const networld::SphereShape& sphere) -> RID {
                RID shape = ps->sphere_shape_create();
                ps->shape_set_data(shape, sphere.radius);
                return shape;
            },
            [&](const networld::CapsuleShape& capsule) -> RID {
                RID shape = ps->capsule_shape_create();
                Dictionary data;
                data["radius"] = capsule.radius;
                data["height"] = capsule.height;
                ps->shape_set_data(shape, data);
                return shape;
            }
        }, desc);
    }

    uint64_t GodotPhysicsBridge::create_body(const networld::PhysicsShapeDesc &shape, uint32_t collision_layer,
        uint32_t collision_mask) {
        PhysicsServer3D* ps = PhysicsServer3D::get_singleton();
        if (!ps) return 0;

        RID shape_rid = create_shape_rid(shape);
        if (!shape_rid.is_valid()) return 0;

        RID body_rid = ps->body_create();
        ps->body_set_mode(body_rid, PhysicsServer3D::BODY_MODE_KINEMATIC);
        ps->body_set_collision_layer(body_rid, collision_layer);
        ps->body_set_collision_mask(body_rid, collision_mask);
        ps->body_add_shape(body_rid, shape_rid);
        if (space_rid_.is_valid()) {
            ps->body_set_space(body_rid, space_rid_);
        }

        uint64_t handle = next_handle_++;
        bodies_[handle] = BodyEntry{body_rid, shape_rid};
        return handle;
    }

    void GodotPhysicsBridge::destroy_body(uint64_t body_handle) {
        auto it = bodies_.find(body_handle);
        if (it == bodies_.end()) return;

        if (PhysicsServer3D* ps = PhysicsServer3D::get_singleton()) {
            if (it->second.body_rid.is_valid()) ps->free_rid(it->second.body_rid);
            if (it->second.shape_rid.is_valid()) ps->free_rid(it->second.shape_rid);
        }
        bodies_.erase(it);
    }

    bool GodotPhysicsBridge::test_motion(uint64_t body_handle, const networld::Vec3 &from_pos,
                                         const networld::Quat &from_rot, const networld::Vec3 &motion, networld::MotionResult &out_result,
                                         float margin) {
        out_result = networld::MotionResult{};
        out_result.travel = motion;

        PhysicsServer3D* ps = PhysicsServer3D::get_singleton();
        auto it = bodies_.find(body_handle);
        if (!ps || !space_rid_.is_valid() || it == bodies_.end()) return false;

        motion_params_->set_from(Transform3D(Basis(to_godot(from_rot)), to_godot(from_pos)));
        motion_params_->set_motion(to_godot(motion));
        motion_params_->set_margin(margin);
        motion_params_->set_max_collisions(1);

        bool collided = ps->body_test_motion(it->second.body_rid, motion_params_, motion_result_);
        out_result.collided = collided;
        out_result.travel = to_net(motion_result_->get_travel());
        out_result.remainder = to_net(motion_result_->get_remainder());
        out_result.safe_fraction = motion_result_->get_collision_safe_fraction();

        if (collided && motion_result_->get_collision_count() > 0) {
            out_result.collision_point = to_net(motion_result_->get_collision_point(0));
            out_result.collision_normal = to_net(motion_result_->get_collision_normal(0));
            out_result.depth = motion_result_->get_collision_depth(0);
        }
        return collided;
    }

    bool GodotPhysicsBridge::raycast(const networld::Vec3 &from, const networld::Vec3 &to, uint32_t collision_mask,
        networld::RaycastHit &hit) {
        hit = networld::RaycastHit{};

        PhysicsServer3D* ps = PhysicsServer3D::get_singleton();
        if (!ps || !space_rid_.is_valid()) return false;

        PhysicsDirectSpaceState3D* space = ps->space_get_direct_state(space_rid_);
        if (!space) return false;

        ray_params_->set_from(to_godot(from));
        ray_params_->set_to(to_godot(to));
        ray_params_->set_collision_mask(collision_mask);
        Dictionary data = space->intersect_ray(ray_params_);

        if (data.is_empty()) return false;

        hit.collider_id = data["collider_id"];
        hit.normal = to_net(data["normal"]);
        hit.point =  to_net(data["position"]);
        hit.hit = true;

        return true;
    }

    bool GodotPhysicsBridge::shapecast(const networld::PhysicsShapeDesc &shape, const networld::Vec3 &from_pos,
        const networld::Quat &from_rot, const networld::Vec3 &motion, uint32_t collision_mask,
        networld::MotionResult &out_result, float margin) {
        out_result = networld::MotionResult{};
        out_result.travel = motion;

        PhysicsServer3D* ps = PhysicsServer3D::get_singleton();
        if (!ps || !space_rid_.is_valid()) return false;

        PhysicsDirectSpaceState3D* space = ps->space_get_direct_state(space_rid_);
        if (!space) return false;

        RID temp_shape_rid = create_shape_rid(shape);
        if (!temp_shape_rid.is_valid()) return false;

        shape_params_->set_shape_rid(temp_shape_rid);
        shape_params_->set_transform(Transform3D(Basis(to_godot(from_rot)),to_godot(from_pos)));
        shape_params_->set_motion(to_godot(motion));
        shape_params_->set_margin(margin);
        shape_params_->set_collision_mask(collision_mask);

        PackedFloat32Array result = space->cast_motion(shape_params_);
        if (result.size() < 2 || result[0] >= 1.0f) {
            out_result.collided = false;
            out_result.travel = motion;
            out_result.remainder = networld::Vec3{};
            out_result.safe_fraction = 1.0f;
            ps->free_rid(temp_shape_rid);
            return false;
        }

        if (result[0] < 1.0f) {
            out_result.collided = true;
            out_result.safe_fraction = result[0];
            out_result.travel = motion * result[0];
            out_result.remainder = motion * (1.0f - result[0]);

            shape_params_->set_transform(
                Transform3D(
                    Basis(
                        to_godot(from_rot)),to_godot(from_pos) + to_godot(motion) * result[1]
                    )
                );
            shape_params_->set_motion(Vector3(0,0,0));
            Dictionary rest = space->get_rest_info(shape_params_);
            if (!rest.is_empty()) {
                out_result.collision_point = to_net(rest["point"]);
                out_result.collision_normal = to_net(rest["normal"]);
            }
        }

        ps->free_rid(temp_shape_rid);
        return true;
    }

    GodotPhysicsBridge::GodotPhysicsBridge() {
        motion_params_.instantiate();
        motion_result_.instantiate();
        ray_params_.instantiate();
        shape_params_.instantiate();
    }

    GodotPhysicsBridge::~GodotPhysicsBridge() {
        PhysicsServer3D* ps = PhysicsServer3D::get_singleton();
        if (ps == nullptr) return;
        for (const auto &body_entry: bodies_ | std::views::values) {
            if (body_entry.body_rid.is_valid()) ps->free_rid(body_entry.body_rid);
            if (body_entry.shape_rid.is_valid()) ps->free_rid(body_entry.shape_rid);
        }
    }

    void GodotPhysicsBridge::set_space(const RID &space_rid) {
        space_rid_ = space_rid;

        PhysicsServer3D* ps = PhysicsServer3D::get_singleton();
        if (ps == nullptr) return;

        for (const auto &body_entry: bodies_ | std::views::values) {
            if (body_entry.body_rid.is_valid()) ps->body_set_space(body_entry.body_rid, space_rid_);
        }
    }
} // godot