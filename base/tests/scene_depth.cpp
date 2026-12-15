#include "../src/materials.h"
#include "dream/render/scene_depth.h"
#include <cassert>
#include <limits>

using namespace dream::render;

int main() {
    SceneDepth map;
    Frame f;
    f.vertices = {{4,4,.001f}, {104,4,.001f}, {4,104,.001f},
                  {10,10,.002f}, {30,10,.002f}, {10,30,.002f}};
    f.lists[0] = {{0,3}, {3,3}};
    auto scene = [](const Polygon& p) { return p.first ? Material::Actor1 : Material::Scene; };
    map.build(f, scene);
    auto at = [&](unsigned x, unsigned y) { return map.pixels[y * SceneDepth::width + x]; };
    assert((at(7,7) & 65535) == 8000);
    assert((at(23,14) & 65535) == 4000);
    assert((at(11,14) >> 16) != 0);
    assert(!at(100,100));
    f.effects.shadows = SceneEffects::Off;
    map.build(f, scene);
    assert((at(11,14) >> 16) == 0 && at(7,7) == 8000);
    f.effects.shadows = SceneEffects::Low;
    f.effects.ssao = SceneEffects::Off;
    map.build(f, scene);
    assert((at(11,14) >> 16) != 0 && !(at(7,7) & 65535));
    f.effects.ssao = SceneEffects::High;
    f.vertices[3].x = std::numeric_limits<float>::quiet_NaN();
    map.build(f, scene);
    assert((at(11,14) >> 16) == 0);
    assert((at(7,7) & 65535) == 4000);
    f.vertices[0].z = f.vertices[1].z = f.vertices[2].z = 1;
    f.lists[0].push_back({999,3});
    map.build(f, scene);
    for (auto v : map.pixels) assert(v == 0);
    assert(floigan::material(0) == Material::Scene);
    assert(floigan::material(0x4555d90a2dd1dd81ULL) == Material::Foliage);
    assert(floigan::material(0x3f1f532f73e8e015ULL) == Material::Water);
}
