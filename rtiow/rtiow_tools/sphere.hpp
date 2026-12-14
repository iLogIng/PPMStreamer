#pragma once

#include "interval.hpp"
#include "ray.hpp"
#include "hittable.hpp"

namespace rtiow
{

class Sphere : public Hittable {
public:
    Sphere(const pnmstream::vec3& center, double radius) : center_(center), radius_(std::fmax(0,radius)) {}

    bool hit(const Ray& r, const Interval& ray_t, HitRecord& rec) const override {
        vec3 oc = center_ - r.origin();
        auto a = r.direction().length_squared();
        auto h = dot(r.direction(), oc);
        auto c = oc.length_squared() - radius_*radius_;

        auto discriminant = h*h - a*c;
        if (discriminant < 0.f) {
            return false;
        }

        auto sqrtd = std::sqrt(discriminant);

        // 找到可接受范围内最近的根
        auto inv_a = 1.f / a;
        auto root = (h - sqrtd) * inv_a;
        if (!ray_t.surrounds(root)) {
            root = (h + sqrtd) * inv_a;
            if (!ray_t.contains(root)) {
                return false;
            }
        }

        rec.t = root;
        rec.p = r.at(rec.t);
        pnmstream::vec3 outward_face = ((rec.p - center_) / radius_).normalize();
        rec.set_face_normal(r, outward_face);

        return true;
    }

    pnmstream::vec3 center() const { return center_; }

    double radius() const { return radius_; }

private:
    pnmstream::vec3 center_;
    double radius_;
}; // class sphere

} // namespace rtiow
