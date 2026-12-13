#pragma once

#include "pnmstream.hpp"

namespace rtiow
{

template<typename ColorT>
static inline void draw_first_ppm(pnmstream::PNMDrawer<ColorT> &drawer, int width, int height)
{
    for (int i = 0; i < height; ++i) {
        for (int j = 0; j < width; ++j) {
            auto pixel_color = pnmstream::RGB(
                double(j)/(width - 1) * 0xFF,
                double(i)/(height - 1) * 0xFF,
                0);
            drawer.draw_point({j, i}, pixel_color);
        }
    }
}

} // namespace rtiow
