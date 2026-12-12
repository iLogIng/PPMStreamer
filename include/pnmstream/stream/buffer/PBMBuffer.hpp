#pragma once

#include "BasicBuffer.hpp"
#include "../../pixel/Binary.hpp"

namespace pnmstream
{

class PBMBuffer
    : public BasicBuffer<Binary>
{
public:
    using BasicBuffer<Binary>::BasicBuffer;

    PBMBuffer() = default;
    PBMBuffer(const PBMBuffer&) = delete;
    PBMBuffer& operator =(const PBMBuffer&) = delete;
    PBMBuffer(PBMBuffer&&) noexcept = default;
    PBMBuffer& operator =(PBMBuffer&&) noexcept = default;
    ~PBMBuffer() override = default;
};

} // namespace pnmstream
