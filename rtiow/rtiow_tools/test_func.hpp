#pragma once

#include "hittable.hpp"
#include "hittable_list.hpp"
#include "sphere.hpp"
#include "camera.hpp"
#include "material.hpp"
#include "bvh.hpp"
#include "texture.hpp"
#include "quad.hpp"
#include "constant_medium.hpp"

#include "pnmstream/math/Utils.hpp"
#include "pnmstream/math/Vec.hpp"
#include "pnmstream/pixel/ColorConvert.hpp"
#include "pnmstream/pixel/RGB.hpp"
#include "pnmstream/stream/PNMDrawer.hpp"
#include "pnmstream/stream/PNMStream.hpp"
#include "pnmstream/stream/buffer/PPMBuffer.hpp"

#include <cmath>
#include <filesystem>
#include <memory>
#include <iomanip>
#include <ios>

#include "CONSTANTS.hpp"

namespace rtiow
{

using point3 = vec3;
using std::make_shared;
using std::shared_ptr;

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

    camera.background = pnmstream::color3f(0.70, 0.80, 1.00);

    camera.render<pnmstream::RGB>(drawer, world);

    ppmstream.close();
    pnmstream::verify_ppm_file(filename.c_str(), WIDTH, HEIGHT);

    return ;
}

inline void cornell_box() {
    pnmstream::PNMStream<pnmstream::PPMBuffer> ppmstream(filename, WIDTH, HEIGHT);
    pnmstream::PNMDrawer drawer(ppmstream.buffer());
    rtiow::HittableList world;

    auto red   = std::make_shared<rtiow::Lambertian>(pnmstream::color3f(.65, .05, .05));
    auto white = std::make_shared<rtiow::Lambertian>(pnmstream::color3f(.73, .73, .73));
    auto green = std::make_shared<rtiow::Lambertian>(pnmstream::color3f(.12, .45, .15));
    auto light = std::make_shared<rtiow::DiffuseLight>(pnmstream::color3f(15, 15, 15));

    world.add(std::make_shared<rtiow::Quad>(pnmstream::vec3(555,0,0), pnmstream::vec3(0,555,0), pnmstream::vec3(0,0,555), green));
    world.add(std::make_shared<rtiow::Quad>(pnmstream::vec3(0,0,0), pnmstream::vec3(0,555,0), pnmstream::vec3(0,0,555), red));
    world.add(std::make_shared<rtiow::Quad>(pnmstream::vec3(343, 554, 332), pnmstream::vec3(-130,0,0), pnmstream::vec3(0,0,-105), light));
    world.add(std::make_shared<rtiow::Quad>(pnmstream::vec3(0,0,0), pnmstream::vec3(555,0,0), pnmstream::vec3(0,0,555), white));
    world.add(std::make_shared<rtiow::Quad>(pnmstream::vec3(555,555,555), pnmstream::vec3(-555,0,0), pnmstream::vec3(0,0,-555), white));
    world.add(std::make_shared<rtiow::Quad>(pnmstream::vec3(0,0,555), pnmstream::vec3(555,0,0), pnmstream::vec3(0,555,0), white));

    // std::shared_ptr<Material> aluminum = make_shared<Metal>(color3f(0.8, 0.85, 0.88), 0.0);
    // std::shared_ptr<rtiow::Hittable> box1 = box(pnmstream::vec3(0,0,0), pnmstream::vec3(165,330,165), aluminum);
    // box1 = make_shared<rtiow::RotateY>(box1, 15);
    // box1 = make_shared<rtiow::Translate>(box1, pnmstream::vec3(265,0,295));
    // world.add(box1);
    // 
    // std::shared_ptr<rtiow::Hittable> box2 = box(pnmstream::vec3(0,0,0), pnmstream::vec3(165,165,165), white);
    // box2 = make_shared<rtiow::RotateY>(box2, -18);
    // box2 = make_shared<rtiow::Translate>(box2, pnmstream::vec3(130,0,65));
    // world.add(box2);

    // Box
    shared_ptr<Hittable> box1 = box(point3(0,0,0), point3(165,330,165), white);
    box1 = make_shared<RotateY>(box1, 15);
    box1 = make_shared<Translate>(box1, vec3(265,0,295));
    world.add(box1);

    // Glass Sphere
    auto glass = make_shared<Dielectric>(1.5);
    world.add(make_shared<Sphere>(point3(190,90,190), 90, glass));

    // Light Sources
    auto empty_material = shared_ptr<Material>();
    // Quad lights(point3(343,554,332), vec3(-130,0,0), vec3(0,0,-105), empty_material);
    HittableList lights;
    lights.add(
        make_shared<Quad>(point3(343,554,332), vec3(-130,0,0), vec3(0,0,-105), empty_material));
    lights.add(make_shared<Sphere>(point3(190, 90, 190), 90, empty_material));

    rtiow::Camera cam;

    cam.aspect_ratio = ASPECT_RATIO;
    cam.image_width = WIDTH;

    cam.samples_per_pixel = 128;
    cam.max_depth         = 64;
    cam.background        = pnmstream::color3f(0,0,0);

    cam.vfov     = 40;
    cam.lookfrom = pnmstream::vec3(278, 278, -800);
    cam.lookat   = pnmstream::vec3(278, 278, 0);
    cam.vup      = pnmstream::vec3(0,1,0);

    cam.defocus_angle = 0;

    cam.render(drawer, world, lights);
}

inline void simple_light() {
    pnmstream::PNMStream<pnmstream::PPMBuffer> ppmstream(filename, WIDTH, HEIGHT);
    pnmstream::PNMDrawer drawer(ppmstream.buffer());
    rtiow::HittableList world;

    auto pertext = std::make_shared<rtiow::NoiseTexture>(4);
    world.add(std::make_shared<rtiow::Sphere>(rtiow::vec3(0,-1000,0), 1000, make_shared<rtiow::Lambertian>(pertext)));
    world.add(std::make_shared<rtiow::Sphere>(rtiow::vec3(0,2,0), 2, make_shared<rtiow::Lambertian>(pertext)));

    auto difflight = std::make_shared<rtiow::DiffuseLight>(pnmstream::color3f(4,4,4));
    world.add(std::make_shared<rtiow::Sphere>(pnmstream::vec3(0, 7, 0), 2, difflight));
    world.add(std::make_shared<rtiow::Quad>(pnmstream::vec3(3,1,-2), pnmstream::vec3(2,0,0), pnmstream::vec3(0,2,0), difflight));

    rtiow::Camera cam;

    cam.aspect_ratio = ASPECT_RATIO;
    cam.image_width = WIDTH;
    cam.samples_per_pixel = 128;
    cam.max_depth         = 64;
    cam.background        = pnmstream::color3f(0,0,0);

    cam.vfov     = 20;
    cam.lookfrom = pnmstream::vec3(26,3,6);
    cam.lookat   = pnmstream::vec3(0,2,0);
    cam.vup      = pnmstream::vec3(0,1,0);

    cam.defocus_angle = 0;

    cam.render(drawer, world);
}

inline void quads()
{
    pnmstream::PNMStream<pnmstream::PPMBuffer> ppmstream(filename, WIDTH, HEIGHT);
    pnmstream::PNMDrawer drawer(ppmstream.buffer());
    rtiow::HittableList world;

    // Materials
    auto left_red     = std::make_shared<rtiow::Lambertian>(pnmstream::color3f(1.0, 0.2, 0.2));
    auto back_green   = std::make_shared<rtiow::Lambertian>(pnmstream::color3f(0.2, 1.0, 0.2));
    auto right_blue   = std::make_shared<rtiow::Lambertian>(pnmstream::color3f(0.2, 0.2, 1.0));
    auto upper_orange = std::make_shared<rtiow::Lambertian>(pnmstream::color3f(1.0, 0.5, 0.0));
    auto lower_teal   = std::make_shared<rtiow::Lambertian>(pnmstream::color3f(0.2, 0.8, 0.8));

    // Quads
    world.add(std::make_shared<rtiow::Quad>(
                pnmstream::vec3(-3,-2, 5), pnmstream::vec3(0, 0,-4), pnmstream::vec3(0, 4, 0), left_red));
    world.add(std::make_shared<rtiow::Quad>(
                pnmstream::vec3(-2,-2, 0), pnmstream::vec3(4, 0, 0), pnmstream::vec3(0, 4, 0), back_green));
    world.add(std::make_shared<rtiow::Quad>(
                pnmstream::vec3( 3,-2, 1), pnmstream::vec3(0, 0, 4), pnmstream::vec3(0, 4, 0), right_blue));
    world.add(std::make_shared<rtiow::Quad>(
                pnmstream::vec3(-2, 3, 1), pnmstream::vec3(4, 0, 0), pnmstream::vec3(0, 0, 4), upper_orange));
    world.add(std::make_shared<rtiow::Quad>(
                pnmstream::vec3(-2,-3, 5), pnmstream::vec3(4, 0, 0), pnmstream::vec3(0, 0,-4), lower_teal));

    rtiow::Camera cam;

    cam.aspect_ratio = ASPECT_RATIO;
    cam.image_width = WIDTH;
    cam.samples_per_pixel = 128;
    cam.max_depth         = 64;
    cam.background = pnmstream::color3f(0.70, 0.80, 1.00);

    cam.vfov     = 80;
    cam.lookfrom = pnmstream::vec3(0,0,9);
    cam.lookat   = pnmstream::vec3(0,0,0);
    cam.vup      = pnmstream::vec3(0,1,0);

    cam.defocus_angle = 0;

    cam.render(drawer, world);
}

inline void perlin_spheres()
{
    pnmstream::PNMStream<pnmstream::PPMBuffer> ppmstream(filename, WIDTH, HEIGHT);
    pnmstream::PNMDrawer drawer(ppmstream.buffer());

    rtiow::HittableList world;

    auto pertex = std::make_shared<rtiow::NoiseTexture>(4);

    world.add(std::make_shared<rtiow::Sphere>(
                pnmstream::vec3(0, -1000, 0), 1000, std::make_shared<rtiow::Lambertian>(pertex)));
    world.add(std::make_shared<rtiow::Sphere>(
                pnmstream::vec3(0,2,0), 2, std::make_shared<rtiow::Lambertian>(pertex)));

    rtiow::Camera cam;

    cam.threads = 12;

    cam.aspect_ratio = ASPECT_RATIO;
    cam.image_width = WIDTH;

    cam.samples_per_pixel = 126;
    cam.max_depth         = 64;
    cam.background = pnmstream::color3f(0.70, 0.80, 1.00);

    cam.vfov     = 20;

    cam.lookfrom = pnmstream::vec3(13,2,3);
    cam.lookat   = pnmstream::vec3(0,0,0);
    cam.vup      = pnmstream::vec3(0,1,0);

    cam.defocus_angle = 0;

    cam.render(drawer, world);

    ppmstream.close();

    pnmstream::verify_ppm_file(filename.c_str(), WIDTH, HEIGHT);
}

inline void earth()
{
    pnmstream::PNMStream<pnmstream::PPMBuffer> ppmstream(filename, WIDTH, HEIGHT);
    pnmstream::PNMDrawer drawer(ppmstream.buffer());

    auto earth_texture = std::make_shared<rtiow::ImageTexture>((projectpath/"rtiow/image/earthmap.jpg").c_str());
    auto earth_surface = std::make_shared<rtiow::Lambertian>(earth_texture);
    auto globe = make_shared<rtiow::Sphere>(pnmstream::vec3(0,0,0), 2, earth_surface);

    rtiow::HittableList world;
    world.add(globe);

    rtiow::Camera cam;

    cam.threads = 12;

    cam.aspect_ratio = ASPECT_RATIO;
    cam.image_width = WIDTH;

    cam.samples_per_pixel = 126;
    cam.max_depth         = 64;
    cam.background = pnmstream::color3f(0.70, 0.80, 1.00);

    cam.vfov     = 20;

    double radius = 12;
    double degree = 180;
    double x = radius * std::sin(pnmstream::degrees_to_radians(degree));
    double z = radius * std::cos(pnmstream::degrees_to_radians(degree));

    cam.lookfrom = pnmstream::vec3(x,0,z);
    cam.lookat   = pnmstream::vec3(0,0,0);
    cam.vup      = pnmstream::vec3(0,1,0);

    cam.defocus_angle = 0;

    cam.render(drawer, world);

    ppmstream.close();

    pnmstream::verify_ppm_file(filename.c_str(), WIDTH, HEIGHT);
}

inline void checker_spheres()
{
    pnmstream::PNMStream<pnmstream::PPMBuffer> ppmstream(filename, WIDTH, HEIGHT);
    pnmstream::PNMDrawer drawer(ppmstream.buffer());

    rtiow::HittableList world;

    auto checker = std::make_shared<rtiow::CheckerTexture>(
            0.32, pnmstream::color3f(1.0, 0.38, 0.0), pnmstream::color3f(0.9, 0.9, 0.9));


    world.add(make_shared<rtiow::Sphere>(pnmstream::vec3(0,-10, 0), 10, make_shared<rtiow::Lambertian>(checker)));
    world.add(make_shared<rtiow::Sphere>(pnmstream::vec3(0, 10, 0), 10, make_shared<rtiow::Lambertian>(checker)));

    rtiow::Camera cam;
    cam.threads = 12;

    cam.aspect_ratio = ASPECT_RATIO;
    cam.image_width = WIDTH;

    cam.samples_per_pixel = 128;
    cam.max_depth = 64;
    cam.background = pnmstream::color3f(0.70, 0.80, 1.00);

    cam.vfov     = 20;
    cam.lookfrom = pnmstream::vec3(13,2,3);
    cam.lookat   = pnmstream::vec3(0,0,0);
    cam.vup      = pnmstream::vec3(0,1,0);

    cam.defocus_angle = 0;

    cam.render(drawer, world);

    ppmstream.close();

    pnmstream::verify_ppm_file(filename.c_str(), WIDTH, HEIGHT);
    return;
}

inline void cornell_smoke()
{
    pnmstream::PNMStream<pnmstream::PPMBuffer> ppmstream(filename, WIDTH, HEIGHT);
    pnmstream::PNMDrawer drawer(ppmstream.buffer());

    HittableList world;

    auto red   = std::make_shared<Lambertian>(color3f(.65, .05, .05));
    auto white = std::make_shared<Lambertian>(color3f(.73, .73, .73));
    auto green = std::make_shared<Lambertian>(color3f(.12, .45, .15));
    auto light = std::make_shared<DiffuseLight>(color3f(7, 7, 7));

    world.add(make_shared<Quad>(vec3(555,0,0), vec3(0,555,0), vec3(0,0,555), green));
    world.add(make_shared<Quad>(vec3(0,0,0), vec3(0,555,0), vec3(0,0,555), red));
    world.add(make_shared<Quad>(vec3(113,554,127), vec3(330,0,0), vec3(0,0,305), light));
    world.add(make_shared<Quad>(vec3(0,555,0), vec3(555,0,0), vec3(0,0,555), white));
    world.add(make_shared<Quad>(vec3(0,0,0), vec3(555,0,0), vec3(0,0,555), white));
    world.add(make_shared<Quad>(vec3(0,0,555), vec3(555,0,0), vec3(0,555,0), white));

    std::shared_ptr<Hittable> box1 = box(vec3(0,0,0), vec3(165,330,165), white);
    box1 = make_shared<RotateY>(box1, 15);
    box1 = make_shared<Translate>(box1, vec3(265,0,295));

    std::shared_ptr<Hittable> box2 = box(vec3(0,0,0), vec3(165,165,165), white);
    box2 = make_shared<RotateY>(box2, -18);
    box2 = make_shared<Translate>(box2, vec3(130,0,65));

    world.add(make_shared<ConstantMedium>(box1, 0.01, color3f(0,0,0)));
    world.add(make_shared<ConstantMedium>(box2, 0.01, color3f(1,1,1)));

    Camera cam;

    cam.threads = 12;
    cam.aspect_ratio = ASPECT_RATIO;
    cam.image_width = WIDTH;

    cam.samples_per_pixel = 128;
    cam.max_depth = 64;
    cam.background = color3f(0,0,0);

    cam.vfov     = 40;
    cam.lookfrom = pnmstream::vec3(278, 278, -800);
    cam.lookat   = pnmstream::vec3(278, 278, 0);
    cam.vup      = vec3(0,1,0);

    cam.defocus_angle = 0;

    cam.render(drawer, world);
}

inline void final_scene()
{
    pnmstream::PNMStream<pnmstream::PPMBuffer> ppmstream(filename, WIDTH, HEIGHT);
    pnmstream::PNMDrawer drawer(ppmstream.buffer());

    HittableList boxes1;
    auto ground = std::make_shared<Lambertian>(color3f(0.48, 0.83, 0.53));

    int boxes_per_side = 20;
    for (int i = 0; i < boxes_per_side; i++) {
        for (int j = 0; j < boxes_per_side; j++) {
            auto w = 100.0;
            auto x0 = -1000.0 + i*w;
            auto z0 = -1000.0 + j*w;
            auto y0 = 0.0;
            auto x1 = x0 + w;
            auto y1 = random_double(1,101);
            auto z1 = z0 + w;

            boxes1.add(box(vec3(x0,y0,z0), vec3(x1,y1,z1), ground));
        }
    }

    HittableList world;

    world.add(make_shared<BVHNode>(boxes1));

    auto light = make_shared<DiffuseLight>(color3f(7, 7, 7));
    world.add(make_shared<Quad>(point3(123,554,147), vec3(300,0,0), vec3(0,0,265), light));

    auto center1 = point3(400, 400, 200);
    auto center2 = center1 + vec3(30,0,0);
    auto sphere_material = make_shared<Lambertian>(color3f(0.7, 0.3, 0.1));
    world.add(make_shared<Sphere>(center1, center2, 50, sphere_material));

    world.add(make_shared<Sphere>(point3(260, 150, 45), 50, make_shared<Dielectric>(1.5)));
    world.add(make_shared<Sphere>(
        point3(0, 150, 145), 50, make_shared<Metal>(color3f(0.8, 0.8, 0.9), 1.0)
    ));

    auto boundary = make_shared<Sphere>(point3(360,150,145), 70, make_shared<Dielectric>(1.5));
    world.add(boundary);
    world.add(make_shared<ConstantMedium>(boundary, 0.2, color3f(0.2, 0.4, 0.9)));
    boundary = make_shared<Sphere>(point3(0,0,0), 5000, make_shared<Dielectric>(1.5));
    world.add(make_shared<ConstantMedium>(boundary, .0001, color3f(1,1,1)));

    auto emat = make_shared<Lambertian>(make_shared<ImageTexture>(projectpath/"rtiow/image/earthmap.jpg"));
    world.add(make_shared<Sphere>(point3(400,200,400), 100, emat));
    auto pertext = make_shared<NoiseTexture>(0.2);
    world.add(make_shared<Sphere>(point3(220,280,300), 80, make_shared<Lambertian>(pertext)));

    HittableList boxes2;
    auto white = make_shared<Lambertian>(color3f(.73, .73, .73));
    int ns = 1000;
    for (int j = 0; j < ns; j++) {
        boxes2.add(make_shared<Sphere>(random_vec<double, 3>(0,165), 10, white));
    }

    world.add(make_shared<Translate>(
        make_shared<RotateY>(
            make_shared<BVHNode>(boxes2), 15),
            vec3(-100,270,395)
        )
    );

    Camera cam;
    cam.threads = 12;

    cam.aspect_ratio      = ASPECT_RATIO;
    cam.image_width       = WIDTH;
    cam.samples_per_pixel = 128; // 100'000
    cam.max_depth         = 64;
    cam.background        = color3f(0,0,0);

    cam.vfov     = 40;
    cam.lookfrom = point3(478, 278, -600);
    cam.lookat   = point3(278, 278, 0);
    cam.vup      = vec3(0,1,0);

    cam.defocus_angle = 0;

    cam.render(drawer, world);
}

inline void estimate_pi(bool realtime = false, int total_pin = 100'000)
{
    std::cout << "Estimate PI by Monte Carlo Algorithm\n" << std::fixed << std::setprecision(12);

    int inside_pin = 0;

    if (realtime) {

        int runs = 0;
        while (true) {
            ++runs;
            double x = pnmstream::random_double(-1,1);
            double y = pnmstream::random_double(-1,1);
            if (x*x + y*y < 1.0) {
                ++inside_pin;
            }

            if (runs % 1'000 == 0) {
                std::cout << "\rstimate of PI = " << (4.0 * inside_pin) / runs;
            }
        }

        return;
    }

    // (pi a*a/4) / (a*a)
    for (int i = 0; i < total_pin; ++i) {
        double x = pnmstream::random_double(-1,1);
        double y = pnmstream::random_double(-1,1);
        if (x*x + y*y < 1.0) {
            ++inside_pin;
        }
    }

    std::cout << "Estimate of PI = " << (4.0 * inside_pin) / total_pin << '\n';

    return;
}

inline void estimate_pi_ex()
{
    std::cout << "Estimate PI by Monte Carlo Algorithm\n" << std::fixed << std::setprecision(12);

    int inside_pin = 0;
    int inside_pin_stratified = 0;
    int sqrt_N = 1000;

    // (pi a*a/4) / (a*a)
    for (int i = 0; i < sqrt_N; ++i) {
        for (int j = 0; j < sqrt_N; ++j) {
            double x = pnmstream::random_double(-1,1);
            double y = pnmstream::random_double(-1,1);
            if (x*x + y*y < 1.0) {
                ++inside_pin;
            }

            x = 2 * ((i + random_double()) / sqrt_N) - 1;
            y = 2 * ((j + random_double()) / sqrt_N) - 1;

            if (x*x + y*y < 1.0) {
                ++inside_pin_stratified;
            }
        }
    }

    std::cout
        << "Regular Estimate of PI = "
        << (4.0 * inside_pin) / (sqrt_N * sqrt_N) << '\n'
        << "Stratified Estimate of PI = "
        << (4.0 * inside_pin_stratified) / (sqrt_N * sqrt_N) << '\n';

    return;
}

inline void estimate_pi_pdf()
{
    struct sample {
        double x;
        double p_x;
    };
    auto compare_by_x = [](const sample& a, const sample& b) -> bool {
        return a.x < b.x;
    };

    const unsigned int N = 10000;
    sample samples[N];
    double sum = 0.0;

    // Iterate through all of our samples.

    double pi = PI<double>;
    for (unsigned int i = 0; i < N; i++) {
        // Get the area under the curve.
        auto x = random_double(0, 2*pi);
        auto sin_x = std::sin(x);
        auto p_x = exp(-x / (2*pi)) * sin_x * sin_x;
        sum += p_x;

        // Store this sample.
        sample this_sample = {x, p_x};
        samples[i] = this_sample;
    }

    // Sort the samples by x.
    std::sort(std::begin(samples), std::end(samples), compare_by_x);

    // Find out the sample at which we have half of our area.
    double half_sum = sum / 2.0;
    double halfway_point = 0.0;
    double accum = 0.0;
    for (unsigned int i = 0; i < N; i++){
        accum += samples[i].p_x;
        if (accum >= half_sum) {
            halfway_point = samples[i].x;
            break;
        }
    }

    std::cout << std::fixed << std::setprecision(12);
    std::cout << "Average = " << sum / N << '\n';
    std::cout << "Area under curve = " << 2 * pi * sum / N << '\n';
    std::cout << "Halfway = " << halfway_point << '\n';
}

} // namespace rtiow
