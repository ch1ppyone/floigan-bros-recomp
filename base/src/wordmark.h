#pragma once

#include "dream/render/display_list.h"
#include <algorithm>
#include <cmath>

namespace floigan::wordmark {

// US TITLE.IFF. Its TM quad carries the overlay and follows the original
// title transform as the game switches to the smaller main-menu logo.
constexpr unsigned letters = 0x480d9284, oval = 0x580d8fac, shadow = 0x880d912c;
constexpr unsigned trademark = 0xd00d7ba4;

inline void replace(dream::render::Frame& frame) {
    using namespace dream::render;
    Vertex* quad = nullptr;
    unsigned parts = 0;
    for (const auto& list : frame.lists) {
        for (const auto& p : list) {
            if (p.tcw == letters)
                ++parts;
            if (p.tcw == trademark && p.count == 4 && size_t(p.first) + 4 <= frame.vertices.size())
                quad = frame.vertices.data() + p.first;
        }
    }
    // A texture address alone can be reused by an unrelated scene.
    if (!quad || parts < 500)
        return;

    constexpr float markWidth = 24.831f;
    constexpr float width = 590.f;
    constexpr float aspect = 236.f / 720.f; // SVG occupies the top of a square PNG.
    const auto origin = quad[0];
    const float dx = (origin.x - quad[2].x) / markWidth;
    const float dy = (origin.y - quad[2].y) / markWidth;
    if (std::hypot(dx, dy) < .01f)
        return;
    for (int i = 0; i < 4; ++i) {
        auto& v = quad[i];
        // Offsets from the original top-right TM vertex in title coordinates.
        const float x = (v.u - .5f) * width - 152.374f;
        const float y = (v.v - .5f) * width * aspect - 53.f;
        v.x = origin.x + dx * x - dy * y;
        v.y = origin.y + dy * x + dx * y - 8.f;
        v.v *= aspect;
    }
    for (auto& list : frame.lists) {
        const auto removed = std::erase_if(list, [](const Polygon& p) {
            return p.tcw == letters || p.tcw == oval || p.tcw == shadow;
        });
        frame.strips -= static_cast<unsigned>(removed);
    }
}
} // namespace floigan::wordmark
