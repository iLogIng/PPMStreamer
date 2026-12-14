#pragma once

#include "hittable.hpp"
#include "pnmstream/math/Utils.hpp"
#include "pnmstream/math/Vec.hpp"
#include "pnmstream/pixel/ColorConvert.hpp"
#include "pnmstream/pixel/RGB.hpp"
#include "pnmstream/stream/PNMDrawer.hpp"
#include "material.hpp"
#include "ray.hpp"

#include <functional>

namespace rtiow
{

template<typename ColorT>
void for_each_pixel(pnmstream::PNMDrawer<ColorT>& drawer, const std::function<ColorT(int x, int y)> &pixel_loc_painter, int width, int height)
{
    for (int y = 0; y < height; ++y) {
        size_t bias = y * width;
        for (int x = 0; x < width; ++x) {
            drawer.draw_point(bias + x, pixel_loc_painter(x, y));
        }
    }
};

class Camera
{
public:
    double aspect_ratio = 1.0;
    int image_width = 100;
    int samples_per_pixel = 64;     // 每像素 MSAA/SSAA 采样数量
    int max_depth = 64;

    double vfov = 90;

    template<typename ColorT>
    void render(pnmstream::PNMDrawer<ColorT>& drawer, const Hittable& world) {
        initialize();
        
        for_each_pixel<ColorT>(drawer, [&world, this](int i, int j) {
            pnmstream::color3f pixel_color{0.f, 0.f, 0.f};
            // 在单位方形内随机采样
            for (int sample = 0; sample < samples_per_pixel; ++sample) {
                Ray r = get_ray(i, j);
                // 从视口发射光线
                pixel_color += ray_color(r, max_depth, world);
            }
            return pnmstream::from_linear(
                pixel_color * pixel_samples_scale,
                Gamma::Gamma2);
        }, image_width, image_height);
    }

private:
    int image_height;

    // camera
    // Y axis up
    // X axis right
    // Z axis view direction
    pnmstream::vec3 camera_pos = {0.f, 0.f, 0.f};
    float focal_len = 1.f;
    double pixel_samples_scale;

    pnmstream::vec3 center;
    pnmstream::vec3 pixel00_loc;
    pnmstream::vec3 pixel_delta_u;
    pnmstream::vec3 pixel_delta_v;

    void initialize() {
        image_height = int(image_width / aspect_ratio);
        image_height = (image_height < 1) ? 1 : image_height;

        pixel_samples_scale = 1.0 / samples_per_pixel;

        center = {0.f, 0.f, 0.f};
        focal_len = 1.f;
        auto theta = degrees_to_radians(vfov);
        auto h = std::tan(theta/2);

        float viewport_height = 2 * h * focal_len;
        float viewport_width = viewport_height * (double(image_width) / image_height);

        pnmstream::vec3 viewport_u = {viewport_width, 0.f, 0.f};
        pnmstream::vec3 viewport_v = {0.f, -viewport_height, 0.f};

        pixel_delta_u = viewport_u / image_width;
        pixel_delta_v = viewport_v / image_height;

        auto viewport_upper_left = 
            camera_pos - pnmstream::vec3{0.f, 0.f, focal_len} - viewport_u/2.f - viewport_v/2.f;
        pixel00_loc = 
            viewport_upper_left + 0.5f * (pixel_delta_u + pixel_delta_v);
    }

    // 采样偏移 MSAA/SSAA
    pnmstream::vec3 sample_square() const {
        // 在单位方形内随机偏移
        return pnmstream::vec3(random_double() - 0.5, random_double() - 0.5, 0.0);
    }

    // 从视口发射光线
    Ray get_ray(int x, int y) const {
        // MSAA/SSAA 偏移
        auto offset = sample_square();
        auto pixel_sample = pixel00_loc
            + ((x + offset.x()) * pixel_delta_u)
            + ((y + offset.y()) * pixel_delta_v);
        auto ray_origin = center;
        auto ray_direction = pixel_sample - ray_origin;
        return Ray(ray_origin, ray_direction);
    }

    // 计算光线颜色
    pnmstream::color3f ray_color(const Ray& r, int depth, const Hittable& world) const {
        if (depth <= 0) {
            return pnmstream::color3f(0.f, 0.f, 0.f);
        }

        rtiow::HitRecord hrecord;
        // 计算是否相交
        if (world.hit(r, Interval(0.00001f, pnmstream::INF<double>), hrecord)) {
            Ray scattered;
            color3f attenuation;
            if (hrecord.material->scatter(r, hrecord, attenuation, scattered)) {
                return attenuation * ray_color(scattered, depth - 1, world);
            }
            return {0.f, 0.f, 0.f};
        }

        auto a = 0.5f * (r.direction().y() + 1.f);
        return pnmstream::lerp(pnmstream::color3f(1.f, 1.f, 1.f),
                               pnmstream::color3f(0.5f, 0.7f, 1.f), a);
    }

}; // class camera

} // namespace rtiow
