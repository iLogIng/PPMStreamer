#include "pnmstream/math/Vec.hpp"
#include "pnmstream/stream/PNMDrawer.hpp"
#include "pnmstream/stream/PNMStream.hpp"
#include "pnmstream/stream/buffer/PPMBuffer.hpp"

#include "rtiow_tools/test_func.hpp"
#include "rtiow_tools/ray.hpp"

#include <functional>
#include <filesystem>
namespace fs = std::filesystem;

constexpr int W = 16;
constexpr int H = 9;
constexpr float ASPECT_RATIO = static_cast<float>(W) / static_cast<float>(H);
constexpr int SCALE = 50;
constexpr int HEIGHT = H * SCALE;
constexpr int WIDTH = W * SCALE; // HEIGHT * ASPECT_RATIO
const fs::path filename = "rt-output.png";

// viewport
constexpr float viewport_height = 2.f;
constexpr float viewport_width = viewport_height * ASPECT_RATIO;

// camera
// Y axis up
// X axis right
// Z axis view direction
constexpr pnmstream::vec3 camera_pos = {0.f, 0.f, 0.f};
constexpr float focal_len = 1.f;

constexpr pnmstream::vec3 viewport_u = {viewport_width, 0.f, 0.f};
constexpr pnmstream::vec3 viewport_v = {0.f, -viewport_height, 0.f};

constexpr pnmstream::vec3 pixel_delta_u = viewport_u / WIDTH;
constexpr pnmstream::vec3 pixel_delta_v = viewport_v / HEIGHT;

constexpr pnmstream::vec3 viewport_upper_left =
    camera_pos - pnmstream::vec3{0.f, 0.f, focal_len} - viewport_u/2.f - viewport_v/2.f;

constexpr pnmstream::vec3 pixel00_loc =
    viewport_upper_left + 0.5f * (pixel_delta_u + pixel_delta_v);

template<typename ColorT>
void for_each_pixel(pnmstream::PNMDrawer<ColorT>& drawer, const std::function<ColorT(int, int)> &pixel_loc_painter)
{
    for (int i = 0; i < WIDTH; ++i) {
        for (int j = 0; j < HEIGHT; ++j) {
            drawer.draw_point({i, j}, pixel_loc_painter(i, j));
        }
    }
};

pnmstream::RGB ray_color(const rtiow::Ray& r) {
    pnmstream::vec3 unit_dir = r.direction();
    auto a = 0.5f * (unit_dir.y() + 1.f);
    return pnmstream::mix(pnmstream::RGB{0xFF'FF'FF}, pnmstream::RGB{0.5f, 0.7f, 1.f}, a);
}

int main()
{
    pnmstream::PNMStream<pnmstream::PPMBuffer> ppmstream(filename, WIDTH, HEIGHT);
    pnmstream::PNMDrawer drawer(ppmstream.buffer());

    for_each_pixel<pnmstream::RGB>(drawer, [](int i, int j) {
        auto pixel_center = pixel00_loc + (i * pixel_delta_u) + (j * pixel_delta_v);
        auto ray_direction = pixel_center - camera_pos;
        rtiow::Ray ray(camera_pos, ray_direction);
        pnmstream::RGB pixel_color(ray_color(ray));
        return pixel_color;
    });

    ppmstream.close();
    pnmstream::verify_ppm_file(filename.c_str(), WIDTH, HEIGHT);
    return 0;
}
