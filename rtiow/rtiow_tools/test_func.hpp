#pragma once

#include "pnmstream/math/Utils.hpp"
#include "pnmstream/math/Vec.hpp"
#include "pnmstream/pixel/ColorConvert.hpp"
#include "pnmstream/pixel/RGB.hpp"
#include "pnmstream/stream/PNMDrawer.hpp"
#include "pnmstream/stream/PNMStream.hpp"
#include "pnmstream/stream/buffer/PPMBuffer.hpp"

#include "hittable_list.hpp"
#include "sphere.hpp"
#include "camera.hpp"
#include "material.hpp"
#include "bvh.hpp"
#include "texture.hpp"

#include <filesystem>
#include <memory>

namespace rtiow
{

template<typename ColorT>
static inline void draw_first_ppm(pnmstream::PNMDrawer<ColorT> &drawer, int width, int height)
{
    for (int i = 0; i < height; ++i) {
        for (int j = 0; j < width; ++j) {
            auto pixel_color = pnmstream::RGB(
                double(j)/(width - 1) * 0xFF,
                double(i)/(height - 1) * 0xFF,
                0);
            drawer.draw_point({j, i}, pixel_color);
        }
    }
}

inline void bouncing_spheres()
{
    namespace fs = std::filesystem;

    constexpr int W = 16;
    constexpr int H = 9;
    constexpr float ASPECT_RATIO = static_cast<float>(W) / static_cast<float>(H);
    constexpr int SCALE = 80;
    constexpr int HEIGHT = H * SCALE;
    constexpr int WIDTH = W * SCALE; // HEIGHT * ASPECT_RATIO
    const fs::path filename = "rt-output.ppm";

    pnmstream::PNMStream<pnmstream::PPMBuffer> ppmstream(filename, WIDTH, HEIGHT);
    pnmstream::PNMDrawer drawer(ppmstream.buffer());

    rtiow::HittableList world;

    auto checker = std::make_shared<rtiow::CheckerTexture>(0.32, pnmstream::color3f(1.0, 0.38, 0.0), pnmstream::color3f(0.9, 0.9, 0.9));
    world.add(std::make_shared<rtiow::Sphere>(
                pnmstream::vec3(0.0, -1000.0, 0.0), 1000, std::make_shared<rtiow::Lambertian>(checker)));

    // auto ground_material = std::make_shared<rtiow::Lambertian>(pnmstream::color3d(0.5, 0.5, 0.5));
    // world.add(std::make_shared<rtiow::Sphere>(pnmstream::vec3(0,-1000,0), 1000, ground_material));

    int entities = 11;
    // 121 个实体
    for (int a = -entities; a < entities; a++) {
        for (int b = -entities; b < entities; b++) {
            auto choose_mat = pnmstream::random_double();
            pnmstream::vec3 center(a + 0.9*pnmstream::random_double(), 0.2, b + 0.9*pnmstream::random_double());

            if ((center - pnmstream::vec3(4, 0.2, 0)).length() > 0.9) {
                std::shared_ptr<rtiow::Material> sphere_material;

                if (choose_mat < 0.8) {
                    // diffuse
                    auto albedo = pnmstream::random_vec<float, 3>() * pnmstream::random_vec<float, 3>();
                    sphere_material = std::make_shared<rtiow::Lambertian>(albedo);

                    auto center2 = center + pnmstream::vec3{
                        0, pnmstream::random_double(0, 0.5), 0};
                    world.add(make_shared<rtiow::Sphere>(center, center2, 0.2, sphere_material));
                } else if (choose_mat < 0.95) {
                    // metal
                    auto albedo = pnmstream::random_vec<float, 3>(0.5, 1);
                    auto fuzz = pnmstream::random_double(0, 0.5);
                    sphere_material = std::make_shared<rtiow::Metal>(albedo, fuzz);

                    world.add(make_shared<rtiow::Sphere>(center, 0.2, sphere_material));
                } else {
                    // glass
                    sphere_material = std::make_shared<rtiow::Dielectric>(1.5);
                    world.add(make_shared<rtiow::Sphere>(center, 0.2, sphere_material));
                }
            }
        }
    }

    auto material1 = std::make_shared<rtiow::Dielectric>(1.5);
    world.add(std::make_shared<rtiow::Sphere>(pnmstream::vec3(0, 1, 0), 1.0, material1));

    auto material2 = std::make_shared<rtiow::Lambertian>(pnmstream::vec3(0.4, 0.2, 0.1));
    world.add(std::make_shared<rtiow::Sphere>(pnmstream::vec3(-4, 1, 0), 1.0, material2));

    auto material3 = std::make_shared<rtiow::Metal>(rtiow::color3f(0.7, 0.6, 0.5), 0.0);
    world.add(std::make_shared<rtiow::Sphere>(pnmstream::vec3(4, 1, 0), 1.0, material3));

    world = rtiow::HittableList(std::make_shared<rtiow::BVHNode>(world));

    rtiow::Camera camera;
    camera.threads = 12;

    camera.aspect_ratio = ASPECT_RATIO;
    camera.image_width = WIDTH;

    camera.samples_per_pixel = 128;
    camera.max_depth = 64;

    camera.vfov = 20;
    camera.lookfrom = {13, 2, 3};
    camera.lookat = {0, 0, 0};
    camera.vup = {0, 1, 0};

    camera.defocus_angle = 0.6;
    camera.focus_dist    = 10;

    camera.render<pnmstream::RGB>(drawer, world);

    ppmstream.close();
    pnmstream::verify_ppm_file(filename.c_str(), WIDTH, HEIGHT);

    return ;
}

} // namespace rtiow
