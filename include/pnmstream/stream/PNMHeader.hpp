#pragma once

#include <cstddef>
#include <cstdint>
#include <istream>
#include <limits>
#include <stdexcept>
#include <string>

namespace pnmstream
{

struct PNMHeader
{
    std::string magic;
    size_t width = 0;
    size_t height = 0;
    int maxval = 0;
    bool has_maxval = false;
    std::streamoff data_offset = 0;
};

namespace detail
{

inline bool is_pnm_space(int c) noexcept
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r'
        || c == '\v' || c == '\f';
}

inline void skip_pnm_space_and_comments(std::istream& in)
{
    for(;;)
    {
        const int c = in.peek();
        if(c == '#')
        {
            in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        else if(is_pnm_space(c))
        {
            in.get();
        }
        else
        {
            break;
        }
    }
}

inline unsigned long long read_pnm_unsigned(std::istream& in, const char* what)
{
    skip_pnm_space_and_comments(in);

    const int c = in.peek();
    if(c < '0' || c > '9')
    {
        throw std::runtime_error(std::string("INVALID ") + what + " IN PNM HEADER");
    }

    unsigned long long value = 0;
    in >> value;
    if(!in)
    {
        throw std::runtime_error(std::string("INVALID ") + what + " IN PNM HEADER");
    }
    return value;
}

// The raster starts after exactly one whitespace character.  Consuming all
// whitespace (std::ws) is wrong: raster bytes may be 0x09/0x0A/0x0D/0x20, and
// they would be eaten as if they were part of the header.
inline void consume_pnm_separator(std::istream& in)
{
    const int c = in.get();
    if(c == std::char_traits<char>::eof())
    {
        throw std::runtime_error("TRUNCATED PNM HEADER");
    }
    if(!is_pnm_space(c))
    {
        throw std::runtime_error("MISSING WHITESPACE BEFORE PNM RASTER");
    }
    if(c == '\r' && in.peek() == '\n')
    {
        in.get();
    }
}

}   // namespace detail

// Parse the textual header shared by P1..P6.  PFM (PF/Pf) is intentionally
// rejected until the float formats are implemented.
inline PNMHeader read_pnm_header(std::istream& in, const std::string& source = {})
{
    PNMHeader header;

    detail::skip_pnm_space_and_comments(in);
    in >> header.magic;
    if(!in || header.magic.empty())
    {
        throw std::runtime_error("CANNOT READ PNM MAGIC"
                                 + (source.empty() ? std::string{} : " FROM: " + source));
    }

    if(header.magic.size() != 2
       || header.magic[0] != 'P'
       || header.magic[1] < '1'
       || header.magic[1] > '6')
    {
        throw std::runtime_error("UNSUPPORTED PNM MAGIC: " + header.magic);
    }

    // PBM (P1/P4) is the only format without a maxval.
    header.has_maxval = (header.magic != "P1" && header.magic != "P4");

    const auto width = detail::read_pnm_unsigned(in, "WIDTH");
    const auto height = detail::read_pnm_unsigned(in, "HEIGHT");

    if(width == 0 || height == 0)
    {
        throw std::runtime_error("PNM DIMENSIONS MUST BE POSITIVE");
    }
    if(width > std::numeric_limits<size_t>::max()
       || height > std::numeric_limits<size_t>::max())
    {
        throw std::runtime_error("PNM DIMENSIONS ARE TOO LARGE");
    }

    header.width = static_cast<size_t>(width);
    header.height = static_cast<size_t>(height);

    if(header.has_maxval)
    {
        const auto maxval = detail::read_pnm_unsigned(in, "MAXVAL");
        if(maxval == 0 || maxval > 65535)
        {
            throw std::runtime_error("PNM MAXVAL OUT OF RANGE");
        }
        header.maxval = static_cast<int>(maxval);
    }

    detail::consume_pnm_separator(in);

    const std::streampos offset = in.tellg();
    if(offset == std::streampos(-1))
    {
        throw std::runtime_error("CANNOT LOCATE THE PNM RASTER");
    }
    header.data_offset = static_cast<std::streamoff>(offset);

    return header;
}

}   // namespace pnmstream
