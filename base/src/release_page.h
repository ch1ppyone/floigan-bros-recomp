#pragma once

#include "save_art.h"
#include <string_view>

namespace floigan::release_page {
constexpr auto url = "https://github.com/ch1ppyone/floigan-bros-recomp";
constexpr std::string_view label = "Release Page";

// The US front end emits one face and shadow pair per non-space character.
// Match the entire caption in the original atlas, never a fixed screen position.
inline void relabel(Frame& frame) {
    constexpr std::string_view old = "GoOnline";
    constexpr auto count = old.size() * 2;
    auto& list = frame.lists[static_cast<unsigned>(dream::render::ListType::Translucent)];
    for (std::size_t start = 0; start + count <= list.size(); ++start) {
        auto match = [&](std::size_t j) {
            const auto& p = list[start + j];
            if (p.tcw != 0x100edb5cu || p.count != 4) return false;
            const auto& v = frame.vertices[p.first];
            const auto g = SaveArt::glyph(old[j / 2]);
            return std::abs(v.u * 256 - .5f - float(g.x)) < .01f &&
                   std::abs(v.v * 256 - .5f - float(g.y)) < .01f;
        };
        std::size_t j = 0;
        while (j < count && match(j)) ++j;
        if (j != count) continue;

        // Follow the original animated row, including its tint and shadow offset.
        const Polygon pair[] = {list[start], list[start + 1]};
        const Vertex origin[] = {frame.vertices[pair[0].first], frame.vertices[pair[1].first]};
        const auto first = SaveArt::glyph(old.front());
        const float sx = (frame.vertices[pair[0].first + 1].x - origin[0].x) / float(first.w);
        const float sy = (frame.vertices[pair[0].first + 2].y - origin[0].y) / float(first.h);
        const float right = frame.vertices[list[start + count - 2].first + 1].x;
        float width = 0;
        for (char c : label) width += float(SaveArt::glyph(c).advance);
        float x = (origin[0].x + right - width * sx) / 2;
        list.erase(list.begin() + start, list.begin() + start + count);
        frame.strips -= static_cast<unsigned>(count);
        SaveArt art{frame, {}, {}};
        for (char c : label) {
            const auto g = SaveArt::glyph(c);
            if (g.w && g.h) {
                for (unsigned i = 0; i < 2; ++i) {
                    const auto& v = origin[i];
                    art.quad(pair[i], x + (v.x - origin[0].x) + sx * float(g.dx),
                             v.y + sy * float(g.dy - first.dy), sx * float(g.w), sy * float(g.h),
                             (float(g.x) + .5f) / 256, (float(g.y) + .5f) / 256,
                             float(g.w - 1) / 256, float(g.h - 1) / 256, v.z, v.base);
                }
            }
            x += sx * float(g.advance);
        }
        return;
    }
}
} // namespace floigan::release_page
