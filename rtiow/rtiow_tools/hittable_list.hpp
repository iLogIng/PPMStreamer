#pragma once

#include "hittable.hpp"
#include "interval.hpp"
#include "aabb.hpp"

#include <vector>
#include <memory>

namespace rtiow
{

class HittableList : public Hittable
{
public:
    std::vector<std::shared_ptr<Hittable>> objects;

    HittableList() {}
    HittableList(const std::shared_ptr<Hittable>& object) { add(object); }

    void clear() { objects.clear(); }

    void add(const std::shared_ptr<Hittable>& object) {
        objects.push_back(object);
        bbox_ = Aabb(bbox_, object->boundingBox());
    }

    Aabb boundingBox() const override {
        return bbox_;
    }

    double pdf_value(const pnmstream::vec3& origin, const vec3& direction) const override {
        auto weight = 1.0 / objects.size();
        auto sum = 0.0;

        for (const auto& object : objects)
            sum += weight * object->pdf_value(origin, direction);

        return sum;
    }

    vec3 random(const pnmstream::vec3& origin) const override {
        auto int_size = int(objects.size());
        return objects[random_int(0, int_size-1)]->random(origin);
    }

    // 相交
    bool hit(const Ray& r, const Interval& ray_t, HitRecord& rec) const override {
        HitRecord temp_rec;
        bool hit_anything = false;
        auto closest_so_far = ray_t.max;

        for (const auto& object : objects) {
            if (object->hit(r, Interval(ray_t.min, closest_so_far), temp_rec)) {
                hit_anything = true;
                closest_so_far = temp_rec.t;
                rec = temp_rec;
            }
        }

        return hit_anything;
    }

private:
    Aabb bbox_;
}; // class HittableList

} // namespace rtiow
