#pragma once
#include "world.hpp"
#include <fstream>
#include <raylib.h>
#include <rlgl.h>
namespace dl {
inline Vector3 vec(V p) {
    return {float(p.x), float(p.y), float(p.z)};
}
constexpr Color paper = {233, 239, 255, 255}, mint = {112, 238, 212, 255},
                gold = {255, 190, 103, 255}, dim = {158, 173, 205, 255}, ink = {12, 17, 35, 255},
                panel = {22, 30, 54, 255};
constexpr int W = 1440, H = 900;
extern Font font, bold, serif;
void drawLineMesh(const Rig&, V shift);
void label(float x, float y, const char* str, float size = 20, Color c = paper, Font* f = nullptr);
struct View {
    World w;
    Camera3D cam{};
    float yaw = 0, pitch = 0;
    bool debug = false, paused = false, slow = false, visible = false, clean = false, fault = false;
    int tab = 0, active = -1;
    float graph[220] = {};
    int cursor = 0;
    double accumulator = 0;
    std::ofstream csv;
    Vector2 mouse{};
    int grabbed = -1, hover = -1;
    V planeNormal{}, planeOrigin{}, grabOffset{};
    bool closeUp = false;
    void drag(bool pressed, bool down, float wheel);
    void release();
    void select(int index);
    void drawGrip();
    std::string notice;
    void home();
    void input();
    void reset(int id = -1, int variant = 0);
    void step();
    void ui();
    void drawScene();
};
} // namespace dl
