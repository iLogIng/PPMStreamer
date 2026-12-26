#pragma once

#include <algorithm>
#include <cmath>
#include "pnmstream/pixel/Point.hpp"
#include "buffer/PNMBuffer.hpp"
#include "PNMStream.hpp"

namespace pnmstream
{

template<typename color_type_>
class PNMDrawer
{
    using color_type = color_type_;
private:

    // binding the PNMBuffer
    PNMBuffer<color_type>& buffer_;

#pragma region Construction
public:
    // constructor
    explicit PNMDrawer(PNMBuffer<color_type>& buffer) noexcept;
    explicit PNMDrawer(PNMStream<color_type>& stream) noexcept;

    // deleted
    PNMDrawer() = delete;
    PNMDrawer(const PNMDrawer&) = delete;
    PNMDrawer& operator =(const PNMDrawer&) = delete;
    PNMDrawer(PNMDrawer&&) = delete;
    PNMDrawer& operator =(PNMDrawer&&) = delete;
    ~PNMDrawer() = default;

#pragma endregion

#pragma region Drawing Operation
public:
    // redraw the whole buffer
    void redraw(color_type color) noexcept;

    // draw pixel by (x, y)
    void draw_point(PointI point, color_type color) noexcept;

    // draw pixel by (index) in buffer
    void draw_point(size_t index, color_type color) noexcept;

    // draw a line (Bresenham)
    void draw_line(PointI p0, PointI p1, color_type color) noexcept;

    // draw a row segment
    void draw_row(PointI p, size_t n, color_type color) noexcept;

    // draw a column segment
    void draw_col(PointI p, size_t n, color_type color) noexcept;

    // fill rectangle
    void fill_rectangle(PointI p, size_t w, size_t h, color_type color) noexcept;

    // draw a rectangle outline
    void draw_rectangle(PointI p, size_t w, size_t h, color_type color) noexcept;

#pragma endregion
    
};

template<typename color_type>
pnmstream::PNMDrawer<color_type>::
PNMDrawer(pnmstream::PNMBuffer<color_type>& buffer) noexcept
    : buffer_(buffer)
{}

template<typename color_type>
pnmstream::PNMDrawer<color_type>::
PNMDrawer(pnmstream::PNMStream<color_type>& stream) noexcept
    : buffer_(stream.buffer())
{}

template<typename color_type>
void
pnmstream::PNMDrawer<color_type>::
redraw(color_type color) noexcept
{
    for(size_t i = 0; i < buffer_.size(); ++i)
    {
        buffer_[i] = color;
    }
}

template<typename color_type>
void
pnmstream::PNMDrawer<color_type>::
draw_point(PointI point, color_type color) noexcept
{
    if(point.x >= 0 && point.y >= 0
        && static_cast<size_t>(point.x) < buffer_.width()
        && static_cast<size_t>(point.y) < buffer_.height())
    {
        buffer_(point.x, point.y) = color;
    }
}

template<typename color_type>
void
pnmstream::PNMDrawer<color_type>::
draw_point(size_t index, color_type color) noexcept {
    if (index < buffer_.size())
    {
        buffer_[index] = color;
    }
}

template<typename color_type>
void
pnmstream::PNMDrawer<color_type>::
draw_line(PointI p0, PointI p1, color_type color) noexcept
{
    int dx = std::abs(p1.x - p0.x);
    int dy = std::abs(p1.y - p0.y);
    int sx = (p0.x < p1.x) ? 1 : -1;
    int sy = (p0.y < p1.y) ? 1 : -1;
    int err = dx - dy;

    while(true)
    {
        draw_point({p0.x, p0.y}, color);
        if(p0.x == p1.x && p0.y == p1.y)
        {
            break;
        }
        int e2 = 2 * err;
        if (e2 > -dy)
        {
            err -= dy;
            p0.x += sx;
        }
        if (e2 < dx)
        {
            err += dx;
            p0.y += sy;
        }
    }
}

template<typename color_type>
void
pnmstream::PNMDrawer<color_type>::
fill_rectangle(PointI p, size_t w, size_t h, color_type color) noexcept
{
    const long long width  = static_cast<long long>(buffer_.width());
    const long long height = static_cast<long long>(buffer_.height());

    const long long x0 = std::max<long long>(p.x, 0);
    const long long y0 = std::max<long long>(p.y, 0);
    const long long x1 = std::min<long long>(
        static_cast<long long>(p.x) + static_cast<long long>(std::min(w, buffer_.width())),
        width);
    const long long y1 = std::min<long long>(
        static_cast<long long>(p.y) + static_cast<long long>(std::min(h, buffer_.height())),
        height);

    for(long long row = y0; row < y1; ++row)
    {
        for(long long col = x0; col < x1; ++col)
        {
            buffer_(static_cast<size_t>(col), static_cast<size_t>(row)) = color;
        }
    }
}

template<typename color_type>
void
pnmstream::PNMDrawer<color_type>::
draw_row(PointI p, size_t n, color_type color) noexcept
{
    if(p.y < 0 || static_cast<size_t>(p.y) >= buffer_.height())
    {
        return;
    }

    const long long width = static_cast<long long>(buffer_.width());
    const long long start = std::max<long long>(p.x, 0);
    const long long end = std::min<long long>(
        static_cast<long long>(p.x) + static_cast<long long>(std::min(n, buffer_.width())),
        width);

    for(long long x = start; x < end; ++x)
    {
        buffer_(static_cast<size_t>(x), static_cast<size_t>(p.y)) = color;
    }
}

template<typename color_type>
void
pnmstream::PNMDrawer<color_type>::
draw_col(PointI p, size_t n, color_type color) noexcept
{
    if(p.x < 0 || static_cast<size_t>(p.x) >= buffer_.width())
    {
        return;
    }

    const long long height = static_cast<long long>(buffer_.height());
    const long long start = std::max<long long>(p.y, 0);
    const long long end = std::min<long long>(
        static_cast<long long>(p.y) + static_cast<long long>(std::min(n, buffer_.height())),
        height);

    for(long long y = start; y < end; ++y)
    {
        buffer_(static_cast<size_t>(p.x), static_cast<size_t>(y)) = color;
    }
}

template<typename color_type>
void
pnmstream::PNMDrawer<color_type>::
draw_rectangle(PointI p, size_t w, size_t h, color_type color) noexcept
{
    if(w == 0 || h == 0)
    {
        return;
    }

    const long long width  = static_cast<long long>(buffer_.width());
    const long long height = static_cast<long long>(buffer_.height());

    const long long x0 = std::max<long long>(p.x, 0);
    const long long y0 = std::max<long long>(p.y, 0);
    const long long x1 = std::min<long long>(
        static_cast<long long>(p.x) + static_cast<long long>(std::min(w, buffer_.width())),
        width);
    const long long y1 = std::min<long long>(
        static_cast<long long>(p.y) + static_cast<long long>(std::min(h, buffer_.height())),
        height);

    if(x0 >= x1 || y0 >= y1)
    {
        return;
    }

    for(long long x = x0; x < x1; ++x)
    {
        buffer_(static_cast<size_t>(x), static_cast<size_t>(y0)) = color;
        buffer_(static_cast<size_t>(x), static_cast<size_t>(y1 - 1)) = color;
    }
    for(long long y = y0; y < y1; ++y)
    {
        buffer_(static_cast<size_t>(x0), static_cast<size_t>(y)) = color;
        buffer_(static_cast<size_t>(x1 - 1), static_cast<size_t>(y)) = color;
    }
}


}   // namespace pnmstream
