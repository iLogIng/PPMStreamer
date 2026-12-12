# math (向量与矩阵数学库)

> ***include/pnmstream/math/Vec.hpp***
> ***include/pnmstream/math/Mat.hpp***
>
> 泛型向量（vec2/vec3/vec4）与矩阵（mat2/mat3/mat4）数学库，支持 `float` / `double`，纯头文件实现。
>
> 依赖:
> ***\<cmath>***
> ***\<utility>***
> ***\<memory>***
> ***\<array>***
> ***\<stdexcept>***
> ***\<initializer_list>***
>

## 结构

所有定义位于 ***namespace pnmstream*** 命名空间中。

---

## Vector

> ***include/pnmstream/math/Vec.hpp***

```cpp
template<typename T, size_t N>
struct Vector;
```

### 类型别名

| 类型 | 定义 |
|------|------|
| `vec2` | `Vector<float, 2>` |
| `vec3` | `Vector<float, 3>` |
| `vec4` | `Vector<float, 4>` |
| `vec2d` | `Vector<double, 2>` |
| `vec3d` | `Vector<double, 3>` |
| `vec4d` | `Vector<double, 4>` |

### 成员函数

| 函数 | 返回值 | 说明 |
|------|--------|------|
| `Vector()` | — | 默认构造函数，所有分量初始化为 0 |
| `Vector(T val)` | — | 标量构造函数，所有分量设为 val |
| `Vector(T x, T y)` | — | 二维构造（仅 vec2） |
| `Vector(T x, T y, T z)` | — | 三维构造（仅 vec3） |
| `Vector(T x, T y, T z, T w)` | — | 四维构造（仅 vec4） |
| `x()` | `T` | 第 1 分量 |
| `y()` | `T` | 第 2 分量 |
| `z()` | `T` | 第 3 分量 |
| `w()` | `T` | 第 4 分量 |
| `length_squared()` | `T` | 模长平方 |
| `length()` | `T` | 向量模长 |
| `near_zero(eps)` | `bool` | 所有分量是否都接近 0 |
| `normalize()` | `Vector` | 归一化；零向量返回零向量 |
| `operator [](size_t i)` | `T&` | 下标访问 |

### 运算符

| 运算符 | 说明 |
|--------|------|
| `+` / `-` | 逐分量加减 |
| `*` / `/` | 逐分量乘除 |
| `* T` / `/ T` | 标量乘除 |
| `T + v` / `T * v` | 标量左运算（反向运算符） |
| `-v` | 一元负号 |
| `+=` / `-=` / `*=` / `/=` | 复合赋值 |
| `==` / `!=` | 逐分量相等比较 |

### 自由函数

| 函数 | 返回值 | 说明 |
|------|--------|------|
| `dot(v1, v2)` | `T` | 点积 |
| `cross(v1, v2)` | `T` / `vec3` | 二维返回标量，三维返回 vec3 |
| `normalize(v)` | `Vector` | 归一化（单位向量） |
| `length(v)` | `T` | 向量模长 |
| `length_squared(v)` | `T` | 模长平方 |

---

## Matrix

> ***include/pnmstream/math/Mat.hpp***

```cpp
template<typename T, size_t N>
struct Matrix;
```

### 类型别名

| 类型 | 定义 |
|------|------|
| `mat2` | `Matrix<float, 2>` |
| `mat3` | `Matrix<float, 3>` |
| `mat4` | `Matrix<float, 4>` |

### 静态方法

| 方法 | 返回值 | 说明 |
|------|--------|------|
| `identity()` | `Matrix` | 单位矩阵 |

### 成员函数

| 函数 | 说明 |
|------|------|
| `operator ()(row, col)` | 带边界检查的访问（越界抛 `std::runtime_error`） |
| `transpose()` | 转置矩阵 |

### 运算符

| 运算符 | 说明 |
|--------|------|
| `+` / `-` | 矩阵加减 |
| `*` | 矩阵乘法 |
| `* T` | 标量乘 |
| `==` / `!=` | 逐元素相等比较 |

### constexpr 约束

- **Vector**: 构造、逐分量算术、`length_squared()` 为 `constexpr` + `noexcept`；
  `length()` / `normalize()` 因 `std::sqrt` 不是 `constexpr`，只保证 `noexcept`。
- **Matrix**: `operator()` 因边界检查含 `throw`，不能标记 `constexpr`；其余操作 `noexcept`。
  注意：部分 `noexcept` 算术内部仍会调用带检查的 `operator()`，越界时理论上会 `std::terminate`；
  目前所有内部索引都在范围内。

---

## Utils

> ***include/pnmstream/math/Utils.hpp***

标量常量和数值工具，不包含随机数、几何或颜色转换。

### 常量

| 名称 | 说明 |
|------|------|
| `PI<T>` / `TWO_PI<T>` / `HALF_PI<T>` / `INV_PI<T>` | 以 `std::numbers` 为基础 |
| `INF<T>` | 正无穷；用于 interval 的初值、光线 `tmax` |
| `EPS<T>` | 机器 epsilon；**不是**射线偏移量 |

### 函数

| 函数 | 说明 |
|------|------|
| `radians(deg)` / `degrees(rad)` | 角度转换 |
| `degrees_to_radians(deg)` / `radians_to_degrees(rad)` | 与教程命名对齐的别名 |
| `wrap_angle(rad)` | 归一到 `[0, 2π)` |
| `clamp(v, lo, hi)` | 夹取；NaN 归到 `lo` |
| `saturate(v)` | 夹到 `[0, 1]` |
| `lerp(a, b, t)` | `a + (b - a) * t`，参数顺序为 `(a, b, t)` |
| `smoothstep(e0, e1, x)` | Hermite 平滑插值 |
| `ceil_div(v, d)` / `align_up(v, a)` | 行字节、stride 等整数计算 |

`lerp` 是泛型的：标量、`Vector` 都可使用；`PI` 等常量基于 C++20 的
`<numbers>`，不再手写十进制常量。
