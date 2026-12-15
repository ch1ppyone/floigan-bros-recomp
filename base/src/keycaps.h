#pragma once
#include "dream/render/overlay.h"
#include "dream/render/display_list.h"
#include <algorithm>
#include <string>
#include <vector>

namespace floigan {
struct Panel {
    dream::render::Frame& frame;
    float depth;
    void box(float x, float y, float w, float h, unsigned color, float bevel = 0) {
        dream::render::Polygon p{};
        p.first = static_cast<unsigned>(frame.vertices.size());
        p.isp = 0xc0000000u;
        p.tsp = 2u << 22;
        auto pair = [&](float dy, float inset) {
            for (float dx : {inset, w-inset}) {
                dream::render::Vertex v{};
                v.x=x+dx; v.y=y+dy; v.z=depth; v.base=color;
                frame.vertices.push_back(v);
            }
        };
        pair(0,bevel);
        if (bevel > 0) { pair(bevel,0); pair(h-bevel,0); }
        pair(h,bevel);
        p.count = static_cast<unsigned>(frame.vertices.size()) - p.first;
        frame.lists[0].push_back(p);
        ++frame.strips;
        depth += .001f;
    }

    void text(float x, float y, std::string_view s, float sx, float sy, unsigned color) {
        unsigned width = dream::render::text_width(s,1);
        std::vector<std::uint32_t> mask(width*7);
        dream::render::draw_text(mask.data(),width,width,7,0,0,s,{0xffffffffu,0,1});
        for (unsigned j=0;j<7;++j)
            for (unsigned i=0;i<width;) {
                if (!mask[j*width+i]) { ++i; continue; }
                unsigned start=i++;
                while (i<width && mask[j*width+i]) ++i;
                box(x+float(start)*sx,y+float(j)*sy,float(i-start)*sx,sy,color);
            }
    }

    void key(float x, float y, std::string_view code, float width=32) {
        static constexpr std::pair<std::string_view,std::string_view> names[] = {
            {"","--"},{"Return","ENT"},{"Space","SPC"},{"Backspace","BSP"},
            {"Left Shift","LSH"},{"Right Shift","RSH"},{"Left Ctrl","LCT"},{"Right Ctrl","RCT"},
            {"Left Alt","LAL"},{"Right Alt","RAL"},{"PageDown","PGD"},{"PageUp","PGU"},
            {"Delete","DEL"},{"Right","RT"},{"Left","LT"},{"Down","DN"},{"Home","HOM"}
        };
        for (auto [name,label]:names) if (code==name) { code=label; break; }
        code=code.substr(0,3);
        box(x-width/2,y-14,width,29,0xff0a1224,4);
        box(x-width/2+2,y-12,width-4,25,0xffa4bad2,3);
        box(x-width/2+2,y-12,width-4,22,0xfffff6dc,3);
        float units=6.f*float(code.size())-1, sx=std::min(2.6f,(width-8)/units);
        text(x-units*sx/2,y-8,code,sx,2,0xff12213d);
    }
};
}
