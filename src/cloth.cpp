#include "model.hpp"
namespace dl {
V hooke(V d, double rest, double k) {
    double length = d.len();
    return length > 1e-12 ? d * (k * (length - rest) / length) : V{};
}
void Cloth::reset(const Params& s, V top, double width) {
    pitch = width / (N - 1);
    springs.clear();
    p.assign(N * N, {});
    for (int i = 0; i < N * N; i++) {
        int x = i % N, y = i / N;
        auto& a = p[i];
        a.old = a.x = top + offset(i);
        a.weigh(s.clothMass / p.size(), y == 0 && (!s.corners || x == 0 || x == N - 1));
        auto link = [&](int j, int kind) {
            springs.push_back({i, j, kind, (offset(i) - offset(j)).len()});
        };
        if (x + 1 < N) {
            link(i + 1, 0);
        }
        if (y + 1 < N) {
            link(i + N, 0);
            if (x + 1 < N) {
                link(i + N + 1, 1);
            }
            if (x > 0) {
                link(i + N - 1, 1);
            }
        }
        if (x + 2 < N) {
            link(i + 2, 2);
        }
        if (y + 2 < N) {
            link(i + 2 * N, 2);
        }
    }
}
double Cloth::pinMass() const {
    double mass = 0;
    for (auto& a : p) {
        if (a.pinned) {
            mass += a.mass;
        }
    }
    return mass;
}
V Cloth::forces(const Params& s, double t) {
    double rad = s.angle * 3.14159265359 / 180;
    V wind =
        V{std::sin(rad), 0, std::cos(rad)} * (s.air ? s.wind * (1 + .25 * std::sin(5 * t)) : 0);
    for (auto& a : p) {
        a.weigh(s.clothMass / p.size(), a.pinned);
        // Weight of moving pins is already included in the carrier.
        a.force = wind * (1. / p.size()) + V{0, a.pinned ? 0 : -s.gravity * a.mass, 0};
    }
    for (auto& e : springs) {
        auto& a = p[e.a];
        auto& b = p[e.b];
        V f = hooke(b.x - a.x, e.rest, s.k[e.kind]);
        a.force = a.force + f;
        b.force = b.force - f;
    }
    V reaction;
    for (auto& a : p) {
        if (a.pinned) {
            reaction = reaction + a.force;
        }
    }
    return reaction;
}
void Cloth::advance(const Params& s, double h, V top, bool worn, Pose pose) {
    for (int i = 0; i < N * N; i++) {
        auto& a = p[i];
        a.predict(h);
        if (a.pinned) {
            a.x = top + pose.rotate(offset(i));
        } else {
            if (worn) {
                for (auto b : body) {
                    collide(a, {top + pose.rotate(b.center), b.radius});
                }
            }
            ground(a);
        }
        a.finish(h, a.pinned ? 0 : s.damping);
    }
}
} // namespace dl
