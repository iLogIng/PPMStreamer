#pragma once

#include <cstdint>

namespace pnmstream
{

// Quantise a unit-range [0, 1] value into an 8-bit channel.
// NaN and negative values become 0; values >= 1 become 255; otherwise the
// result is rounded to the nearest byte.
inline constexpr std::uint8_t quantize(float unit) noexcept
{
    if(!(unit > 0.0f))
    {
        return 0x00;
    }
    if(unit >= 1.0f)
    {
        return 0xFF;
    }
    return static_cast<std::uint8_t>(unit * 255.0f + 0.5f);
}

// Decode an 8-bit channel into [0, 1].
inline constexpr float dequantize(std::uint8_t byte) noexcept
{
    return static_cast<float>(byte) / 255.0f;
}

}   // namespace pnmstream
