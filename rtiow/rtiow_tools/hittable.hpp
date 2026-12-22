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

}; // class hittable

} // namespace rtiow
