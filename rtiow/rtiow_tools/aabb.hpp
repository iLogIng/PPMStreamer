#pragma once

#include "pnmstream/math/Vec.hpp"
#include "interval.hpp"
#include "ray.hpp"

namespace rtiow
{

class Aabb
{
public:
    Interval x;
    Interval y;
    Interval z;

    Aabb() {}

    Aabb(const Interval& bx, const Interval& by, const Interval& bz)
        : x(bx)
        , y(by)
        , z(bz)
    {
        pad_to_minimums();
    }

    Aabb(const pnmstream::vec3& a, const pnmstream::vec3& b) {
        x = (a.x() <= b.x()) ? Interval(a.x(), b.x()) : Interval(b.x(), a.x());
        y = (a.y() <= b.y()) ? Interval(a.y(), b.y()) : Interval(b.y(), a.y());
        z = (a.z() <= b.z()) ? Interval(a.z(), b.z()) : Interval(b.z(), a.z());

        pad_to_minimums();
    }

    Aabb(const Aabb& a, const Aabb& b) {
        x = Interval(a.x, b.x);
        y = Interval(a.y, b.y);
        z = Interval(a.z, b.z);
    }

    const Interval& axis_interval(int n) const {
        if (n == 1)
            return y;
        if (n == 2)
            return z;
        return x;
    }

    bool hit(const Ray& r, Interval ray_t) const {
        const pnmstream::vec3& ray_origin = r.origin();
        const pnmstream::vec3& ray_dir = r.direction();

        for (int axis = 0; axis < 3; ++axis) {
            const Interval& ax = axis_interval(axis);
            const double d = ray_dir[axis];

            if (std::fabs(d) < 1e-12) {
                if (ray_origin[axis] < ax.min || ray_origin[axis] > ax.max) {
                    return false;
                }
                continue;
            }

            const double adinv = 1.0 / ray_dir[axis];
            auto t0 = (ax.min - ray_origin[axis]) * adinv;
            auto t1 = (ax.max - ray_origin[axis]) * adinv;

            if (t0 < t1) {
                if (t0 > ray_t.min) ray_t.min = t0;
                if (t1 < ray_t.max) ray_t.max = t1;
            } else {
                if (t1 > ray_t.min) ray_t.min = t1;
                if (t0 < ray_t.max) ray_t.max = t0;
            }

            if (ray_t.max <= ray_t.min)
                return false;
        }
        return true;
    }

    int longest_axis() const {
        // Returns the index of the longest axis of the bounding box.

        if (x.size() > y.size())
            return x.size() > z.size() ? 0 : 2;
        else
            return y.size() > z.size() ? 1 : 2;
    }

    static const Aabb empty, universe;

private:

    void pad_to_minimums() {
        // Adjust the AABB so that no side is narrower than some delta, padding if necessary.

        double delta = 0.0001;
        if (x.size() < delta) x = x.expand(delta);
        if (y.size() < delta) y = y.expand(delta);
        if (z.size() < delta) z = z.expand(delta);
    }

}; // class Aabb

inline const Aabb Aabb::empty    = Aabb(Interval::empty,    Interval::empty,    Interval::empty);
inline const Aabb Aabb::universe = Aabb(Interval::universe, Interval::universe, Interval::universe);

inline Aabb operator+(const Aabb& bbox, const vec3& offset) {
    return Aabb(bbox.x + offset.x(), bbox.y + offset.y(), bbox.z + offset.z());
}

inline Aabb operator+(const vec3& offset, const Aabb& bbox) {
    return bbox + offset;
}


} // namespace rtiow
