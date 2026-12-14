#pragma once

#include "Mat.hpp"
#include "Vec.hpp"

namespace pnmstream
{

template<typename Type, size_t N>
void convolution(const Matrix<Type, N>& kernel, vec2 pos, int width, int height, Matrix<Type, N>& buffer)
{
    kernel.cols();
}

} // namespace pnmstream
