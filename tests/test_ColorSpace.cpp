#include <gtest/gtest.h>

#include <cmath>

#include <pnmstream/pixel/ColorSpace.hpp>

using namespace pnmstream;

TEST(ColorSpaceTest, HsvPrimaries)
{
    const HSV red = rgb_to_hsv(RGB::red());
    EXPECT_NEAR(red.h, 0.0f, 1e-4f);
    EXPECT_NEAR(red.s, 1.0f, 1e-6f);
    EXPECT_NEAR(red.v, 1.0f, 1e-6f);

    const HSV green = rgb_to_hsv(RGB::green());
    EXPECT_NEAR(green.h, 120.0f, 1e-4f);

    const HSV blue = rgb_to_hsv(RGB::blue());
    EXPECT_NEAR(blue.h, 240.0f, 1e-4f);

    EXPECT_EQ(hsv_to_rgb(HSV(0.0f, 1.0f, 1.0f)), RGB::red());
    EXPECT_EQ(hsv_to_rgb(HSV(120.0f, 1.0f, 1.0f)), RGB::green());
    EXPECT_EQ(hsv_to_rgb(HSV(240.0f, 1.0f, 1.0f)), RGB::blue());
}

TEST(ColorSpaceTest, HsvGrayAndWrap)
{
    const HSV gray = rgb_to_hsv(RGB(128, 128, 128));
    EXPECT_FLOAT_EQ(gray.h, 0.0f);
    EXPECT_FLOAT_EQ(gray.s, 0.0f);
    EXPECT_NEAR(gray.v, 128.0f / 255.0f, 1e-6f);

    const RGB mid = hsv_to_rgb(HSV(0.0f, 0.0f, 0.5f));
    EXPECT_EQ(mid, RGB(128, 128, 128));

    EXPECT_FLOAT_EQ(wrap_hue(-30.0f), 330.0f);
    EXPECT_FLOAT_EQ(wrap_hue(390.0f), 30.0f);
    EXPECT_FLOAT_EQ(wrap_hue(360.0f), 0.0f);
}

TEST(ColorSpaceTest, HslRoundTrip)
{
    const RGB colors[] = {
        RGB::red(), RGB::green(), RGB::blue(),
        RGB(10, 200, 90), RGB(200, 50, 150), RGB(128, 128, 128)
    };

    for(const RGB& original : colors)
    {
        const RGB round_trip = hsl_to_rgb(rgb_to_hsl(original));
        EXPECT_NEAR(static_cast<int>(round_trip.r), original.r, 1);
        EXPECT_NEAR(static_cast<int>(round_trip.g), original.g, 1);
        EXPECT_NEAR(static_cast<int>(round_trip.b), original.b, 1);
    }
}

TEST(ColorSpaceTest, HsvFloatRoundTrip)
{
    const color3f original(0.25f, 0.5f, 0.75f);
    const color3f round_trip = hsv_to_color(color_to_hsv(original));
    EXPECT_NEAR(round_trip.x(), original.x(), 1e-5f);
    EXPECT_NEAR(round_trip.y(), original.y(), 1e-5f);
    EXPECT_NEAR(round_trip.z(), original.z(), 1e-5f);
}

TEST(ColorSpaceTest, Luminance)
{
    EXPECT_FLOAT_EQ(luminance(RGB::white()), 1.0f);
    EXPECT_FLOAT_EQ(luminance(RGB::black()), 0.0f);
    EXPECT_NEAR(luminance(color3f(1.0f, 1.0f, 1.0f)), 1.0f, 1e-6f);
    EXPECT_NEAR(luminance(color3f(1.0f, 0.0f, 0.0f)), 0.2126f, 1e-6f);
    EXPECT_NEAR(luminance(color3f(0.0f, 1.0f, 0.0f)), 0.7152f, 1e-6f);
}
