#pragma once

#include <algorithm>
#include <cmath>

#include "RGB.hpp"
#include "ColorConvert.hpp"
#include "../math/Utils.hpp"

namespace pnmstream
{

// Display-referred hue/saturation/value.  Hue is in degrees [0, 360),
// saturation and value are in [0, 1].  Do not feed linear HDR radiance into
// these types; convert it to display RGB first.
struct HSV
{
    float h = 0.0f;
    float s = 0.0f;
    float v = 0.0f;

    constexpr HSV() noexcept = default;
    constexpr HSV(float hue, float saturation, float value) noexcept
        : h(hue), s(saturation), v(value)
    {}

    constexpr bool operator ==(const HSV& other) const noexcept = default;
};

// Display-referred hue/saturation/lightness.
struct HSL
{
    float h = 0.0f;
    float s = 0.0f;
    float l = 0.0f;

    constexpr HSL() noexcept = default;
    constexpr HSL(float hue, float saturation, float lightness) noexcept
        : h(hue), s(saturation), l(lightness)
    {}

    constexpr bool operator ==(const HSL& other) const noexcept = default;
};

// Wrap an angle in degrees into [0, 360).
inline float wrap_hue(float hue_degrees) noexcept
{
    hue_degrees = std::fmod(hue_degrees, 360.0f);
    if(hue_degrees < 0.0f)
    {
        hue_degrees += 360.0f;
    }
    return hue_degrees;
}

namespace detail
{

struct HsvChannels
{
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float max = 0.0f;
    float min = 0.0f;
    float delta = 0.0f;
};

inline HsvChannels make_channels(const RGB& rgb) noexcept
{
    HsvChannels channels;
    channels.r = static_cast<float>(rgb.r) / 255.0f;
    channels.g = static_cast<float>(rgb.g) / 255.0f;
    channels.b = static_cast<float>(rgb.b) / 255.0f;
    channels.max = std::max({channels.r, channels.g, channels.b});
    channels.min = std::min({channels.r, channels.g, channels.b});
    channels.delta = channels.max - channels.min;
    return channels;
}

inline HsvChannels make_channels(const color3f& color) noexcept
{
    HsvChannels channels;
    channels.r = saturate(color.x());
    channels.g = saturate(color.y());
    channels.b = saturate(color.z());
    channels.max = std::max({channels.r, channels.g, channels.b});
    channels.min = std::min({channels.r, channels.g, channels.b});
    channels.delta = channels.max - channels.min;
    return channels;
}

inline float hue_from_channels(const HsvChannels& channels) noexcept
{
    if(channels.delta <= 0.0f)
    {
        return 0.0f;
    }

    float hue = 0.0f;
    if(channels.max == channels.r)
    {
        hue = 60.0f * std::fmod((channels.g - channels.b) / channels.delta, 6.0f);
    }
    else if(channels.max == channels.g)
    {
        hue = 60.0f * ((channels.b - channels.r) / channels.delta + 2.0f);
    }
    else
    {
        hue = 60.0f * ((channels.r - channels.g) / channels.delta + 4.0f);
    }

    return wrap_hue(hue);
}

inline color3f hue_to_color(float hue_degrees, float saturation, float value) noexcept
{
    const float hue = wrap_hue(hue_degrees) / 60.0f;
    const float s = saturate(saturation);
    const float v = saturate(value);

    const float sector = std::floor(hue);
    const float fraction = hue - sector;
    const int index = static_cast<int>(sector) % 6;

    const float p = v * (1.0f - s);
    const float q = v * (1.0f - fraction * s);
    const float t = v * (1.0f - (1.0f - fraction) * s);

    switch(index)
    {
        case 0: return color3f(v, t, p);
        case 1: return color3f(q, v, p);
        case 2: return color3f(p, v, t);
        case 3: return color3f(p, q, v);
        case 4: return color3f(t, p, v);
        default: return color3f(v, p, q);
    }
}

inline color3f hue_lightness_to_color(float hue_degrees, float saturation,
                                      float lightness) noexcept
{
    const float s = saturate(saturation);
    const float l = saturate(lightness);
    const float chroma = (1.0f - std::fabs(2.0f * l - 1.0f)) * s;
    const float hue = wrap_hue(hue_degrees) / 60.0f;
    const float x = chroma * (1.0f - std::fabs(std::fmod(hue, 2.0f) - 1.0f));
    const float m = l - chroma / 2.0f;

    const int index = static_cast<int>(std::floor(hue)) % 6;
    color3f rgb;
    switch(index)
    {
        case 0: rgb = color3f(chroma, x, 0.0f); break;
        case 1: rgb = color3f(x, chroma, 0.0f); break;
        case 2: rgb = color3f(0.0f, chroma, x); break;
        case 3: rgb = color3f(0.0f, x, chroma); break;
        case 4: rgb = color3f(x, 0.0f, chroma); break;
        default: rgb = color3f(chroma, 0.0f, x); break;
    }

    return color3f(rgb.x() + m, rgb.y() + m, rgb.z() + m);
}

}   // namespace detail

inline HSV rgb_to_hsv(const RGB& rgb) noexcept
{
    const detail::HsvChannels channels = detail::make_channels(rgb);
    return HSV(detail::hue_from_channels(channels),
               channels.max > 0.0f ? channels.delta / channels.max : 0.0f,
               channels.max);
}

inline HSV color_to_hsv(const color3f& color) noexcept
{
    const detail::HsvChannels channels = detail::make_channels(color);
    return HSV(detail::hue_from_channels(channels),
               channels.max > 0.0f ? channels.delta / channels.max : 0.0f,
               channels.max);
}

inline color3f hsv_to_color(const HSV& hsv) noexcept
{
    return detail::hue_to_color(hsv.h, hsv.s, hsv.v);
}

inline RGB hsv_to_rgb(const HSV& hsv) noexcept
{
    const color3f color = hsv_to_color(hsv);
    return RGB(RGB::float_to_int(color.x()),
               RGB::float_to_int(color.y()),
               RGB::float_to_int(color.z()));
}

inline HSL rgb_to_hsl(const RGB& rgb) noexcept
{
    const detail::HsvChannels channels = detail::make_channels(rgb);
    const float lightness = (channels.max + channels.min) / 2.0f;
    const float denominator = 1.0f - std::fabs(2.0f * lightness - 1.0f);
    const float saturation = denominator > 0.0f
        ? channels.delta / denominator
        : 0.0f;

    return HSL(detail::hue_from_channels(channels), saturation, lightness);
}

inline HSL color_to_hsl(const color3f& color) noexcept
{
    const detail::HsvChannels channels = detail::make_channels(color);
    const float lightness = (channels.max + channels.min) / 2.0f;
    const float denominator = 1.0f - std::fabs(2.0f * lightness - 1.0f);
    const float saturation = denominator > 0.0f
        ? channels.delta / denominator
        : 0.0f;

    return HSL(detail::hue_from_channels(channels), saturation, lightness);
}

inline color3f hsl_to_color(const HSL& hsl) noexcept
{
    return detail::hue_lightness_to_color(hsl.h, hsl.s, hsl.l);
}

inline RGB hsl_to_rgb(const HSL& hsl) noexcept
{
    const color3f color = hsl_to_color(hsl);
    return RGB(RGB::float_to_int(color.x()),
               RGB::float_to_int(color.y()),
               RGB::float_to_int(color.z()));
}

// Rec.601 luma of a display-referred 8-bit colour, in [0, 1].
inline float luminance(const RGB& rgb) noexcept
{
    return (0.299f * static_cast<float>(rgb.r)
            + 0.587f * static_cast<float>(rgb.g)
            + 0.114f * static_cast<float>(rgb.b)) / 255.0f;
}

// Rec.709 relative luminance of a linear-light colour.
inline float luminance(const color3f& color) noexcept
{
    return 0.2126f * color.x() + 0.7152f * color.y() + 0.0722f * color.z();
}

}   // namespace pnmstream
