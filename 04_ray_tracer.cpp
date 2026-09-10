// =====================================================================
//  ICG202  --  Simple ray tracer (NO GPU).
//
//  Self-contained and visually impressive: casts one ray per pixel into
//  a scene of spheres, computes ray-sphere intersections, and shades hits
//  with ambient + diffuse + specular (Phong) lighting plus hard shadows.
//  Forces you to understand rays, intersections, and shading from first
//  principles. Outputs a PNG.
//
//  Build:  g++ -std=c++17 -O2 -I../external 04_ray_tracer.cpp -o raytracer
//  Run:    ./raytracer   ->  writes raytracer_output.png
// =====================================================================
#include <vector>
#include <cmath>
#include <limits>
#include <algorithm>
#include <cstdint>
#include <iostream>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

// ---------------------------------------------------------------------
//  Minimal 3D vector maths.
// ---------------------------------------------------------------------
struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s)       const { return {x * s, y * s, z * s}; }
    Vec3 mul(const Vec3& o)       const { return {x * o.x, y * o.y, z * o.z}; }
};
float dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
float length(const Vec3& v) { return std::sqrt(dot(v, v)); }
Vec3  normalize(const Vec3& v) { float l = length(v); return l > 0 ? v * (1.0f / l) : v; }
Vec3  reflect(const Vec3& d, const Vec3& n) { return d - n * (2 * dot(d, n)); }

struct Sphere {
    Vec3 center;
    float radius;
    Vec3 color;
    float specular;   // shininess exponent
};

struct Light { Vec3 position; float intensity; };

// Ray-sphere intersection. Returns nearest positive t, or -1 on miss.
float intersect(const Vec3& origin, const Vec3& dir, const Sphere& s) {
    Vec3 oc = origin - s.center;
    float a = dot(dir, dir);
    float b = 2 * dot(oc, dir);
    float c = dot(oc, oc) - s.radius * s.radius;
    float disc = b * b - 4 * a * c;
    if (disc < 0) return -1;
    float sq = std::sqrt(disc);
    float t1 = (-b - sq) / (2 * a);
    float t2 = (-b + sq) / (2 * a);
    if (t1 > 1e-3f) return t1;
    if (t2 > 1e-3f) return t2;
    return -1;
}

int main() {
    const int W = 800, H = 600;
    const float fov = 3.14159265f / 3.0f;   // 60 degrees

    std::vector<Sphere> spheres = {
        {{ 0.0f, -1.0f,  4.0f}, 1.0f, {0.85f, 0.30f, 0.30f}, 200},
        {{ 2.2f,  0.0f,  5.0f}, 1.0f, {0.30f, 0.75f, 0.40f},  50},
        {{-2.2f,  0.0f,  5.0f}, 1.0f, {0.35f, 0.45f, 0.85f}, 500},
        {{ 0.0f, -5001.f, 0.0f}, 5000.f, {0.55f, 0.55f, 0.55f}, 10}, // ground
    };
    std::vector<Light> lights = {
        {{-6, 6, -2}, 0.8f},
        {{ 6, 8,  0}, 0.5f},
    };
    Vec3 origin{0, 0, 0};
    Vec3 ambient{0.1f, 0.1f, 0.1f};

    std::vector<uint8_t> image(W * H * 3);

    for (int py = 0; py < H; ++py) {
        for (int px = 0; px < W; ++px) {
            // Map pixel to a camera ray direction.
            float ndc_x = (2 * (px + 0.5f) / W - 1) * std::tan(fov / 2) * W / H;
            float ndc_y = (1 - 2 * (py + 0.5f) / H) * std::tan(fov / 2);
            Vec3 dir = normalize({ndc_x, ndc_y, 1});

            // Find the closest sphere hit.
            float closest = std::numeric_limits<float>::max();
            const Sphere* hit = nullptr;
            for (const auto& s : spheres) {
                float t = intersect(origin, dir, s);
                if (t > 0 && t < closest) { closest = t; hit = &s; }
            }

            Vec3 color{0.53f, 0.62f, 0.78f};   // sky background
            if (hit) {
                Vec3 point  = origin + dir * closest;
                Vec3 normal = normalize(point - hit->center);
                Vec3 lit = hit->color.mul(ambient);

                for (const auto& L : lights) {
                    Vec3 to_light = normalize(L.position - point);

                    // Shadow ray: is anything between the point and the light?
                    bool shadowed = false;
                    for (const auto& s : spheres) {
                        if (&s == hit) continue;
                        if (intersect(point, to_light, s) > 0) { shadowed = true; break; }
                    }
                    if (shadowed) continue;

                    float diff = std::max(0.0f, dot(normal, to_light));
                    lit = lit + hit->color * (diff * L.intensity);

                    if (hit->specular > 0) {                     // Phong specular
                        Vec3 r = reflect(to_light * -1.0f, normal);
                        float spec = std::pow(std::max(0.0f, dot(r, dir * -1.0f)), hit->specular);
                        lit = lit + Vec3{1, 1, 1} * (spec * L.intensity);
                    }
                }
                color = lit;
            }

            auto to_byte = [](float v) {
                return (uint8_t)(std::clamp(v, 0.0f, 1.0f) * 255.0f);
            };
            size_t i = (size_t)(py * W + px) * 3;
            image[i]     = to_byte(color.x);
            image[i + 1] = to_byte(color.y);
            image[i + 2] = to_byte(color.z);
        }
    }

    if (stbi_write_png("raytracer_output.png", W, H, 3, image.data(), W * 3)) {
        std::cout << "Wrote raytracer_output.png (" << W << "x" << H << ")\n";
        std::cout << "Three shaded spheres on a ground plane with shadows + specular.\n";
    } else {
        std::cerr << "Failed to write output.\n";
        return 1;
    }
    return 0;
}
