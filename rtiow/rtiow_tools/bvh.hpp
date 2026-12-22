#pragma once

#include "aabb.hpp"
#include "hittable.hpp"
#include "hittable_list.hpp"
#include "interval.hpp"

#include <algorithm>
#include <memory>
#include <vector>

namespace rtiow
{

namespace {

using HittablePtr = std::shared_ptr<Hittable>;

inline bool box_x_compare(const HittablePtr& box1, const HittablePtr& box2) {
    return box1->boundingBox().x.min < box2->boundingBox().x.min;
}

inline bool box_y_compare(const HittablePtr& box1, const HittablePtr& box2) {
    return box1->boundingBox().y.min < box2->boundingBox().y.min;
}

inline bool box_z_compare(const HittablePtr& box1, const HittablePtr& box2) {
    return box1->boundingBox().z.min < box2->boundingBox().z.min;
}
}

class BVHNode
    : public Hittable
{
public:

    BVHNode(std::vector<std::shared_ptr<Hittable>>& objects, size_t start, size_t end) {
        if (start >= end) {
            left = nullptr;
            right = nullptr;
            bbox_ = Aabb::empty;
            return;
        }
        bbox_ = Aabb::empty;
        for (size_t obj_idx = start; obj_idx < end; ++obj_idx) {
            bbox_ = Aabb(bbox_, objects[obj_idx]->boundingBox());
        }
        int axis = bbox_.longest_axis();
        
        auto Comparator = (axis == 0) ? box_x_compare :
                          ((axis == 1) ? box_y_compare :
                                         box_z_compare);

        size_t object_span = end - start;
        if (object_span == 1) {
            left = objects[start];
            right = nullptr;

            bbox_ = left->boundingBox();
            return;
        }
        else if (object_span == 2) {
            left = objects[start];
            right = objects[start + 1];
        }
        else {
            std::sort(objects.begin() + start, objects.begin() + end, Comparator);

            auto mid = start + object_span / 2;
            left = std::make_shared<BVHNode>(objects, start, mid);
            right = std::make_shared<BVHNode>(objects, mid, end);
        }
    }

    BVHNode(HittableList list)
        : BVHNode(list.objects, 0, list.objects.size()) {}

    Aabb boundingBox() const override {
        return bbox_;
    }

    bool hit(const Ray& r, const Interval& ray_t, HitRecord& rec) const override {
        if (!left || !bbox_.hit(r, ray_t)) {
            return false;
        }
        bool hit_left = left->hit(r, ray_t, rec);
        bool hit_right = false;

        if (right) {
            hit_right = right->hit(r, Interval(ray_t.min, hit_left ? rec.t : ray_t.max), rec);
        }

        return hit_left || hit_right;
    }

private:

    std::shared_ptr<Hittable> left;
    std::shared_ptr<Hittable> right;
    Aabb bbox_;

}; // class BVHNode

} // namespace rtiow
