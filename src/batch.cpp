#include "world.hpp"
#include <fstream>
#include <iostream>
using namespace dl;
int main(int argc, char** argv) {
    std::ofstream out(argc > 1 ? argv[1] : "runs.csv");
    out.exceptions(std::ios::badbit | std::ios::failbit);
    Stats::header(out);
    World w;
    auto run = [&](int seconds = 5) {
        w.reset();
        int block = w.s.hz / 30;
        double elapsed = 0;
        for (int i = 1; i <= w.s.hz * seconds; i++) {
            w.tick();
            elapsed += w.ms;
            if (i % block == 0) {
                w.ms = elapsed / block;
                elapsed = 0;
                Stats(w).row(out, w);
            }
        }
        std::cout << "scene " << w.scene << " t=" << w.time << " err=" << Stats(w).peak << "\n";
    };
    for (double m : {0., .5, 1., 2., 3., 5.}) {
        w.preset(1);
        w.s.load = m;
        run();
    }
    for (int i : {0, 1}) {
        w.preset(2, i);
        run();
    }
    for (int n : {2, 4, 8, 16, 32, 64}) {
        w.preset(3);
        w.s.iterations = n;
        run();
    }
    for (double k : {35., 60., 90., 135., 180.}) {
        w.preset(4);
        w.s.k[0] = k;
        run();
    }
    for (double force : {0., 1.6, 3.2}) {
        for (double angle : {0., 90., 180.}) {
            if (force == 0 && angle != 0) {
                continue;
            }
            w.preset(5);
            w.s.wind = force;
            w.s.angle = angle;
            run();
        }
    }
    for (int i : {0, 1}) {
        w.preset(6, i);
        run(9);
        w.preset(7, i);
        run();
    }
    for (int hz : {30, 60, 120, 240, 480}) {
        w.preset(8);
        w.s.hz = hz;
        run();
    }
    for (int i : {0, 1}) {
        w.preset(9, i);
        run();
    }
    w.preset(9);
    w.s.air = false;
    run();
}
