#include "pnmstream/math/Vec.hpp"
#include "pnmstream/pixel/RGB.hpp"
#include "pnmstream/stream/PNMDrawer.hpp"
#include "pnmstream/stream/PNMStream.hpp"
#include "pnmstream/stream/buffer/PPMBuffer.hpp"

#include "rtiow_tools/hittable_list.hpp"
#include "rtiow_tools/sphere.hpp"
#include "rtiow_tools/camera.hpp"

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

    rtiow::HittableList world;
    world.add(std::make_shared<rtiow::Sphere>(
        pnmstream::vec3(0.f, 0.f, -1.f), 0.5f));
    world.add(std::make_shared<rtiow::Sphere>(
        pnmstream::vec3(0.f, -100.5f, -1.f), 100.f));

    rtiow::Camera camera;
    camera.aspect_ratio = ASPECT_RATIO;
    camera.image_width = WIDTH;
    camera.render<pnmstream::RGB>(drawer, world);

    ppmstream.close();
    pnmstream::verify_ppm_file(filename.c_str(), WIDTH, HEIGHT);
    return 0;
}
