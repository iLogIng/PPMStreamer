# stream (文件流)

> ***include/pnmstream/stream/PNMStream.hpp***
> ***include/pnmstream/stream/OpenMode.hpp***
>
> PNM（PPM/PGM/PBM）文件读写流模板，通过模板参数 `BufferT` 派生子类。提供 open / read / save / close 完整生命周期管理。
>
> 依赖:
> ***[buffer module](./buffer.md)*** — BufferT 类型参数
> ***\<fstream>***
> ***\<string>***
> ***\<stdexcept>***
>

## 结构

所有定义位于 ***namespace pnmstream*** 命名空间中。

```cpp
template<typename BufferT = PPMBuffer>
class PNMStream {
    using color_type = typename BufferT::color_type;
};
```

`BufferT` 必须是 `PNMBuffer<color_type>` 的子类（`static_assert` 校验）。

---

## PNM 格式特征

通过模板特化 `pnm_format_traits<BufferT>` 描述各格式的差异：

| 特化 | 魔数 | 有色深 |
|------|------|--------|
| `pnm_format_traits<PPMBuffer>` | `"P6"` | 是 |
| `pnm_format_traits<PGMBuffer>` | `"P5"` | 是 |
| `pnm_format_traits<PBMBuffer>` | `"P4"` | 否 |

---

## 构造函数

| 构造方式 | 说明 |
|----------|------|
| `PNMStream()` | 默认构造（空） |
| `PNMStream(filename, width, height, color_depth, bk_color, mode)` | 打开并初始化 |
| `PNMStream(filename, scale, w, h, color_depth, bk_color, mode)` | 等比缩放初始化 |

---

## 成员函数

### 打开/关闭

| 函数 | 返回值 | 说明 |
|------|--------|------|
| `open(filename, w, h, depth, color, mode)` | `PNMStream&` | 写入模式，创建文件 + 写入头信息 |
| `open(filename, scale, w, h, depth, color, mode)` | `PNMStream&` | 等比缩放版本 |
| `read(filename)` | `PNMStream&` | 只读打开，解析头信息 + 加载像素数据（不再要求写权限） |
| `save()` | `void` | 将缓冲区写回文件；读取模式下等价于 `save_as(源路径)` |
| `save_as(filename)` | `void` | 从内存完整写出一份新文件（头 + 数据），可用于另存/替换 |
| `close()` | `void` | 写入模式自动 `save()` 后关闭；读取模式只关闭 |

### 查询

| 函数 | 返回值 | 说明 |
|------|--------|------|
| `buffer()` | `PNMBuffer<color_type>&` | 缓冲区引用 |
| `is_open()` | `bool` `noexcept` | 文件是否已打开 |
| `eof()` | `bool` `noexcept` | 是否到达文件尾 |

---

## PNMHeader

> ***include/pnmstream/stream/PNMHeader.hpp***

```cpp
struct PNMHeader {
    std::string magic;
    size_t width, height;
    int maxval;
    bool has_maxval;
    std::streamoff data_offset;
};

PNMHeader read_pnm_header(std::istream& in, const std::string& source = {});
```

P1–P6 共用的头解析器。`ppm_file_info()` 与 `PNMStream::read()` 使用同一份实现，
因此 CRLF、注释、P4 无 maxval 的行为一致。PFM（`PF`/`Pf`）暂不支持。

---

## 元信息查询

```cpp
ppm_meta_info ppm_file_info(const std::string& filename);
void verify_ppm_file(const std::string& filename,
                     size_t expected_width,
                     size_t expected_height);
```

### ppm_meta_info

| 字段 | 类型 | 说明 |
|------|------|------|
| `magic` | `std::string` | 魔数字符串 |
| `width` | `size_t` | 图像宽度 |
| `height` | `size_t` | 图像高度 |
| `color_depth` | `int` | 色深 |
| `file_size` | `size_t` | 文件大小 |
| `pixels_size` | `size_t` | 像素数据大小 |

---

## OpenMode

> ***include/pnmstream/stream/OpenMode.hpp***

```cpp
enum class OpenMode {
    Read,   // in | binary
    Write,  // out | binary | trunc
    Alter   // in | out | binary
};
```

| 枚举值 | 打开模式 | 用途 |
|--------|----------|------|
| `Read` | `in \| binary` | 只读；`read()` 使用 |
| `Write` | `out \| binary \| trunc` | 写入（创建/覆盖） |
| `Alter` | `in \| out \| binary` | 读写（保留给原地修改） |

> `read()` 不再使用 `Alter`，所以只读文件也能正常读取。写入模式在析构时自动 `save()`；
> 读取模式析构时只关闭文件，不会把读入的内容写回。
> 析构函数会吞掉保存异常；需要可靠落盘时请显式调用 `save()` 或 `close()`。

---

## 读写流程

### 写入

```
open() → 写入头信息（魔数 + 宽高 + 色深） → reset 缓冲区 → save()
→ 写入像素数据 → close()
```

### 读取

```
read() → 只读打开 → 解析魔数/宽高/maxval（共享 PNMHeader） → 消费一个分隔符
→ 校验文件长度 → reset 缓冲区 → 读取像素数据（maxval != 255 时缩放到 8-bit；
PBM 按位解包） → 关闭由析构函数完成
```

头解析规则：
- 支持 token 之间的注释和 CRLF；`\r\n` 按一个分隔符处理。
- 头与光栅之间只消费**一个**空白字符，不再使用 `std::ws`，因此首像素为 `0x09/0x0A/0x0D/0x20` 也不会被吞掉。
- maxval 支持 `[1, 255]`；读入时线性缩放到 0–255，写出时再缩放到目标 maxval。
- 16-bit（maxval > 255）目前会明确抛出异常，而不是静默读出半张图。

### 格式特化

- **PPM / PGM**: 二进制格式读写，`buffer_.data()` 直接 `read`/`write`
- **PBM**: 按位打包/解包，每像素 1 bit，每 8 像素打包为 1 字节
