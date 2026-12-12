#pragma once

#include "OpenMode.hpp"
#include "PNMHeader.hpp"
#include "buffer/PNMBuffer.hpp"
#include "buffer/PPMBuffer.hpp"
#include "buffer/PGMBuffer.hpp"
#include "buffer/PBMBuffer.hpp"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace pnmstream
{

// PNM format traits 扩展新格式时特化该模板
template<typename BufferT>
struct pnm_format_traits;

template<>
struct pnm_format_traits<PPMBuffer>
{
    static constexpr const char* magic = "P6";
    static constexpr bool has_color_depth = true;
};

template<>
struct pnm_format_traits<PGMBuffer>
{
    static constexpr const char* magic = "P5";
    static constexpr bool has_color_depth = true;
};

template<>
struct pnm_format_traits<PBMBuffer>
{
    static constexpr const char* magic = "P4";
    static constexpr bool has_color_depth = false;
};

// PPM 文件元信息结构
struct ppm_meta_info
{
    std::string magic;
    size_t width = 0;
    size_t height = 0;
    int color_depth = 0;
    size_t file_size = 0;
    size_t pixels_size = 0;
};

ppm_meta_info ppm_file_info(const std::string& filename);
void verify_ppm_file(const std::string& filename, size_t expected_width, size_t expected_height);

namespace detail
{

inline size_t checked_mul(size_t a, size_t b, const char* what)
{
    if(a != 0 && b > std::numeric_limits<size_t>::max() / a)
    {
        throw std::length_error(what);
    }
    return a * b;
}

}   // namespace detail

// 通用 PNMStream 模板
template<typename BufferT = PPMBuffer>
class PNMStream
{
    static_assert(std::is_base_of_v<PNMBuffer<typename BufferT::color_type>, BufferT>,
                  "BufferT must derive from PNMBuffer<color_type>");

public:
    using color_type = typename BufferT::color_type;

private:
    std::fstream file_;
    BufferT buffer_;
    int color_depth_ = 255;
    std::streampos header_size_ = 0;
    OpenMode mode_ = OpenMode::Write;
    std::string file_path_;

private:
    void open_file(const std::string& filename, OpenMode mode);
    void init_header(size_t w, size_t h, int c);
    void write_header(std::ostream& out, size_t w, size_t h, int maxval);
    void write_data(std::ostream& out);

    static uint8_t scale_from_maxval(uint8_t value, int maxval) noexcept;
    static uint8_t scale_to_maxval(uint8_t value, int maxval) noexcept;

public:
    PNMStream() = default;

    PNMStream(const std::string& filename,
              size_t width, size_t height,
              int color_depth = 255,
              color_type bk_color = color_type{},
              OpenMode mode = OpenMode::Write);

    PNMStream(const std::string& filename,
              size_t scale, size_t w, size_t h,
              int color_depth = 255,
              color_type bk_color = color_type{},
              OpenMode mode = OpenMode::Write);

    PNMStream(const PNMStream&) = delete;
    PNMStream& operator=(const PNMStream&) = delete;

    ~PNMStream();

    // 写入模式，创建/打开文件，写入头信息
    PNMStream& open(const std::string& filename,
                    size_t width, size_t height,
                    int color_depth = 255,
                    color_type bk_color = color_type{},
                    OpenMode mode = OpenMode::Write);

    PNMStream& open(const std::string& filename,
                    size_t scale, size_t w, size_t h,
                    int color_depth = 255,
                    color_type bk_color = color_type{},
                    OpenMode mode = OpenMode::Write);

    // 读取模式，打开文件，解析头信息，加载像素数据
    PNMStream& read(const std::string& filename);

    // 保存，将缓冲写入文件
    void save();

    // 从内存完整写出一份新文件（可用于只读读入后另存，或原子替换）
    void save_as(const std::string& filename);

    // 关闭文件流；写入模式会自动 save()，读取模式只关闭
    void close();

    PNMBuffer<color_type>& buffer() noexcept;
    const PNMBuffer<color_type>& buffer() const noexcept;

    bool is_open() const noexcept;
    bool eof() const noexcept;
};

// = = = = = = = =

template<typename BufferT>
PNMStream<BufferT>::
PNMStream(const std::string& filename,
          size_t width, size_t height,
          int color_depth, color_type bk_color,
          OpenMode mode)
{
    open(filename, width, height, color_depth, bk_color, mode);
}

template<typename BufferT>
PNMStream<BufferT>::
PNMStream(const std::string& filename,
          size_t scale, size_t w, size_t h,
          int color_depth, color_type bk_color,
          OpenMode mode)
    : PNMStream(filename,
                detail::checked_mul(w, scale, "SCALED WIDTH OVERFLOW"),
                detail::checked_mul(h, scale, "SCALED HEIGHT OVERFLOW"),
                color_depth, bk_color, mode)
{}

template<typename BufferT>
PNMStream<BufferT>::
~PNMStream()
{
    // close() can throw via save(); never let that escape a destructor.
    try
    {
        close();
    }
    catch(...)
    {}
}

template<typename BufferT>
void
PNMStream<BufferT>::
open_file(const std::string& filename, OpenMode mode)
{
    if(file_.is_open())
    {
        file_.close();
    }
    file_.open(filename, static_cast<std::ios::openmode>(mode));
    if(!file_.is_open())
    {
        throw std::runtime_error("CANNOT OPEN FILE: " + filename);
    }
}

template<typename BufferT>
void
PNMStream<BufferT>::
write_header(std::ostream& out, size_t w, size_t h, int maxval)
{
    using traits = pnm_format_traits<BufferT>;

    out << traits::magic << '\n';
    out << w << ' ' << h << '\n';
    if constexpr(traits::has_color_depth)
    {
        out << maxval << '\n';
    }
}

template<typename BufferT>
void
PNMStream<BufferT>::
init_header(size_t w, size_t h, int c)
{
    write_header(file_, w, h, c);
    file_.flush();
    header_size_ = file_.tellp();
}

template<typename BufferT>
PNMStream<BufferT>&
PNMStream<BufferT>::
open(const std::string& filename,
     size_t width, size_t height,
     int color_depth, color_type bk_color,
     OpenMode mode)
{
    using traits = pnm_format_traits<BufferT>;

    if(mode == OpenMode::Read)
    {
        throw std::invalid_argument("USE PNMStream::read() TO READ A PNM FILE");
    }
    if(width == 0 || height == 0)
    {
        throw std::invalid_argument("PNM DIMENSIONS MUST BE POSITIVE");
    }
    (void)detail::checked_mul(width, height, "PNM DIMENSIONS OVERFLOW");
    if constexpr(traits::has_color_depth)
    {
        if(color_depth < 1 || color_depth > 255)
        {
            throw std::invalid_argument("PNM MAXVAL MUST BE IN [1, 255]");
        }
    }

    color_depth_ = traits::has_color_depth ? color_depth : 1;
    mode_ = mode;
    file_path_ = filename;

    open_file(filename, mode);
    init_header(width, height, color_depth_);
    buffer_.reset(width, height, bk_color);
    return *this;
}

template<typename BufferT>
PNMStream<BufferT>&
PNMStream<BufferT>::
open(const std::string& filename,
     size_t scale, size_t w, size_t h,
     int color_depth, color_type bk_color,
     OpenMode mode)
{
    return open(filename,
                detail::checked_mul(w, scale, "SCALED WIDTH OVERFLOW"),
                detail::checked_mul(h, scale, "SCALED HEIGHT OVERFLOW"),
                color_depth, bk_color, mode);
}

template<typename BufferT>
uint8_t
PNMStream<BufferT>::
scale_from_maxval(uint8_t value, int maxval) noexcept
{
    if(value > maxval)
    {
        value = static_cast<uint8_t>(maxval);
    }
    return static_cast<uint8_t>(
        (static_cast<unsigned>(value) * 255u + static_cast<unsigned>(maxval) / 2u)
        / static_cast<unsigned>(maxval));
}

template<typename BufferT>
uint8_t
PNMStream<BufferT>::
scale_to_maxval(uint8_t value, int maxval) noexcept
{
    return static_cast<uint8_t>(
        (static_cast<unsigned>(value) * static_cast<unsigned>(maxval) + 127u)
        / 255u);
}

template<typename BufferT>
PNMStream<BufferT>&
PNMStream<BufferT>::
read(const std::string& filename)
{
    using traits = pnm_format_traits<BufferT>;

    open_file(filename, OpenMode::Read);
    mode_ = OpenMode::Read;
    file_path_ = filename;

    const PNMHeader header = read_pnm_header(file_, filename);

    if(header.magic != traits::magic)
    {
        throw std::runtime_error("UNEXPECTED MAGIC NUMBER: " + header.magic
                                 + " (expected " + traits::magic + ")");
    }
    if(header.has_maxval != traits::has_color_depth)
    {
        throw std::runtime_error("UNEXPECTED MAXVAL PRESENCE IN: " + filename);
    }
    if constexpr(traits::has_color_depth)
    {
        if(header.maxval > 255)
        {
            throw std::runtime_error("16-BIT PNM IS NOT SUPPORTED YET: " + filename);
        }
    }

    const size_t w = header.width;
    const size_t h = header.height;
    const size_t area = detail::checked_mul(w, h, "PNM DIMENSIONS OVERFLOW");

    size_t row_bytes = 0;
    size_t data_bytes = 0;
    if constexpr(std::is_same_v<BufferT, PPMBuffer>)
    {
        row_bytes = detail::checked_mul(w, 3, "PNM ROW OVERFLOW");
        data_bytes = detail::checked_mul(area, 3, "PNM RASTER OVERFLOW");
    }
    else if constexpr(std::is_same_v<BufferT, PGMBuffer>)
    {
        row_bytes = w;
        data_bytes = area;
    }
    else
    {
        row_bytes = w / 8 + (w % 8 != 0 ? 1 : 0);
        data_bytes = detail::checked_mul(row_bytes, h, "PNM RASTER OVERFLOW");
    }

    // Validate the raster before allocating anything.
    file_.seekg(0, std::ios::end);
    const std::streampos end_pos = file_.tellg();
    if(end_pos == std::streampos(-1))
    {
        throw std::runtime_error("CANNOT DETERMINE FILE SIZE: " + filename);
    }
    const std::streamoff available =
        static_cast<std::streamoff>(end_pos) - header.data_offset;
    if(available < 0 || static_cast<size_t>(available) < data_bytes)
    {
        throw std::runtime_error("TRUNCATED PIXEL DATA IN: " + filename);
    }
    file_.seekg(header.data_offset);
    if(!file_)
    {
        throw std::runtime_error("CANNOT SEEK TO PIXEL DATA IN: " + filename);
    }

    buffer_.reset(w, h);

    const bool needs_scaling = header.has_maxval && header.maxval != 255;

    if constexpr(std::is_same_v<BufferT, PBMBuffer>)
    {
        std::vector<uint8_t> packed(data_bytes);
        file_.read(reinterpret_cast<char*>(packed.data()),
                   static_cast<std::streamsize>(data_bytes));
        if(!file_)
        {
            throw std::runtime_error("FAILED TO READ PIXEL DATA FROM: " + filename);
        }
        for(size_t y = 0; y < h; ++y)
        {
            for(size_t x = 0; x < w; ++x)
            {
                const size_t byte_idx = y * row_bytes + x / 8;
                const size_t bit_idx  = 7 - (x % 8);
                buffer_.data()[y * w + x] = color_type{static_cast<uint8_t>(
                    (packed[byte_idx] >> bit_idx) & 1u)};
            }
        }
    }
    else if(!needs_scaling)
    {
        file_.read(reinterpret_cast<char*>(buffer_.data()),
                   static_cast<std::streamsize>(data_bytes));
        if(!file_)
        {
            throw std::runtime_error("FAILED TO READ PIXEL DATA FROM: " + filename);
        }
    }
    else
    {
        std::vector<uint8_t> row(row_bytes);
        for(size_t y = 0; y < h; ++y)
        {
            file_.read(reinterpret_cast<char*>(row.data()),
                       static_cast<std::streamsize>(row_bytes));
            if(!file_)
            {
                throw std::runtime_error("FAILED TO READ PIXEL DATA FROM: " + filename);
            }

            if constexpr(std::is_same_v<BufferT, PPMBuffer>)
            {
                for(size_t x = 0; x < w; ++x)
                {
                    color_type& px = buffer_(x, y);
                    px.r = scale_from_maxval(row[x * 3 + 0], header.maxval);
                    px.g = scale_from_maxval(row[x * 3 + 1], header.maxval);
                    px.b = scale_from_maxval(row[x * 3 + 2], header.maxval);
                }
            }
            else
            {
                for(size_t x = 0; x < w; ++x)
                {
                    buffer_(x, y).g = scale_from_maxval(row[x], header.maxval);
                }
            }
        }
    }

    header_size_ = std::streampos(header.data_offset);
    color_depth_ = header.has_maxval ? header.maxval : 1;
    return *this;
}

template<typename BufferT>
void
PNMStream<BufferT>::
write_data(std::ostream& out)
{
    if constexpr(std::is_same_v<BufferT, PBMBuffer>)
    {
        const size_t w = buffer_.width();
        const size_t h = buffer_.height();
        const size_t row_bytes = w / 8 + (w % 8 != 0 ? 1 : 0);
        std::vector<uint8_t> packed(row_bytes, 0);
        for(size_t y = 0; y < h; ++y)
        {
            std::fill(packed.begin(), packed.end(), 0);
            for(size_t x = 0; x < w; ++x)
            {
                if(buffer_.data()[y * w + x].is_black())
                {
                    packed[x / 8] |= static_cast<uint8_t>(1u << (7u - (x % 8u)));
                }
            }
            out.write(reinterpret_cast<const char*>(packed.data()),
                      static_cast<std::streamsize>(row_bytes));
        }
    }
    else
    {
        const size_t w = buffer_.width();
        const size_t h = buffer_.height();

        if(color_depth_ == 255)
        {
            out.write(reinterpret_cast<const char*>(buffer_.data()),
                      static_cast<std::streamsize>(buffer_.bytes()));
        }
        else if constexpr(std::is_same_v<BufferT, PPMBuffer>)
        {
            const size_t row_values = detail::checked_mul(w, 3, "PNM ROW OVERFLOW");
            std::vector<uint8_t> row(row_values);
            for(size_t y = 0; y < h; ++y)
            {
                const color_type* src = buffer_.data() + y * w;
                for(size_t x = 0; x < w; ++x)
                {
                    row[x * 3 + 0] = scale_to_maxval(src[x].r, color_depth_);
                    row[x * 3 + 1] = scale_to_maxval(src[x].g, color_depth_);
                    row[x * 3 + 2] = scale_to_maxval(src[x].b, color_depth_);
                }
                out.write(reinterpret_cast<const char*>(row.data()),
                          static_cast<std::streamsize>(row_values));
            }
        }
        else
        {
            std::vector<uint8_t> row(w);
            for(size_t y = 0; y < h; ++y)
            {
                const color_type* src = buffer_.data() + y * w;
                for(size_t x = 0; x < w; ++x)
                {
                    row[x] = scale_to_maxval(src[x].g, color_depth_);
                }
                out.write(reinterpret_cast<const char*>(row.data()),
                          static_cast<std::streamsize>(w));
            }
        }
    }
}

template<typename BufferT>
void
PNMStream<BufferT>::
save_as(const std::string& filename)
{
    using traits = pnm_format_traits<BufferT>;

    if(buffer_.empty())
    {
        throw std::runtime_error("CANNOT SAVE AN EMPTY PNM BUFFER");
    }
    if constexpr(traits::has_color_depth)
    {
        if(color_depth_ < 1 || color_depth_ > 255)
        {
            throw std::runtime_error("PNM MAXVAL MUST BE IN [1, 255]");
        }
    }

    if(file_.is_open())
    {
        // Do not silently leave the previous output file with only a header.
        if(mode_ != OpenMode::Read && filename != file_path_)
        {
            save();
        }
        file_.close();
    }

    std::ofstream out(filename, std::ios::binary | std::ios::trunc);
    if(!out)
    {
        throw std::runtime_error("CANNOT OPEN FILE FOR WRITING: " + filename);
    }

    write_header(out, buffer_.width(), buffer_.height(), color_depth_);
    write_data(out);
    out.flush();
    if(!out)
    {
        throw std::runtime_error("FAILED TO WRITE PNM DATA TO: " + filename);
    }

    file_path_ = filename;
    mode_ = OpenMode::Write;
}

template<typename BufferT>
void
PNMStream<BufferT>::
save()
{
    if(mode_ == OpenMode::Read)
    {
        save_as(file_path_);
        return;
    }

    if(!file_.is_open())
    {
        if(file_path_.empty())
        {
            throw std::runtime_error("NO OUTPUT FILE: CALL open() OR save_as()");
        }
        save_as(file_path_);
        return;
    }

    if(buffer_.empty())
    {
        throw std::runtime_error("CANNOT SAVE AN EMPTY PNM BUFFER");
    }

    file_.seekp(header_size_);
    if(!file_)
    {
        throw std::runtime_error("CANNOT SEEK TO PIXEL DATA FOR WRITING");
    }

    write_data(file_);
    file_.flush();
    if(!file_)
    {
        throw std::runtime_error("FAILED TO WRITE PNM PIXEL DATA");
    }
}

template<typename BufferT>
void
PNMStream<BufferT>::
close()
{
    if(!file_.is_open())
    {
        return;
    }

    if(mode_ == OpenMode::Read)
    {
        file_.close();
        return;
    }

    save();
    file_.close();
}

template<typename BufferT>
PNMBuffer<typename BufferT::color_type>&
PNMStream<BufferT>::
buffer() noexcept
{
    return buffer_;
}

template<typename BufferT>
const PNMBuffer<typename BufferT::color_type>&
PNMStream<BufferT>::
buffer() const noexcept
{
    return buffer_;
}

template<typename BufferT>
bool
PNMStream<BufferT>::
is_open() const noexcept
{
    return file_.is_open();
}

template<typename BufferT>
bool
PNMStream<BufferT>::
eof() const noexcept
{
    return file_.eof();
}

} // namespace pnmstream
