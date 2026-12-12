#pragma once

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "PNMBuffer.hpp"

namespace pnmstream
{

// Shared storage implementation for the concrete PNM buffers.
//
// The public PNMBuffer interface is kept so that PNMDrawer and PNMStream can
// stay format-agnostic.  PPMBuffer / PGMBuffer / PBMBuffer only differ in the
// pixel type and the default background colour, so all of the storage logic
// lives here.
template<typename color_type_>
class BasicBuffer
    : public PNMBuffer<color_type_>
{
public:
    using color_type = color_type_;
    using buffer_type = std::vector<color_type>;
    using base_type = PNMBuffer<color_type>;

private:
    buffer_type pixels_;
    size_t width_ = 0;
    size_t height_ = 0;

    static size_t checked_area(size_t width, size_t height)
    {
        if(width != 0 && height > std::numeric_limits<size_t>::max() / width)
        {
            throw std::length_error("BUFFER DIMENSIONS OVERFLOW");
        }
        return width * height;
    }

public:
    BasicBuffer() = default;

    BasicBuffer(size_t width, size_t height, color_type bk_color = color_type{})
        : pixels_(checked_area(width, height), bk_color)
        , width_(width)
        , height_(height)
    {}

    BasicBuffer(const BasicBuffer&) = delete;
    BasicBuffer& operator =(const BasicBuffer&) = delete;

    BasicBuffer(BasicBuffer&& other) noexcept
        : pixels_(std::move(other.pixels_))
        , width_(other.width_)
        , height_(other.height_)
    {
        other.width_ = 0;
        other.height_ = 0;
    }

    BasicBuffer& operator =(BasicBuffer&& other) noexcept
    {
        if(&other != this)
        {
            pixels_ = std::move(other.pixels_);
            width_ = other.width_;
            height_ = other.height_;
            other.width_ = 0;
            other.height_ = 0;
        }
        return *this;
    }

    ~BasicBuffer() override = default;

public:
    size_t width() const noexcept override
    {
        return width_;
    }

    size_t height() const noexcept override
    {
        return height_;
    }

    size_t size() const noexcept override
    {
        return pixels_.size();
    }

    size_t bytes() const noexcept override
    {
        return pixels_.size() * sizeof(color_type);
    }

    const color_type* data() const noexcept override
    {
        return pixels_.data();
    }

    color_type* data() noexcept override
    {
        return pixels_.data();
    }

    buffer_type& buffer() noexcept override
    {
        return pixels_;
    }

    const buffer_type& buffer() const noexcept override
    {
        return pixels_;
    }

    bool empty() const noexcept override
    {
        return pixels_.empty();
    }

    void reset(size_t width, size_t height, color_type color = color_type{}) override
    {
        pixels_.assign(checked_area(width, height), color);
        width_ = width;
        height_ = height;
    }

private:
    void check_bounds(size_t x, size_t y) const override
    {
        if(x >= width_ || y >= height_)
        {
            throw std::out_of_range("OUT OF FILE BUFFER RANGE");
        }
    }

public:
    color_type& operator ()(size_t x, size_t y) noexcept override
    {
        return pixels_[x + y * width_];
    }

    const color_type& operator ()(size_t x, size_t y) const noexcept override
    {
        return pixels_[x + y * width_];
    }

    color_type& at(size_t x, size_t y) override
    {
        check_bounds(x, y);
        return pixels_[x + y * width_];
    }

    const color_type& at(size_t x, size_t y) const override
    {
        check_bounds(x, y);
        return pixels_[x + y * width_];
    }

    color_type& operator [](size_t n) noexcept override
    {
        return pixels_[n];
    }

    const color_type& operator [](size_t n) const noexcept override
    {
        return pixels_[n];
    }

    void clear() noexcept override
    {
        pixels_.clear();
        width_ = 0;
        height_ = 0;
    }
};

}   // namespace pnmstream
