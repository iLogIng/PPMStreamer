#pragma once

#include "pnmstream.hpp"
#include "pnmstream/math/Vec.hpp"
#include "pnmstream/pixel/Point.hpp"

namespace rtiow
{

namespace
{
using namespace pnmstream;
}

class Ray
{
public:

    Ray() {}

    Ray(const vec3& origin, const vec3& direction, double time)
        : orig(origin)
        , dir(direction.normalize())
        , tm(time) {}

    Ray(const vec3& origin, const vec3& direction)
        : orig(origin)
        , dir(direction.normalize())
        , tm(0.0)   {}

    Ray(const Ray& other)
        : orig(other.orig)
        , dir(other.dir)
        , tm(other.tm) {}

    vec3 origin() const {
        return orig;
    }

    vec3 direction() const {
        return dir;
    }

    double time() const {
        return tm;
    }

    vec3 at(double t) const {
        return orig + dir * t;
    }

private:
    vec3 orig;
    vec3 dir;
    double tm;
}; // class Ray

} // namespace rtiow
