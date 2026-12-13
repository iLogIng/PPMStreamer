#pragma once

#include <cstdint>
#include <type_traits>

#include "ColorChannel.hpp"

namespace pnmstream
{

// RGBA storage type.  Alpha is kept as an 8-bit channel; compositing and
// conversion live in ColorOps.
struct RGBA
{
    using rgba_type = std::uint8_t;
    using color_type = std::uint32_t;

    rgba_type r, g, b, a;    // red green blue alpha channels

    constexpr RGBA() noexcept
        : r(0x00), g(0x00), b(0x00), a(0x00)
    { }

    constexpr RGBA(rgba_type red, rgba_type green, rgba_type blue, rgba_type alpha) noexcept
        : r(red), g(green), b(blue), a(alpha)
    { }

    // Build from unit-range floats, e.g. RGBA(0.5f, 0.25f, 1.0f, 1.0f).
    template<typename R, typename G, typename B, typename A,
             std::enable_if_t<std::is_floating_point_v<R>
                              && std::is_floating_point_v<G>
                              && std::is_floating_point_v<B>
                              && std::is_floating_point_v<A>, int> = 0>
    constexpr RGBA(R red, G green, B blue, A alpha) noexcept
        : r(quantize(static_cast<float>(red)))
        , g(quantize(static_cast<float>(green)))
        , b(quantize(static_cast<float>(blue)))
        , a(quantize(static_cast<float>(alpha)))
    { }

    constexpr RGBA(color_type color) noexcept
        : r((color >> 24) & 0xFF)
        , g((color >> 16) & 0xFF)
        , b((color >> 8) & 0xFF)
        , a(color & 0xFF)
    { }

    constexpr RGBA(const RGBA& other) noexcept
        : r(other.r), g(other.g), b(other.b), a(other.a)
    { }

    constexpr RGBA& operator =(const RGBA& other) noexcept
    {
        r = other.r;
        g = other.g;
        b = other.b;
        a = other.a;
        return *this;
    }

    constexpr RGBA(RGBA&& other) noexcept
        : r(other.r), g(other.g), b(other.b), a(other.a)
    { }

    constexpr RGBA& operator =(RGBA&& other) noexcept
    {
        if(&other != this)
        {
            r = other.r;
            g = other.g;
            b = other.b;
            a = other.a;
        }
        return *this;
    }

    ~RGBA() = default;

    constexpr bool operator ==(const RGBA& other) const noexcept
    {
        return r == other.r && g == other.g && b == other.b && a == other.a;
    }

    constexpr bool operator !=(const RGBA& other) const noexcept
    {
        return !(*this == other);
    }

    constexpr void reset(rgba_type red, rgba_type green, rgba_type blue, rgba_type alpha) noexcept
    {
        r = red;
        g = green;
        b = blue;
        a = alpha;
    }

    constexpr void reset(float red, float green, float blue, float alpha) noexcept
    {
        r = quantize(red);
        g = quantize(green);
        b = quantize(blue);
        a = quantize(alpha);
    }

    constexpr color_type to_int() const noexcept
    {
        return (static_cast<color_type>(r) << 24)
                | (static_cast<color_type>(g) << 16)
                | (static_cast<color_type>(b) << 8)
                | static_cast<color_type>(a);
    }

// colors ============================================================

    constexpr static RGBA red()            noexcept { return RGBA(0xFF, 0x00, 0x00, 0xFF); }
    constexpr static RGBA green()          noexcept { return RGBA(0x00, 0xFF, 0x00, 0xFF); }
    constexpr static RGBA blue()           noexcept { return RGBA(0x00, 0x00, 0xFF, 0xFF); }
    constexpr static RGBA yellow()         noexcept { return RGBA(0xFF, 0xFF, 0x00, 0xFF); }
    constexpr static RGBA magenta()        noexcept { return RGBA(0xFF, 0x00, 0xFF, 0xFF); }
    constexpr static RGBA cyan()           noexcept { return RGBA(0x00, 0xFF, 0xFF, 0xFF); }

    constexpr static RGBA white()          noexcept { return RGBA(0xFF, 0xFF, 0xFF, 0xFF); }
    constexpr static RGBA black()          noexcept { return RGBA(0x00, 0x00, 0x00, 0xFF); }
    constexpr static RGBA gray()           noexcept { return RGBA(0x80, 0x80, 0x80, 0xFF); }

    constexpr static RGBA orange()     noexcept { return RGBA(0xFF, 0xA5, 0x00, 0xFF); }
    constexpr static RGBA purple()     noexcept { return RGBA(0x80, 0x00, 0x80, 0xFF); }
    constexpr static RGBA pink()       noexcept { return RGBA(0xFF, 0xC0, 0xCB, 0xFF); }
    constexpr static RGBA brown()      noexcept { return RGBA(0xA5, 0x2A, 0x2A, 0xFF); }
    constexpr static RGBA navy()       noexcept { return RGBA(0x00, 0x00, 0x80, 0xFF); }
    constexpr static RGBA teal()       noexcept { return RGBA(0x00, 0x80, 0x80, 0xFF); }
    constexpr static RGBA olive()      noexcept { return RGBA(0x80, 0x80, 0x00, 0xFF); }
    constexpr static RGBA maroon()     noexcept { return RGBA(0x80, 0x00, 0x00, 0xFF); }
    constexpr static RGBA violet()     noexcept { return RGBA(0xEE, 0x82, 0xEE, 0xFF); }
    constexpr static RGBA indigo()     noexcept { return RGBA(0x4B, 0x00, 0x82, 0xFF); }
    constexpr static RGBA gold()       noexcept { return RGBA(0xFF, 0xD7, 0x00, 0xFF); }
    constexpr static RGBA silver()     noexcept { return RGBA(0xC0, 0xC0, 0xC0, 0xFF); }
    constexpr static RGBA coral()      noexcept { return RGBA(0xFF, 0x7F, 0x50, 0xFF); }
    constexpr static RGBA salmon()     noexcept { return RGBA(0xFA, 0x80, 0x72, 0xFF); }
    constexpr static RGBA lime()       noexcept { return RGBA(0x00, 0xFF, 0x00, 0xFF); }
    constexpr static RGBA turquoise()  noexcept { return RGBA(0x40, 0xE0, 0xD0, 0xFF); }
    constexpr static RGBA lavender()   noexcept { return RGBA(0xE6, 0xE6, 0xFA, 0xFF); }
    constexpr static RGBA chocolate()  noexcept { return RGBA(0xD2, 0x69, 0x1E, 0xFF); }

};  // class RGBA

static_assert(sizeof(RGBA) == 4, "RGBA must stay tightly packed");

} // namespace pnmstream
