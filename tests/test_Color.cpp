#include <gtest/gtest.h>

#include <cmath>
#include <limits>

#include <pnmstream/pixel/ColorConvert.hpp>

using namespace pnmstream;

TEST(RGBConversionTest, FloatToIntClampsAndRounds)
{
    EXPECT_EQ(RGB::float_to_int(0.0f), 0u);
    EXPECT_EQ(RGB::float_to_int(0.5f), 128u);
    EXPECT_EQ(RGB::float_to_int(1.0f), 255u);
    EXPECT_EQ(RGB::float_to_int(1.5f), 255u);
    EXPECT_EQ(RGB::float_to_int(-0.2f), 0u);
    EXPECT_EQ(RGB::float_to_int(std::numeric_limits<float>::quiet_NaN()), 0u);
    EXPECT_EQ(RGB::float_to_int(std::numeric_limits<float>::infinity()), 255u);
}

TEST(ColorConvertTest, Gamma2MatchesBook)
{
    const RGB rgb = to_rgb(color3d(0.25, 0.0, 1.0));
    EXPECT_EQ(rgb.r, 128u);
    EXPECT_EQ(rgb.g, 0u);
    EXPECT_EQ(rgb.b, 255u);
}

TEST(ColorConvertTest, LinearAndSrgb)
{
    const RGB linear = to_rgb(color3d(0.5, 0.5, 0.5), Gamma::Linear);
    EXPECT_EQ(linear.r, 128u);

    const RGB srgb = to_rgb(color3d(0.5, 0.5, 0.5), Gamma::SRGB);
    EXPECT_NEAR(static_cast<int>(srgb.r), 188, 1);
}

TEST(ColorConvertTest, ExposureClampAndNan)
{
    const RGB exposed = to_rgb(color3d(0.25, 0.25, 0.25), Gamma::Linear, 2.0);
    EXPECT_EQ(exposed.r, 128u);

    const RGB clamped = to_rgb(color3d(4.0, -1.0, std::numeric_limits<double>::quiet_NaN()),
                               Gamma::Linear);
    EXPECT_EQ(clamped.r, 255u);
    EXPECT_EQ(clamped.g, 0u);
    EXPECT_EQ(clamped.b, 0u);
}

TEST(ColorConvertTest, FloatColorType)
{
    const RGB rgb = to_rgb(color3f(0.0f, 0.5f, 1.0f), Gamma::Gamma2);
    EXPECT_EQ(rgb.r, 0u);
    EXPECT_EQ(rgb.g, 180u); // sqrt(0.5) * 255 = 180.3
    EXPECT_EQ(rgb.b, 255u);
}

TEST(ColorConvertTest, Gamma2DecodeRoundTrip)
{
    const RGB original(128, 64, 32);
    const color3f linear = to_linear(original, Gamma::Gamma2);
    const RGB round_trip = to_rgb(linear, Gamma::Gamma2);
    EXPECT_NEAR(static_cast<int>(round_trip.r), original.r, 1);
    EXPECT_NEAR(static_cast<int>(round_trip.g), original.g, 1);
    EXPECT_NEAR(static_cast<int>(round_trip.b), original.b, 1);
}

TEST(ColorConvertTest, SrgbDecodeRoundTrip)
{
    const RGB original(200, 100, 50);
    const color3f linear = to_linear(original, Gamma::SRGB);
    const RGB round_trip = to_rgb(linear, Gamma::SRGB);
    EXPECT_NEAR(static_cast<int>(round_trip.r), original.r, 1);
    EXPECT_NEAR(static_cast<int>(round_trip.g), original.g, 1);
    EXPECT_NEAR(static_cast<int>(round_trip.b), original.b, 1);
}

TEST(ColorConvertTest, LinearDecodeIsPlainNormalisation)
{
    const color3f linear = to_linear(RGB(128, 0, 255), Gamma::Linear);
    EXPECT_NEAR(linear.x(), 128.0f / 255.0f, 1e-6f);
    EXPECT_FLOAT_EQ(linear.y(), 0.0f);
    EXPECT_FLOAT_EQ(linear.z(), 1.0f);
}
