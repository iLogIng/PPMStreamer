#include <algorithm>
#include <iostream>
#include <filesystem>
#include <cmath>
#include <chrono>
#include <thread>
#include <algorithm>

#include "../include/pnmstream.hpp"

void chess_board();

int shader_test();

int multi_thread_shader_test();

void pure_dark_red();

void rainbow_picture();

void rhombus();

void gray_graph();

void binary_map();

std::filesystem::path outputs_dir;
std::filesystem::path output_frames_dir;
std::filesystem::path output_video_dir;

int main(int argc, char** argv)
{
    namespace fs = std::filesystem;
    (void)argc;

    fs::path exe_dir = fs::absolute(argv[0]).parent_path();
    outputs_dir = exe_dir;
    output_frames_dir = outputs_dir / "output-frames";
    output_video_dir = outputs_dir / "output-video";

    fs::create_directories(output_frames_dir);
    fs::create_directories(output_video_dir);

    // chess_board();
    // shader_test();
    // multi_thread_shader_test();
    // pure_dark_red();
    // rainbow_picture();
    // rhombus();

    gray_graph();
    // binary_map();

}

void chess_board()
{
    using namespace pnmstream;

    const size_t scale = 120;
    const size_t w = 16;
    const size_t h = 9;
    const int colors = 255;
    std::string output_file_name = "chess-board.ppm";
    std::filesystem::path output_file = output_frames_dir / output_file_name;
    PNMStream<PPMBuffer> ppms(output_file.c_str(), scale, w, h, colors);
    PNMDrawer drawer(ppms.buffer());

    for(int y = 0; static_cast<size_t>(y) < scale * h; ++y)
    {
        for(int x = 0; static_cast<size_t>(x) < scale * w; ++x)
        {
            if((y/scale + x/scale) % 2)
            {
                drawer.draw_point({x, y}, {0xFF, 0x00, 0x00});
            }
            else
            {
                drawer.draw_point({x, y}, {0x00, 0x00, 0x00});
            }
        }
    }

    ppms.close();

    std::cout << "Generate " << output_file << std::endl;
}

int shader_test()
{
    using namespace pnmstream;

    char buff[255];
    const size_t fps = 30;
    const size_t sec = 10;
    const size_t total_frame = fps * sec;

    const int scale = 120;
    const int w = 16;
    const int h = 9;
    const int width = w * scale;
    const int height = h * scale;
    const int colors = 255;

    size_t shade_duration = 0ULL;

    std::string file_format("output-%03d.ppm");
    std::filesystem::path ppm_path_format = output_frames_dir / file_format;

    PNMStream<PPMBuffer> ppms;

    for(size_t frame = 0; frame < total_frame; ++frame)
    {
        std::snprintf(buff, sizeof(buff), ppm_path_format.c_str(), frame);
        std::string output_path(buff);

        ppms.open(output_path, scale, w, h, colors, RGB::black(), OpenMode::Write);
        PNMDrawer drawer(ppms.buffer());

        float t = (float)frame / fps;
        vec2 r = {(float)width, (float)height};

        vec4 o;
        vec2 FC, p, l, i, v;

        // draw begin
        auto draw_begin = std::chrono::system_clock::now();

        for(int y = 0; y < height; ++y)
        {
            for(int x = 0; x < width; ++x)
            {
                o = {0.0f, 0.0f, 0.0f, 0.0f};
                FC = {(float)x, (float)y};
                p = (FC * 2.0 - r) / r.y();
                l += 4.0 - 4.0 * std::abs(0.7 - dot(p,p));
                i = {0.0f, 0.0f};
                v = p * l;

                for(; i.y()++ < 8.0; o += ( sin( v.xyyx() ) + 1.0 ) * std::abs(v.x() - v.y()))
                {
                    v += cos(v.yx() * i.y() + i + t) / i.y() + 0.7f;
                }
                o = tanh(5.0f * exp(l.x() - 4.0f - p.y() * vec4(-1,1,2,0)) / o);

                RGB::rgb_type r = o.x() * 0xFF;
                RGB::rgb_type g = o.y() * 0xFF;
                RGB::rgb_type b = o.z() * 0xFF;

                drawer.draw_point({x, y}, {r, g, b});
            }
        }

        // draw end
        auto draw_end = std::chrono::system_clock::now();

        // total draw time
        auto draw_time = std::chrono::duration_cast<std::chrono::milliseconds>(draw_end - draw_begin);

        shade_duration += draw_time.count();

        ppms.close();

        std::cout << "Generate " << output_path << "\t\t" << std::chrono::milliseconds(draw_time).count() << "ms" << std::endl;
    }

    std::cout << "\nFINISHED\n";
    std::cout << "total shading time:\t" << static_cast<float>(shade_duration) / 1000.0f / 60.0f << "min\n";
    std::cout << "average shading time:\t" << shade_duration / total_frame << "ms\n";
    std::cout << std::endl;

    int statue = system((std::string("ffmpeg -i ") + ppm_path_format.c_str() + " -r " + std::to_string(fps) + " " + (output_video_dir / "output.mp4").c_str()).data());
    return statue;
}

void multi_thread_shader_for_shader_test(size_t fps, size_t start_frame, size_t end_frame, const std::string& ppm_path_format)
{
    using namespace pnmstream;

    char buff[255];

    const int scale = 120;
    const int w = 16;
    const int h = 9;
    const int width = w * scale;
    const int height = h * scale;
    const int colors = 255;

    PNMStream<PPMBuffer> ppms;
    
    // scale of the picture
    vec2 r = {(float)width, (float)height};
    // the seconds
    float t = 0.0f;

    // the calculating elem
    vec4 o;
    vec2 FC, p, l, i, v;
    const vec4 ConstVec4(-1,1,2,0);

    RGB::rgb_type r_c;   // red channel
    RGB::rgb_type g_c;   // green channel
    RGB::rgb_type b_c;   // blue channel

    // the frame of this thread
    for(size_t frame = start_frame; frame < end_frame; ++frame)
    {
        std::snprintf(buff, sizeof(buff), ppm_path_format.data(), frame);
        std::string output_path(buff);

        // open ppm file
        ppms.open(output_path, scale, w, h, colors, RGB::black(), OpenMode::Write);
        // drawer
        PNMDrawer drawer(ppms.buffer());

        // the seconds
        t = (float)frame / fps;

        // shade start
        auto shade_start = std::chrono::system_clock::now();

        // shading algorithm
        for(int y = 0; y < height; ++y)
        {
            for(int x = 0; x < width; ++x)
            {
                o = vec4{};
                FC = {(float)x, (float)y};
                p = (FC * 2.0 - r) / r.y();
                l = vec2(4.0 - 4.0 * std::abs(0.7 - dot(p,p)));
                v = p * l;
                
                i = vec2{};
                for(; i.y()++ < 8.0; o += ( sin( v.xyyx() ) + 1.0 ) * std::abs(v.x() - v.y()))
                {
                    v += cos(v.yx() * i.y() + i + t) / i.y() + 0.7f;
                }
                o = tanh(5.0f * exp(l.x() - 4.0f - p.y() * ConstVec4) / o);

                r_c = o.x() * 0xFF;
                g_c = o.y() * 0xFF;
                b_c = o.z() * 0xFF;

                drawer.draw_point({x, y}, {r_c, g_c, b_c});
            }
        }   // shading algorithm

        // shade end
        auto shade_end = std::chrono::system_clock::now();

        // shading duration
        std::chrono::duration shading_duration = std::chrono::duration_cast<std::chrono::milliseconds>(shade_end - shade_start);

        ppms.close();

        std::cout << "Generate " << output_path << "\t\t" << shading_duration.count() << "ms" << std::endl;

    }   // frames shading

    return;
}

int multi_thread_shader_test()
{
    using namespace pnmstream;

    const size_t fps = 30;                  // frame per second
    const size_t sec = 10;                  // seconds
    const size_t total_frame = fps * sec;   // total frames

    // storage path
    std::string ppm_frames_format = "output-%03d.ppm";
    std::string ppm_video_format = "output.mp4";
    std::filesystem::path ppm_path_format = output_frames_dir / ppm_frames_format;
    std::filesystem::path mp4_path_format = output_video_dir / ppm_video_format;

    size_t Nthrd = 6;   // N threads
    const size_t piece = total_frame / Nthrd;  // every piece of thread

    // thread list
    std::vector<std::thread> thrds;

    // task start
    auto task_start = std::chrono::system_clock::now();

    for(size_t i = 0; i < Nthrd; ++i)
    {
        thrds.emplace_back(
            multi_thread_shader_for_shader_test,
            fps,
            i * piece, std::min((i + 1) * piece, total_frame),
            ppm_path_format
        );
    }

    for(size_t i = 0; i < Nthrd; ++i)
    {
        thrds[i].join();
    }

    // task end
    auto task_end = std::chrono::system_clock::now();

    // total task duration
    std::chrono::duration total_duration = std::chrono::duration_cast<std::chrono::milliseconds>(task_end - task_start);

    std::cout << "\nFINISHED\n";
    std::cout << "total shading time:\t" << static_cast<float>(total_duration.count()) / 1000.0f / 60.0f << "min\n";
    std::cout << "average shading time:\t" << total_duration.count() / total_frame << "ms\n";
    std::cout << std::endl;

    // use the ffmpeg to create the mp4
    int statue = system((std::string("ffmpeg -i ") + ppm_path_format.c_str() + " -r " + std::to_string(fps).append(" ") + mp4_path_format.c_str()).data());
    return statue;
}

void pure_dark_red()
{
    using namespace pnmstream;

    std::string ppm_file_name = "pure_dark_red.ppm";
    std::filesystem::path ppm_output_path = output_frames_dir / ppm_file_name;
    const int scale = 120;
    const int width = 16 * scale;
    const int height = 9 * scale;
    const int colors = 255;

    PNMStream<PPMBuffer> ppms(ppm_output_path, width, height, colors);
    PNMDrawer drawer(ppms.buffer());

    for(int y = 0; y < height; ++y)
    {
        for(int x = 0; x < width; ++x)
        {
            drawer.draw_point({x, y}, {0xAA, 0x00, 0x00});
        }
    }

    ppms.close();

    std::cout << "Generate " << ppm_output_path << std::endl;

}

void rainbow_picture()
{
    using namespace pnmstream;
    
    std::string output_file_name = "rainbow_picture.ppm";
    std::filesystem::path ppm_output_path = output_frames_dir / output_file_name;
    const int width = 800;
    const int height = 600;
    const int colors = 255;
    
    PNMStream<PPMBuffer> ppms(ppm_output_path, width, height, colors);
    
    for(int y = 0; y < height; ++y)
    {
        for(int x = 0; x < width; ++x)
        {
            // 创建彩虹渐变
            float fx = static_cast<float>(x) / width;
            float fy = static_cast<float>(y) / height;
            
            // HSV 到 RGB 的简单转换
            float hue = fx * 360.0f;
            float saturation = 1.0f;
            float value = 1.0f - fy * 0.5f;  // 从上到下变暗
            
            int hi = static_cast<int>(hue / 60.0f) % 6;
            float f = hue / 60.0f - hi;
            float p = value * (1 - saturation);
            float q = value * (1 - f * saturation);
            float t = value * (1 - (1 - f) * saturation);
            
            float r, g, b;
            switch(hi) {
                case 0: r = value; g = t; b = p; break;
                case 1: r = q; g = value; b = p; break;
                case 2: r = p; g = value; b = t; break;
                case 3: r = p; g = q; b = value; break;
                case 4: r = t; g = p; b = value; break;
                default: r = value; g = p; b = q; break;
            }
            
            ppms.buffer()(x, y) = {
                static_cast<uint8_t>(r * 255),
                static_cast<uint8_t>(g * 255),
                static_cast<uint8_t>(b * 255)
            };
        }
    }
    
    ppms.close();
    std::cout << "Generated: " << ppm_output_path << std::endl;
}

void rhombus()
{
    using namespace pnmstream;

    std::string ppm_file_name = "rhombus.ppm";
    std::filesystem::path ppm_output_path = output_frames_dir / ppm_file_name;
    const int scale = 60;
    const int w = 16;
    const int h = 9;
    const int width = w * scale;
    const int height = h * scale;
    const int colors = 255;

    PNMStream<PPMBuffer> stream(ppm_output_path, width, height, colors, RGB(0xAA, 0x00, 0x00));
    PNMDrawer drawer(stream.buffer());

    const int N = 100;
    for(int i = 0; i < N; ++i)
    {
        drawer.draw_line({3 * N, i + N * 2}, {4 * N, i + N * 2 + N / 2}, RGB::black());
    }

    stream.close();
    std::cout << "Generate: " << ppm_output_path << std::endl;

}


void gray_graph()
{
    using namespace pnmstream;

    std::string ppm_file_name = "gray_graph.ppm";
    std::filesystem::path ppm_output_path = output_frames_dir / ppm_file_name;
    const int scale = 60;
    const int w = 16;
    const int h = 9;
    const int width = w * scale;
    const int height = h * scale;
    const int colors = 255;

    Grayscale bright = 0x00;
    Grayscale dark = 0xAA;

    PNMStream<PGMBuffer> stream(ppm_output_path, width, height, colors, dark);
    PNMDrawer drawer(stream.buffer());

    for (int i = 0; i < width; ++i) {
        drawer.draw_col({i, 0}, height,
                (static_cast<float>(i) / static_cast<float>(width) * 0x99 + 0x11));
    }

    stream.close();
    std::cout << "Generate: " << ppm_output_path << std::endl;

}


void binary_map()
{
    using namespace pnmstream;
    namespace fs = std::filesystem;

    std::string ppm_file_name{"binary_map.ppm"};
    fs::path ppm_output_path = output_frames_dir / ppm_file_name;
    const int scale = 60;
    const int w = 16;
    const int h = 9;
    const int width = w * scale;
    const int height = h * scale;
    const int colors = 255;

    PNMStream<PBMBuffer> stream{ppm_output_path, width, height, colors, Binary::white()};
    PNMDrawer drawer{stream.buffer()};

    for (int i = 0; i < w; ++i) {
        for (int j = 0; j < h; ++j) {
            if ((i + j) % 2 == 0) {
                drawer.fill_rectangle({i * scale, j * scale}, scale, scale, pnmstream::Binary::white());
            }
            else {
                drawer.fill_rectangle({i * scale, j * scale}, scale, scale, pnmstream::Binary::black());
            }
        }
    }

    stream.close();
    std::cout << "Generate: " << ppm_output_path << std::endl;

}
