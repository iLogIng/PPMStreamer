#include <gtest/gtest.h>

#include <cmath>
#include <limits>

#include <pnmstream/math/Utils.hpp>
#include <pnmstream/math/Vec.hpp>

using namespace pnmstream;

TEST(UtilsTest, Constants)
{
    EXPECT_NEAR(PI<double>, 3.14159265358979323846, 1e-15);
    EXPECT_DOUBLE_EQ(TWO_PI<double>, 2.0 * PI<double>);
    EXPECT_DOUBLE_EQ(HALF_PI<double>, PI<double> / 2.0);
    EXPECT_NEAR(INV_PI<double>, 1.0 / PI<double>, 1e-15);
    EXPECT_GT(INF<double>, 1e300);
    EXPECT_GT(EPS<double>, 0.0);
}

TEST(UtilsTest, AngleConversions)
{
    EXPECT_NEAR(radians(180.0), PI<double>, 1e-12);
    EXPECT_NEAR(degrees(PI<double>), 180.0, 1e-12);
    EXPECT_NEAR(degrees_to_radians(180.0), PI<double>, 1e-12);
    EXPECT_NEAR(radians_to_degrees(PI<double>), 180.0, 1e-12);
    EXPECT_NEAR(radians(0.0), 0.0, 1e-15);
}

TEST(UtilsTest, WrapAngle)
{
    EXPECT_NEAR(wrap_angle(0.1), 0.1, 1e-12);
    EXPECT_NEAR(wrap_angle(TWO_PI<double> + 0.1), 0.1, 1e-12);
    EXPECT_NEAR(wrap_angle(-0.1), TWO_PI<double> - 0.1, 1e-12);
}

TEST(UtilsTest, ClampAndSaturate)
{
    EXPECT_DOUBLE_EQ(clamp(0.5, 0.0, 1.0), 0.5);
    EXPECT_DOUBLE_EQ(clamp(-1.0, 0.0, 1.0), 0.0);
    EXPECT_DOUBLE_EQ(clamp(2.0, 0.0, 1.0), 1.0);
    EXPECT_DOUBLE_EQ(clamp(std::numeric_limits<double>::quiet_NaN(), 0.0, 1.0), 0.0);

    EXPECT_FLOAT_EQ(saturate(0.25f), 0.25f);
    EXPECT_FLOAT_EQ(saturate(-0.25f), 0.0f);
    EXPECT_FLOAT_EQ(saturate(1.25f), 1.0f);
}

TEST(UtilsTest, LerpOrderAndVectors)
{
    EXPECT_DOUBLE_EQ(lerp(10.0, 20.0, 0.25), 12.5);

    const vec2 a(0.0f, 0.0f);
    const vec2 b(10.0f, 20.0f);
    const vec2 mid = lerp(a, b, 0.5f);
    EXPECT_FLOAT_EQ(mid.x(), 5.0f);
    EXPECT_FLOAT_EQ(mid.y(), 10.0f);
}

TEST(UtilsTest, Smoothstep)
{
    EXPECT_DOUBLE_EQ(smoothstep(0.0, 1.0, -1.0), 0.0);
    EXPECT_DOUBLE_EQ(smoothstep(0.0, 1.0, 0.0), 0.0);
    EXPECT_DOUBLE_EQ(smoothstep(0.0, 1.0, 0.5), 0.5);
    EXPECT_DOUBLE_EQ(smoothstep(0.0, 1.0, 1.0), 1.0);
    EXPECT_DOUBLE_EQ(smoothstep(0.0, 1.0, 2.0), 1.0);
}

TEST(UtilsTest, IntegerHelpers)
{
    EXPECT_EQ(ceil_div(0, 8), 0u);
    EXPECT_EQ(ceil_div(1, 8), 1u);
    EXPECT_EQ(ceil_div(8, 8), 1u);
    EXPECT_EQ(ceil_div(9, 8), 2u);
    EXPECT_EQ(align_up(0, 8), 0u);
    EXPECT_EQ(align_up(9, 8), 16u);
    EXPECT_EQ(align_up(16, 8), 16u);
}
