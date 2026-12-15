// c++ -std=c++20 -Itools/dreamcomp/engine/render/include base/tests/geometry_smoothing.cpp -o /tmp/floigan-smooth && /tmp/floigan-smooth
#include "../src/geometry_smoothing.h"
#include <cassert>

using namespace dream::render;

// Two triangles share a vertical edge. Adjust depth to change the crease.
static Frame patch(float depth, float outer) {
    Frame frame;
    frame.vertices = {{320, 200, depth, 0, 0}, {320, 280, depth, 0, 1}, {270, 240, outer},
                      {320, 280, depth, 1, 1}, {320, 200, depth, 1, 0}, {370, 240, outer}};
    for (unsigned first : {0u, 3u}) {
        Polygon strip;
        strip.first = first;
        strip.count = 3;
        strip.pcw = 0x8000008a;
        strip.tcw = first + 1;
        frame.lists[0].push_back(strip);
        ++frame.strips;
    }
    return frame;
}

int main() {
    // Flat surfaces, UI depth, sharp folds and clipped polygons stay intact.
    auto clipped = patch(.01f, .0095f);
    clipped.lists[0][0].tile_clip = 2;
    for (auto f : {patch(.01f, .01f), patch(1, .95f), patch(.01f, .008f), clipped}) {
        floigan::smoothing::apply(f);
        assert(f.strips == 2 && f.vertices.size() == 6);
    }
    auto f = patch(.01f, .0095f);
    floigan::smoothing::apply(f);
    assert(f.strips == 4 && f.lists[0].size() == 4 && f.vertices.size() == 22);
    const auto &a = f.vertices[f.lists[0][0].first + 1];
    const auto &b = f.vertices[f.lists[0][2].first + 1];
    assert(a.z < .01f && a.z > .0095f);
    assert(a.x == b.x && a.y == b.y && a.z == b.z);
    assert(a.u == 0 && b.u == 1 && a.v == .5f && b.v == .5f);
    for (const auto &strip : f.lists[0])
        assert(strip.first + strip.count <= f.vertices.size());
}
