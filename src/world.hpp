#pragma once
#include "model.hpp"
#include "suspension.hpp"
#include <ostream>
#include <string>
namespace dl {
// A local coordinate system per suspension. Only rendering offsets the two rigs.
struct Rig {
    Rope rope;
    Cloth cloth;
    bool worn = false;
    bool pendulum = false;
    Suspension line;
    Particle bob;
    Grip grip;
    V shift{};
    double tension = 0, extension = 0;
    Pose pose() const { return pendulum ? Pose{(bob.x - root()).unit()} : Pose{}; }
    const Particle& loadPoint() const { return pendulum ? bob : rope.p[rope.mid()]; }
    double mass = 0;
    V root() const { return rope.p[rope.mid()].x; }
    V top() const { return worn ? root() + pose().rotate({0, -.72, -.21}) : V{0, 3.05, 0}; }
    const Particle& probe() const {
        if (!cloth.p.empty()) {
            return cloth.p[217];
        }
        if (rope.freeEnd) {
            return rope.p.back();
        }
        return rope.p[rope.mid()];
    }
    void step(const Params&, double t, double h);
    void buildLine(const Params&);
    void advanceLine(const Params&, double h, V reaction);
};
struct World {
    Params s;
    int scene = 0, variant = 0, steps = 0;
    double time = 0, ms = 0;
    std::vector<Rig> rigs;
    int selected = 0;
    void preset(int id, int alt = 0);
    void reset();
    int subdivisions() const;
    void tick();
};
struct Stats {
    double peak = 0, mean = 0, sag = 0, strain = 0, speed = 0, z = 0, sym = 0, stretch = 0;
    int particles = 0, links = 0;
    explicit Stats(const World&);
    static void header(std::ostream&, bool interactive = false);
    void row(std::ostream&, const World&, int fps = -1) const;
};
} // namespace dl
