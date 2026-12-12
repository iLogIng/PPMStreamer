#pragma once

namespace pnmstream
{

template<typename T = float>
inline constexpr T PI = static_cast<T>(3.14159265358979323846);

template<typename T>
constexpr T radians(T degrees) noexcept {
    return degrees * (PI<T> / static_cast<T>(180));
}

template<typename data_type>
data_type clamp(const data_type& val, const data_type& low, const data_type& high) {
    if (val <= low) {
        return low;
    }
    else if (val >= high) {
        return high;
    }
    else {
        return val;
    }
}

template<typename data_type>
data_type lerp(float alpha, const data_type& low, const data_type& high) {
    return static_cast<data_type>((high - low) * alpha + low);
}

} // namespace pnmstream
