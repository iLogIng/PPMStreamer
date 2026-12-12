#pragma once

#include "BasicBuffer.hpp"
#include "../../pixel/Grayscale.hpp"

namespace pnmstream
{

class PGMBuffer
    : public BasicBuffer<Grayscale>
{
public:
    using BasicBuffer<Grayscale>::BasicBuffer;

    PGMBuffer() = default;
    PGMBuffer(const PGMBuffer&) = delete;
    PGMBuffer& operator =(const PGMBuffer&) = delete;
    PGMBuffer(PGMBuffer&&) noexcept = default;
    PGMBuffer& operator =(PGMBuffer&&) noexcept = default;
    ~PGMBuffer() override = default;
};

} // namespace pnmstream
