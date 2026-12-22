#include "model.hpp"
namespace dl {
void project(Particle& a, Particle& b, double rest) {
    V d = b.x - a.x;
    double length = d.len(), sum = a.w + b.w;
    if (sum == 0) {
        return;
    }
    // At exact coincidence choose a deterministic separation axis.
    V n = length > 1e-12 ? d * (1 / length) : V{1, 0, 0};
    V delta = n * ((length - rest) / sum);
    a.x = a.x + delta * a.w;
    b.x = b.x - delta * b.w;
}
void Rope::reset(const Params& s, bool loose) {
    if (s.segments < 20 || s.segments > 100 || s.length < 4) {
        throw std::invalid_argument("Rope dimensions");
    }
    freeEnd = loose;
    p.assign(s.segments + 1, {});
    double sag = std::sqrt(s.length * s.length * .25 - 4);
    for (int i = 0; i <= s.segments; i++) {
        double t = double(i) / s.segments;
        auto& a = p[i];
        a.x = loose ? V{-2 + s.length * t, height, 0}
                    : V{4 * t - 2, height - sag * (1 - std::abs(2 * t - 1)), 0};
        a.old = a.x;
        a.weigh(s.ropeMass / p.size(), i == 0 || (!loose && i == s.segments));
        if (!a.pinned) {
            a.v.z = loose ? 0 : .75 * std::sin(3.14159265359 * t);
        }
    }
}
void Rope::solve(const Params& s, double h, V extra, double payload, double clearance) {
    for (int i = 0; i < int(p.size()); ++i) {
        auto& a = p[i];
        a.weigh(s.ropeMass / p.size() + (i == mid() ? payload : 0), a.pinned);
        a.force = V{0, -s.gravity * a.mass, 0} + (i == mid() ? extra : V{});
        a.predict(h);
    }
    // Bound the prescribed speed so a slider change cannot teleport a support.
    V move = V{-2, height, 0} + s.anchor - p[0].x;
    p[0].x = p[0].x + move.unit() * std::min(1.5 * h, move.len());
    for (int pass = 0; pass < s.iterations; pass++) {
        for (int j = 0; j < s.segments; j++) {
            int i = pass % 2 ? s.segments - 1 - j : j;
            project(p[i], p[i + 1], s.length / s.segments);
        }
        for (int i = 0; i < int(p.size()); i++) {
            ground(p[i], i == mid() ? clearance : .025);
        }
    }
    for (auto& a : p) {
        a.finish(h, s.drag);
    }
}
} // namespace dl
