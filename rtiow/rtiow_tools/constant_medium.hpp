#pragma once

#include "hittable.hpp"
#include "material.hpp"
#include "pnmstream/pixel/ColorConvert.hpp"
#include "texture.hpp"

namespace rtiow
{

class ConstantMedium : public Hittable
{
public:
    ConstantMedium(const std::shared_ptr<Hittable>& boundary, double density, const std::shared_ptr<Texture>& tex)
      : boundary(boundary), neg_inv_density(-1/density)
      , phase_function(make_shared<Isotropic>(tex))
    {}

    ConstantMedium(const std::shared_ptr<Hittable>& boundary, double density, const pnmstream::color3f& albedo)
      : boundary(boundary), neg_inv_density(-1/density)
      , phase_function(std::make_shared<Isotropic>(albedo))
    {}

    bool hit(const Ray& r, const Interval& ray_t, HitRecord& rec) const override {
        HitRecord rec1, rec2;

        if (!boundary->hit(r, Interval::universe, rec1))
            return false;

        if (!boundary->hit(r, Interval(rec1.t+0.0001, pnmstream::INF<double>), rec2))
            return false;

        if (rec1.t < ray_t.min) rec1.t = ray_t.min;
        if (rec2.t > ray_t.max) rec2.t = ray_t.max;

        if (rec1.t >= rec2.t)
            return false;

        if (rec1.t < 0)
            rec1.t = 0;

        auto ray_length = r.direction().length();
        auto distance_inside_boundary = (rec2.t - rec1.t) * ray_length;
        auto hit_distance = neg_inv_density * std::log(random_double());

        if (hit_distance > distance_inside_boundary)
            return false;

        rec.t = rec1.t + hit_distance / ray_length;
        rec.p = r.at(rec.t);

        rec.normal = vec3(1,0,0);  // arbitrary
        rec.front_face = true;     // also arbitrary
        rec.material = phase_function;

        return true;
    }

    Aabb boundingBox() const override { return boundary->boundingBox(); }

private:
    std::shared_ptr<Hittable> boundary;
    std::shared_ptr<Material> phase_function;
    double neg_inv_density;
};

} // namespace rtiow
