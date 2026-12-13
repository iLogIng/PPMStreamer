#pragma once

#include <cstdint>
#include <type_traits>

#include "ColorChannel.hpp"

namespace pnmstream
{

// Single-channel grayscale storage.
// Conversion from/to RGB/RGBA lives in ColorOps;
// this type only owns the byte.
struct Grayscale
{
    using gray_type = std::uint8_t;

    gray_type g;

    constexpr Grayscale() noexcept
        : g(0x00)
    {}

    constexpr Grayscale(gray_type gray) noexcept
        : g(gray)
    {}

    // Build from a unit-range float, e.g. Grayscale(0.5f) -> 128.
    template<typename T, std::enable_if_t<std::is_floating_point_v<T>, int> = 0>
    constexpr Grayscale(T gray) noexcept
        : g(quantize(static_cast<float>(gray)))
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

    constexpr void reset(gray_type gray) noexcept
    {
        g = gray;
    }

    constexpr void reset(float gray) noexcept
    {
        g = quantize(gray);
    }

    constexpr static Grayscale black() noexcept { return Grayscale{0x00}; }
    constexpr static Grayscale white() noexcept { return Grayscale{0xFF}; }
};

static_assert(sizeof(Grayscale) == 1, "Grayscale must stay tightly packed");

} // namespace pnmstream
