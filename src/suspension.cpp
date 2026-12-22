#include "world.hpp"
#include <array>
namespace dl {
Suspension Suspension::defaults(bool metal) {
    Suspension cfg;
    cfg.chain = metal;
    cfg.selectSize(metal ? 3 : 5);
    if (metal) {
        cfg.drag = .27;
    }
    return cfg;
}
int Suspension::linkLimit(double metres, bool upper) const {
    double pairs = metres * 500 / steel[size].pitch;
    return int(upper ? std::floor(pairs + 1e-8) : std::ceil(pairs - 1e-8)) * 2;
}
void Suspension::links(int count) {
    segments = std::clamp(count / 2 * 2, linkLimit(4.10, false), linkLimit(5, true));
    length = segments * steel[size].pitch * .001;
}
void Suspension::selectSize(int index) {
    if (index < 0 || index >= (chain ? 4 : 6)) {
        throw std::invalid_argument("Unknown line size");
    }
    size = index;
    if (chain) {
        links(int(std::round(length * 500 / steel[size].pitch)) * 2);
    }
    eaKN = catalogueEA();
}
V Grip::pull(const Particle& point) {
    if (!active) {
        return force = {};
    }
    // A damped spring with a bounded force. No velocity is set on release.
    V spring = (target - point.x) * stiffness;
    if (spring.len() > limit) {
        spring = spring.unit() * limit;
    }
    V f = spring - point.v * (1.4 * std::sqrt(stiffness * point.mass));
    return force = f.len() > limit ? f.unit() * limit : f;
}
void Rig::buildLine(const Params& s) {
    Params start = s;
    start.length = line.length;
    start.segments = line.segments;
    start.ropeMass = line.mass();
    rope.reset(start);
    if (line.chain) {
        for (auto& pt : rope.p) {
            pt.v.z *= -.7;
        }
    }
    mass = line.load;
    bob = {};
    bob.old = bob.x = root() + V{0, -arm, 0};
    bob.v = rope.p[rope.mid()].v;
    cloth.reset(s, top(), .92);
    bob.weigh(mass + cloth.pinMass(), false);
    grip.release();
    tension = extension = 0;
}

namespace {
// Simultaneous XPBD projection. The segment Gram matrix is tridiagonal.
// The pendulum adds one row and column which we eliminate by a Schur complement.
struct Row {
    V normal;
    double diagonal, off, rhs, coupling, response;
};
void projectSystem(std::vector<Particle>& p, Particle& bob, const Suspension& cfg, double h,
                   double& tension) {
    int n = cfg.segments, m = n / 2;
    std::array<Row, 100> row;
    std::array<double, 100> lambda{};
    const double alpha = cfg.chain ? 0 : cfg.rest() / (1000 * cfg.eaKN * h * h);
    for (int pass = 0; pass < cfg.passes; pass++) {
        V offset = bob.x - p[m].x;
        V axis = offset.len() > 1e-10 ? offset.unit() : V{0, -1, 0};
        double bobRhs = arm - offset.len(), pivot = bob.w + p[m].w;
        for (int i = 0; i < n; i++) {
            Row& a = row[i];
            V d = p[i + 1].x - p[i].x;
            a.normal = d.len() > 1e-10 ? d.unit() : V{1, 0, 0};
            a.rhs = cfg.rest() - d.len() - alpha * lambda[i];
            a.diagonal = p[i].w + p[i + 1].w + alpha;
            a.coupling = (i == m ? 1 : i == m - 1 ? -1 : 0) * p[m].w * a.normal.dot(axis);
            a.response = a.coupling;
            if (i) {
                auto& prev = row[i - 1];
                a.off = -p[i].w * a.normal.dot(prev.normal);
                double mult = a.off / prev.diagonal;
                a.diagonal -= mult * a.off;
                a.rhs -= mult * prev.rhs;
                a.response -= mult * prev.response;
            }
            // Near a perfectly straight rigid chain the Jacobian can lose rank.
            a.diagonal = std::max(a.diagonal, 1e-10);
        }
        for (int i = n - 1; i >= 0; i--) {
            Row& a = row[i];
            if (i + 1 < n) {
                a.rhs -= row[i + 1].off * row[i + 1].rhs;
                a.response -= row[i + 1].off * row[i + 1].response;
            }
            a.rhs /= a.diagonal;
            a.response /= a.diagonal;
            bobRhs -= a.coupling * a.rhs;
            pivot -= a.coupling * a.response;
        }
        double impulse = bobRhs / std::max(pivot, bob.w);
        bob.x = bob.x + axis * (impulse * bob.w);
        p[m].x = p[m].x - axis * (impulse * p[m].w);
        double maxCorrection = std::abs(impulse) * (bob.w + p[m].w);
        for (int i = 0; i < n; i++) {
            double dl = row[i].rhs - row[i].response * impulse;
            lambda[i] += dl;
            p[i].x = p[i].x - row[i].normal * (p[i].w * dl);
            p[i + 1].x = p[i + 1].x + row[i].normal * (p[i + 1].w * dl);
            maxCorrection = std::max(maxCorrection, std::abs(dl) * (p[i].w + p[i + 1].w));
        }
        ground(bob, .89);
        if (maxCorrection < 1e-10) {
            break;
        }
    }
    tension = 0;
    for (int i = 0; i < n; i++) {
        tension = std::max(tension, -lambda[i] / (h * h));
    }
}
} // namespace

void Rig::advanceLine(const Params& s, double h, V reaction) {
    auto& p = rope.p;
    if (line.segments < 2 || line.segments > 100 || int(p.size()) != line.segments + 1 ||
        (!line.chain && !(line.eaKN > 0))) {
        throw std::invalid_argument("Invalid suspension");
    }
    // Resolve transverse waves during a pull, especially on thin, finely divided lines.
    // The cloth keeps its own fixed step. Hold its boundary force across these microsteps.
    double weight = (line.mass() + line.load + s.clothMass) * s.gravity;
    double expected = std::max(tension, weight + (grip.active ? grip.limit : 0.));
    int count = int(std::clamp(
        std::ceil(h * std::sqrt(expected / line.linearMass()) / (.68 * line.rest())), 1., 32.));
    h /= count;
    for (int sub = 0; sub < count; sub++) {
        // Split each element mass equally between its two ends.
        for (int i = 0; i <= line.segments; i++) {
            auto& a = p[i];
            a.weigh(line.mass() / line.segments * (a.pinned ? .5 : 1.), a.pinned);
            a.force = {0, -s.gravity * a.mass, 0};
            a.predict(h);
        }
        V move = V{-2, height, 0} + line.anchor - p.front().x;
        p.front().x = p.front().x + move.unit() * std::min(1.5 * h, move.len());
        bob.weigh(line.load + cloth.pinMass(), false);
        bob.force = V{0, -s.gravity * bob.mass, 0} + reaction + grip.pull(bob);
        bob.predict(h);
        projectSystem(p, bob, line, h, tension);
        extension = 0;
        for (int i = 0; i <= line.segments; i++) {
            if (i) {
                extension += (p[i].x - p[i - 1].x).len() - line.rest();
            }
            p[i].finish(h, line.drag);
        }
        bob.finish(h, line.drag);
    }
}
} // namespace dl
