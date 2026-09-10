// =====================================================================
//  ICG202  --  Software rasteriser (NO GPU).
//
//  Nothing teaches the graphics pipeline like building it by hand. This
//  writes directly to an RGB pixel buffer: Bresenham line drawing and
//  barycentric triangle filling with per-vertex colour interpolation,
//  then saves the result as a PNG.
//
//  Build (via CMake) or standalone:
//    g++ -std=c++17 -O2 -I../external 01_software_rasteriser.cpp -o rasteriser
//  Run:  ./rasteriser   ->  writes rasteriser_output.png
// =====================================================================
#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <iostream>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

struct Color { uint8_t r, g, b; };
struct Vec2  { float x, y; };

// ---------------------------------------------------------------------
//  Framebuffer: a flat RGB byte array we set pixels into.
// ---------------------------------------------------------------------
class Framebuffer {
    int w_, h_;
    std::vector<uint8_t> pixels_;
public:
    Framebuffer(int w, int h) : w_(w), h_(h), pixels_(w * h * 3, 0) {}

    void set(int x, int y, Color c) {
        if (x < 0 || x >= w_ || y < 0 || y >= h_) return;
        size_t i = (size_t)(y * w_ + x) * 3;
        pixels_[i] = c.r; pixels_[i + 1] = c.g; pixels_[i + 2] = c.b;
    }

    void clear(Color c) {
        for (int y = 0; y < h_; ++y)
            for (int x = 0; x < w_; ++x) set(x, y, c);
    }

    int width()  const { return w_; }
    int height() const { return h_; }
    bool save(const char* path) const {
        // stb writes top-down; our origin is top-left, so no flip needed.
        return stbi_write_png(path, w_, h_, 3, pixels_.data(), w_ * 3) != 0;
    }
};

// ---------------------------------------------------------------------
//  Bresenham's line algorithm -- integer-only line drawing.
// ---------------------------------------------------------------------
void draw_line(Framebuffer& fb, int x0, int y0, int x1, int y1, Color c) {
    int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    while (true) {
        fb.set(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

// Signed area of the triangle (a,b,p) * 2 -- the edge function.
float edge(const Vec2& a, const Vec2& b, const Vec2& p) {
    return (p.x - a.x) * (b.y - a.y) - (p.y - a.y) * (b.x - a.x);
}

// ---------------------------------------------------------------------
//  Filled triangle with barycentric colour interpolation.
// ---------------------------------------------------------------------
void fill_triangle(Framebuffer& fb, Vec2 v0, Vec2 v1, Vec2 v2,
                   Color c0, Color c1, Color c2) {
    int min_x = (int)std::floor(std::min({v0.x, v1.x, v2.x}));
    int max_x = (int)std::ceil (std::max({v0.x, v1.x, v2.x}));
    int min_y = (int)std::floor(std::min({v0.y, v1.y, v2.y}));
    int max_y = (int)std::ceil (std::max({v0.y, v1.y, v2.y}));

    float area = edge(v0, v1, v2);
    if (area == 0) return;

    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            Vec2 p{x + 0.5f, y + 0.5f};
            float w0 = edge(v1, v2, p) / area;
            float w1 = edge(v2, v0, p) / area;
            float w2 = edge(v0, v1, p) / area;
            if (w0 >= 0 && w1 >= 0 && w2 >= 0) {         // inside the triangle
                Color c{
                    (uint8_t)(w0 * c0.r + w1 * c1.r + w2 * c2.r),
                    (uint8_t)(w0 * c0.g + w1 * c1.g + w2 * c2.g),
                    (uint8_t)(w0 * c0.b + w1 * c1.b + w2 * c2.b)
                };
                fb.set(x, y, c);
            }
        }
    }
}

int main() {
    Framebuffer fb(800, 600);
    fb.clear({20, 24, 34});

    // A Gouraud-shaded triangle (colour interpolated across the surface).
    fill_triangle(fb,
        {400, 80}, {120, 500}, {680, 500},
        {230, 60, 60}, {60, 200, 90}, {70, 110, 230});

    // A wireframe fan of Bresenham lines from the centre.
    int cx = 400, cy = 300;
    for (int a = 0; a < 360; a += 15) {
        float rad = a * 3.14159265f / 180.0f;
        int x = cx + (int)(260 * std::cos(rad));
        int y = cy + (int)(260 * std::sin(rad));
        draw_line(fb, cx, cy, x, y, {255, 210, 80});
    }

    if (fb.save("rasteriser_output.png")) {
        std::cout << "Wrote rasteriser_output.png (800x600)\n";
        std::cout << "Contains a Gouraud-shaded triangle + a Bresenham line fan.\n";
    } else {
        std::cerr << "Failed to write output.\n";
        return 1;
    }
    return 0;
}
