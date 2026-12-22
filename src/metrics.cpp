#include "world.hpp"
#include <iomanip>
namespace dl {
Stats::Stats(const World& world) {
    int count = 0;
    for (auto& rig : world.rigs) {
        auto& line = rig.rope.p;
        auto& c = rig.cloth;
        particles += int(line.size() + c.p.size());
        links += int(c.springs.size());
        if (rig.pendulum) {
            particles++;
            links++;
        }
        if (!line.empty()) {
            double length = rig.pendulum ? rig.line.length : world.s.length;
            double rest = length / (line.size() - 1), total = 0;
            for (size_t i = 1; i < line.size(); i++) {
                double l = (line[i].x - line[i - 1].x).len(), error = std::abs(l / rest - 1);
                links++;
                if (&rig != &world.rigs[world.selected]) {
                    continue;
                }
                peak = std::max(peak, error);
                mean += error;
                count++;
                total += l;
                sag = std::max(sag, line.front().x.y - line[i].x.y);
            }
            stretch = std::max(stretch, total / length - 1);
        }
        if (&rig != &world.rigs[world.selected]) {
            continue;
        }
        for (auto& e : c.springs) {
            double ratio = (c.p[e.a].x - c.p[e.b].x).len() / e.rest;
            strain = std::max(strain, ratio - 1);
        }
        for (int i = 0; i < int(c.p.size()); i++) {
            sym = std::max(sym, std::abs(c.p[i].x.y - c.p[i / 15 * 15 + 14 - i % 15].x.y));
        }
    }
    if (count) {
        mean /= count;
    }
    auto& a = world.rigs[world.selected].probe();
    speed = a.v.len();
    z = a.x.z;
}
void Stats::header(std::ostream& f, bool interactive) {
    f << "scene,variant,t_s,physics_ms,fps,particles,links,iters,max_error,mean_error,sag_m,strain,"
         "speed_m_s,abs_z_m,z_m,dt_s,substeps,rope_kg,load_kg,cloth_kg,k,k_shear,k_bend,damping,"
         "wind_N,angle_deg,asym_m,stretch,gravity,rope_m,rope_drag,anchor_x,anchor_y,anchor_z,"
         "corners,requested_substeps,probe_x,probe_y,root_z";
    if (interactive) {
        f << ",selected,kind,segments,diameter_mm,kg_m,EA_kN,tension_N,extension_mm,grab_N,grab_x,"
             "grab_y,grab_z,load_x,load_y,load_z,load_speed,load_vx,load_vy,load_vz";
    }
    f << '\n';
}
void Stats::row(std::ostream& f, const World& w, int fps) const {
    auto s = w.s;
    auto& r = w.rigs[w.selected];
    auto& cfg = r.line;
    if (r.pendulum) {
        s.ropeMass = cfg.mass();
        s.length = cfg.length;
        s.load = cfg.load;
        s.iterations = cfg.passes;
        s.drag = cfg.drag;
        s.anchor = cfg.anchor;
        s.segments = cfg.segments;
    }
    V x = r.probe().x;
    f << std::setprecision(10) << w.scene << ',' << w.variant << ',' << w.time << ',' << w.ms
      << ',';
    if (fps >= 0) {
        f << fps;
    }
    f << ',' << particles << ',' << links << ',' << s.iterations << ',' << peak << ',' << mean
      << ',' << sag << ',' << strain << ',' << speed << ',' << std::abs(z) << ',' << z << ','
      << s.dt() << ',' << w.subdivisions() << ',' << s.ropeMass << ',' << s.load << ','
      << s.clothMass << ',' << s.k[0] << ',' << s.k[1] << ',' << s.k[2] << ',' << s.damping << ','
      << (s.air ? s.wind : 0) << ',' << s.angle << ',' << sym << ',' << stretch << ',' << s.gravity
      << ',' << s.length << ',' << s.drag << ',' << s.anchor.x << ',' << s.anchor.y << ','
      << s.anchor.z << ',' << s.corners << ',' << s.substeps << ',' << x.x << ',' << x.y << ',';
    if (!r.rope.p.empty()) {
        f << r.root().z;
    }
    if (fps >= 0) {
        f << ',' << w.selected << ','
          << (r.pendulum ? (cfg.chain ? "chain" : "polyester")
                         : (r.rope.p.empty() ? "cloth" : "PBD"))
          << ',' << (r.rope.p.empty() ? 0 : s.segments);
        if (r.pendulum) {
            f << ',' << 1000 * cfg.diameter() << ',' << cfg.linearMass() << ','
              << (cfg.chain ? "" : std::to_string(cfg.eaKN)) << ',' << r.tension << ','
              << 1000 * r.extension;
        } else {
            f << ",,,,,";
        }
        V force = r.grip.force;
        f << ',' << force.len() << ',' << force.x << ',' << force.y << ',' << force.z;
        if (!r.rope.p.empty()) {
            auto& a = r.loadPoint();
            f << ',' << a.x.x << ',' << a.x.y << ',' << a.x.z << ',' << a.v.len() << ',' << a.v.x
              << ',' << a.v.y << ',' << a.v.z;
        } else {
            f << ",,,,,,,";
        }
    }
    f << '\n';
}
} // namespace dl
