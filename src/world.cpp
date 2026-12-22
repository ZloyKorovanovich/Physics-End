#include "world.hpp"
#include <chrono>
namespace dl {
void Rig::step(const Params& s, double t, double h) {
    V reaction;
    if (!cloth.p.empty()) {
        reaction = cloth.forces(s, t);
    }
    if (!rope.p.empty()) {
        // Pinned cloth nodes share the carrier's velocity by rigid translation.
        // Their inertia belongs here; free nodes load it through boundary spring forces.
        if (pendulum) {
            advanceLine(s, h, reaction);
        } else {
            double payload = mass + (worn ? cloth.pinMass() : 0);
            rope.solve(s, h, reaction + grip.pull(loadPoint()), payload,
                       worn       ? 1.88
                       : mass > 0 ? .18
                                  : .025);
        }
    }
    if (!cloth.p.empty()) {
        cloth.advance(s, h, top(), worn, pose());
    }
}
void World::preset(int id, int alt) {
    scene = id;
    selected = 0;
    rigs.clear();
    variant = alt;
    s = Params{};
    switch (id) {
    case 0:
        s.angle = 164;
        break;
    case 1:
        s.load = alt ? 0 : 3;
        break;
    case 2:
        s.load = 0;
        if (alt) {
            s.anchor = {.85, 0, 1};
        }
        break;
    case 3:
        s.iterations = alt ? 32 : 4;
        break;
    case 4:
        s.k[0] = alt ? 180 : 35;
        s.air = false;
        break;
    case 5:
        s.air = !alt;
        break;
    case 6:
        s.damping = alt ? 3 : .6;
        break;
    case 7:
        s.air = false;
        s.corners = !alt;
        break;
    case 8:
        s.hz = alt ? 240 : 60;
        break;
    case 9:
        if (alt) {
            s.load = 0;
        }
        break;
    }
    reset();
}
void World::reset() {
    time = ms = 0;
    steps = 0;
    auto old = std::move(rigs);
    rigs.clear();
    rigs.resize(scene == 0 ? 2 : 1);
    for (int i = 0; i < int(rigs.size()); ++i) {
        Rig& r = rigs[i];
        if (scene == 0) {
            r.pendulum = r.worn = true;
            r.shift = {i ? 3.92 : -3.92, 0, .1};
            r.line = old.size() == 2 ? old[i].line : Suspension::defaults(i == 1);
            if (old.size() == 2) {
                r.grip = old[i].grip;
            }
            r.buildLine(s);
            continue;
        }
        r.worn = scene == 9 && !variant;
        if (scene <= 3 || scene >= 8) {
            r.rope.reset(s, scene == 2);
        }
        if (r.worn || (scene >= 4 && scene <= 7)) {
            r.cloth.reset(s, r.top(), r.worn ? .92 : 1.4);
        }
        r.mass = s.load;
    }
}
int World::subdivisions() const {
    int n = s.substeps;
    if (scene == 0) {
        n = std::max(n, int(std::ceil(s.dt() * 480)));
    }
    if (!rigs.front().cloth.p.empty()) {
        // Linearized upper frequency from twice the maximum weighted degree.
        double omega = std::sqrt(8 * (s.k[0] + s.k[1] + s.k[2]) * 225 / s.clothMass);
        n = std::max(n, int(std::ceil(s.dt() * omega / 1.7)));
    }
    return n;
}
void World::tick() {
    using Clock = std::chrono::steady_clock;
    auto start = Clock::now();
    if (s.hz < 1 || s.substeps < 1 || s.iterations < 1 || s.clothMass <= 0) {
        throw std::invalid_argument("Invalid step");
    }
    int n = subdivisions();
    double h = s.dt() / n;
    if (scene == 6 && time >= 2 - 1e-10) {
        s.air = false;
    }
    for (auto& r : rigs) {
        r.mass = r.pendulum ? r.line.load : s.load;
        for (int j = 0; j < n; j++) {
            r.step(s, time + j * h, h);
        }
    }
    time += s.dt();
    ++steps;
    ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}
} // namespace dl
