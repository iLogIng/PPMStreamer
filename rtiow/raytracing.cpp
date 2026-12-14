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

#include <filesystem>
#include <memory>
namespace fs = std::filesystem;

constexpr int W = 16;
constexpr int H = 9;
constexpr float ASPECT_RATIO = static_cast<float>(W) / static_cast<float>(H);
constexpr int SCALE = 50;
constexpr int HEIGHT = H * SCALE;
constexpr int WIDTH = W * SCALE; // HEIGHT * ASPECT_RATIO
const fs::path filename = "rt-output.ppm";

int main()
{
    pnmstream::PNMStream<pnmstream::PPMBuffer> ppmstream(filename, WIDTH, HEIGHT);
    pnmstream::PNMDrawer drawer(ppmstream.buffer());

    auto material_ground = std::make_shared<rtiow::Lambertian>(pnmstream::color3f(0.8, 0.8, 0.0));
    auto material_center = std::make_shared<rtiow::Lambertian>(pnmstream::color3f(0.1, 0.2, 0.5));
    auto material_left   = std::make_shared<rtiow::Dielectric>(1.50);
    auto material_bubble = std::make_shared<rtiow::Dielectric>(1.00 / 1.50);
    auto material_right  = std::make_shared<rtiow::Metal>(pnmstream::color3f(0.8, 0.6, 0.2), 1.0);

    rtiow::HittableList world;
    world.add(make_shared<rtiow::Sphere>(pnmstream::vec3( 0.0, -100.5, -1.0), 100.0, material_ground));
    world.add(make_shared<rtiow::Sphere>(pnmstream::vec3( 0.0,    0.0, -1.2),   0.5, material_center));
    world.add(make_shared<rtiow::Sphere>(pnmstream::vec3(-1.0,    0.0, -1.0),   0.5, material_left));
    world.add(make_shared<rtiow::Sphere>(pnmstream::vec3(-1.0,    0.0, -1.0),   0.4, material_bubble));
    world.add(make_shared<rtiow::Sphere>(pnmstream::vec3( 1.0,    0.0, -1.0),   0.5, material_right));

    rtiow::Camera camera;
    camera.aspect_ratio = ASPECT_RATIO;
    camera.image_width = WIDTH;
    camera.render<pnmstream::RGB>(drawer, world);

    ppmstream.close();
    pnmstream::verify_ppm_file(filename.c_str(), WIDTH, HEIGHT);
    return 0;
}
