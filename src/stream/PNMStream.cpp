#include "../../include/pnmstream/stream/PNMStream.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace pnmstream
{

ppm_meta_info
ppm_file_info(const std::string& filename)
{
    std::ifstream file(filename, std::ios::binary);
    if(!file)
    {
        throw std::runtime_error("CANNOT OPEN THE PNM FILE: " + filename);
    }

    const PNMHeader header = read_pnm_header(file, filename);

    file.seekg(0, std::ios::end);
    const std::streampos end_pos = file.tellg();
    if(end_pos == std::streampos(-1))
    {
        throw std::runtime_error("CANNOT DETERMINE FILE SIZE: " + filename);
    }

    const std::streamoff file_size = static_cast<std::streamoff>(end_pos);
    if(file_size < header.data_offset)
    {
        throw std::runtime_error("INVALID PNM HEADER OFFSET: " + filename);
    }

    ppm_meta_info meta;
    meta.magic = header.magic;
    meta.width = header.width;
    meta.height = header.height;
    meta.color_depth = header.maxval;
    meta.file_size = static_cast<size_t>(file_size);
    meta.pixels_size = static_cast<size_t>(file_size - header.data_offset);
    return meta;
}

void
verify_ppm_file(const std::string& filename, size_t expected_width, size_t expected_height)
{
    const ppm_meta_info meta = ppm_file_info(filename);

    size_t channels = 0;
    if(meta.magic == "P6")
    {
        channels = 3;
    }
    else if(meta.magic == "P5")
    {
        channels = 1;
    }

    size_t expected_pixel_data_size = 0;
    if(meta.magic == "P6")
    {
        expected_pixel_data_size = expected_width * expected_height * 3;
    }
    else if(meta.magic == "P5")
    {
        expected_pixel_data_size = expected_width * expected_height;
    }
    else if(meta.magic == "P4")
    {
        expected_pixel_data_size = ((expected_width + 7) / 8) * expected_height;
    }

    std::cout << "FILE NAME:\t" << filename << std::endl;
    std::cout << "FORMAT:\t\t" << meta.magic << std::endl;
    std::cout << "FILE SIZE:\t" << meta.file_size << " byte\n";
    std::cout << "PIX DATA SIZE:\t" << meta.pixels_size << " byte\n";
    if(channels != 0)
    {
        std::cout << "ABOUT\t" << meta.pixels_size / channels << " pixels\n";
    }
    std::cout << std::endl;
    std::cout << "EXPECTED WIDTH:\t" << expected_width << " pixels\n";
    std::cout << "EXPECTED HEIGHT:\t" << expected_height << " pixels\n";
    std::cout << "EXPECTED PIX DATA SIZE:\t" << expected_pixel_data_size << " byte\n";
    std::cout << std::endl;

    if(meta.pixels_size == expected_pixel_data_size)
    {
        std::cout << "CORRECT FILE SIZE" << std::endl;
    }
    else
    {
        std::cout << "WRONG FILE SIZE" << std::endl;
        if(expected_pixel_data_size > meta.pixels_size)
        {
            std::cout << "LACK:\t" << expected_pixel_data_size - meta.pixels_size << " byte\n";
        }
    }

    std::cout << std::endl;
}

} // namespace pnmstream
