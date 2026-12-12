#pragma once

#include <cmath>
#include <type_traits>

#include "RGB.hpp"
#include "../math/Vec.hpp"

namespace pnmstream
{

// Linear-light colour values used while rendering / accumulating.
// Both aliases are ordinary Vector instances, so all of the usual vector
// arithmetic (+, -, *, /, += ...) is available.
using color3f = Vector<float, 3>;
using color3d = Vector<double, 3>;

enum class Gamma
{
    Linear,     // no transfer function
    Gamma2,     // sqrt, matches "Ray Tracing in One Weekend"
    SRGB        // IEC 61966-2-1 sRGB transfer function
};

// sRGB encode, input/output in [0, 1].
inline float linear_to_srgb(float linear) noexcept
{
    if(!(linear > 0.0f))
    {
        return 0.0f;
    }
    if(linear <= 0.0031308f)
    {
        return 12.92f * linear;
    }
    return 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f;
}

// Convert a linear-light colour to the 8-bit RGB storage representation.
//
// exposure is applied before the transfer function, which is the usual
// "camera exposure" control.  Values above 1 are clipped, negative values and
// NaNs become 0, and the final byte is rounded rather than truncated.
template<typename T>
inline RGB to_rgb(const Vector<T, 3>& linear,
                  Gamma gamma = Gamma::Gamma2,
                  T exposure = T{1}) noexcept
{
    static_assert(std::is_floating_point_v<T>,
        "to_rgb expects a floating point colour type");

    auto encode = [gamma](T value) -> float
    {
        if(!(value > T{0}))     // NaN or <= 0
        {
            return 0.0f;
        }
        if(value > T{1})
        {
            value = T{1};
        }

        const float linear_value = static_cast<float>(value);
        switch(gamma)
        {
            case Gamma::Linear: return linear_value;
            case Gamma::Gamma2: return std::sqrt(linear_value);
            case Gamma::SRGB:   return linear_to_srgb(linear_value);
        }
        return linear_value;
    };

    const Vector<T, 3> scaled = linear * exposure;
    return RGB(RGB::float_to_int(encode(scaled.x())),
               RGB::float_to_int(encode(scaled.y())),
               RGB::float_to_int(encode(scaled.z())));
}

}   // namespace pnmstream
