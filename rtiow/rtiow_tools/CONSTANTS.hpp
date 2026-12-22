#pragma once

#include <filesystem>

namespace fs = std::filesystem;
constexpr int W = 16;
constexpr int H = 9;
constexpr float ASPECT_RATIO = static_cast<float>(W) / static_cast<float>(H);
constexpr int SCALE = 80;
constexpr int HEIGHT = H * SCALE;
constexpr int WIDTH = W * SCALE; // HEIGHT * ASPECT_RATIO
constexpr int SAMPLE_PER_PIXEL = 128;
constexpr int MAX_DEPTH = 64;
const fs::path filename = "rt-output.ppm";
const fs::path projectpath = "/home/fedora/WorkSpace/Projects/PPMStream";
