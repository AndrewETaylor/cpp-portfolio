// =====================================================================
//  ICG202  --  Image processing tool (NO GPU).
//
//  Loads a real image (PNG/JPG via stb_image), applies a chosen filter,
//  and writes the result. Demonstrates manipulation of visual data:
//  greyscale, box blur (convolution), and Sobel edge detection.
//
//  Build:  g++ -std=c++17 -O2 -I../external 05_image_processing.cpp -o imgproc
//  Run:    ./imgproc <input.png> <greyscale|blur|edges> <output.png>
//  e.g.:   ./imgproc raytracer_output.png edges edges.png
// =====================================================================
#include <vector>
#include <cmath>
#include <string>
#include <algorithm>
#include <cstdint>
#include <iostream>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

struct Image {
    int w = 0, h = 0;
    std::vector<uint8_t> data;   // RGB, row-major
    uint8_t& at(int x, int y, int c) { return data[(size_t)(y * w + x) * 3 + c]; }
    uint8_t  at(int x, int y, int c) const { return data[(size_t)(y * w + x) * 3 + c]; }
};

int clampi(int v, int lo, int hi) { return std::max(lo, std::min(hi, v)); }

Image to_greyscale(const Image& in) {
    Image out = in;
    for (int y = 0; y < in.h; ++y)
        for (int x = 0; x < in.w; ++x) {
            // Rec. 601 luma weights.
            float lum = 0.299f * in.at(x, y, 0) + 0.587f * in.at(x, y, 1) + 0.114f * in.at(x, y, 2);
            uint8_t g = (uint8_t)std::clamp(lum, 0.0f, 255.0f);
            out.at(x, y, 0) = out.at(x, y, 1) = out.at(x, y, 2) = g;
        }
    return out;
}

Image box_blur(const Image& in, int radius = 2) {
    Image out = in;
    for (int y = 0; y < in.h; ++y)
        for (int x = 0; x < in.w; ++x)
            for (int c = 0; c < 3; ++c) {
                int sum = 0, count = 0;
                for (int dy = -radius; dy <= radius; ++dy)
                    for (int dx = -radius; dx <= radius; ++dx) {
                        int nx = clampi(x + dx, 0, in.w - 1);
                        int ny = clampi(y + dy, 0, in.h - 1);
                        sum += in.at(nx, ny, c); ++count;
                    }
                out.at(x, y, c) = (uint8_t)(sum / count);
            }
    return out;
}

Image sobel_edges(const Image& in) {
    Image grey = to_greyscale(in);
    Image out = grey;
    const int gx[3][3] = {{-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1}};
    const int gy[3][3] = {{-1, -2, -1}, {0, 0, 0}, {1, 2, 1}};
    for (int y = 0; y < in.h; ++y)
        for (int x = 0; x < in.w; ++x) {
            int sx = 0, sy = 0;
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx) {
                    int nx = clampi(x + dx, 0, in.w - 1);
                    int ny = clampi(y + dy, 0, in.h - 1);
                    int v = grey.at(nx, ny, 0);
                    sx += gx[dy + 1][dx + 1] * v;
                    sy += gy[dy + 1][dx + 1] * v;
                }
            int mag = (int)std::sqrt((float)(sx * sx + sy * sy));
            uint8_t e = (uint8_t)std::min(255, mag);
            out.at(x, y, 0) = out.at(x, y, 1) = out.at(x, y, 2) = e;
        }
    return out;
}

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Usage: " << argv[0] << " <input> <greyscale|blur|edges> <output.png>\n";
        return 1;
    }
    std::string input = argv[1], filter = argv[2], output = argv[3];

    int w, h, channels;
    uint8_t* raw = stbi_load(input.c_str(), &w, &h, &channels, 3);   // force RGB
    if (!raw) { std::cerr << "Could not load '" << input << "'\n"; return 1; }

    Image img;
    img.w = w; img.h = h;
    img.data.assign(raw, raw + (size_t)w * h * 3);
    stbi_image_free(raw);
    std::cout << "Loaded " << input << " (" << w << "x" << h << ")\n";

    Image result;
    if (filter == "greyscale")   result = to_greyscale(img);
    else if (filter == "blur")   result = box_blur(img, 3);
    else if (filter == "edges")  result = sobel_edges(img);
    else { std::cerr << "Unknown filter '" << filter << "'\n"; return 1; }

    if (!stbi_write_png(output.c_str(), w, h, 3, result.data.data(), w * 3)) {
        std::cerr << "Failed to write '" << output << "'\n"; return 1;
    }
    std::cout << "Applied '" << filter << "' -> " << output << "\n";
    return 0;
}
