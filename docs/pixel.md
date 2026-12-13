# pixel (像素模型)

> ***include/pnmstream/pixel/RGB.hpp***
> ***include/pnmstream/pixel/RGBA.hpp***
> ***include/pnmstream/pixel/Grayscale.hpp***
> ***include/pnmstream/pixel/Binary.hpp***
> ***include/pnmstream/pixel/ColorChannel.hpp***
> ***include/pnmstream/pixel/ColorOps.hpp***
> ***include/pnmstream/pixel/ColorConvert.hpp***
> ***include/pnmstream/pixel/ColorSpace.hpp***
> ***include/pnmstream/pixel/Point.hpp***
> ***include/pnmstream/pixel/Pixel.hpp***
>
> 色彩模型、颜色操作与坐标点定义。
>
> 依赖:
> ***\<cstdint>***
> ***\<cmath>***
> ***\<type_traits>***
>

## 结构

颜色层分成“存储类型”和“操作层”两部分：

```text
RGB / RGBA / Grayscale / Binary     存储：通道、构造、相等、打包
        ▲
        │
ColorChannel                        quantize / dequantize
ColorOps                            mix / complement / to_*
ColorConvert                        linear ↔ display / gamma
ColorSpace                          HSV / HSL / luminance
```

存储类型只依赖 `ColorChannel`；跨类型转换和算法都在自由函数层。

---

## RGB

> ***include/pnmstream/pixel/RGB.hpp***

```cpp
struct RGB {
    uint8_t r, g, b;
};
```

RGB 888 存储类型，24 位真彩色。

### 构造函数

| 构造方式 | 说明 |
|----------|------|
| `RGB()` | 默认黑 |
| `RGB(r, g, b)` | 三个整型通道 |
| `RGB(rf, gf, bf)` | 三个浮点通道，按 `[0,1]` 量化；`RGB(0.5f, 0.25f, 1.0f)` |
| `RGB(color)` | 从 `uint32_t` 构造：`0x00RRGGBB` |
| `RGB(RGB&&)` / `RGB(const RGB&)` | 移动/拷贝 |

### 成员函数

| 函数 | 说明 |
|------|------|
| `to_int()` | 打包为 `0x00RRGGBB` |
| `reset(r, g, b)` | 整型通道重置 |
| `reset(rf, gf, bf)` | 浮点通道重置（量化） |
| `operator==` / `!=` | 通道相等 |

> `mix`、`complement`、`to_grayscale` 等已移到 [ColorOps](#colorops)；
> `RGB` 不再包含 gamma、HSV 或混合逻辑。

### 静态颜色

`red()` `green()` `blue()` `yellow()` `magenta()` `cyan()`
`white()` `black()` `gray()` `orange()` `purple()` `pink()`
`brown()` `navy()` `teal()` `olive()` `maroon()` `violet()`
`indigo()` `gold()` `silver()` `coral()` `salmon()` `lime()`
`turquoise()` `lavender()` `chocolate()`

---

## RGBA

> ***include/pnmstream/pixel/RGBA.hpp***

```cpp
struct RGBA {
    uint8_t r, g, b, a;
};
```

RGBA 存储类型，32 位（RGB + Alpha）。

### 构造函数

| 构造方式 | 说明 |
|----------|------|
| `RGBA()` | 全 0 |
| `RGBA(r, g, b, a)` | 四个整型通道 |
| `RGBA(rf, gf, bf, af)` | 四个浮点通道，量化；`RGBA(0.5f, 0.25f, 1.0f, 1.0f)` |
| `RGBA(color)` | 从 `uint32_t` 构造：`0xRRGGBBAA` |

### 成员函数

| 函数 | 说明 |
|------|------|
| `to_int()` | 打包为 `0xRRGGBBAA` |
| `reset(r, g, b, a)` | 整型通道重置 |
| `reset(rf, gf, bf, af)` | 浮点通道重置（量化） |
| `operator==` / `!=` | 通道相等 |

`to_rgb` / `to_rgba` / `complement` 等见 [ColorOps](#colorops)。

---

## Grayscale

> ***include/pnmstream/pixel/Grayscale.hpp***

```cpp
struct Grayscale {
    uint8_t g;
};
```

单通道灰度存储类型。

### 构造函数与成员

| 形式 | 说明 |
|------|------|
| `Grayscale()` | 0x00 |
| `Grayscale(val)` | 字节值 |
| `Grayscale(f)` | 浮点 `[0,1]`，量化 |
| `reset(val)` / `reset(f)` | 字节/浮点重置 |
| `operator==` / `!=` | 灰度值相等 |
| `black()` / `white()` | 静态颜色 |

`to_rgb` / `to_rgba` / `to_grayscale` / `mix` 见 [ColorOps](#colorops)。

---

## Binary

> ***include/pnmstream/pixel/Binary.hpp***

```cpp
struct Binary {
    uint8_t c;   // 0 = White, 1 = Black
};
```

二值存储类型，遵循 PBM 约定：0 白，1 黑。

### 构造函数与成员

| 形式 | 说明 |
|------|------|
| `Binary()` | 白色 |
| `Binary(val)` | 非零→黑 |
| `Binary(f)` | 非零浮点→黑 |
| `reset(val)` | 重置位值 |
| `is_white()` / `is_black()` | 位值查询 |
| `white()` / `black()` | 静态颜色 |
| `operator==` / `!=` | 位值相等 |

`to_binary` / `to_rgb` / `to_grayscale` 等见 [ColorOps](#colorops)。

---

## ColorChannel

> ***include/pnmstream/pixel/ColorChannel.hpp***

```cpp
uint8_t quantize(float unit) noexcept;   // [0,1] -> byte
float   dequantize(uint8_t byte) noexcept;
```

所有颜色类型共用的通道量化：

- `quantize`：NaN/负数→0，≥1→255，否则四舍五入；
- `dequantize`：字节 → `[0,1]`。

浮点通道构造函数、`reset(float...)` 和 `ColorOps` 内部都使用这两个函数。

---

## ColorOps

> ***include/pnmstream/pixel/ColorOps.hpp***

### 混合与互补

```cpp
RGB       mix(const RGB&, const RGB&, float t) noexcept;
RGBA      mix(const RGBA&, const RGBA&, float t) noexcept;
Grayscale mix(const Grayscale&, const Grayscale&, float t) noexcept;

RGB  complement(const RGB&) noexcept;
RGBA complement(const RGBA&) noexcept;   // 保留 Alpha
```

### 类型转换

```cpp
RGB to_rgb(const RGBA&) noexcept;
RGB to_rgb(const Grayscale&) noexcept;
RGB to_rgb(const Binary&) noexcept;

RGBA to_rgba(const RGB&, uint8_t alpha = 0xFF) noexcept;
RGBA to_rgba(const Grayscale&, uint8_t alpha = 0xFF) noexcept;
RGBA to_rgba(const Binary&, uint8_t alpha = 0xFF) noexcept;

Grayscale to_grayscale(const RGB&) noexcept;
Grayscale to_grayscale(const RGBA&) noexcept;
Grayscale to_grayscale(const Binary&) noexcept;

Binary to_binary(const RGB&) noexcept;
Binary to_binary(const RGBA&) noexcept;
Binary to_binary(const Grayscale&) noexcept;
```

`to_grayscale(RGB)` 使用 `ColorSpace::luminance`（Rec.601）。

`to_binary` 当前策略：

- RGB/RGBA：任一颜色通道非零 → 黑；RGBA 的 Alpha 被忽略；
- Grayscale：只有精确 0 → 黑，其余 → 白。

---

## ColorConvert

> ***include/pnmstream/pixel/ColorConvert.hpp***

```cpp
using color3f = Vector<float, 3>;
using color3d = Vector<double, 3>;

enum class Gamma { Linear, Gamma2, SRGB };

template<typename T>
RGB from_linear(const Vector<T, 3>& linear,
                Gamma gamma = Gamma::Gamma2,
                T exposure = T{1}) noexcept;

color3f to_linear(const RGB&, Gamma gamma = Gamma::Gamma2) noexcept;
```

渲染时用线性光累积，写出 P6 前调用 `from_linear`：

1. 乘曝光；
2. <=0 和 NaN → 0，>1 截断；
3. `Linear` 不变、`Gamma2` 取 `sqrt`（教程做法）、`SRGB` 用 sRGB 曲线；
4. `quantize` 到 `[0,255]`。

`to_linear` 是反向解码；8-bit 量化不可逆，往返误差在 1 个字节以内。

---

## ColorSpace

> ***include/pnmstream/pixel/ColorSpace.hpp***

```cpp
struct HSV { float h = 0, s = 0, v = 0; };
struct HSL { float h = 0, s = 0, l = 0; };

HSV     rgb_to_hsv(const RGB&);
RGB     hsv_to_rgb(const HSV&);
HSV     color_to_hsv(const color3f&);
color3f hsv_to_color(const HSV&);

HSL     rgb_to_hsl(const RGB&);
RGB     hsl_to_rgb(const HSL&);
HSL     color_to_hsl(const color3f&);
color3f hsl_to_color(const HSL&);

float wrap_hue(float degrees) noexcept;
float luminance(const RGB&) noexcept;      // Rec.601，显示空间
float luminance(const color3f&) noexcept;  // Rec.709，线性空间
```

HSV/HSL 是**显示参照色**空间：`RGB` 直接使用；`color3f` 输入必须是已经
gamma 编码的显示色，不要把线性 HDR 直接传进来。

`luminance` 的两套权重不要混用：8-bit 显示色用 Rec.601，线性光用 Rec.709。

---

## Point

> ***include/pnmstream/pixel/Point.hpp***

```cpp
template<typename Ty>
struct Point {
    Ty x, y;
};
```

二维像素坐标模板（整数或浮点），是栅格坐标，不是 3D 几何点。

### 类型别名

| 类型 | 定义 |
|------|------|
| `PointI` | `Point<int>` |
| `PointF` | `Point<float>` |
| `PointD` | `Point<double>` |

### 构造函数

| 构造方式 | 说明 |
|----------|------|
| `Point()` | 默认构造 (0, 0) |
| `Point(x, y)` | 坐标构造 |
| `Point(pair)` | 从 `std::pair` 构造 |
| `Point(Point<U>&)` | 跨类型转换构造（如 `PointF` → `PointI`） |

---

## Pixel (Class)

> ***include/pnmstream/pixel/Pixel.hpp***

```cpp
template<typename T>
class Pixel {
    Point<T> point_;
    RGBA color_;
};
```

颜色 + 位置组合。用于表示一个带有坐标的像素点。

### 成员函数

| 函数 | 返回值 | 说明 |
|------|--------|------|
| `color()` | `RGBA&` | 颜色引用 |
| `point()` | `Point<T>&` | 坐标引用 |
