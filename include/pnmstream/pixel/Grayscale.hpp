#pragma once

#include <algorithm>
#include <cstdint>
#include "RGBA.hpp"

namespace pnmstream
{

struct Grayscale
{
    using gray_type = uint8_t;

    gray_type g;

    constexpr static gray_type value_lim(const gray_type& v) noexcept {
        return v < 0xFF ? v : 0xFF;
    }

    constexpr Grayscale() noexcept
        : g(0x00)
    {}

    constexpr Grayscale(gray_type gray) noexcept
        : g(gray)
    {}

    constexpr Grayscale(const Grayscale& gray) noexcept
        : g(gray.g)
    {}

    constexpr Grayscale& operator =(const Grayscale& other) noexcept
    {
        g = other.g;
        return *this;
    }

    constexpr Grayscale(Grayscale&& other) noexcept
        : g(other.g)
    { }

    constexpr Grayscale& operator =(Grayscale&& other) noexcept
    {
        if(&other != this)
        {
            g = other.g;
        }
        return *this;
    }

    ~Grayscale() = default;

    constexpr bool operator ==(const Grayscale& other) const noexcept
    {
        return g == other.g;
    }

    constexpr bool operator !=(const Grayscale& other) const noexcept
    {
        return !(*this == other);
    }

    constexpr Grayscale(const RGB& rgb) noexcept
        : g(rgb.gray_scale().r)
    {}
    constexpr Grayscale(const RGBA& rgba) noexcept
        : g(rgba.gray_scale().r)
    {}

    constexpr static gray_type float_to_int(float c) noexcept
    {
        if(!(c > 0.0f))
        {
            return 0x00;
        }
        if(c >= 1.0f)
        {
            return 0xFF;
        }
        return static_cast<gray_type>(c * 255.0f + 0.5f);
    }

    constexpr static float int_to_float(gray_type c) noexcept
    {
        return static_cast<float>(c) / 255.0f;
    }

    constexpr float to_float() const noexcept
    {
        return int_to_float(g);
    }

    constexpr RGB to_rgb() const noexcept
    {
        return RGB(g, g, g);
    }

    constexpr RGBA to_rgba(RGBA::rgba_type alpha = 0xFF) const noexcept
    {
        return RGBA(g, g, g, alpha);
    }

    void mix(const Grayscale& other, float t) noexcept
    {
        t = std::max(0.0f, std::min(1.0f, t));
        const float k = 1.0f - t;
        g = static_cast<gray_type>(static_cast<float>(g) * k
                                   + static_cast<float>(other.g) * t + 0.5f);
    }

    static Grayscale mix(const Grayscale& a, const Grayscale& b, float t) noexcept
    {
        t = std::max(0.0f, std::min(1.0f, t));
        const float k = 1.0f - t;
        return Grayscale(static_cast<gray_type>(
            static_cast<float>(a.g) * k + static_cast<float>(b.g) * t + 0.5f));
    }

    constexpr static Grayscale black() noexcept { return Grayscale{0x00}; }
    constexpr static Grayscale white() noexcept { return Grayscale{0xFF}; }
};

} // namespace pnmstream

static_assert(sizeof(pnmstream::Grayscale) == 1, "Grayscale must stay tightly packed");
