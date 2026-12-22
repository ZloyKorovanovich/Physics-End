#pragma once
#include "model.hpp"

namespace dl {
// Catalogue dimensions (mm), linear mass (kg/m) and minimum breaking load (kN).
struct CordSize {
    int diameter;
    double kgPerM, minKN;
};
struct LinkSize {
    int wire, pitch, width;
    double kgPerM;
};
inline constexpr CordSize polyester[] = {{12, .109, 22.27}, {16, .194, 39.83},  {20, .303, 62.29},
                                         {24, .460, 89.57}, {28, .628, 119.98}, {32, .820, 154.02}};
inline constexpr LinkSize steel[] = {
    {8, 52, 32, 1.10}, {10, 65, 40, 1.75}, {13, 82, 52, 2.95}, {16, 100, 64, 4.45}};
inline constexpr double arm = .97; // m, hanger to centre of mass

struct Suspension {
    bool chain = false;
    int size = 5, segments = 56, passes = 5;
    double length = 4.36, load = 2, drag = .52, eaKN = 0;
    V anchor{};
    static Suspension defaults(bool metal);
    void selectSize(int index);
    void links(int count);
    int linkLimit(double metres, bool upper) const;
    double linearMass() const { return chain ? steel[size].kgPerM : polyester[size].kgPerM; }
    double mass() const { return length * linearMass(); }
    double diameter() const { return .001 * (chain ? steel[size].wire : polyester[size].diameter); }
    double catalogueEA() const { return chain ? 0 : polyester[size].minKN * .5 / .12; }
    double rest() const { return length / segments; }
};
struct Grip {
    bool active = false;
    V target{}, force{};
    double limit = 130, stiffness = 260;
    V pull(const Particle&);
    void release() {
        active = false;
        force = {};
    }
};
} // namespace dl
