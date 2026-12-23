#pragma once

#include "hittable.hpp"
#include "pnmstream/math/Utils.hpp"
#include "pnmstream/math/Vec.hpp"
#include "pnmstream/pixel/ColorConvert.hpp"
#include "pnmstream/stream/PNMDrawer.hpp"
#include "material.hpp"
#include "ray.hpp"
#include "pdf.hpp"

#include "threadpool.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <future>
#include <vector>

namespace rtiow
{

template<typename ColorT>
void for_each_pixel(pnmstream::PNMDrawer<ColorT>& drawer, const std::function<ColorT(int x, int y)> &pixel_loc_painter, int x0, int y0, int x1, int y1)
{
    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
            drawer.draw_point(pnmstream::PointI{x, y}, pixel_loc_painter(x, y));
        }
    }
};

class Camera
{
public:
    double aspect_ratio = 1.0;
    int image_width = 100;
    int samples_per_pixel = 32;     // 每像素 MSAA/SSAA 采样数量
    int max_depth = 64;
    color3f background;

    double vfov = 90;   // 视场角度
    vec3 lookfrom   = vec3(0,0,0);   // 相机中心
    vec3 lookat     = vec3(0,0,-1);  // 相机看向的方向
    vec3 vup        = vec3(0,1,0);      // 相机的 "上"
    double defocus_angle = 0;  // 散焦圆锥角度 类似光圈，控制散焦盘大小，值越大-光圈越小，值越小，光圈越大
    double focus_dist = 10;    // 从相机中心到焦平面的距离

    int threads = 4;

    template<typename ColorT>
    void render(pnmstream::PNMDrawer<ColorT>& drawer, const Hittable& world) {
        render_impl<ColorT>(drawer, world, nullptr);
    }

    template<typename ColorT>
    void render(pnmstream::PNMDrawer<ColorT>& drawer, const Hittable& world, const Hittable& lights) {
        render_impl<ColorT>(drawer, world, &lights);
    }

private:
    template<typename ColorT>
    void render_impl(pnmstream::PNMDrawer<ColorT>& drawer, const Hittable& world, const Hittable* lights) {
        initialize();

        ThreadPool thpool(threads);
        std::vector<std::future<void>> futures;

        int batch_width = image_width / 10;
        int batch_height = image_height / 10;

        for (int x = 0; x < image_width; x+=batch_width) {
            for (int y = 0; y < image_height; y+=batch_height) {
                int x1 = std::min(x + batch_width, image_width);
                int y1 = std::min(y + batch_height, image_height);

                futures.emplace_back(
                    thpool.enqueue(for_each_pixel<ColorT>, std::ref(drawer),
                    [&world, lights, this](int i, int j) {
                        color3f pixel_color{0.f, 0.f, 0.f};
                        // 在单位方形内随机采样
                        // for (int sample = 0; sample < samples_per_pixel; ++sample) {
                        //     Ray r = get_ray(i, j);
                        //     // 从视口发射光线
                        //     pixel_color += ray_color(r, max_depth, world);
                        // }
                        for (int s_j = 0; s_j < sqrt_spp; ++s_j) {
                            for (int s_i = 0; s_i < sqrt_spp; ++s_i) {
                                Ray r = get_ray(i, j, s_i, s_j);
                                pixel_color += ray_color(r, max_depth, world, lights);
                            }
                        }
                        return pnmstream::from_linear(
                            pixel_color * pixel_samples_scale, Gamma::Gamma2);
                    },
                    x, y,
                    x1, y1)
                );
            }
        }

        for (auto& future: futures) {
            future.get();
        }
    }

    int image_height;

    // camera
    // Y axis up
    // X axis right
    // Z axis view direction
    pnmstream::vec3 camera_pos = {0.f, 0.f, 0.f};
    float focal_len = 1.f;
    double pixel_samples_scale;

    int sqrt_spp; // sample per pixel
    double recip_sqrt_spp;

    pnmstream::vec3 center;
    pnmstream::vec3 pixel00_loc;
    pnmstream::vec3 pixel_delta_u;
    pnmstream::vec3 pixel_delta_v;
    vec3 u, v, w; // Camera frame basis vectors
    vec3   defocus_disk_u;       // Defocus disk horizontal radius
    vec3   defocus_disk_v;       // Defocus disk vertical radius

    void initialize() {
        image_height = int(image_width / aspect_ratio);
        image_height = (image_height < 1) ? 1 : image_height;

        sqrt_spp = static_cast<int>(std::sqrt(samples_per_pixel));
        pixel_samples_scale = 1.0 / (sqrt_spp * sqrt_spp);
        recip_sqrt_spp = 1.0 / sqrt_spp;

        center = lookfrom;
        // focal_len = (lookfrom - lookat).length();
        auto theta = degrees_to_radians(vfov);
        auto h = std::tan(theta/2);

        auto viewport_height = 2 * h * focus_dist;
        float viewport_width = viewport_height * (double(image_width) / image_height);

        w = (lookfrom - lookat).normalize();
        u = cross(vup, w).normalize();
        v = cross(w, u);

        pnmstream::vec3 viewport_u = viewport_width * u;
        pnmstream::vec3 viewport_v = viewport_height * -v;

        pixel_delta_u = viewport_u / image_width;
        pixel_delta_v = viewport_v / image_height;

        auto viewport_upper_left =
            center - (focus_dist * w) - viewport_u/2 - viewport_v/2;
        pixel00_loc = 
            viewport_upper_left + 0.5f * (pixel_delta_u + pixel_delta_v);

        // 焦平面上的散焦盘半径
        auto defocus_radius =
            focus_dist * std::tan(degrees_to_radians(defocus_angle / 2));

        defocus_disk_u = u * defocus_radius;
        defocus_disk_v = v * defocus_radius;
    }

    // 采样偏移 MSAA/SSAA
    pnmstream::vec3 sample_square() const {
        // 在单位方形内随机偏移
        return pnmstream::vec3(random_double() - 0.5, random_double() - 0.5, 0.0);
    }

    vec3 sample_square_stratified(int s_x, int s_y) const {
        // Returns the vector to a random point in the square sub-pixel specified by grid
        // indices s_i and s_j, for an idealized unit square pixel [-.5,-.5] to [+.5,+.5].

        auto px = ((s_x + random_double()) * recip_sqrt_spp) - 0.5;
        auto py = ((s_y + random_double()) * recip_sqrt_spp) - 0.5;

        return vec3(px, py, 0);
    }

    vec3 defocus_disk_sample() const {
        // Returns a random point in the camera defocus disk.
        auto p = random_in_unit_disk();
        return center + (p[0] * defocus_disk_u) + (p[1] * defocus_disk_v);
    }

    // 从视口发射光线
    Ray get_ray(int x, int y, int s_x, int s_y) const {
        // Construct a camera ray originating from the defocus disk and directed at a randomly
        // sampled point around the pixel location i, j.

        // MSAA/SSAA 偏移
        auto offset = sample_square_stratified(s_x, s_y);
        auto pixel_sample = pixel00_loc
            + ((x + offset.x()) * pixel_delta_u)
            + ((y + offset.y()) * pixel_delta_v);
        auto ray_origin = (defocus_angle <= 0) ? center : defocus_disk_sample();
        auto ray_direction = pixel_sample - ray_origin;

        // 光线时间
        auto ray_time = random_double();

        return Ray(ray_origin, ray_direction, ray_time);
    }

    // 计算光线颜色。
    // lights == nullptr：只按材质 PDF 采样（BSDF sampling）；
    // lights != nullptr：使用光源 PDF 与材质 PDF 的 MixturePdf。
    pnmstream::color3f ray_color(const Ray& r,
                                 int depth,
                                 const Hittable& world,
                                 const Hittable* lights = nullptr) const {
        if (depth <= 0) {
            return pnmstream::color3f(0.f, 0.f, 0.f);
        }

        rtiow::HitRecord rec;
        if (!world.hit(r, Interval(0.001f, pnmstream::INF<double>), rec)) {
            return background;
        }

        rtiow::ScatterRecord srec;
        const color3f color_from_emission =
            rec.material->emitted(rec.u, rec.v, rec.p);

        if (!rec.material->scatter(r, rec, srec)) {
            return color_from_emission;
        }

        if (srec.skip_pdf) {
            return color_from_emission
                 + srec.attenuation
                 * ray_color(srec.skip_pdf_ray, depth - 1, world, lights);
        }

        if (!srec.pdf_ptr) {
            return color_from_emission;
        }

        std::shared_ptr<Pdf> pdf = srec.pdf_ptr;

        if (lights) {
            auto light_pdf = std::make_shared<HittablePdf>(*lights, rec.p);
            pdf = std::make_shared<MixturePdf>(light_pdf, srec.pdf_ptr);
        }

        Ray scattered(rec.p, pdf->generate(), r.time());
        const double pdf_value = pdf->value(scattered.direction());
        if (pdf_value <= 0.0) {
            return color_from_emission;
        }

        const double scattering_pdf =
            rec.material->scattering_pdf(r, rec, scattered);
        const color3f child =
            ray_color(scattered, depth - 1, world, lights);

        return color_from_emission
             + srec.attenuation * scattering_pdf * child / pdf_value;
    }

}; // class camera

} // namespace rtiow
