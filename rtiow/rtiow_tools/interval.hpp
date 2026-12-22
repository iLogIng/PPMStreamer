#pragma once

#include "pnmstream/math/Utils.hpp"

namespace rtiow
{

class Interval
{
public:

    double min;
    double max;

    Interval()
        : min(+pnmstream::INF<double>)
        , max(-pnmstream::INF<double>) {}

    Interval(double min, double max)
        : min(min)
        , max(max) {}

    Interval(const Interval& a, const Interval& b) {
        min = a.min <= b.min ? a.min : b.min;
        max = a.max >= b.max ? a.max : b.max;
    }

    double size() const {
        return max - min;
    }

    bool contains(double x) const {
        return min <= x && x <= max;
    }

    bool surrounds(double x) const {
        return min < x && x < max;
    }

    Interval expand(double delta) const {
        double padding = delta / 2;
        return {min - padding, max + padding};
    }

    double clamp(double x) const {
        if (x < min)
            return min;
        if (x > max)
            return max;
        return x;
    }

    static const Interval empty;
    static const Interval universe;
}; // class Interval

inline const Interval Interval::empty = Interval(+pnmstream::INF<double>, -pnmstream::INF<double>);
inline const Interval Interval::universe = Interval(-pnmstream::INF<double>, +pnmstream::INF<double>);

inline Interval operator+(const Interval& ival, double displacement) {
    return Interval(ival.min + displacement, ival.max + displacement);
}

inline Interval operator+(double displacement, const Interval& ival) {
    return ival + displacement;
}


} // namespace rtiow
