// c++ -std=c++20 base/tests/camera_collision.cpp -o /tmp/floigan-camera && /tmp/floigan-camera
#include "../src/camera_collision.h"
#include <cassert>
#include <vector>

using namespace floigan::collision;

int main() {
    const Triangle wall{{-500,-500,300},{500,-500,300},{0,500,300}};
    const Triangle reverse{wall.c,wall.b,wall.a};
    for (Triangle t : {wall,reverse}) {
        Sweep hit({}, {0,0,1}, 600);
        hit.test(t);
        assert(std::abs(hit.distance()-276.f) < 0.01f);
        Sweep away({}, {0,0,-1}, 600);
        away.test(t);
        assert(away.distance()==600);
    }
    Sweep edge({0,-512,0},{0,0,1},600);
    edge.test(wall);
    assert(edge.distance()>279 && edge.distance()<280);
    Sweep corner({0,510,0},{0,0,1},600);
    corner.test(wall);
    assert(corner.distance()>278 && corner.distance()<279);

    // One active gate with an identity transform, then an open gate.
    std::vector<std::uint8_t> ram(0x140000);
    auto put = [&](unsigned offset, auto v) { std::memcpy(ram.data()+offset,&v,sizeof v); };
    put(0x133508,0x0c001000u);
    put(0x133518,1u);
    put(0x1000+52,1u);
    put(0x1000+56,0x0c002000u);
    put(0x1000+72,1u);
    put(0x1000+224,Vec{-300,-500,0});
    put(0x1000+236,Vec{300,500,10});
    put(0x2930,Vec{0,0,100});
    put(0x2948,Vec{1,0,0});
    put(0x2958,Vec{0,1,0});
    put(0x2968,Vec{0,0,1});
    World world;
    auto update = [&] {return world.constrain(ram,{},Vec{0,0,500}).eye;};
    Vec pos{};
    for (int i=0;i<60;++i) {
        pos=update();
        assert(pos.z<=76.01f && pos.z>0);
    }
    assert(pos.y>100);
    put(0x1000+72,0u);
    Vec next=update();
    assert(next.z>pos.z && next.z<500);
    for (int i=0;i<120;++i) next=update();
    assert(next.z==500 && next.y==0);

    // Relocated world triangle, then an invalid pointer during a level change.
    put(0x1000+52,3u);
    put(0x1000+56,0u);
    put(0x1000+72,1u);
    put(0x1000+224,0x0c003000u);
    put(0x3000,0x2e2e8bf8u);
    put(0x3004,1u);
    put(0x300c,0x0c003040u);
    put(0x3010,0x0c003014u);
    put(0x3040,reverse);
    assert(update().z==276);
    world.reset();
    put(0x300c,0x0cfffff0u);
    assert(update().z==500);
}
