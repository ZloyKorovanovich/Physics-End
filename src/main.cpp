#include "view.hpp"
#include <iostream>
namespace dl {
void initializeScene();
void shutdownScene();
Font load(const char* face, int size) {
    std::vector<int> codes;
    for (int i = 32; i <= 126; i++) {
        codes.push_back(i);
    }
    for (int i = 1024; i < 1120; i++) {
        codes.push_back(i);
    }
    for (int c : {178, 215, 8315, 185}) {
        codes.push_back(c);
    }
    Font f = LoadFontEx(face, size, codes.data(), int(codes.size()));
    SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
    return f;
}
} // namespace dl
int main(int argc, char** argv) {
    using namespace dl;
    bool capture = argc > 1 && std::string(argv[1]) == "--capture";
    bool sample = argc > 1 && std::string(argv[1]) == "--sample";
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | ((capture || sample) ? FLAG_WINDOW_HIDDEN : 0));
    InitWindow(1280, 800, "DEADLINE   /   Physics Lab");
    if (!IsWindowReady()) {
        return 1;
    }
    SetWindowMinSize(960, 600);
    SetTargetFPS(capture ? 0 : 60);
    font = load("C:/Windows/Fonts/arial.ttf", 38);
    bold = load("C:/Windows/Fonts/arialbd.ttf", 44);
    serif = load("C:/Windows/Fonts/georgiab.ttf", 112);
    initializeScene();
    auto scene = LoadRenderTexture(W * 2, H * 2);
    SetTextureFilter(scene.texture, TEXTURE_FILTER_BILINEAR);
    auto display = LoadRenderTexture(W, H);
    SetTextureFilter(display.texture, TEXTURE_FILTER_BILINEAR);
    View view;
    view.reset(0);
    if (sample) {
        view.csv.open("window.csv");
        if (!view.csv) {
            return 4;
        }
        Stats::header(view.csv, true);
    }
    int frame = 0;
    while (!WindowShouldClose()) {
        float scale = std::min(GetScreenWidth() / float(W), GetScreenHeight() / float(H));
        Rectangle dest{(GetScreenWidth() - W * scale) / 2, (GetScreenHeight() - H * scale) / 2,
                       W * scale, H * scale};
        view.mouse = {(GetMouseX() - dest.x) / scale, (GetMouseY() - dest.y) / scale};
        if (capture) {
            int ids[] = {0, 0, 9, 7, 3, 2, 4, 5, 6, 8, 1, 0, 0, 0, 0};
            view.visible = frame != 1 && frame != 0;
            view.clean = frame == 1;
            view.debug = frame == 2 || frame == 4;
            view.reset(ids[frame]);
            if (frame >= 11) {
                view.select(frame == 12 || frame == 14);
                view.closeUp = frame <= 12;
                view.visible = frame != 13;
                if (frame == 14) {
                    view.tab = 3;
                }
                view.home();
            }
            for (int i = 0; i < view.w.s.hz * 2; i++) {
                view.step();
            }
            if (frame >= 13) {
                // Exercise picking, off-centre dragging, depth control and release.
                int id = frame - 13;
                auto& r = view.w.rigs[id];
                view.mouse =
                    GetWorldToScreenEx(vec(r.bob.x + r.shift + V{0, .23, 0}), view.cam, W, H);
                view.drag(true, true, 0);
                if (view.grabbed != id || (r.grip.target - r.bob.x).len() > 1e-4) {
                    return 5;
                }
                for (int i = 0; i < 34; i++) {
                    view.mouse.x += id ? -3 : 3;
                    view.mouse.y -= 1;
                    view.drag(false, true, i == 6 ? 1 : 0);
                    view.step();
                }
                if (r.grip.force.len() < 1 || r.bob.v.len() < .1) {
                    return 6;
                }
            }
            if (view.fault) {
                return 2;
            }
        } else {
            view.input();
        }
        BeginDrawing();
        ClearBackground(BLACK);
        BeginTextureMode(scene);
        view.drawScene();
        EndTextureMode();
        BeginTextureMode(display);
        ClearBackground(ink);
        DrawTexturePro(scene.texture, {0, 0, W * 2, -H * 2}, {0, 0, W, H}, {0, 0}, 0, WHITE);
        if (view.w.scene == 0 && !view.debug) {
            DrawRectangleGradientV(0, 0, W, 156, Fade(ink, .55f), Fade(ink, 0));
            DrawRectangleGradientV(0, 673, W, 227, Fade(ink, 0), Fade(ink, .95f));
        }
        view.ui();
        EndTextureMode();
        DrawTexturePro(display.texture, {0, 0, W, -H}, dest, {0, 0}, 0, WHITE);
        EndDrawing();
        if (sample && ++frame >= 240) {
            break;
        }
        if (capture) {
            Image img = LoadImageFromTexture(display.texture);
            ImageFlipVertical(&img);
            if (!ExportImage(img, TextFormat("shot%d.png", frame))) {
                return 3;
            }
            UnloadImage(img);
            if (frame >= 13) {
                view.drag(false, false, 0);
                if (view.grabbed >= 0 || view.w.rigs[frame - 13].grip.active) {
                    return 7;
                }
            }
            if (++frame == 15) {
                break;
            }
        }
    }
    UnloadRenderTexture(scene);
    UnloadRenderTexture(display);
    shutdownScene();
    UnloadFont(font);
    UnloadFont(bold);
    UnloadFont(serif);
    CloseWindow();
}
