#pragma once

#include "interval.hpp"
#include "material.hpp"
#include "ray.hpp"
#include "hittable.hpp"
#include "aabb.hpp"
#include <memory>

namespace rtiow
{

class Sphere : public Hittable {
public:
    Sphere(const pnmstream::vec3& center1, const pnmstream::vec3& center2, double radius, const std::shared_ptr<Material>& material)
        : center_start_(center1)
        , center_vec_(center2 - center1)
        , radius_(std::fmax(0, radius))
        , material_(material)
    {
        auto rvec = vec3(radius);
        Aabb box1(center1 - rvec, center1 + rvec);
        Aabb box2(center2 - rvec, center2 + rvec);
        bbox_ = Aabb(box1, box2);
    }

    Sphere(const pnmstream::vec3& center, double radius, const std::shared_ptr<Material>& material)
        : center_start_(center)
        , center_vec_(0, 0, 0)
        , radius_(std::fmax(0, radius))
        , material_(material)
        , bbox_(center - vec3(radius), center + vec3(radius))
    { }

    bool hit(const Ray& r, const Interval& ray_t, HitRecord& rec) const override {
        if (radius_ <= 0.0) {
            return false;
        }

        const vec3 dir = r.direction();
        const vec3 current_center = center_at(r.time());
        const vec3 oc = current_center - r.origin();

        const auto h = dot(dir, oc);
        const auto c = oc.length_squared() - radius_ * radius_;
        const auto discriminant = h * h - c;
        if (discriminant < 0.0) {
            return false;
        }

        // 求交 找到可接受范围内最近的根
        const auto sqrtd = std::sqrt(discriminant);
        auto root = h - sqrtd;
        if (!ray_t.surrounds(root)) {
            root = h + sqrtd;
            if (!ray_t.contains(root)) {
                return false;
            }
        }

        rec.t = root;
        rec.p = r.at(root);
        // 外法线
        vec3 outward_normal = (rec.p - current_center) / radius_;
        rec.set_face_normal(r, outward_normal.normalize());
        getShpereUv(outward_normal, rec.u, rec.v);
        rec.material = material_;

        return true;
    }

    Aabb boundingBox() const override {
        return bbox_;
    }

    double pdf_value(const pnmstream::vec3& origin, const vec3& direction) const override {
        // This method only works for stationary spheres.

        HitRecord rec;
        if (!this->hit(Ray(origin, direction), Interval(0.001, pnmstream::INF<double>), rec))
            return 0;

        auto dist_squared = (center_start_[0] - origin).length_squared();
        auto cos_theta_max = std::sqrt(1 - radius_*radius_/dist_squared);
        auto solid_angle = 2*PI<double>*(1-cos_theta_max);

        return  1 / solid_angle;
    }

    vec3 random(const pnmstream::vec3& origin) const override {
        vec3 direction = center_start_[0] - origin;
        auto distance_squared = direction.length_squared();
        onb uvw(direction);
        return uvw.transform(random_to_sphere(radius_, distance_squared));
    }

    pnmstream::vec3 center() const { return center_start_; }

    double radius() const { return radius_; }

private:
    vec3 center_at(double time) const {
        return center_start_ + center_vec_ * time;
    }

    static void getShpereUv(const pnmstream::vec3& p, double& u, double& v) {
        // p: a given point on the sphere of radius one, centered at the origin.
        // u: returned value [0,1] of angle around the Y axis from X=-1.
        // v: returned value [0,1] of angle from Y=-1 to Y=+1.
        //     <1 0 0> yields <0.50 0.50>       <-1  0  0> yields <0.00 0.50>
        //     <0 1 0> yields <0.50 1.00>       < 0 -1  0> yields <0.50 0.00>
        //     <0 0 1> yields <0.25 0.50>       < 0  0 -1> yields <0.75 0.50>

        auto theta = std::acos(-p.y());
        auto phi = std::atan2(-p.z(), p.x()) + pnmstream::PI<double>;

        u = phi / (2 * pnmstream::PI<double>);
        v = theta / pnmstream::PI<double>;
    }

    static vec3 random_to_sphere(double radius, double distance_squared) {
        auto r1 = random_double();
        auto r2 = random_double();
        auto z = 1 + r2*(std::sqrt(1-radius*radius/distance_squared) - 1);

        auto phi = 2*PI<double>*r1;
        auto x = std::cos(phi) * std::sqrt(1-z*z);
        auto y = std::sin(phi) * std::sqrt(1-z*z);

        return vec3(x, y, z);
    }

    vec3 center_start_;
    vec3 center_vec_;
    double radius_;
    std::shared_ptr<Material> material_;
    Aabb bbox_;
}; // class sphere

} // namespace rtiow
