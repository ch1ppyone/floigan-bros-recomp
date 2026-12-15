#pragma once
#include "dream/render/display_list.h"
#include <algorithm>
#include <cmath>

namespace dream::render {
// Screen-space prepass for a TA stream. No world matrices or readable MSAA
// depth attachment required. RG stores reciprocal depth. BA holds silhouette
// coverage and premultiplied receiver depth. The fragment shader rejects unrelated receivers.
class SceneDepth {
public:
    static constexpr int width = 320, height = 240;
    std::vector<std::uint32_t> pixels;
    static bool surface(const Frame& f, const Polygon& p) {
        if (p.count < 3 || p.tile_clip || size_t(p.first) + p.count > f.vertices.size())
            return false;
        // Near-clipped terrain may start with a synthetic vertex at z=1.
        for (unsigned j = 0; j < std::min(p.count, 3u); ++j) {
            const auto z = f.vertices[p.first + j].z;
            if (z > 1e-6f && z < .05f) return true;
        }
        return false;
    }

    template<class Classify>
    void build(const Frame& frame, Classify classify) {
        pixels.assign(width * height, 0);
        Foot feet[2]{};
        const auto& opaque = frame.lists[unsigned(ListType::Opaque)];
        for (const auto& p : opaque) {
            if (!surface(frame, p)) continue;
            const auto part = classify(p);
            if (frame.effects.shadows && part >= Material::Actor1) {
                auto& foot = feet[unsigned(part) - unsigned(Material::Actor1)];
                for (unsigned j = 0; j < p.count; ++j) {
                    const auto& v = frame.vertices[p.first + j];
                    if (v.y > foot.y && v.z > 0 && v.z < .05f)
                        foot = {v.y, v.z};
                }
            }
            if (frame.effects.ssao) strip(frame, p, nullptr);
        }
        if (!frame.effects.shadows) return;
        bool projected = false;
        for (const auto& p : opaque) {
            const auto part = classify(p);
            if (part < Material::Actor1 || !surface(frame, p)) continue;
            const auto& foot = feet[unsigned(part) - unsigned(Material::Actor1)];
            if (foot.z > 0 && foot.y < 540) {
                strip(frame, p, &foot);
                projected = true;
            }
        }
        if (projected) soften();
    }

private:
    // Coverage and depth are filtered together to avoid false depth matches
    // at a silhouette boundary. Each pass applies the [1 2 1] kernel.
    std::vector<std::uint32_t> scratch;
    void soften() {
        scratch.resize(pixels.size());
        for (int y = 0; y < height; ++y) {
            unsigned prev = 0, cur = 0;
            for (int x = 0; x <= width; ++x) {
                auto i = size_t(y * width + x);
                unsigned z = x < width ? pixels[i] >> 16 : 0;
                unsigned next = z ? (std::min(255u, z / 200u) << 16) | 255u : 0;
                if (x) scratch[i-1] = prev + 2 * cur + next;
                prev = cur;
                cur = next;
            }
        }
        for (size_t i = 0; i < pixels.size(); ++i) {
            unsigned sum = 2 * scratch[i];
            if (i >= width) sum += scratch[i-width];
            if (i + width < pixels.size()) sum += scratch[i+width];
            sum = (sum + 0x80008u) >> 4;
            pixels[i] = (pixels[i] & 65535u) | ((sum & 255u) << 16) | ((sum >> 16) << 24);
        }
    }

    struct Foot { float y = -1, z = 0; };
    struct Point { float x, y, z; };
    void strip(const Frame& frame, const Polygon& p, const Foot* foot) {
        Point a{}, b{};
        for (unsigned i = 0; i < p.count; ++i) {
            const auto& v = frame.vertices[p.first + i];
            Point c{v.x * .5f, v.y * .5f, v.z};
            if (foot) {
                // Skew each animated vertex along the light direction and
                // preserve the fore/aft separation of the two feet.
                float h = (foot->y - v.y) * .5f;
                c.x += h * .57f;
                c.y = foot->y * .5f - h * .11f + 54.f * (v.z / foot->z - 1.f);
                c.z = foot->z * (1.f - h * .0014f);
            }
            if (i >= 2) triangle(a, b, c, foot != nullptr);
            a = b;
            b = c;
        }
    }
    void triangle(Point a, Point b, Point c, bool shadow) {
        auto valid = [](Point p) {
            return std::abs(p.x) < 1e7f && std::abs(p.y) < 1e7f && p.z > 0 && p.z <= 1;
        };
        if (!valid(a) || !valid(b) || !valid(c)) return;
        const int x0 = std::max(0, int(std::min({a.x,b.x,c.x})));
        const int y0 = std::max(0, int(std::min({a.y,b.y,c.y})));
        const int x1 = std::min(width-1, int(std::max({a.x,b.x,c.x})));
        const int y1 = std::min(height-1, int(std::max({a.y,b.y,c.y})));
        if (x1 < x0 || y1 < y0) return;
        const float bx = b.x-a.x, by = b.y-a.y, cx = c.x-a.x, cy = c.y-a.y;
        const float det = bx*cy - by*cx;
        if (std::abs(det) < .01f) return;
        const float dx = cy/det, dy = -cx/det, ex = -by/det, ey = bx/det;
        for (int y = y0; y <= y1; ++y) {
            float u = (float(x0)+.5f-a.x)*dx + (float(y)+.5f-a.y)*dy;
            float v = (float(x0)+.5f-a.x)*ex + (float(y)+.5f-a.y)*ey;
            for (int x = x0; x <= x1; ++x, u += dx, v += ex) {
                if (u < 0 || v < 0 || u+v > 1) continue;
                const float z = a.z + u*(b.z-a.z) + v*(c.z-a.z);
                auto& dst = pixels[size_t(y*width+x)];
                auto value = unsigned(std::clamp(z * 4000000.f, 0.f, 65535.f));
                if (shadow) value = (value << 16) | (dst & 65535u);
                dst = std::max(dst, value);
            }
        }
    }
};
} // namespace dream::render
