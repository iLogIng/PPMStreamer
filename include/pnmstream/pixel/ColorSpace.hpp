#pragma once

namespace pnmstream
{

struct HSV
{
    float h;    // 色相     [0.f, 360.f]
    float s;    // 饱和度   [0.f, 1.f]
    float v;    // 明度     [0.f, 1.f]
};

struct HSL
{
    float h;    // 色相     [0.f, 360.f]
    float s;    // 饱和度   [0.f, 1.f]
    float l;    // 亮度     [0.f, 1.f]
};

} // namespace pnmstream
