#pragma once

#include "hittable.hpp"
#include "aabb.hpp"
#include "pnmstream/math/Vec.hpp"

namespace rtiow
{

class Quad : public Hittable
{
public:
    Quad(const pnmstream::vec3& Q, const pnmstream::vec3& u, const pnmstream::vec3& v, std::shared_ptr<Material> mat)
      : Q_(Q), u_(u), v_(v), material_(mat)
    {
        auto n = pnmstream::cross(u_, v_);
        normal_ = n.normalize();
        D_ = pnmstream::dot(normal_, Q_);
        w_ = n / dot(n, n);

        setBoundingBox();
    }

    virtual ~Quad() = default;

    virtual void setBoundingBox() {
        // Compute the bounding box of all four vertices.
        auto bbox_diagonal1 = Aabb(Q_, Q_ + u_ + v_);
        auto bbox_diagonal2 = Aabb(Q_ + u_, Q_ + v_);
        bbox_ = Aabb(bbox_diagonal1, bbox_diagonal2);
    }

    Aabb boundingBox() const override { return bbox_; }

    bool hit(const Ray& r, const Interval& ray_t, HitRecord& rec) const override {
        auto denom = pnmstream::dot(normal_, r.direction());

        if (std::fabs(denom) < 1e-8) {
            return false;
        }

        auto t = (D_ - pnmstream::dot(normal_, r.origin())) / denom;
        if (!ray_t.contains(t)) {
            return false;
        }

        auto intersection = r.at(t);

        pnmstream::vec3 planar_hitpt_vec = intersection - Q_;
        auto alpha = dot(w_, cross(planar_hitpt_vec, v_));
        auto beta = dot(w_, cross(u_, planar_hitpt_vec));

        if (!is_interior(alpha, beta, rec)) {
            return false;
        }

        rec.t = t;
        rec.p = intersection;
        rec.material = material_;
        rec.set_face_normal(r, normal_);
        return true;
    }

    virtual bool is_interior(double a, double b, HitRecord& rec) const {
        Interval unit_interval = Interval(0, 1);
        // Given the hit point in plane coordinates, return false if it is outside the
        // primitive, otherwise set the hit record UV coordinates and return true.

        if (!unit_interval.contains(a) || !unit_interval.contains(b))
            return false;

        rec.u = a;
        rec.v = b;
        return true;
    }

private:
    pnmstream::vec3 Q_;
    vec3 u_;
    vec3 v_;
    vec3 w_;
    std::shared_ptr<Material> material_;
    Aabb bbox_;
    pnmstream::vec3 normal_;
    double D_;
}; // class Quad

} // namespace rtiow
