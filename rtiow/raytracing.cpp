#include "pnmstream/math/Utils.hpp"
#include "pnmstream/math/Vec.hpp"
#include "pnmstream/pixel/ColorConvert.hpp"
#include "pnmstream/pixel/RGB.hpp"
#include "pnmstream/stream/PNMDrawer.hpp"
#include "pnmstream/stream/PNMStream.hpp"
#include "pnmstream/stream/buffer/PPMBuffer.hpp"

#include "rtiow_tools/hittable_list.hpp"
#include "rtiow_tools/sphere.hpp"
#include "rtiow_tools/camera.hpp"
#include "rtiow_tools/material.hpp"
#include "rtiow_tools/bvh.hpp"
#include "rtiow_tools/texture.hpp"
#include "rtiow_tools/quad.hpp"

#include <filesystem>
#include <memory>
namespace fs = std::filesystem;

constexpr int W = 16;
constexpr int H = 9;
constexpr float ASPECT_RATIO = static_cast<float>(W) / static_cast<float>(H);
constexpr int SCALE = 80;
constexpr int HEIGHT = H * SCALE;
constexpr int WIDTH = W * SCALE; // HEIGHT * ASPECT_RATIO
const fs::path filename = "rt-output.ppm";
const fs::path projectpath = "/home/fedora/WorkSpace/Projects/PPMStream";

void bouncing_spheres();
void checker_spheres();
void earth();
void perlin_spheres();
void quads();

int main()
{
    switch (5) {
    case 1: bouncing_spheres(); break;
    case 2: checker_spheres(); break;
    case 3: earth(); break;
    case 4: perlin_spheres(); break;
    case 5: quads(); break;
    }
}

void quads()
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

    cam.vfov     = 80;
    cam.lookfrom = pnmstream::vec3(0,0,9);
    cam.lookat   = pnmstream::vec3(0,0,0);
    cam.vup      = pnmstream::vec3(0,1,0);

    cam.defocus_angle = 0;

    cam.render(drawer, world);
}

void perlin_spheres()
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

    cam.vfov     = 20;

    cam.lookfrom = pnmstream::vec3(13,2,3);
    cam.lookat   = pnmstream::vec3(0,0,0);
    cam.vup      = pnmstream::vec3(0,1,0);

    cam.defocus_angle = 0;

    cam.render(drawer, world);

    ppmstream.close();

    pnmstream::verify_ppm_file(filename.c_str(), WIDTH, HEIGHT);
}

void earth()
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

void checker_spheres()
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

void bouncing_spheres()
{
    pnmstream::PNMStream<pnmstream::PPMBuffer> ppmstream(filename, WIDTH, HEIGHT);
    pnmstream::PNMDrawer drawer(ppmstream.buffer());

    rtiow::HittableList world;

    auto checker = std::make_shared<rtiow::CheckerTexture>(0.32, pnmstream::color3f(1.0, 0.38, 0.0), pnmstream::color3f(0.9, 0.9, 0.9));
    world.add(std::make_shared<rtiow::Sphere>(
                pnmstream::vec3(0.0, -1000.0, 0.0), 1000, std::make_shared<rtiow::Lambertian>(checker)));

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

    return;
}
