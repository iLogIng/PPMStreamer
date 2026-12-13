#pragma once

#include <cstdint>
#include <type_traits>

#include "ColorChannel.hpp"

namespace pnmstream
{

// RGB 888 storage type.
// This header intentionally contains no gamma, HSV or blending logic;
// those live in ColorConvert / ColorSpace / ColorOps.
struct RGB
{
    using rgb_type = std::uint8_t;
    using color_type = std::uint32_t;

    rgb_type r, g, b;    // red green blue channels

    constexpr RGB() noexcept
        : r(0x00), g(0x00), b(0x00)
    { }

    constexpr RGB(rgb_type red, rgb_type green, rgb_type blue) noexcept
        : r(red), g(green), b(blue)
    { }

    // Build from unit-range floats, e.g. RGB(0.5f, 0.25f, 1.0f).
    template<typename R, typename G, typename B,
             std::enable_if_t<std::is_floating_point_v<R>
                              && std::is_floating_point_v<G>
                              && std::is_floating_point_v<B>, int> = 0>
    constexpr RGB(R red, G green, B blue) noexcept
        : r(quantize(static_cast<float>(red)))
        , g(quantize(static_cast<float>(green)))
        , b(quantize(static_cast<float>(blue)))
    { }

    constexpr RGB(color_type color) noexcept
        : r((color >> 16) & 0xFF),
        g((color >> 8) & 0xFF),
        b(color & 0xFF)
    { }

    constexpr RGB(const RGB& other) noexcept
        : r(other.r), g(other.g), b(other.b)
    { }

    constexpr RGB& operator =(const RGB& other) noexcept
    {
        r = other.r;
        g = other.g;
        b = other.b;
        return *this;
    }

    constexpr RGB(RGB&& other) noexcept
        : r(other.r), g(other.g), b(other.b)
    { }

    constexpr RGB& operator =(RGB&& other) noexcept
    {
        if(&other != this)
        {
            r = other.r;
            g = other.g;
            b = other.b;
        }
        return *this;
    }

    ~RGB() = default;

    constexpr bool operator ==(const RGB& other) const noexcept
    {
        return r == other.r && g == other.g && b == other.b;
    }

    constexpr bool operator !=(const RGB& other) const noexcept
    {
        return !(*this == other);
    }

    constexpr void reset(rgb_type red, rgb_type green, rgb_type blue) noexcept
    {
        r = red;
        g = green;
        b = blue;
    }

    constexpr void reset(float red, float green, float blue) noexcept
    {
        r = quantize(red);
        g = quantize(green);
        b = quantize(blue);
    }

    constexpr color_type to_int() const noexcept
    {
        return (static_cast<color_type>(r) << 16)
                | (static_cast<color_type>(g) << 8)
                | static_cast<color_type>(b);
    }

// colors ============================================================

    constexpr static RGB red()            noexcept { return RGB(0xFF, 0x00, 0x00); }
    constexpr static RGB green()          noexcept { return RGB(0x00, 0xFF, 0x00); }
    constexpr static RGB blue()           noexcept { return RGB(0x00, 0x00, 0xFF); }
    constexpr static RGB yellow()         noexcept { return RGB(0xFF, 0xFF, 0x00); }
    constexpr static RGB magenta()        noexcept { return RGB(0xFF, 0x00, 0xFF); }
    constexpr static RGB cyan()           noexcept { return RGB(0x00, 0xFF, 0xFF); }

    constexpr static RGB white()          noexcept { return RGB(0xFF, 0xFF, 0xFF); }
    constexpr static RGB black()          noexcept { return RGB(0x00, 0x00, 0x00); }
    constexpr static RGB gray()           noexcept { return RGB(0x80, 0x80, 0x80); }

    constexpr static RGB orange()     noexcept { return RGB(0xFF, 0xA5, 0x00); }
    constexpr static RGB purple()     noexcept { return RGB(0x80, 0x00, 0x80); }
    constexpr static RGB pink()       noexcept { return RGB(0xFF, 0xC0, 0xCB); }
    constexpr static RGB brown()      noexcept { return RGB(0xA5, 0x2A, 0x2A); }
    constexpr static RGB navy()       noexcept { return RGB(0x00, 0x00, 0x80); }
    constexpr static RGB teal()       noexcept { return RGB(0x00, 0x80, 0x80); }
    constexpr static RGB olive()      noexcept { return RGB(0x80, 0x80, 0x00); }
    constexpr static RGB maroon()     noexcept { return RGB(0x80, 0x00, 0x00); }
    constexpr static RGB violet()     noexcept { return RGB(0xEE, 0x82, 0xEE); }
    constexpr static RGB indigo()     noexcept { return RGB(0x4B, 0x00, 0x82); }
    constexpr static RGB gold()       noexcept { return RGB(0xFF, 0xD7, 0x00); }
    constexpr static RGB silver()     noexcept { return RGB(0xC0, 0xC0, 0xC0); }
    constexpr static RGB coral()      noexcept { return RGB(0xFF, 0x7F, 0x50); }
    constexpr static RGB salmon()     noexcept { return RGB(0xFA, 0x80, 0x72); }
    constexpr static RGB lime()       noexcept { return RGB(0x00, 0xFF, 0x00); }
    constexpr static RGB turquoise()  noexcept { return RGB(0x40, 0xE0, 0xD0); }
    constexpr static RGB lavender()   noexcept { return RGB(0xE6, 0xE6, 0xFA); }
    constexpr static RGB chocolate()  noexcept { return RGB(0xD2, 0x69, 0x1E); }

};  // class RGB

static_assert(sizeof(RGB) == 3, "RGB must stay tightly packed for P6 I/O");

}   // namespace pnmstream
