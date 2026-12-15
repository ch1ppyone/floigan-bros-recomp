#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <span>

namespace floigan::collision {

struct Vec {
    float x, y, z;
    Vec operator+(Vec b) const { return {x + b.x, y + b.y, z + b.z}; }
    Vec operator-(Vec b) const { return {x - b.x, y - b.y, z - b.z}; }
    Vec operator*(float s) const { return {x * s, y * s, z * s}; }
    float dot(Vec b) const { return x * b.x + y * b.y + z * b.z; }
    Vec cross(Vec b) const { return {y*b.z-z*b.y, z*b.x-x*b.z, x*b.y-y*b.x}; }
};

struct Triangle { Vec a, b, c; };
static_assert(sizeof(Triangle) == 36);

// Sweep the near camera volume from the look-at point, testing both sides of
// the face and the rounded edges. A center ray alone can graze a door frame.
class Sweep {
    static constexpr float clearance = 24.f;
    Vec origin, direction, lo, hi;
    float limit;

    static bool outside(float a, float b, float c, float low, float high) {
        return (a < low && b < low && c < low) || (a > high && b > high && c > high);
    }

    // First contact with a sphere, or with a cylinder after projecting out
    // the edge direction. Ignore existing contacts we are moving away from.
    float contact(Vec delta, Vec velocity) const {
        const float a = velocity.dot(velocity), b = delta.dot(velocity);
        const float c = delta.dot(delta) - clearance * clearance;
        const float discriminant = b*b - a*c;
        if (b >= 0 || a < 1e-8f || discriminant < 0)
            return limit;
        return std::max(0.f, (-b - std::sqrt(discriminant)) / a);
    }

    void edge(Vec start, Vec end) {
        const Vec d = end - start, v = origin - start;
        limit = std::min(limit, contact(v, direction));
        const float length2 = d.dot(d);
        if (length2 < 1e-6f)
            return;
        const float u = v.dot(d) / length2, slope = direction.dot(d) / length2;
        const float t = contact(v - d*u, direction - d*slope);
        const float along = u + t*slope;
        if (along >= 0 && along <= 1)
            limit = std::min(limit, t);
    }

public:
    Sweep(Vec target, Vec unit, float reach) : origin(target), direction(unit), limit(reach) {
        const Vec end = target + unit*reach;
        lo = {std::min(target.x,end.x)-clearance, std::min(target.y,end.y)-clearance,
              std::min(target.z,end.z)-clearance};
        hi = {std::max(target.x,end.x)+clearance, std::max(target.y,end.y)+clearance,
              std::max(target.z,end.z)+clearance};
    }

    void test(Triangle triangle) {
        const auto [a,b,c] = triangle;
        if (outside(a.x,b.x,c.x,lo.x,hi.x) || outside(a.z,b.z,c.z,lo.z,hi.z) ||
            outside(a.y,b.y,c.y,lo.y,hi.y))
            return;
        Vec n = (b-a).cross(c-a);
        const float area = std::sqrt(n.dot(n));
        if (!(area > 1e-5f))
            return;
        n = n * (1.f / area);
        const float dist = (origin-a).dot(n), speed = direction.dot(n);
        if (std::abs(dist) > clearance && std::abs(dist) - std::abs(speed)*limit > clearance)
            return;
        if (dist*speed < 0) {
            const float t = std::max(0.f, (std::abs(dist)-clearance) / std::abs(speed));
            const Vec p = origin + direction*t;
            if (t < limit && (b-a).cross(p-a).dot(n) >= 0 &&
                (c-b).cross(p-b).dot(n) >= 0 && (a-c).cross(p-c).dot(n) >= 0) {
                limit = t;
                return;
            }
        }
        edge(a,b);
        edge(b,c);
        edge(c,a);
    }

    float distance() const { return limit; }
};

// US collision manager. Follow its active instances each frame: map resources
// move on load, and the same door can be enabled or disabled during play.
class World {
    using Address = std::uint32_t;
    static constexpr Address list = 0x0c133504;
    static constexpr Address base = 0x0c000000;
    static constexpr Address world_id = 0x2e2e8bf8;
    static constexpr Address player_id = 0xb800cb6b;
    static constexpr Address stride = 56;
    std::span<const std::uint8_t> ram;
    float reach = 0, lift = 0;

    bool valid(Address at, std::size_t bytes) const {
        return at >= base && !(at & 3u) && at-base <= ram.size() && bytes <= ram.size()-(at-base);
    }

    template<class T = Address> T read(Address at) const {
        T value{};
        if (valid(at, sizeof(T)))
            std::memcpy(&value, ram.data() + (at-base), sizeof value);
        return value;
    }

    struct Transform {
        Vec position, x, y, z;
        Vec apply(Vec p) const { return position + x*p.x + y*p.y + z*p.z; }
    };

    void mesh(Sweep& sweep, Address at, const Transform* transform) const {
        const auto count = read(at+4), faces = read(at+12);
        if (!valid(at, 20) || read(at+16) != at+20 || faces <= at+20 ||
            count > 65535 || !valid(faces, count*stride))
            return;
        for (Address i = 0; i < count; ++i) {
            Triangle tri;
            std::memcpy(&tri, ram.data() + (faces-base) + i*stride, sizeof tri);
            if (transform)
                tri = {transform->apply(tri.a), transform->apply(tri.b), transform->apply(tri.c)};
            sweep.test(tri);
        }
    }

    // Type 1 uses local min/max corners, including narrow rotating gates.
    static void box(Sweep& sweep, Vec low, Vec high, const Transform& transform) {
        if (!(low.x < high.x && low.y < high.y && low.z < high.z))
            return;
        Vec corners[8];
        for (unsigned i = 0; i < 8; ++i)
            corners[i] = transform.apply({i&1 ? high.x : low.x, i&2 ? high.y : low.y,
                                           i&4 ? high.z : low.z});
        for (unsigned axis : {1u,2u,4u}) {
            const unsigned u = axis == 4 ? 1 : axis*2, v = 7 ^ axis ^ u;
            for (unsigned i : {0u, axis}) {
                sweep.test({corners[i],corners[i|u],corners[i|v]});
                sweep.test({corners[i|u],corners[i|v],corners[i|u|v]});
            }
        }
    }

    float cast(Address first, unsigned count, Vec origin, Vec direction, float length) const {
        Sweep sweep(origin, direction, length);
        auto node = first;
        for (unsigned i = 0; i < count && node != list && valid(node,264); ++i, node=read(node+4)) {
            const auto type = read(node+52), actor = read(node+56), data = read(node+224);
            if (!read(node+72) || (type != 1 && type != 3))
                continue;
            if (!actor && type == 3 && read(data) == world_id) {
                mesh(sweep,data,nullptr);
            } else if (valid(actor,0x978)) {
                const Transform transform{read<Vec>(actor+0x930),read<Vec>(actor+0x948),
                                          read<Vec>(actor+0x958),read<Vec>(actor+0x968)};
                if (type == 1)
                    box(sweep,read<Vec>(node+224),read<Vec>(node+236),transform);
                else
                    mesh(sweep,data,&transform);
            }
        }
        return sweep.distance();
    }

public:
    struct View { Vec eye, aim; };

    void reset() { reach = lift = 0; }

    View constrain(std::span<const std::uint8_t> memory, Vec target, Vec desired) {
        ram = memory;
        // The look-ahead target can be beyond a closed gate. Start the
        // sweep at the player's chest instead, while retaining the camera angle.
        Vec origin = target;
        const auto first = read(list+4);
        const auto count = std::min(read(list+20), 512u);
        auto node = first;
        for (unsigned i = 0; i < count && node != list && valid(node,264); ++i, node=read(node+4)) {
            if (read(node) != player_id)
                continue;
            const auto actor = read(node+56);
            if (valid(actor,0x93c)) {
                Vec chest = read<Vec>(actor+0x930) + Vec{0,100,0};
                const auto shift = chest-target;
                if (shift.dot(shift) < 400.f*400.f)
                    origin = chest;
            }
            break;
        }
        const Vec arm = desired-origin;
        const float length = std::sqrt(arm.dot(arm));
        if (!(length > 1.f))
            return {desired,target};
        const Vec direction = arm*(1.f/length);
        const float direct = cast(first, count, origin, direction, length);
        // Near a wall, gain vertical space instead of framing just the face.
        // Test the elevated path independently so a low ceiling still wins.
        const float wanted = direct < length ? std::clamp((200.f-direct)/125.f, 0.f, 1.f) : 0.f;
        lift += (wanted-lift)*(wanted > lift ? 0.26f : 0.12f);
        if (lift < 0.001f)
            lift = 0;
        Vec ray = direction;
        float safe = direct;
        const float planar = std::hypot(direction.x,direction.z);
        if (lift > 0 && planar > 0.001f) {
            const float angle = std::atan2(direction.y, planar);
            const float raised = angle + lift*std::max(0.f,1.26f-angle);
            const float scale = std::cos(raised)/planar;
            ray = {direction.x*scale,std::sin(raised),direction.z*scale};
            // Clearing the top edge of a low fence must not fling the camera
            // to its full outdoor distance or put it behind the fence.
            const float capped = length - lift*std::max(0.f, length-265.f);
            const float projected = scale > 0.001f ? direct/scale : length;
            safe = cast(first,count,origin,ray,std::min(capped, projected));
        }
        safe = std::max(1.f,safe);
        // Shorten immediately. Smooth only the return, and only after a hit.
        if (reach == 0.f || safe <= reach || safe-reach < 0.1f)
            reach = safe;
        else
            reach += (safe-reach)*0.12f;
        if (reach == length && lift == 0) {
            reset();
            return {desired,target};
        }
        return {origin + ray*reach, origin + (target-origin)*(reach/length)};
    }
};
} // namespace floigan::collision
