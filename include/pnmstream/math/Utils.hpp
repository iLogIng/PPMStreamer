#pragma once

#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <numbers>
#include <random>
#include <thread>
#include "Rng.hpp"

namespace pnmstream
{

// ============================================================================
// Constants
// ============================================================================

template<typename T>
inline constexpr T PI = std::numbers::pi_v<T>;

template<typename T>
inline constexpr T TWO_PI = T{2} * PI<T>;

template<typename T>
inline constexpr T HALF_PI = PI<T> / T{2};

template<typename T>
inline constexpr T INV_PI = T{1} / PI<T>;

// Positive infinity, useful for an interval's initial max / ray tmax.
template<typename T>
inline constexpr T INF = std::numeric_limits<T>::infinity();

// Machine epsilon.  This is NOT the epsilon used for ray offsets; a renderer
// normally wants a much larger scene-scale value such as 1e-4.
template<typename T>
inline constexpr T EPS = std::numeric_limits<T>::epsilon();

// ============================================================================
// Angles
// ============================================================================

template<typename T>
constexpr T radians(T degrees) noexcept
{
    return degrees * (PI<T> / T{180});
}

template<typename T>
constexpr T degrees(T radians) noexcept
{
    return radians * (T{180} / PI<T>);
}

// Book-style names.
template<typename T>
constexpr T degrees_to_radians(T degrees) noexcept
{
    return radians(degrees);
}

template<typename T>
constexpr T radians_to_degrees(T radians) noexcept
{
    return degrees(radians);
}

// Wrap an angle in radians into [0, 2*pi).
template<typename T>
T wrap_angle(T angle) noexcept
{
    const T period = TWO_PI<T>;
    angle = std::fmod(angle, period);
    if(angle < T{0})
    {
        angle += period;
    }
    return angle;
}

// ============================================================================
// Random
// ============================================================================

inline double random_double() {
    static thread_local std::uniform_real_distribution<double> distribution(0.0, 1.0);
    static thread_local std::mt19937_64 generator([] {
        std::random_device rd;
        auto time_seed = static_cast<uint64_t>(
            std::chrono::high_resolution_clock::now().time_since_epoch().count());
        auto thread_seed = std::hash<std::thread::id>{}(std::this_thread::get_id());
        std::seed_seq seq{rd(), rd(), static_cast<uint32_t>(time_seed),
                          static_cast<uint32_t>(time_seed >> 32),
                          static_cast<uint32_t>(thread_seed)};
        return std::mt19937_64(seq);
    }());
    return distribution(generator);
}

inline double random_double(double min, double max) {
    return min + (max - min) * random_double();
}

inline int random_int(int min, int max) {
    return static_cast<int>(random_double(min, max + 1));
}

// ============================================================================
// Scalar helpers
// ============================================================================

// Clamp to [low, high].  NaN is mapped to low so that a broken colour value
// becomes black rather than poisoning a whole image.
template<typename T>
constexpr T clamp(T value, T low, T high) noexcept
{
    if(!(value > low))
    {
        return low;
    }
    if(value > high)
    {
        return high;
    }
    return value;
}

// Clamp to [0, 1].
template<typename T>
constexpr T saturate(T value) noexcept
{
    return clamp(value, T{0}, T{1});
}

// Linear interpolation: a + (b - a) * t.
//
// The argument order is (a, b, t), unlike the old (alpha, low, high) version.
// Works for scalars as well as Vector (and any type with -, + and scalar *).
template<typename T, typename U>
constexpr auto lerp(const T& a, const T& b, U t) noexcept
    -> decltype(a + (b - a) * t)
{
    return a + (b - a) * t;
}

// Hermite smoothstep.  edge0 must be less than edge1.
template<typename T>
constexpr T smoothstep(T edge0, T edge1, T x) noexcept
{
    if(edge0 == edge1)
    {
        return x < edge0 ? T{0} : T{1};
    }
    const T t = clamp((x - edge0) / (edge1 - edge0), T{0}, T{1});
    return t * t * (T{3} - T{2} * t);
}

// ============================================================================
// Integer helpers (row bytes, strides, ...)
// ============================================================================

// Ceiling division.  divisor must be non-zero.
constexpr size_t ceil_div(size_t value, size_t divisor) noexcept
{
    assert(divisor != 0);
    return value / divisor + (value % divisor != 0 ? 1 : 0);
}

// Round value up to the next multiple of alignment.  alignment must be non-zero.
constexpr size_t align_up(size_t value, size_t alignment) noexcept
{
    return ceil_div(value, alignment) * alignment;
}

}   // namespace pnmstream
