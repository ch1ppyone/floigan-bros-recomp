#pragma once
#include "prompts.h"

namespace floigan {
// Reuse the game's translucent quad state and its own font atlas (including HD packs).
struct SaveArt {
    Frame& frame;
    Polygon font, icon;

    void quad(Polygon p, float x, float y, float w, float h, float u, float v,
              float du, float dv, float z, unsigned color) {
        p.first=static_cast<unsigned>(frame.vertices.size());
        for (int i=0;i<4;++i) {
            Vertex point{};
            point.x=x+((i&1)?w:0); point.y=y+((i&2)?h:0); point.z=z;
            point.u=u+((i&1)?du:0); point.v=v+((i&2)?dv:0);
            point.base=color;
            frame.vertices.push_back(point);
        }
        frame.lists[2].push_back(p);
        ++frame.strips;
    }

    void sprite(bool file, float x, float y, float size, unsigned tint=0xffffffff) {
        quad(icon,x-size/2,y-size/2,size,size,file?.501f:.001f,0,.498f,1,1,tint);
    }

    void text(std::string_view str, float cx, float y, float available, float scale, unsigned color) {
        struct Glyph { int x,y,w,h,advance,dx,dy; };
        static constexpr Glyph layout[] = {
#ifdef FLOIGAN_RU_FONT
#include "ru_glyphs.inc"
#else
#include "title_glyphs.inc"
#endif
        };
        auto glyph=[](char c) {
            if (c==' ') return Glyph{0,0,0,0,8,0,0};
            return layout[(c>=33 && c<=126 ? c : '?')-33];
        };
        float width=0;
        for (char c:str) width+=float(glyph(c).advance);
        float sx=std::min(.82f*scale,available/std::max(width,1.f));
        float x=cx-width*sx/2;
        for (char c:str) {
            auto g=glyph(c);
            if (g.w && g.h)
                for (bool shadow:{true,false})
                    quad(font,x+sx*float(g.dx)+(shadow?3:0),y+scale*float(g.dy)+(shadow?4:0),
                         sx*float(g.w),scale*float(g.h),(float(g.x)+.5f)/256,(float(g.y)+.5f)/256,
                         float(g.w-1)/256,float(g.h-1)/256,shadow?2.f:2.1f,shadow?0xff191919:color);
            x+=sx*float(g.advance);
        }
    }
};
}
