#pragma once

#include "pnmstream/pixel/ColorConvert.hpp"
#include "pnmstream/math/Vec.hpp"
#include "interval.hpp"
#include "rtw_stb_image.hpp"
#include "perlin.hpp"
#include <cmath>
#include <memory>
#include <filesystem>

namespace rtiow
{

class Texture
{
public:
    virtual ~Texture() = default;

    virtual pnmstream::color3f value(double u, double v, const pnmstream::vec3& p) const = 0;

}; // class Texture

class SolidColor : public Texture
{
public:
    SolidColor(const pnmstream::color3f& albedo)
        : albedo(albedo) {}

    SolidColor(double red, double green, double blue)
        : rtiow::SolidColor(pnmstream::color3f(red,green,blue)) {}

    pnmstream::color3f value(double u, double v, const pnmstream::vec3& p) const override {
        return albedo;
    }

private:
    pnmstream::color3f albedo;
}; // class SolidColor

class CheckerTexture : public Texture
{
public:
    CheckerTexture(double scale, const std::shared_ptr<Texture>& even, const std::shared_ptr<Texture>& odd)
        : inv_scale_(1.0 / scale)
        , even_(even)
        , odd_(odd) {}

    CheckerTexture(double scale, const pnmstream::color3f& c1, const pnmstream::color3f& c2)
            : CheckerTexture(
                scale,
                std::make_shared<SolidColor>(c1),
                std::make_shared<SolidColor>(c2) ) {}

    pnmstream::color3f value(double u, double v, const pnmstream::vec3& p) const override{
        auto x_int = static_cast<int>(std::floor(inv_scale_ * p.x()));
        auto y_int = static_cast<int>(std::floor(inv_scale_ * p.y()));
        auto z_int = static_cast<int>(std::floor(inv_scale_ * p.z()));

        bool isEven = (x_int + y_int + z_int) % 2 == 0;

        return isEven ? even_->value(u, v, p) : odd_->value(u, v, p);
    }

private:

    double inv_scale_;
    std::shared_ptr<Texture> even_;
    std::shared_ptr<Texture> odd_;
}; // class CheckerTexture

class ImageTexture : public Texture
{
public:
    ImageTexture(const char* filename) : image_(filename) {}
    ImageTexture(const std::filesystem::path& filename) : image_(filename.c_str()) {}

    pnmstream::color3f value(double u, double v, const pnmstream::vec3& p) const override {
        // If we have no texture data, then return solid cyan as a debugging aid.
        if (image_.height() <= 0) {
            return pnmstream::color3f(0,1,1);
        }

        // Clamp input texture coordinates to [0,1] x [1,0]
        u = Interval(0,1).clamp(u);
        v = 1.0 - Interval(0,1).clamp(v);  // Flip V to image coordinates

        auto i = int(u * image_.width());
        auto j = int(v * image_.height());
        auto pixel = image_.pixel_data(i,j);

        auto color_scale = 1.0 / 255.0;
        return pnmstream::color3f(color_scale*pixel[0], color_scale*pixel[1], color_scale*pixel[2]);
    }

private:
    rtw_image image_;
}; // class ImageTexture

class NoiseTexture : public Texture
{
public:
    NoiseTexture(double scale)
        : scale_(scale){}

    pnmstream::color3f value(double u, double v, const pnmstream::vec3& p) const override {
        // return pnmstream::color3f(1,1,1) * 0.5 * (1.0 + noise_.noise(scale_ * p));
        // return pnmstream::color3f(1,1,1) * noise_.turb(p, 7);
        return pnmstream::color3f(0.5,0.5,0.5) * (1 + std::sin(scale_ * p.z() + 10 * noise_.turb(p, 7)));
    }

private:

    Perlin noise_;
    double scale_;

}; // class NoiseTexture

} // namespace rtiow
