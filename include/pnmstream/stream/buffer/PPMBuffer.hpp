#pragma once

#include "BasicBuffer.hpp"
#include "../../pixel/RGB.hpp"

namespace pnmstream
{

class PPMBuffer
    : public BasicBuffer<RGB>
{
public:
    using BasicBuffer<RGB>::BasicBuffer;

    PPMBuffer() = default;
    PPMBuffer(const PPMBuffer&) = delete;
    PPMBuffer& operator =(const PPMBuffer&) = delete;
    PPMBuffer(PPMBuffer&&) noexcept = default;
    PPMBuffer& operator =(PPMBuffer&&) noexcept = default;
    ~PPMBuffer() override = default;
};

}   // namespace pnmstream
