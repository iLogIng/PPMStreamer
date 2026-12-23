#pragma once

#include "pnmstream/math/Vec.hpp"
#include "interval.hpp"
#include "ray.hpp"
#include "aabb.hpp"
#include <memory>


namespace rtiow
{

class Material;

// 记录命中
class HitRecord
{
public:
    pnmstream::vec3 p;      // 命中时坐标
    pnmstream::vec3 normal; // 法向
    std::shared_ptr<Material> material; // 材质
    double t;               // 最小根
    double u;
    double v;
    bool front_face;        // 是否为迎光面

    // 设置迎光面
    void set_face_normal(const Ray& r, const pnmstream::vec3& outward_normal) {
        front_face = pnmstream::dot(r.direction(), outward_normal) < 0.f;
        normal = front_face ? outward_normal : -outward_normal;
    }
}; // class hit_record

// 可否相交
class Hittable
{
public:
    virtual ~Hittable() = default;

    virtual bool hit(const Ray& ray, const Interval& ray_t, HitRecord& hrecord) const = 0;
    
    virtual Aabb boundingBox() const = 0;

    virtual double pdf_value(const vec3& origin, const vec3& direction) const {
        return 0.0;
    }

    virtual vec3 random(const vec3& origin) const {
        return vec3(1,0,0);
    }
}; // class hittable

class Translate : public Hittable
{
public:
    Translate(const std::shared_ptr<Hittable>& object, const vec3& offset)
      : object_(object), offset_(offset)
    {
        bbox_ = object->boundingBox() + offset_;
    }

    bool hit(const Ray& r, const Interval& ray_t, HitRecord& rec) const override {
        // Move the ray backwards by the offset
        Ray offset_r(r.origin() - offset_, r.direction(), r.time());

        // Determine whether an intersection exists along the offset ray (and if so, where)
        if (!object_->hit(offset_r, ray_t, rec))
            return false;

        // Move the intersection point forwards by the offset
        rec.p += offset_;

        return true;
    }
    
    Aabb boundingBox() const override { return bbox_; }

private:
    std::shared_ptr<Hittable> object_;
    vec3 offset_;
    Aabb bbox_;
}; // class Translate

class RotateY : public Hittable
{
public:

    RotateY(const std::shared_ptr<Hittable>& object, double angle)
        : object_(object) {
        auto radians = degrees_to_radians(angle);
        sin_theta_ = std::sin(radians);
        cos_theta_ = std::cos(radians);
        bbox_ = object->boundingBox();

        pnmstream::vec3 min( pnmstream::INF<double>,  pnmstream::INF<double>,  pnmstream::INF<double>);
        pnmstream::vec3 max(-pnmstream::INF<double>, -pnmstream::INF<double>, -pnmstream::INF<double>);

        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {
                for (int k = 0; k < 2; k++) {
                    auto x = i*bbox_.x.max + (1-i)*bbox_.x.min;
                    auto y = j*bbox_.y.max + (1-j)*bbox_.y.min;
                    auto z = k*bbox_.z.max + (1-k)*bbox_.z.min;

                    auto newx =  cos_theta_*x + sin_theta_*z;
                    auto newz = -sin_theta_*x + cos_theta_*z;

                    vec3 tester(newx, y, newz);

                    for (int c = 0; c < 3; c++) {
                        min[c] = std::fmin(min[c], tester[c]);
                        max[c] = std::fmax(max[c], tester[c]);
                    }
                }
            }
        }

        bbox_ = Aabb(min, max);
    }

    bool hit(const Ray& r, const Interval& ray_t, HitRecord& rec) const override {

        // Transform the ray from world space to object space.

        auto origin = pnmstream::vec3(
            (cos_theta_ * r.origin().x()) - (sin_theta_ * r.origin().z()),
            r.origin().y(),
            (sin_theta_ * r.origin().x()) + (cos_theta_ * r.origin().z())
        );

        auto direction = vec3(
            (cos_theta_ * r.direction().x()) - (sin_theta_ * r.direction().z()),
            r.direction().y(),
            (sin_theta_ * r.direction().x()) + (cos_theta_ * r.direction().z())
        );

        Ray rotated_r(origin, direction, r.time());

        // Determine whether an intersection exists in object space (and if so, where).

        if (!object_->hit(rotated_r, ray_t, rec))
            return false;

        // Transform the intersection from object space back to world space.

        rec.p = pnmstream::vec3(
            (cos_theta_ * rec.p.x()) + (sin_theta_ * rec.p.z()),
            rec.p.y(),
            (-sin_theta_ * rec.p.x()) + (cos_theta_ * rec.p.z())
        );

        rec.normal = vec3(
            (cos_theta_ * rec.normal.x()) + (sin_theta_ * rec.normal.z()),
            rec.normal.y(),
            (-sin_theta_ * rec.normal.x()) + (cos_theta_ * rec.normal.z())
        );

        return true;
    }

    Aabb boundingBox() const override { return bbox_; }

private:
    std::shared_ptr<Hittable> object_;
    double sin_theta_;
    double cos_theta_;
    Aabb bbox_;
}; // class RotateY


} // namespace rtiow
