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

    Ray(const vec3& origin, const vec3& direction)
        : orig(origin)
        , dir(direction.normalize()) {}

    vec3 origin() const {
        return orig;
    }

    vec3 direction() const {
        // dir was normalised in the constructor; returning it directly avoids
        // a redundant sqrt on every hit() call.
        return dir;
    }

    vec3 at(double t) const {
        return orig + dir * t;
    }

private:
    vec3 orig;
    vec3 dir;
}; // class Ray

} // namespace rtiow
