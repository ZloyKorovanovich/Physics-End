#pragma once
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>
namespace dl {
struct V {
    double x = 0, y = 0, z = 0;
    V operator+(V b) const { return {x + b.x, y + b.y, z + b.z}; }
    V operator-(V b) const { return {x - b.x, y - b.y, z - b.z}; }
    V operator*(double k) const { return {x * k, y * k, z * k}; }
    double dot(V b) const { return x * b.x + y * b.y + z * b.z; }
    V cross(V b) const { return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x}; }
    double len() const { return std::sqrt(dot(*this)); }
    V unit() const {
        double d = len();
        return d > 1e-12 ? *this * (1 / d) : V{};
    }
};
struct Particle {
    V x, old, v, force;
    double mass = 1, w = 1; // w is zero for kinematic anchors, otherwise 1/mass.
    bool pinned = false;
    void weigh(double m, bool fixed) {
        if (!(m > 0 && std::isfinite(m))) {
            throw std::invalid_argument("Invalid mass");
        }
        mass = m;
        pinned = fixed;
        w = fixed ? 0 : 1 / m;
    }
    void predict(double h) {
        old = x;
        if (!pinned) {
            v = v + force * (w * h);
            x = x + v * h;
        }
    }
    void finish(double h, double damping) {
        v = (x - old) * (std::exp(-damping * h) / h);
        if (!(x.dot(x) < 1e8 && v.dot(v) < 1e10)) {
            throw std::runtime_error("Solver diverged");
        }
    }
};
// SI units. Wind is the nominal total force distributed over one panel.
struct Params {
    int segments = 40, iterations = 16, substeps = 4, hz = 120;
    double length = 4.36, ropeMass = 1, load = 2, drag = .72, gravity = 9.81;
    double clothMass = .45, k[3] = {90, 52, 9}, damping = 1.6, wind = 1.6, angle = 0;
    bool corners = false, air = true;
    V anchor{};
    double dt() const { return 1. / hz; }
};
constexpr double height = 4.15;
void project(Particle& a, Particle& b, double rest);
struct Rope {
    std::vector<Particle> p;
    bool freeEnd = false;
    int mid() const { return int(p.size() / 2); }
    void reset(const Params& s, bool loose = false);
    void solve(const Params& s, double h, V extra = {}, double payload = 0,
               double clearance = .025);
};
// Minimal rotation taking the downward axis into the bob direction.
struct Pose {
    V down{0, -1, 0};
    V rotate(V v) const {
        V axis = V{0, -1, 0}.cross(down);
        if (1 - down.y < 1e-8) {
            return {v.x, -v.y, -v.z};
        }
        return v + axis.cross(v) + axis.cross(axis.cross(v)) * (1 / (1 - down.y));
    }
};
struct Spring {
    int a, b, kind;
    double rest;
};
V hooke(V d, double rest, double k);
struct Cloth {
    static constexpr int N = 15;
    std::vector<Particle> p;
    std::vector<Spring> springs;
    double pitch = 0;
    V offset(int i) const { return {(i % N - 7) * pitch, -(i / N) * pitch, 0}; }
    void reset(const Params&, V top, double width);
    V forces(const Params&, double t);
    void advance(const Params&, double h, V top, bool worn = false, Pose pose = {});
    double pinMass() const;
};
inline void ground(Particle& a, double floor = .015) {
    if (!a.pinned) {
        a.x.y = std::max(a.x.y, floor);
    }
}
struct Sphere {
    V center;
    double radius;
};
inline constexpr Sphere body[] = {
    {{0, -.18, .21}, .21}, {{0, -.43, .21}, .17}, {{0, .17, .21}, .22}};
inline void collide(Particle& a, Sphere sphere) {
    V d = a.x - sphere.center;
    if (!a.pinned && d.len() < sphere.radius) {
        a.x = sphere.center + (d.len() > 1e-12 ? d.unit() : V{0, 0, -1}) * sphere.radius;
    }
}
} // namespace dl
