#pragma once

#include "pnmstream/math/Vec.hpp"

namespace rtiow
{

class onb {
public:
    onb(const pnmstream::vec3& n) {
        axis[2] = n.normalize();
        pnmstream::vec3 a = (std::fabs(axis[2].x()) > 0.9) ? pnmstream::vec3(0,1,0) : pnmstream::vec3(1,0,0);
        axis[1] = (cross(axis[2], a)).normalize();
        axis[0] = cross(axis[2], axis[1]);
    }

    const pnmstream::vec3& u() const { return axis[0]; }
    const pnmstream::vec3& v() const { return axis[1]; }
    const pnmstream::vec3& w() const { return axis[2]; }

    pnmstream::vec3 transform(const pnmstream::vec3& v) const {
        // Transform from basis coordinates to local space.
        return (v[0] * axis[0]) + (v[1] * axis[1]) + (v[2] * axis[2]);
    }

private:
    pnmstream::vec3 axis[3];
};

} // namespace rtiow
