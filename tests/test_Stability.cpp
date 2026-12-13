#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#ifndef _WIN32
#include <sys/stat.h>
#endif

#include <pnmstream.hpp>

using namespace pnmstream;

namespace
{

void write_raw(const std::filesystem::path& path, const std::string& data)
{
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    ASSERT_TRUE(out.good());
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
    ASSERT_TRUE(out.good());
}

std::string read_raw(const std::filesystem::path& path)
{
    std::ifstream in(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)),
                       std::istreambuf_iterator<char>());
}

}   // namespace

class StabilityTest : public ::testing::Test
{
protected:
    std::filesystem::path dir_;

    void SetUp() override
    {
        dir_ = std::filesystem::temp_directory_path() / "pnmstream_stability_tests";
        std::filesystem::remove_all(dir_);
        std::filesystem::create_directories(dir_);
    }

    void TearDown() override
    {
        std::filesystem::remove_all(dir_);
    }

    std::filesystem::path file(const char* name) const
    {
        return dir_ / name;
    }
};

TEST_F(StabilityTest, WhitespaceLeadingRasterIsPixelData)
{
    for(const unsigned char first : {0x09, 0x0A, 0x0D, 0x20})
    {
        const auto path = file("whitespace.ppm");
        std::string data = "P6\n2 1\n255\n";
        data.push_back(static_cast<char>(first));
        data += std::string("\x11\x22\x33\x44\x55", 5);
        write_raw(path, data);

        PNMStream<PPMBuffer> stream;
        stream.read(path.string());

        EXPECT_EQ(stream.buffer().width(), 2u);
        EXPECT_EQ(stream.buffer().height(), 1u);
        EXPECT_EQ(stream.buffer()(0, 0).r, first);
        EXPECT_EQ(stream.buffer()(0, 0).g, 0x11);
        EXPECT_EQ(stream.buffer()(1, 0).r, 0x33);
    }
}

TEST_F(StabilityTest, PbmWhitespaceLeadingRasterIsPixelData)
{
    const auto path = file("whitespace.pbm");
    // 0x0A = 00001010 -> pixels 4 and 6 are black.
    write_raw(path, std::string("P4\n8 1\n") + std::string(1, '\x0A'));

    PNMStream<PBMBuffer> stream;
    stream.read(path.string());

    EXPECT_TRUE(stream.buffer()(0, 0).is_white());
    EXPECT_TRUE(stream.buffer()(4, 0).is_black());
    EXPECT_TRUE(stream.buffer()(6, 0).is_black());
}

TEST_F(StabilityTest, CrlfHeaderAndComments)
{
    const auto path = file("crlf.ppm");
    write_raw(path, std::string("P6\r\n2 # comment\r\n1\r\n255\r\n")
                    + std::string("\x10\x11\x12\x13\x14\x15", 6));

    const ppm_meta_info meta = ppm_file_info(path.string());
    EXPECT_EQ(meta.magic, "P6");
    EXPECT_EQ(meta.width, 2u);
    EXPECT_EQ(meta.height, 1u);
    EXPECT_EQ(meta.color_depth, 255);
    EXPECT_EQ(meta.pixels_size, 6u);

    PNMStream<PPMBuffer> stream;
    stream.read(path.string());
    EXPECT_EQ(stream.buffer()(0, 0).r, 0x10);
    EXPECT_EQ(stream.buffer()(1, 0).b, 0x15);
}

TEST_F(StabilityTest, MaxvalIsWrittenAndReadBack)
{
    const auto path = file("maxval.ppm");
    {
        PNMStream<PPMBuffer> stream(path.string(), 1, 1, 100, RGB::black());
        stream.buffer()(0, 0) = RGB(255, 128, 0);
        stream.close();
    }

    const std::string data = read_raw(path);
    ASSERT_EQ(data.size(), 14u);
    EXPECT_EQ(static_cast<unsigned char>(data[11]), 100u);
    EXPECT_EQ(static_cast<unsigned char>(data[12]), 50u);
    EXPECT_EQ(static_cast<unsigned char>(data[13]), 0u);

    PNMStream<PPMBuffer> stream;
    stream.read(path.string());
    EXPECT_EQ(stream.buffer()(0, 0).r, 255u);
    EXPECT_EQ(stream.buffer()(0, 0).g, 128u);
    EXPECT_EQ(stream.buffer()(0, 0).b, 0u);
}

TEST_F(StabilityTest, PgmMaxvalIsScaledOnRead)
{
    const auto path = file("maxval.pgm");
    write_raw(path, std::string("P5\n2 1\n100\n")
                    + std::string{static_cast<char>(50), static_cast<char>(100)});

    PNMStream<PGMBuffer> stream;
    stream.read(path.string());
    EXPECT_EQ(stream.buffer()(0, 0).g, 128u);
    EXPECT_EQ(stream.buffer()(1, 0).g, 255u);
}

TEST_F(StabilityTest, ReadOnlyFileCanBeReadAndSavedElsewhere)
{
#ifndef _WIN32
    const auto path = file("readonly.ppm");
    write_raw(path, std::string("P6\n1 1\n255\n") + std::string("\x01\x02\x03", 3));
    chmod(path.c_str(), 0444);

    PNMStream<PPMBuffer> stream;
    ASSERT_NO_THROW(stream.read(path.string()));
    EXPECT_EQ(stream.buffer()(0, 0).r, 0x01);

    const auto copy = file("readonly-copy.ppm");
    ASSERT_NO_THROW(stream.save_as(copy.string()));
    chmod(path.c_str(), 0644);

    PNMStream<PPMBuffer> reread;
    reread.read(copy.string());
    EXPECT_EQ(reread.buffer()(0, 0).b, 0x03);
#endif
}

TEST_F(StabilityTest, SixteenBitPnmIsRejected)
{
    const auto path = file("16bit.ppm");
    write_raw(path, std::string("P6\n1 1\n65535\n") + std::string(6, '\x10'));

    PNMStream<PPMBuffer> stream;
    EXPECT_THROW(stream.read(path.string()), std::runtime_error);
}

TEST_F(StabilityTest, TruncatedRasterIsRejected)
{
    const auto path = file("truncated.ppm");
    write_raw(path, std::string("P6\n2 2\n255\n") + std::string("\x01\x02\x03", 3));

    PNMStream<PPMBuffer> stream;
    EXPECT_THROW(stream.read(path.string()), std::runtime_error);
}

TEST_F(StabilityTest, ClearResetsDimensions)
{
    PPMBuffer buffer(4, 4);
    buffer.clear();
    EXPECT_EQ(buffer.width(), 0u);
    EXPECT_EQ(buffer.height(), 0u);
    EXPECT_EQ(buffer.size(), 0u);
    EXPECT_TRUE(buffer.empty());
}

TEST_F(StabilityTest, DrawerClipsBothCoordinates)
{
    PPMBuffer buffer(5, 5);
    PNMDrawer<RGB> drawer(buffer);

    drawer.draw_row({0, 100}, 5, RGB::red());   // y out of range
    drawer.draw_col({100, 0}, 5, RGB::red());   // x out of range

    drawer.draw_row({-2, 1}, 4, RGB::red());
    EXPECT_EQ(buffer(0, 1), RGB::red());
    EXPECT_EQ(buffer(1, 1), RGB::red());
    EXPECT_NE(buffer(2, 1), RGB::red());

    drawer.draw_col({2, -2}, 4, RGB::green());
    EXPECT_EQ(buffer(2, 0), RGB::green());
    EXPECT_EQ(buffer(2, 1), RGB::green());
    EXPECT_NE(buffer(2, 2), RGB::green());
}

TEST_F(StabilityTest, FillRectangleClipsNegativeOrigin)
{
    PPMBuffer buffer(5, 5);
    PNMDrawer<RGB> drawer(buffer);
    drawer.fill_rectangle({-1, -1}, 3, 3, RGB::green());

    size_t count = 0;
    for(size_t y = 0; y < 5; ++y)
    {
        for(size_t x = 0; x < 5; ++x)
        {
            if(buffer(x, y) == RGB::green())
            {
                ++count;
            }
        }
    }
    EXPECT_EQ(count, 4u);
}

TEST_F(StabilityTest, DrawRectangleDrawsOutlineOnly)
{
    PPMBuffer buffer(5, 5);
    PNMDrawer<RGB> drawer(buffer);
    drawer.draw_rectangle({1, 1}, 3, 3, RGB::blue());

    EXPECT_EQ(buffer(1, 1), RGB::blue());
    EXPECT_EQ(buffer(3, 1), RGB::blue());
    EXPECT_EQ(buffer(1, 3), RGB::blue());
    EXPECT_EQ(buffer(3, 3), RGB::blue());
    EXPECT_EQ(buffer(2, 1), RGB::blue());
    EXPECT_EQ(buffer(2, 2), RGB::black());
}

TEST_F(StabilityTest, SaveAsAfterRead)
{
    const auto source = file("source.ppm");
    write_raw(source, std::string("P6\n1 1\n255\n") + std::string("\x01\x02\x03", 3));

    PNMStream<PPMBuffer> stream;
    stream.read(source.string());
    stream.buffer()(0, 0) = RGB::blue();

    const auto target = file("target.ppm");
    ASSERT_NO_THROW(stream.save_as(target.string()));

    PNMStream<PPMBuffer> reread;
    reread.read(target.string());
    EXPECT_EQ(reread.buffer()(0, 0), RGB::blue());
}

TEST_F(StabilityTest, SaveOnReaderRewritesSource)
{
    const auto path = file("rewrite.ppm");
    write_raw(path, std::string("P6\n1 1\n255\n") + std::string("\x01\x02\x03", 3));

    PNMStream<PPMBuffer> stream;
    stream.read(path.string());
    stream.buffer()(0, 0) = RGB::blue();
    ASSERT_NO_THROW(stream.save());

    PNMStream<PPMBuffer> reread;
    reread.read(path.string());
    EXPECT_EQ(reread.buffer()(0, 0), RGB::blue());
}

TEST_F(StabilityTest, SaveAsEmptyBufferThrows)
{
    PNMStream<PPMBuffer> stream;
    EXPECT_THROW(stream.save_as(file("empty.ppm").string()), std::runtime_error);
}

TEST_F(StabilityTest, SaveAsFlushesWriterAndWritesTarget)
{
    const auto first = file("writer-first.ppm");
    const auto second = file("writer-second.ppm");

    PNMStream<PPMBuffer> stream(first.string(), 1, 1, 255, RGB::black());
    stream.buffer()(0, 0) = RGB::red();
    ASSERT_NO_THROW(stream.save_as(second.string()));

    PNMStream<PPMBuffer> reread_first;
    reread_first.read(first.string());
    EXPECT_EQ(reread_first.buffer()(0, 0), RGB::red());

    PNMStream<PPMBuffer> reread_second;
    reread_second.read(second.string());
    EXPECT_EQ(reread_second.buffer()(0, 0), RGB::red());
}

TEST_F(StabilityTest, P6LinearGradientUsesGamma)
{
    const auto path = file("gamma.ppm");
    {
        PNMStream<PPMBuffer> stream(path.string(), 3, 1, 255, RGB::black());
        stream.buffer()(0, 0) = from_linear(color3d(0.25, 0.0, 0.0));
        stream.buffer()(1, 0) = from_linear(color3d(1.0, 0.0, 0.0));
        stream.buffer()(2, 0) = from_linear(color3d(4.0, 0.0, 0.0));
        stream.close();
    }

    PNMStream<PPMBuffer> stream;
    stream.read(path.string());
    EXPECT_EQ(stream.buffer()(0, 0).r, 128u);
    EXPECT_EQ(stream.buffer()(1, 0).r, 255u);
    EXPECT_EQ(stream.buffer()(2, 0).r, 255u);
}
