#pragma once

#include <cmath>
#include <cstdint>
#include <type_traits>

#include "ColorChannel.hpp"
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

// sRGB decode, input/output in [0, 1].
inline float srgb_to_linear(float encoded) noexcept
{
    if(!(encoded > 0.0f))
    {
        return 0.0f;
    }
    if(encoded <= 0.04045f)
    {
        return encoded / 12.92f;
    }
    return std::pow((encoded + 0.055f) / 1.055f, 2.4f);
}

// Decode an 8-bit display colour into linear light.
// This is the inverse of from_linear() below (up to the 8-bit quantisation step).
inline color3f to_linear(const RGB& rgb, Gamma gamma = Gamma::Gamma2) noexcept
{
    const auto decode = [gamma](std::uint8_t channel) -> float
    {
        const float value = static_cast<float>(channel) / 255.0f;
        switch(gamma)
        {
            case Gamma::Linear: return value;
            case Gamma::Gamma2: return value * value;
            case Gamma::SRGB:   return srgb_to_linear(value);
        }
        return value;
    };

    return color3f(decode(rgb.r), decode(rgb.g), decode(rgb.b));
}

// Encode a linear-light colour into the 8-bit RGB storage representation.
//
// exposure is applied before the transfer function, which is the usual
// "camera exposure" control.  Values above 1 are clipped, negative values and
// NaNs become 0, and the final byte is rounded rather than truncated.
template<typename T>
inline RGB from_linear(const Vector<T, 3>& linear,
                       Gamma gamma = Gamma::Gamma2,
                       T exposure = T{1}) noexcept
{
    static_assert(std::is_floating_point_v<T>,
        "from_linear expects a floating point colour type");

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
    return RGB(quantize(encode(scaled.x())),
               quantize(encode(scaled.y())),
               quantize(encode(scaled.z())));
}

}   // namespace pnmstream
