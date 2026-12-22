#include "view.hpp"
#include <array>
namespace dl {
namespace {
constexpr double tau = 6.283185307179586;
using Ring = std::array<V, 8>;

Ring section(V center, V x, V y, double radius) {
    Ring ring;
    static constexpr double c[] = {1, .70710678, 0, -.70710678, -1, -.70710678, 0, .70710678};
    for (int k = 0; k < 8; k++) {
        ring[k] = center + (x * c[k] + y * c[(k + 6) % 8]) * radius;
    }
    return ring;
}
void bridge(const Ring& a, const Ring& b, Color shade) {
    rlCheckRenderBatchLimit(32);
    rlBegin(RL_QUADS);
    rlColor4ub(shade.r, shade.g, shade.b, 255);
    auto vertex = [](V v) { rlVertex3f(v.x, v.y, v.z); };
    for (int i = 0; i < 8; i++) {
        int j = (i + 1) % 8;
        vertex(a[i]);
        vertex(a[j]);
        vertex(b[j]);
        vertex(b[i]);
    }
    rlEnd();
}
V perpendicular(V tangent, V preferred) {
    V n = preferred - tangent * tangent.dot(preferred);
    if (n.len() < 1e-6) {
        n = tangent.cross(std::abs(tangent.x) < .8 ? V{1, 0, 0} : V{0, 1, 0});
    }
    return n.unit();
}
void chain(const Rig& r, V shift) {
    auto& p = r.rope.p;
    auto& spec = steel[r.line.size];
    double wire = spec.wire * .001;
    double radius = (spec.width * .001 - wire) * .5;
    double straight = (r.line.rest() + wire) * .5 - radius;
    V up{0, 1, 0};
    for (int i = 0; i < r.line.segments; i++) {
        V t = (p[i + 1].x - p[i].x).unit();
        up = perpendicular(t, up);
        // Neighbours share the contact point at the ends of the inner pitch.
        double phase = .34 + (i % 2) * tau * .25;
        V width = up * std::cos(phase) + t.cross(up) * std::sin(phase);
        V normal = t.cross(width);
        V center = (p[i].x + p[i + 1].x) * .5 + shift;
        Ring first, prev;
        for (int j = 0; j < 18; j++) {
            double theta = (j % 9) * tau / 16 - tau / 4 + (j / 9) * tau / 2;
            V radial = t * std::cos(theta) + width * std::sin(theta);
            V pos = center + t * (j < 9 ? straight : -straight) + radial * radius;
            Ring next = section(pos, normal, radial, wire * .5);
            if (j) {
                bridge(prev, next, {168, 187, 209, 255});
            } else {
                first = next;
            }
            prev = next;
        }
        bridge(prev, first, {168, 187, 209, 255});
    }
}
void braid(const Rig& r, V shift) {
    auto& p = r.rope.p;
    const double d = r.pendulum ? r.line.diameter() : .034;
    const Color shades[] = {{231, 169, 94, 255}, {175, 103, 54, 255}, {215, 145, 73, 255}};
    V normal{0, 1, 0};
    Ring prev[3];
    for (size_t i = 1; i < p.size(); i++) {
        V delta = p[i].x - p[i - 1].x;
        V start = i > 1 ? (p[i].x - p[i - 2].x).unit() : delta.unit();
        V end = i + 1 < p.size() ? (p[i + 1].x - p[i - 1].x).unit() : delta.unit();
        double rest = r.pendulum ? r.line.rest() : 4.36 / (p.size() - 1);
        int slices = std::max(3, int(std::ceil(rest * 16 / (7 * d))));
        for (int j = i == 1 ? 0 : 1; j <= slices; j++) {
            double u = double(j) / slices;
            V t = (start * (1 - u) + end * u).unit();
            normal = perpendicular(t, normal);
            V center = p[i - 1].x + delta * u + shift;
            for (int k = 0; k < 3; k++) {
                // Material coordinate, so the strands cannot slide as the line stretches.
                double phase = tau * ((i - 1 + u) * rest / (7 * d) + k / 3.);
                V axis = normal * std::cos(phase) + t.cross(normal) * std::sin(phase);
                Ring next = section(center + axis * (.254 * d), axis, t.cross(axis), .246 * d);
                if (i != 1 || j != 0) {
                    bridge(prev[k], next, shades[k]);
                }
                prev[k] = next;
            }
        }
    }
}
} // namespace
void drawLineMesh(const Rig& r, V shift) {
    if (r.pendulum && r.line.chain) {
        chain(r, shift);
    } else {
        braid(r, shift);
    }
}
} // namespace dl
