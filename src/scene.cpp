#include "view.hpp"
#include <random>
namespace dl {
namespace {
Shader light;
RenderTexture2D epitaph;
Color rock = {94, 103, 140, 255}, dark = {41, 43, 78, 255}, bone = {247, 233, 193, 255},
      wood = {33, 31, 58, 255};
void box(V p, double x, double y, double z, Color c) {
    DrawCube(vec(p), x, y, z, c);
}
void ball(V p, double r, Color c) {
    DrawSphereEx(vec(p), r, 6, 9, c);
}
void rod(V a, V b, double r, Color c, double end = -1) {
    if ((b - a).len() > 1e-7) {
        DrawCylinderEx(vec(a), vec(b), r, end < 0 ? r : end, 7, c);
    }
}
void textCenter(int y, const char* s, int size, Color c) {
    label(512 - MeasureTextEx(serif, s, size, .5).x / 2, y, s, size, c, &serif);
}
void setup() {
    // Positions are submitted in world space. Fragment derivatives yield flat face normals.
    light = LoadShaderFromMemory(R"(#version 330
 in vec3 vertexPosition; in vec4 vertexColor; in vec2 vertexTexCoord;
 uniform mat4 mvp;
 out vec3 pos;out vec4 col;out vec2 uv;
 void main(){pos=vertexPosition;col=vertexColor;uv=vertexTexCoord;gl_Position=mvp*vec4(pos,1);}
 )",
                                 R"(#version 330
 in vec3 pos; in vec4 col; in vec2 uv;out vec4 finalColor;
 uniform sampler2D texture0;uniform vec3 eye;
 void main(){
 vec4 base=texture(texture0,uv)*col;
 vec3 n=normalize(cross(dFdx(pos),dFdy(pos)));
 vec3 sun=normalize(vec3(-.72,1.,.31));
 float lambert=max(dot(n,sun),0.);
 float rim=max(dot(n,normalize(vec3(.6,.5,-1.))),0.);
 vec3 rgb=base.rgb*(vec3(.39,.42,.59)+vec3(.45,.56,.81)*lambert+vec3(.6,.81,1.12)*rim);
 if(base.r>.75 || (base.g>.56 && base.r<.26))rgb=base.rgb*(.82+.42*lambert);
 if(base.r>.93 && base.g<.84)rgb=base.rgb*1.16;
 if(col.r==1. && col.g==1. && col.b==1.)rgb=base.rgb;
 if(abs(base.r-.65882)<.001 && abs(base.g-.73333)<.001){
   vec3 halfVector=normalize(normalize(eye-pos)+sun);
   rgb=base.rgb*(.54+.7*lambert+.77*rim)+vec3(.85)*pow(max(0.,dot(n,halfVector)),12.);
 }
 vec3 candle=abs(pos)-vec3(1.37,.35,1.08);
 if(pos.y<.10){
 vec2 xz=abs(pos.xz);
 float ao=exp(-2.*length(max(xz-vec2(1.61,.64),vec2(0))));
 ao+=exp(-2.2*length(vec2(abs(xz.x-3.92)-2.,xz.y)));
 ao+=.64*exp(-2.1*length(vec2(xz.x-3.92,xz.y*.66)));
 rgb*=1.-.84*ao;
 rgb*=.86+.11*sin(pos.x*3.+sin(pos.z*5.))+.07*cos(pos.z*6.);
 }
 rgb+=vec3(.94,.38,.095)*exp(-1.85*length(candle));
 float fog=clamp(1.-exp(-.094*max(-pos.z-1.6,0.)),0.,.97);
 vec3 haze=mix(vec3(.39,.45,.64),vec3(.12,.115,.29),smoothstep(.2,7.,pos.y));
 finalColor=vec4(mix(rgb,haze,fog),base.a);
 })");
    epitaph = LoadRenderTexture(1024, 512);
    SetTextureFilter(epitaph.texture, TEXTURE_FILTER_BILINEAR);
    BeginTextureMode(epitaph);
    ClearBackground({40, 44, 74, 255});
    for (int j : {-1, 1}) {
        DrawLineEx({512.f + 116 * j, 360}, {512.f + 294 * j, 360}, 4, {155, 161, 190, 255});
        DrawPoly({512.f + 315 * j, 360}, 4, 12, 0, gold);
    }
    textCenter(37, "КОМПЬЮТЕРНАЯ", 93, bone);
    textCenter(141, "ГРАФИКА", 146, bone);
    textCenter(319, "R.I.P.", 68, gold);
    textCenter(418, "ОТЛОЖЕНО ДО ЗАВТРА", 52, {189, 199, 225, 255});
    EndTextureMode();
}
void stone() {
    box({0, .16, -.6}, 3.52, .32, 1.8, dark);
    box({0, .41, -.6}, 3.21, .2, 1.46, rock);
    box({0, 1.63, -.65}, 2.91, 2.32, .82, rock);
    box({0, 2.81, -.65}, 3.11, .16, 1.02, rock);
    for (int i = -1; i <= 1; i += 2) {
        V a = {i * 1.33, 1.62, -.21};
        box(a, .16, 2.17, .23, dark);
        box(a + V{0, 1.36, -.38}, .29, .43, .45, rock);
        rod(a + V{0, 1.56, -.38}, a + V{0, 1.98, -.38}, .205, rock, 0);
    }
    // Rounded crown and a carved winged skull.
    rod({0, 2.38, -1.02}, {0, 2.38, -.264}, 1.11, rock);
    rod({0, 2.38, -.266}, {0, 2.38, -.202}, 1.01, dark);
    rod({0, 2.38, -.207}, {0, 2.38, -.188}, .923, rock);
    for (int j : {-1, 1}) {
        for (int i = 0; i < 3; i++) {
            rod({j * .15, 2.61 + i * .078, -.132}, {j * (.43 + .146 * i), 2.65 + i * .109, -.132},
                .055, {144, 162, 200, 255}, .018);
        }
    }
    ball({0, 2.79, -.127}, .23, {166, 177, 200, 255});
    for (int j : {-1, 1}) {
        ball({.086 * j, 2.8, .069}, .064, dark);
    }
    box({0, 2.62, .054}, .216, .1, .041, {154, 170, 196, 255});
    for (int i : {-1, 0, 1}) {
        box({i * .052, 2.58, .077}, .018, .055, .025, dark);
    }
    box({0, 1.68, -.215}, 2.44, 1.47, .09, dark);
    rlSetTexture(epitaph.texture.id);
    rlBegin(RL_QUADS);
    rlColor4ub(255, 255, 255, 255);
    rlTexCoord2f(0, 0);
    rlVertex3f(-1.19, .99, -.16);
    rlTexCoord2f(1, 0);
    rlVertex3f(1.19, .99, -.16);
    rlTexCoord2f(1, 1);
    rlVertex3f(1.19, 2.36, -.16);
    rlTexCoord2f(0, 1);
    rlVertex3f(-1.19, 2.36, -.16);
    rlEnd();
    rlSetTexture(0);
}
void branch(V a, double length, double angle, double radius, int depth, std::mt19937& rng) {
    auto jitter = [&]() { return double(rng() % 1000) * .001; };
    V elbow = a + V{sin(angle), cos(angle), jitter() * .44 - .22} * (length * .53);
    angle += .55 * (jitter() - .5);
    V b = elbow + V{sin(angle), cos(angle), jitter() * .8 - .4} * (length * .51);
    rod(a, elbow, radius, wood, radius * .74);
    rod(elbow, b, radius * .76, wood, depth ? radius * .46 : 0);
    if (!depth) {
        return;
    }
    double side = jitter() < .5 ? 1 : -1;
    branch(b, length * (.59 + .25 * jitter()), angle + .43 * side, radius * .54, depth - 1, rng);
    branch(elbow, length * .66, angle - (.69 + .45 * jitter()) * side, radius * .44, depth - 1,
           rng);
    if (depth == 3) {
        branch(b, length * .78, angle - .44 * side, radius * .47, depth - 1, rng);
    }
}
void tree(V a, double size, int sign) {
    std::mt19937 rng(int(3100 + a.x * 95 + a.z * 13));
    branch(a, size * 2.9, .18 * sign, size * .277, 3, rng);
}
void pillar(V a) {
    V p = {a.x, 0, a.z};
    box(p + V{0, a.y * .5, 0}, .26, a.y, .3, rock);
    for (double h : {.23, a.y - .31, a.y + .07}) {
        box(p + V{0, h, 0}, .44, .15, .46, rock);
    }
    box(p + V{0, .32, 0}, .45, .64, .45, dark);
    rod(a + V{0, .12, 0}, a + V{0, .55, 0}, .24, dark, 0);
    ball(a + V{0, .57, 0}, .072, gold);
}
void graveyard() {
    box({0, -.16, 0}, 110, .31, 110, {42, 52, 84, 255});
    std::mt19937 rng(173);
    auto rand = [&]() { return double(rng() % 1000) / 1000.; };
    for (int i = 0; i < 110; i++) {
        double x = rand() * 32 - 16, z = -rand() * 21 + 3;
        if (z > -3 && std::abs(x) < 6.65) {
            continue;
        }
        V p = {x, 0, z};
        double h = .6 + rand() * 1.25;
        rlPushMatrix();
        rlTranslatef(x, 0, z);
        rlRotatef(rand() * 30 - 15, 0, 0, 1);
        rlRotatef(rand() * 50 - 25, 0, 1, 0);
        if (i % 3 == 0) {
            box({0, h * .45, 0}, .19, h, .22, rock);
            box({0, h * .71, 0}, .81, .17, .22, rock);
        } else {
            box({0, .5 * h, 0}, .72, h, .29, rock);
            box({0, .98 * h, 0}, .55, .14, .27, rock);
            box({0, h * .54, .15}, .38, .05, .01, dark);
        }
        rlPopMatrix();
    }
    for (int i = 0; i < 14; i++) {
        double x = rand() * 35 - 17.5;
        tree({x, 0, -8 - rand() * 12}, .69 + rand() * .65, i % 2 ? 1 : -1);
    }
    for (int j : {-1, 1}) {
        tree({j * 6.37, 0, -1.25}, j == 1 ? 1.39 : 1.28, -j);
        tree({j * 5.3, 0, -6.2}, 1.14, j);
        for (int i = 0; i < 4; i++) {
            V p = {j * (1.37 + .157 * (i - 1)), .01, .88 + .19 * (i % 2)};
            double h = .16 + .096 * ((i + (j > 0 ? 1 : 3)) % 4);
            rod(p, p + V{0, h, 0}, .057, bone);
            rod(p + V{0, h, 0}, p + V{.022, h + .143, 0}, .041, gold, 0);
        }
        // Crooked iron fence, interrupted by a pair of graves.
        for (int i = 0; i < 20; i++) {
            V a = {j * (2.08 + i * .247), 0, -2.61};
            double h = 1.22 + .12 * cos(i * .76);
            V top = a + V{.064 * sin(i * 1.3), h, 0};
            rod(a, top, .023, wood);
            rod(top, top + V{0, .17, 0}, .068, wood, 0);
        }
        for (double y : {.46, .98}) {
            box({4.48 * j, y, -2.61}, 4.93, .047, .075, wood);
        }
        for (int i = 0; i < 2; i++) {
            rlPushMatrix();
            rlTranslatef(j * (4.4 + i * .92), 0, 2.35 + i * .46 + (j < 0 ? .46 : 0));
            rlRotatef(j * (i ? 16 : -19), 0, 0, 1);
            rlRotatef(j * 21, 0, 1, 0);
            if ((j < 0) == (i == 0)) {
                box({0, .61, 0}, .236, 1.62, .19, dark);
                box({0, 1.04, 0}, .93, .213, .19, dark);
            } else {
                box({0, .39, 0}, .95, 1.07, .26, dark);
                rod({0, .85, -.13}, {0, .85, .13}, .474, dark);
                box({0, .74, .138}, .095, .61, .02, rock);
                box({0, .87, .138}, .43, .094, .02, rock);
            }
            rlPopMatrix();
        }
    }
    // A stack of abandoned textbooks.
    for (int i = 0; i < 4; i++) {
        rlPushMatrix();
        rlTranslatef(-.92, .1 + i * .122, 1.42);
        rlRotatef(i * 19 - 28, 0, 1, 0);
        box({}, .57, .108, .39, i % 2 ? Color{132, 51, 59, 255} : Color{66, 104, 121, 255});
        box({0, 0, .026}, .54, .071, .38, {176, 148, 114, 255});
        rlPopMatrix();
    }
    for (int i = 0; i < 10; i++) {
        rlPushMatrix();
        rlTranslatef(.14 * sin(i), .01, .6 + i * .63);
        rlRotatef(9 * sin(i * 2), 0, 1, 0);
        box({}, 1.18 + .28 * rand(), .057, .48, {85, 89, 116, 255});
        rlPopMatrix();
    }
    for (int i = 0; i < 338; i++) {
        double x = rand() * 15 - 7.5, z = rand() * 8 - 4;
        if (std::abs(x) < 1.02) {
            continue;
        }
        V p = {x, 0, z};
        if (i % 11 == 0) {
            ball(p + V{0, .42 + rand(), 0}, .016, gold);
        }
        for (int d : {-1, 1}) {
            rod(p, p + V{.108 * d, .04 + .16 * rand(), .05}, .045,
                i % 3 ? Color{37, 60, 78, 255} : Color{71, 75, 116, 255}, 0);
        }
    }
    stone();
}
void skeleton(V root, int index) {
    V p = root + V{0, -.72, 0};
    Color coat = index ? Color{221, 94, 83, 255} : Color{51, 185, 173, 255};
    rod(root, p + V{index ? .11 : -.08, .48, 0}, .026, gold);
    // Bone offsets are local to the moving shoulder frame.
    for (int j : {-1, 1}) {
        V a = p + V{j * .21, -.08, 0}, b = p + V{j * .37, -.43, .04}, c = p + V{j * .43, -.69, .13};
        if (index && j == 1) {
            b = p + V{.44, -.28, .07};
            c = p + V{.55, -.03, .15};
        }
        if (!index && j == -1) {
            b = p + V{-.43, -.29, .04};
            c = p + V{-.31, -.48, .21};
        }
        rod(a, b, .104, coat, .067);
        rod(b, c, .038, bone);
        ball(c, .064, bone);
        if (index && j == 1) {
            for (int k : {-1, 1}) {
                rod(c, c + V{.071 * k, .144, .012}, .018, bone);
            }
        }
        V leg = p + V{j * .115, -.54, 0}, knee = p + V{j * .135, -.795, .04},
          foot = p + V{j * .19, -1.03, -.01};
        if (j == (index ? 1 : -1)) {
            knee = knee + V{.094 * j, .038, .15};
            foot = foot + V{.14 * j, .112, -.14};
        }
        rod(leg, knee, .055, bone);
        ball(knee, .065, bone);
        rod(knee, foot, .041, bone);
        box(foot + V{0, 0, .041}, .145, .096, .23, dark);
        box(foot + V{0, -.041, .041}, .154, .032, .24, coat);
    }
    rlPushMatrix();
    rlTranslatef(p.x, p.y, p.z);
    rlRotatef(index ? -13 : 9, 0, 0, 1);
    rlRotatef(index ? -13 : 16, 0, 1, 0);
    ball({0, .222, 0}, .259, bone);
    box({0, .058, .067}, .32, .134, .29, bone);
    for (int j : {-1, 1}) {
        ball({j * .104, .208, .212}, .085, ink);
        ball({j * .093, .215, .289}, .022, index ? gold : mint);
        box({j * .059, .023, .215}, .017, .055, .013, ink);
    }
    ball({0, .113, .235}, .029, ink);
    if (!index) {
        for (int j : {-1, 1}) {
            for (int i = 0; i < 12; i++) {
                auto rim = [&](int k) {
                    return V{j * .114 + .102 * cos(k * .523599), .208 + .102 * sin(k * .523599),
                             .301};
                };
                rod(rim(i), rim(i + 1), .012, {138, 81, 38, 255});
            }
        }
        box({0, .214, .299}, .056, .017, .024, gold);
    }
    rod({0, .415, 0}, {0, .49, 0}, .219, ink);
    box({0, .492, 0}, .59, .043, .47, ink);
    rod({.235, .5, .21}, {.24, .293, .21}, .014, gold);
    ball({.24, .29, .21}, .034, gold);
    rlPopMatrix();
    rod(p, p + V{0, -.58, 0}, .04, bone);
    for (int j = 0; j < 4; j++) {
        box(p + V{0, -.135 - j * .086, .036}, .4 - .043 * j, .047, .128, bone);
    }
    box(p + V{0, -.515, 0}, .325, .12, .156, bone);
    rod(p + V{-.29, -.06, 0}, p + V{.29, -.06, 0}, .073, coat);
    for (int j : {-1, 1}) {
        rod(p + V{j * .22, -.06, 0}, p + V{j * .22, 0, -.21}, .045, coat);
    }
    rod(p + V{0, -.08, .115}, p + V{.025, -.31, .154}, .025, coat, .059);
}
void triangle(V a, V b, V c, Color color) {
    DrawTriangle3D(vec(a), vec(b), vec(c), color);
    DrawTriangle3D(vec(a), vec(c), vec(b), color);
}
void arrows(const Particle& a, V shift) {
    for (int i : {0, 1}) {
        V p = a.x + shift, v = i ? a.force : a.v;
        Color color = i ? ORANGE : LIME;
        V end = p + v.unit() * std::min(.39, v.len() * (i ? .84 : .25));
        if ((end - p).len() > .001) {
            DrawLine3D(vec(p), vec(end), color);
            ball(end, .012, color);
        }
    }
}
void renderRig(const Rig& r, const Params& s, V shift, int index, bool debug, bool yard) {
    auto& line = r.rope.p;
    if (!line.empty()) {
        if (yard) {
            pillar(line[0].x + shift);
            pillar(line.back().x + shift);
        }
        if (!debug) {
            drawLineMesh(r, shift);
        }
        for (int i = 0; i < int(line.size()); i++) {
            auto& a = line[i];
            V x = a.x + shift;
            if (i && debug) {
                V prev = line[i - 1].x + shift;
                double rest = r.pendulum ? r.line.rest() : s.length / s.segments;
                double error = std::abs((x - prev).len() / rest - 1);
                rod(prev, x, .011, error > .01 ? RED : SKYBLUE);
            }
            if (debug || a.pinned) {
                ball(x, a.pinned ? .073 : .031, a.pinned ? gold : paper);
            }
            if (debug && i % 4 == 0) {
                arrows(a, shift);
            }
        }
        V root = r.root() + shift;
        if (r.worn) {
            if (!debug) {
                V down = r.pose().down;
                V axis = V{0, -1, 0}.cross(down);
                rlPushMatrix();
                rlTranslatef(root.x, root.y, root.z);
                if (axis.len() > 1e-7) {
                    axis = axis.unit();
                    rlRotatef(std::acos(std::clamp(-down.y, -1., 1.)) * RAD2DEG, axis.x, axis.y,
                              axis.z);
                } else if (down.y > 0) {
                    rlRotatef(180, 1, 0, 0);
                }
                skeleton({}, index);
                rlPopMatrix();
                ball(root, .044, index ? Color{168, 187, 209, 255} : gold);
            } else {
                ball(root, .09, gold);
                rod(root, r.loadPoint().x + shift, .014, gold);
                if (r.pendulum) {
                    ball(r.bob.x + shift, .055, gold);
                    arrows(r.bob, shift);
                }
                rod(r.loadPoint().x + shift, r.top() + shift, .012, gold);
                for (auto b : body) {
                    DrawSphereWires(vec(r.top() + shift + r.pose().rotate(b.center)), b.radius, 7,
                                    10, PINK);
                }
            }
        } else if (r.mass > 0) {
            ball(root, .18, gold);
        }
    }
    auto& c = r.cloth;
    if (c.p.empty()) {
        return;
    }
    auto at = [&](int i) { return c.p[i].x + shift; };
    for (int j = 0; j < 14; j++) {
        for (int i = 0; i < 14; i++) {
            int a = j * 15 + i, b = a + 1, d = a + 15, e = d + 1;
            if (debug) {
                if (IsKeyDown(KEY_M)) {
                    for (int n : {b, d, e}) {
                        DrawLine3D(vec(at(a)), vec(at(n)), paper);
                    }
                    DrawLine3D(vec(at(b)), vec(at(e)), paper);
                    DrawLine3D(vec(at(d)), vec(at(e)), paper);
                }
            } else {
                Color base = index ? Color{191, 60, 78, 255} : Color{35, 164, 168, 255};
                if (!r.worn) {
                    base = {74, 148, 219, 255};
                }
                if (j == 1 || j == 11 || i == 0 || i == 13) {
                    base = gold;
                }
                triangle(at(a), at(d), at(e), base);
                if (!r.worn || j < 13 || i % 3 == 1) {
                    triangle(at(a), at(e), at(b), base);
                }
            }
        }
    }
    if (debug) {
        Color types[] = {mint, SKYBLUE, VIOLET};
        if (!IsKeyDown(KEY_M)) {
            for (auto& e : c.springs) {
                V a = at(e.a), b = at(e.b);
                if (e.kind == 2) {
                    V mid = (a + b) * .5 + V{0, 0, .022};
                    DrawLine3D(vec(a), vec(mid), VIOLET);
                    DrawLine3D(vec(mid), vec(b), VIOLET);
                } else {
                    DrawLine3D(vec(a), vec(b), types[e.kind]);
                }
            }
        }
        for (int i = 0; i < 225; i++) {
            auto& a = c.p[i];
            ball(at(i), a.pinned ? .023 : .012, a.pinned ? gold : paper);
            if (i % 4 == 0 && i / 15 % 3 == 0) {
                arrows(a, shift);
            }
        }
    }
}
} // namespace
void initializeScene() {
    setup();
}
void shutdownScene() {
    UnloadRenderTexture(epitaph);
    UnloadShader(light);
}
void View::drawScene() {
    bool yard = w.scene == 0 && !debug;
    ClearBackground(ink);
    if (yard) {
        rlPushMatrix();
        rlScalef(2, 2, 1);
        DrawRectangleGradientV(0, 0, W, 521, {9, 10, 35, 255}, {105, 119, 166, 255});
        DrawRectangle(0, 521, W, H - 521, {105, 119, 166, 255});
        std::mt19937 rng(721);
        for (int i = 0; i < 292; i++) {
            int x = rng() % W, y = rng() % 378;
            DrawCircle(x, y, i % 5 ? .84 : 1.55, Fade(paper, .65f));
            if (i % 27 == 0) {
                DrawLine(x - 4, y, x + 4, y, paper);
                DrawLine(x, y - 5, x, y + 5, paper);
            }
        }
        V sun = {1.98, 6.65, -9};
        Vector2 moon = GetWorldToScreenEx(vec(sun), cam, W, H);
        if ((sun - V{cam.position.x, cam.position.y, cam.position.z})
                .dot({cam.target.x - cam.position.x, cam.target.y - cam.position.y,
                      cam.target.z - cam.position.z}) > 0) {
            DrawCircleGradient(moon.x, moon.y, 306, Fade(SKYBLUE, .56f), Fade(SKYBLUE, 0));
            DrawCircleGradient(moon.x, moon.y, 151, Fade(paper, .63f), Fade(paper, 0));
            DrawCircleV(moon, 84, {252, 240, 201, 255});
            DrawCircleV({moon.x - 6, moon.y - 5}, 77, {255, 246, 216, 255});
            for (int j = 0; j < 9; j++) {
                float t = j * .41f, r = 42 + j * 3;
                DrawCircle(moon.x - r * cosf(t), moon.y + r * sinf(t), 3 + j % 6,
                           {244, 229, 199, 255});
            }
            for (int j = 0; j < 6; j++) {
                float x = moon.x - 212 + j * 53, y = moon.y - 20 + 32 * sinf(j * 1.3f),
                      r = 7 + j % 3 * 3;
                DrawLineEx({x - r, y - r * .61f}, {x, y}, 3, ink);
                DrawLineEx({x + r, y - r * .38f}, {x, y}, 3, ink);
            }
        }
        rlPopMatrix();
    }
    BeginMode3D(cam);
    if (!debug) {
        SetShaderValue(light, GetShaderLocation(light, "eye"), &cam.position, SHADER_UNIFORM_VEC3);
        BeginShaderMode(light);
    }
    if (yard) {
        graveyard();
    } else {
        for (int i = -16; i <= 16; i++) {
            Color grid = {45, 54, 76, 255};
            DrawLine3D({i * .5f, 0, -8}, {i * .5f, 0, 8}, grid);
            DrawLine3D({-8, 0, i * .5f}, {8, 0, i * .5f}, grid);
        }
    }
    for (int i = 0; i < int(w.rigs.size()); i++) {
        renderRig(w.rigs[i], w.s, w.rigs[i].shift, i, debug, yard);
    }
    if (!debug) {
        EndShaderMode();
    }
    EndMode3D();
}
} // namespace dl
