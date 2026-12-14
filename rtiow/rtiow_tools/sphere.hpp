#pragma once

#include "interval.hpp"
#include "material.hpp"
#include "ray.hpp"
#include "hittable.hpp"
#include <memory>

namespace rtiow
{

class Sphere : public Hittable {
public:
    Sphere(const pnmstream::vec3& center, double radius, std::shared_ptr<Material> material)
        : center_(center)
        , radius_(std::fmax(0,radius))
        , material_(material)
    {
    }

    bool hit(const Ray& r, const Interval& ray_t, HitRecord& rec) const override {
        if (radius_ <= 0.0) {
            return false;
        }

        // Ray::direction() is already normalised, so a = D·D = 1 and the
        // quadratic reduces to t = h +/- sqrt(h*h - c).
        const vec3 dir = r.direction();
        const vec3 oc = center_ - r.origin();

        const auto h = dot(dir, oc);
        const auto c = oc.length_squared() - radius_ * radius_;
        const auto discriminant = h * h - c;
        if (discriminant < 0.0) {
            return false;
        }

        // 找到可接受范围内最近的根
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
        rec.normal = (rec.p - center_) / radius_;   // already unit length
        rec.set_face_normal(r, rec.normal);
        rec.material = material_;

        return true;
    }

    pnmstream::vec3 center() const { return center_; }

    double radius() const { return radius_; }

private:
    pnmstream::vec3 center_;
    double radius_;
    std::shared_ptr<Material> material_;
}; // class sphere

} // namespace rtiow
