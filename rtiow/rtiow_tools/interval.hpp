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

    double size() const {
        return max - min;
    }

    bool contains(double x) const {
        return min <= x && x <= max;
    }

    bool surrounds(double x) const {
        return min < x && x < max;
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

} // namespace rtiow
