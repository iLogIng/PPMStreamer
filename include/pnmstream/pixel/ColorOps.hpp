#pragma once

#include <cstdint>

#include "RGB.hpp"
#include "RGBA.hpp"
#include "Grayscale.hpp"
#include "Binary.hpp"
#include "ColorChannel.hpp"
#include "ColorSpace.hpp"
#include "../math/Utils.hpp"

namespace pnmstream
{

// ============================================================================
// Blending / complement
// ============================================================================

inline RGB mix(const RGB& a, const RGB& b, float t) noexcept
{
    t = clamp(t, 0.0f, 1.0f);
    const float k = 1.0f - t;
    return RGB(
        quantize(dequantize(a.r) * k + dequantize(b.r) * t),
        quantize(dequantize(a.g) * k + dequantize(b.g) * t),
        quantize(dequantize(a.b) * k + dequantize(b.b) * t));
}

inline RGBA mix(const RGBA& a, const RGBA& b, float t) noexcept
{
    t = clamp(t, 0.0f, 1.0f);
    const float k = 1.0f - t;
    return RGBA(
        quantize(dequantize(a.r) * k + dequantize(b.r) * t),
        quantize(dequantize(a.g) * k + dequantize(b.g) * t),
        quantize(dequantize(a.b) * k + dequantize(b.b) * t),
        quantize(dequantize(a.a) * k + dequantize(b.a) * t));
}

inline Grayscale mix(const Grayscale& a, const Grayscale& b, float t) noexcept
{
    t = clamp(t, 0.0f, 1.0f);
    const float k = 1.0f - t;
    return Grayscale(quantize(dequantize(a.g) * k + dequantize(b.g) * t));
}

inline RGB complement(const RGB& color) noexcept
{
    return RGB(static_cast<std::uint8_t>(0xFF - color.r),
               static_cast<std::uint8_t>(0xFF - color.g),
               static_cast<std::uint8_t>(0xFF - color.b));
}

inline RGBA complement(const RGBA& color) noexcept
{
    return RGBA(static_cast<std::uint8_t>(0xFF - color.r),
                static_cast<std::uint8_t>(0xFF - color.g),
                static_cast<std::uint8_t>(0xFF - color.b),
                color.a);
}

// ============================================================================
// Pixel-type conversions
// ============================================================================

inline RGB to_rgb(const RGBA& color) noexcept
{
    return RGB(color.r, color.g, color.b);
}

inline RGB to_rgb(const Grayscale& gray) noexcept
{
    return RGB(gray.g, gray.g, gray.g);
}

inline RGB to_rgb(const Binary& binary) noexcept
{
    return binary.is_black() ? RGB::black() : RGB::white();
}

inline RGBA to_rgba(const RGB& color, std::uint8_t alpha = 0xFF) noexcept
{
    return RGBA(color.r, color.g, color.b, alpha);
}

inline RGBA to_rgba(const Grayscale& gray, std::uint8_t alpha = 0xFF) noexcept
{
    return RGBA(gray.g, gray.g, gray.g, alpha);
}

inline RGBA to_rgba(const Binary& binary, std::uint8_t alpha = 0xFF) noexcept
{
    return binary.is_black()
        ? RGBA(0x00, 0x00, 0x00, alpha)
        : RGBA(0xFF, 0xFF, 0xFF, alpha);
}

inline Grayscale to_grayscale(const RGB& color) noexcept
{
    return Grayscale(quantize(luminance(color)));
}

inline Grayscale to_grayscale(const RGBA& color) noexcept
{
    return to_grayscale(to_rgb(color));
}

inline Grayscale to_grayscale(const Binary& binary) noexcept
{
    return binary.is_black() ? Grayscale::black() : Grayscale::white();
}

// Current PBM conversion policy:
// - RGB/RGBA: any non-zero colour channel becomes black (alpha is ignored);
// - Grayscale: only exact 0 becomes black, any non-zero value becomes white.
inline Binary to_binary(const RGB& color) noexcept
{
    return color.to_int() != 0 ? Binary::black() : Binary::white();
}

inline Binary to_binary(const RGBA& color) noexcept
{
    return to_binary(to_rgb(color));
}

inline Binary to_binary(const Grayscale& gray) noexcept
{
    return gray.g == 0 ? Binary::black() : Binary::white();
}

}   // namespace pnmstream
