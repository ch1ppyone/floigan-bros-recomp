#pragma once

#include "keycaps.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "dream/render/display_list.h"

namespace floigan {
using dream::render::Frame;
using dream::render::Polygon;
using dream::render::Vertex;
enum class Prompts { Dreamcast, Xbox, PlayStation };

// The US action wheel consists of four 3D button meshes and separate text/shadow
// quads. The font is shared with dialogue, so require a wheel on the same side.
inline int button_side(const dream::render::Polygon& strip, const dream::render::Vertex& v) {
    switch (strip.tcw) {
        case 0xc80f7a48u:
        case 0xc80f7bf4u:
        case 0xc80f7da0u:
        case 0xc80f7f4cu:
            if (v.z > 0.9f && v.z < 1.1f && v.y >= 0.f && v.y < 180.f)
                return v.x > 420.f ? 1 : v.x < 220.f ? -1 : 0;
    }
    return 0;
}

// Draw at guest resolution using plain triangle strips. These inherit the
// game's viewport, projection, MSAA and screenshot path.
struct Badge {
    Frame& frame;
    float x, y;
    std::uint32_t ink;
    float depth = 2.f;

    void strip(const std::vector<Vertex>& points, std::uint32_t color) {
        Polygon p;
        p.first = static_cast<std::uint32_t>(frame.vertices.size());
        p.count = static_cast<std::uint32_t>(points.size());
        p.isp = 0xc0000000u; // greater or equal, no culling
        p.tsp = 2u << 22; // no fog
        for (auto v : points) {
            v.x += x;
            v.y += y;
            v.base = color;
            v.z = depth;
            frame.vertices.push_back(v);
        }
        frame.lists[0].push_back(p);
        ++frame.strips;
    }

    void disc(float radius, std::uint32_t color) {
        std::vector<Vertex> points;
        points.reserve(66);
        for (int i = 0; i <= 32; ++i) {
            const float a = static_cast<float>(i) * 0.09817477f;
            const float dx = radius * std::sin(a), dy = radius * std::cos(a);
            points.push_back({-dx, dy});
            points.push_back({dx, dy});
        }
        strip(points, color);
        depth += 0.1f;
    }

    void line(float ax, float ay, float bx, float by) {
        const float k = 1.25f / std::hypot(bx - ax, by - ay);
        const float dx = (by - ay) * k, dy = (ax - bx) * k;
        strip({{ax-dx, ay-dy}, {ax+dx, ay+dy}, {bx-dx, by-dy}, {bx+dx, by+dy}}, ink);
    }

    void draw(unsigned key, Prompts style, bool hd) {
        const bool ps = style == Prompts::PlayStation;
        constexpr std::uint32_t dreamcast[] = {0xffff5140,0xff55adff,0xffffce31,0xff7be34b};
        constexpr std::uint32_t xbox[] = {0xff95ee50,0xffff5656,0xff51bcff,0xffffd641};
        constexpr std::uint32_t sony[] = {0xff78bfff,0xffff7474,0xffff9dda,0xff60efcb};
        ink = ps ? sony[key] : style == Prompts::Xbox ? xbox[key] : dreamcast[key];
        constexpr std::uint32_t face = 0xff151b28;
        if (hd) {
            // Offset nested discs to give the cap a dark lip and a lit top edge.
            y += 1.5f;
            disc(15.2f, 0xff100c1e);
            y -= 1.5f;
            disc(14.2f, 0xff100c1e);
            disc(13.1f, ink);
            y -= 0.65f;
            disc(12.1f, 0xfffff8dd);
            y += 0.65f;
            disc(11.4f, face);
            if (style == Prompts::Dreamcast) {
                disc(11.2f, ink);
                ink = 0xff171021;
            }
        } else {
            disc(14.f, 0xff0a1020);
            disc(12.8f, 0xff75819a);
            disc(11.7f, face);
        }
        if ((ps && key == 0) || (!ps && key == 2)) {
            line(-5,-6,5,6); line(-5,6,5,-6);
        } else if (ps && key == 1) {
            disc(7.5f, ink); disc(5.f, 0xff151b28);
        } else if (ps && key == 2) {
            line(-6,-5,6,-5); line(-6,5,6,5);
            line(-5,-6,-5,6); line(5,-6,5,6);
        } else if (ps) {
            line(0,-7,-7,5); line(0,-7,7,5); line(-8,5,8,5);
        } else if (key == 0) {
            line(-5,7,0,-7); line(0,-7,5,7); line(-4,2,4,2);
        } else if (key == 1) {
            line(-4,-7,-4,7);
            for (float dy : {-6.f,0.f}) {
                line(-4,dy,2,dy); line(2,dy,5,dy+3); line(5,dy+3,2,dy+6);
            }
            line(-4,6,2,6);
        } else {
            line(-5,-7,0,0); line(5,-7,0,0); line(0,0,0,7);
        }
    }
};

// Save confirmations use the same face meshes inline, at a separate depth.
inline void dialog_keys(Frame& frame, const std::string* keys) {
    constexpr unsigned textures[] = {0xc80f7f4cu,0xc80f7da0u,0xc80f7bf4u,0xc80f7a48u};
    for (unsigned a=0;a<4;++a) {
        float l=640,r=0,t=480,b=0;
        auto match = [&](const Polygon& p) {
            if (p.tcw!=textures[a] || !p.count) return false;
            float z=frame.vertices[p.first].z;
            return z>8 && z<9;
        };
        for (const auto& list:frame.lists)
            for (const auto& p:list)
                if (match(p))
                    for (unsigned i=0;i<p.count;++i) {
                        auto& v=frame.vertices[p.first+i];
                        l=std::min(l,v.x); r=std::max(r,v.x);
                        t=std::min(t,v.y); b=std::max(b,v.y);
                    }
        if (r-l<20 || r-l>42 || b-t<20 || b-t>45) continue;
        for (auto& list:frame.lists) frame.strips-=std::erase_if(list,match);
        Panel{frame,110.f}.key((l+r)/2,(t+b)/2,keys[a],30);
    }
}

// The US game emits the captions from bottom to top, in A/B/X/Y order.
// Group the glyphs with their shadows and lay out only the active commands.
inline void captions(Frame& frame, float cx, Prompts style, const unsigned* bindings, bool hd = false, const std::string* keys = nullptr) {
    struct Row {
        std::vector<unsigned> first;
        float right = -1000.f;
    };
    std::array<Row, 4> rows;
    for (const auto& list : frame.lists) {
        int action = -1;
        float last = -1000.f;
        for (const auto& p : list) {
            if (p.tcw != 0x100edb5cu || p.count != 4)
                continue;
            const auto* v = frame.vertices.data() + p.first;
            if (v->x < cx - 145.f || v->x > cx + 100.f || v->y < 25.f || v->y > 147.f)
                continue;
            if (v->z == 10.f) {
                if (v->y >= 96.f)
                    action = 0;
                else if (v->y < 64.f)
                    action = 3;
                else if (action < 1 || action > 2 || v->x < last - 8.f)
                    action = v->x < cx - 18.f ? 2 : 1;
                last = v->x;
            } else if (std::abs(v->z - 9.09091f) > 0.001f || action < 0) {
                continue;
            }
            auto& row = rows[static_cast<unsigned>(action)];
            row.first.push_back(p.first);
            for (int i = 0; i < 4; ++i)
                row.right = std::max(row.right, v[i].x);
        }
    }
    int count = 0;
    for (const auto& row : rows)
        count += !row.first.empty();
    if (!count)
        return;

    for (auto& list : frame.lists) {
        const auto removed = std::erase_if(list, [&](const Polygon& p) {
            const auto& v = frame.vertices[p.first];
            return button_side(p, v) && std::abs(v.x - cx) < 100.f;
        });
        frame.strips -= static_cast<std::uint32_t>(removed);
    }
    float y = 44.f;
    constexpr float old_y[] = {117.f,85.f,85.f,53.f};
    for (unsigned action : {3u,2u,1u,0u}) {
        const auto& row = rows[action];
        if (row.first.empty())
            continue;
        for (const auto first : row.first)
            for (unsigned i = first; i < first + 4; ++i) {
                frame.vertices[i].x += cx + (keys ? 11.f : 19.f) - row.right;
                frame.vertices[i].y += y - old_y[action];
            }
        // Dreamcast letters refer to the guest keys regardless of host remapping.
        const unsigned key = style == Prompts::Dreamcast ? action : bindings[action];
        if (keys)
            Panel{frame,2.f}.key(cx+34.f,y,keys[action],36);
        else
            Badge{frame, cx + 38.f, y, 0}.draw(key, style, hd);
        y += 34.f;
    }
}
} // namespace floigan
