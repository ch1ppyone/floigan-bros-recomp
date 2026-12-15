#pragma once
#include "dream/render/display_list.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <unordered_map>
#include <vector>

namespace floigan::smoothing {
using namespace dream::render;
// Guest viewport before widescreen expansion. The focal length is approximate.
constexpr float focal = 443.f;
struct Point {
    float x, y, z;
    Point operator+(Point b) const { return {x + b.x, y + b.y, z + b.z}; }
    Point operator-(Point b) const { return {x - b.x, y - b.y, z - b.z}; }
    float dot(Point p) const { return x * p.x + y * p.y + z * p.z; }
    float length() const { return std::sqrt(dot(*this)); }
    Point operator*(float t) const { return {x * t, y * t, z * t}; }
    bool operator==(const Point &) const = default;
};
struct Hash {
    size_t operator()(Point p) const {
        auto bits = [](float v) { return std::bit_cast<unsigned>(v == 0 ? 0.f : v); };
        return bits(p.x) * 2654435761u ^ bits(p.y) * 2246822519u ^ bits(p.z) * 3266489917u;
    }
};
struct Node {
    Point pos, sum{}, moved{};
    float radius = 1e8f, weight = 1.f, bend = 0.f;
    int degree = 0;
};
struct Edge {
    unsigned a, b;
    unsigned opposite[2]{}, faces = 0;
    Point mid{};
    bool changed = false;
};
struct Tri {
    unsigned original[3], id[3], edge[3], strip;
};
static unsigned avg(unsigned a, unsigned b) { return (a & b) + (((a ^ b) & 0xfefefefeu) >> 1); }
static Vertex project(Vertex v, Point p) {
    v.z = 1.f / p.z;
    v.x = 320 + focal * p.x * v.z;
    v.y = 240 + focal * p.y * v.z;
    return v;
}
static float ramp(float x) { return std::clamp(x, 0.f, 1.f); }
static Point limit(Point offset, float maximum) {
    float size = offset.length();
    return size > maximum ? offset * (maximum / size) : offset;
}
// Reject screenspace UI, backgrounds, flat-shaded sprites and malformed strips.
// No texture or character IDs: each frame supplies its own animated geometry.
static bool eligible(const Frame &f, const Polygon &p) {
    if (p.count < 3 || p.count > 2048 || !(p.pcw & 2) || p.tile_clip ||
        size_t(p.first) + p.count > f.vertices.size())
        return false;
    for (unsigned j = 0; j < p.count; j++) {
        auto v = f.vertices[p.first + j];
        if (!(v.z > 1e-6f && v.z < .1f && std::abs(v.x) < 8192 && std::abs(v.y) < 8192))
            return false;
    }
    return true;
}
static void smooth_list(Frame &f, std::vector<Polygon> &list) {
    if (list.empty())
        return;
    std::unordered_map<Point, unsigned, Hash> lookup;
    std::unordered_map<uint64_t, unsigned> pairs;
    std::vector<Node> nodes;
    std::vector<Edge> edges;
    std::vector<Tri> tris;
    lookup.reserve(list.size() * 2);
    pairs.reserve(list.size() * 4);
    nodes.reserve(list.size() * 2);
    edges.reserve(list.size() * 4);
    tris.reserve(list.size() * 2);
    for (unsigned i = 0; i < list.size(); ++i) {
        const auto &p = list[i];
        if (!eligible(f, p))
            continue;
        unsigned ids[2048];
        for (unsigned j = 0; j < p.count; j++) {
            auto v = f.vertices[p.first + j];
            auto [it, added] = lookup.emplace(Point{v.x, v.y, v.z}, unsigned(nodes.size()));
            ids[j] = it->second;
            if (added) {
                float d = 1 / v.z;
                nodes.push_back({{(v.x - 320) * d / focal, (v.y - 240) * d / focal, d}});
            }
        }
        for (unsigned j = 2; j < p.count; j++) {
            Tri t{};
            t.strip = i;
            for (unsigned k = 0; k < 3; k++) {
                unsigned u = j - 2 + ((j % 2 && k < 2) ? 1 - k : k);
                t.original[k] = p.first + u;
                t.id[k] = ids[u];
            }
            if (t.id[0] == t.id[1] || t.id[1] == t.id[2] || t.id[2] == t.id[0])
                continue;
            for (unsigned k = 0; k < 3; k++) {
                unsigned a = t.id[k], b = t.id[(k + 1) % 3];
                uint64_t key = uint64_t(std::min(a, b)) << 32 | std::max(a, b);
                auto [it, added] = pairs.emplace(key, unsigned(edges.size()));
                if (added)
                    edges.push_back({a, b});
                t.edge[k] = it->second;
                auto &e = edges[it->second];
                if (e.faces < 2)
                    e.opposite[e.faces] = t.id[(k + 2) % 3];
                e.faces++;
            }
            tris.push_back(t);
            if (tris.size() > 50000)
                return;
        }
    }
    if (tris.empty())
        return;
    // Inverse projection gives camera space. Compare opposite faces across
    // each edge, independent of strip winding and material/UV boundaries.
    for (auto &e : edges) {
        auto &a = nodes[e.a];
        auto &b = nodes[e.b];
        Point axis = b.pos - a.pos;
        float len = axis.length();
        e.mid = (a.pos + b.pos) * .5f;
        if (e.faces != 2 || len < 1e-5f) {
            a.weight = b.weight = 0;
            continue;
        }
        axis = axis * (1 / len);
        auto height = [&](unsigned i) {
            Point v = nodes[i].pos - a.pos;
            return v - axis * v.dot(axis);
        };
        Point u = height(e.opposite[0]), v = height(e.opposite[1]);
        float h = u.length(), g = v.length();
        if (std::min(h, g) < 1e-5f) {
            a.weight = b.weight = 0;
            continue;
        }
        u = u * (1 / h);
        v = v * (1 / g);
        float cosine = -u.dot(v);
        // Fade out near sharp creases, and on nearly flat or skinny triangles.
        float rounded = ramp((cosine - .32f) / .34f);
        float bend = ramp((.999f - cosine) * 55.f);
        float extent = std::min({len, h, g});
        for (Node *n : {&a, &b}) {
            n->radius = std::min(n->radius, extent);
            n->weight = std::min(n->weight, rounded);
            n->bend = std::max(n->bend, bend);
        }
        a.sum = a.sum + axis;
        b.sum = b.sum - axis;
        a.degree++;
        b.degree++;
        if (rounded * bend > 0) {
            e.mid = e.mid + (u + v) * (.105f * rounded * bend * extent);
            e.changed = true;
        }
    }
    for (auto &n : nodes) {
        n.moved = n.pos;
        if (n.degree < 3 || n.weight * n.bend == 0)
            continue;
        Point shift = n.sum * (.34f * n.radius / float(n.degree));
        n.moved = n.pos + limit(shift, .14f * n.radius) * (n.weight * n.bend);
    }
    // Rebuild only affected strips. Each refined triangle becomes two strips
    // (three triangles and one triangle), preserving winding and per-face UVs.
    std::vector<Polygon> result;
    result.reserve(list.size() + tris.size() * 2);
    f.vertices.reserve(f.vertices.size() + 8 * tris.size());
    size_t cursor = 0;
    for (unsigned i = 0; i < list.size(); i++) {
        const size_t start = cursor;
        bool refine = false;
        while (cursor < tris.size() && tris[cursor].strip == i) {
            const auto &t = tris[cursor++];
            for (int k = 0; k < 3; k++) {
                auto &n = nodes[t.id[k]];
                refine |= edges[t.edge[k]].changed || !(n.pos == n.moved);
            }
        }
        if (!refine) {
            result.push_back(list[i]);
            continue;
        }
        for (size_t j = start; j < cursor; j++) {
            const auto &t = tris[j];
            Vertex v[3], m[3];
            for (int k = 0; k < 3; k++) {
                auto a = f.vertices[t.original[k]], b = f.vertices[t.original[(k + 1) % 3]];
                auto &n = nodes[t.id[k]];
                v[k] = n.pos == n.moved ? a : project(a, n.moved);
                a.u = (a.u + b.u) * .5f;
                a.v = (a.v + b.v) * .5f;
                a.base = avg(a.base, b.base);
                a.offset = avg(a.offset, b.offset);
                m[k] = project(a, edges[t.edge[k]].mid);
            }
            auto p = list[i];
            p.first = unsigned(f.vertices.size());
            p.count = 5;
            result.push_back(p);
            p.first += 5;
            p.count = 3;
            result.push_back(p);
            f.vertices.insert(f.vertices.end(), {v[0], m[0], m[2], m[1], v[2], m[0], v[1], m[1]});
        }
    }
    f.strips += unsigned(result.size() - list.size());
    list.swap(result);
}
static void apply(Frame &frame) {
    for (auto &list : frame.lists)
        smooth_list(frame, list);
}
} // namespace floigan::smoothing
