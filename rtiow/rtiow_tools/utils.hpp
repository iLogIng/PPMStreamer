#pragma once

#include "pnmstream/math/Vec.hpp"

namespace rtiow
{

static inline pnmstream::vec3 rotateAxis(const pnmstream::vec3& v,
                            const pnmstream::vec3& axis,
                            double angle) {
    pnmstream::vec3 k = axis.normalize();
    if (k.length_squared() == 0.0f) {
        return v;
    }

    double c = std::cos(angle);
    double s = std::sin(angle);

    return v * c
         + pnmstream::cross(k, v) * s
         + k * (pnmstream::dot(k, v) * (1.0 - c));
}

}
