#pragma once

#include <cstdint>
#include <type_traits>

namespace pnmstream
{

// 二值色 (White = 0, Black = 1) —— 与 PBM 文件位值一致（P4 规范：位 1 为黑，位 0 为白）
inline constexpr std::uint8_t WHITE = 0;
inline constexpr std::uint8_t BLACK = 1;

// Binary storage.
// Conversion from RGB/RGBA/Grayscale lives in ColorOps.
struct Binary
{
    std::uint8_t c;

    constexpr Binary() noexcept
        : c(WHITE)
    { }

    constexpr Binary(std::uint8_t value) noexcept
        : c(value ? BLACK : WHITE)
    { }

    // Unit-range float constructor: anything non-zero becomes black.
    template<typename T, std::enable_if_t<std::is_floating_point_v<T>, int> = 0>
    constexpr Binary(T value) noexcept
        : c(value != T{0} ? BLACK : WHITE)
    { }

    constexpr Binary(const Binary& other) noexcept
        : c(other.c)
    { }

    constexpr Binary& operator =(const Binary& other) noexcept
    {
        c = other.c;
        return *this;
    }

    constexpr Binary(Binary&& other) noexcept
        : c(other.c)
    { }

    constexpr Binary& operator =(Binary&& other) noexcept
    {
        if(&other != this)
        {
            c = other.c;
        }
        return *this;
    }

    ~Binary() = default;

    constexpr bool operator ==(const Binary& other) const noexcept
    {
        return c == other.c;
    }

    constexpr bool operator !=(const Binary& other) const noexcept
    {
        return !(*this == other);
    }

    constexpr void reset(std::uint8_t value) noexcept
    {
        c = value ? BLACK : WHITE;
    }

    template<typename T, std::enable_if_t<std::is_floating_point_v<T>, int> = 0>
    constexpr void reset(T value) noexcept
    {
        c = value != T{0} ? BLACK : WHITE;
    }

    constexpr static Binary white() noexcept { return Binary{WHITE}; }
    constexpr static Binary black() noexcept { return Binary{BLACK}; }

    constexpr bool is_white() const noexcept { return c == WHITE; }
    constexpr bool is_black() const noexcept { return c == BLACK; }
};

static_assert(sizeof(Binary) == 1, "Binary must stay tightly packed");

} // namespace pnmstream
