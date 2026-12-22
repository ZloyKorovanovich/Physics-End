#include "view.hpp"
#include <filesystem>
#include <raymath.h>
namespace dl {
Font font, bold, serif;
void label(float x, float y, const char* str, float size, Color c, Font* f) {
    DrawTextEx(f ? *f : font, str, {x, y}, size, 0.5, c);
}
static const char* names[] = {
    "Последняя пересдача", "Масса груза", "Свободный конец", "Итерации PBD", "Жёсткость ткани",
    "Направление ветра",   "Затухание",   "Крепление ткани", "Шаг времени",  "Общий подвес"};
static const char* hints[] = {"Два подвеса   /   ветер действует на плащи",
                              "3 кг   /   без груза",
                              "Неподвижная опора   /   сдвиг опоры",
                              "4 прохода   /   32 прохода",
                              "35 Н/м   /   180 Н/м",
                              "Ветер вдоль Z   /   штиль",
                              "Ветер до 2 с   /   затухание 0.6 или 3 с⁻¹",
                              "Два угла   /   весь верхний край",
                              "60 Гц   /   240 Гц",
                              "Скелет и плащ   /   пустая верёвка"};
void View::home() {
    release();
    bool cloth = w.scene >= 4 && w.scene <= 7;
    double distance = w.scene == 0 ? (visible ? 14.1 : 10.85) : cloth ? 4.7 : 7.7;
    double y = w.scene == 0 ? 2.23 : cloth ? 2.32 : 2.08;
    yaw = 0;
    pitch = w.scene == 0 ? -.028f : -.09f;
    cam = {vec({(visible ? .154 : 0) * distance, y - distance * std::tan(pitch), distance}),
           {},
           {0, 1, 0},
           42,
           CAMERA_PERSPECTIVE};
    cam.target = Vector3Add(cam.position, {0, sinf(pitch), -cosf(pitch)});
    if (!w.scene && closeUp) {
        double d = visible ? 5.40 : 4.45;
        cam.position =
            vec(w.rigs[w.selected].shift + V{visible ? .154 * d : 0, visible ? 2.91 : 3.04, d});
        cam.target = Vector3Add(cam.position, {0, sinf(pitch), -cosf(pitch)});
    }
}
void View::reset(int id, int alt) {
    release();
    if (id >= 0) {
        closeUp = false;
    }
    if (id < 0) {
        if (w.scene == 6) {
            w.s.air = true;
        }
        w.reset();
    } else {
        if (id && !clean) {
            visible = true;
        }
        w.preset(id, alt);
        tab = id >= 4 && id <= 7 ? 1 : id == 8 ? 2 : 0;
        home();
    }
    fault = false;
    cursor = 0;
    accumulator = 0;
    std::fill_n(graph, 220, 0);
}
void View::step() {
    if (fault) {
        return;
    }
    try {
        w.tick();
    } catch (const std::exception&) {
        fault = paused = true;
        return;
    }
    Stats m(w);
    if (int(w.time * 30 + 1e-8) != int((w.time - w.s.dt()) * 30 + 1e-8)) {
        graph[(cursor++) % 220] = float(m.z);
    }
    if (csv.is_open()) {
        m.row(csv, w, GetFPS());
        if (!csv) {
            notice = "Ошибка записи";
            csv.close();
        }
    }
}
void View::input() {
    for (int i = 0; i < 10; i++) {
        if (IsKeyPressed(KEY_ZERO + i)) {
            reset(i);
        }
    }
    if (IsKeyPressed(KEY_B) && w.scene) {
        reset(w.scene, !w.variant);
    }
    if (IsKeyPressed(KEY_TAB)) {
        debug = !debug;
        if (debug && !visible && !clean) {
            visible = true;
            home();
        }
    }
    if (IsKeyPressed(KEY_H)) {
        visible = !visible;
        clean = false;
        home();
    }
    if (IsKeyPressed(KEY_F1)) {
        clean = !clean;
        visible = false;
        home();
    }
    if (IsKeyPressed(KEY_SPACE)) {
        paused = !paused;
    }
    if (IsKeyPressed(KEY_T)) {
        slow = !slow;
    }
    if (IsKeyPressed(KEY_R)) {
        reset();
    }
    if (IsKeyPressed(KEY_BACKSPACE)) {
        reset(w.scene);
    }
    if (IsKeyPressed(KEY_V)) {
        w.s.air = !w.s.air;
    }
    if (IsKeyPressed(KEY_HOME)) {
        closeUp = false;
        home();
    }
    if (!w.scene && IsKeyPressed(KEY_F)) {
        closeUp = !closeUp;
        home();
    }
    if (!w.scene && IsKeyPressed(KEY_B)) {
        select(1 - w.selected);
    }
    if (IsKeyPressed(KEY_C)) {
        if (csv.is_open()) {
            csv.close();
            notice = "Сохранено в CSV";
        } else {
            int i = 1;
            std::string path;
            do {
                path = "record" + std::to_string(i++) + ".csv";
            } while (std::filesystem::exists(path));
            csv.open(path);
            if (csv) {
                Stats::header(csv, true);
                notice = path;
            } else {
                notice = "Ошибка записи";
            }
        }
    }
    auto delta = GetMouseDelta();
    if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) {
        yaw += delta.x * .003f;
        pitch = Clamp(pitch - delta.y * .003f, -1.5f, 1.5f);
    }
    Vector3 f = {sinf(yaw) * cosf(pitch), sinf(pitch), -cosf(yaw) * cosf(pitch)};
    Vector3 right = {cosf(yaw), 0, sinf(yaw)};
    float speed = std::min(GetFrameTime(), .05f) * (IsKeyDown(KEY_LEFT_SHIFT) ? 9 : 4);
    auto move = [&](Vector3 axis, float amount) {
        cam.position = Vector3Add(cam.position, Vector3Scale(axis, amount));
    };
    float wheel = GetMouseWheelMove();
    move(f, (IsKeyDown(KEY_W) - IsKeyDown(KEY_S)) * speed + (grabbed < 0 ? wheel * .45f : 0));
    move(right, (IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) * speed);
    move(cam.up, (IsKeyDown(KEY_E) - IsKeyDown(KEY_Q)) * speed);
    cam.target = Vector3Add(cam.position, f);
    drag(IsMouseButtonPressed(MOUSE_LEFT_BUTTON),
         IsMouseButtonDown(MOUSE_LEFT_BUTTON) && IsWindowFocused(), wheel);
    if (IsKeyPressed(KEY_N)) {
        paused = true;
        step();
    }
    if (!paused && !fault) {
        accumulator += std::min(.15f, GetFrameTime()) * (slow ? .25 : 1);
        int budget = 12;
        while (accumulator >= w.s.dt() && budget-- > 0 && !fault) {
            step();
            accumulator -= w.s.dt();
        }
        if (accumulator >= w.s.dt()) {
            accumulator = std::fmod(accumulator, w.s.dt());
        }
    }
}
void View::ui() {
    if (clean && !fault) {
        return;
    }
    drawGrip();
    if (!visible) {
        label(38, 28, "DEADLINE", 43, {248, 232, 189, 255}, &serif);
        DrawRectangle(42, 87, 43, 2, gold);
        label(96, 76, w.scene ? names[w.scene] : "Последняя пересдача", 21, paper);
        label(42, 843,
              w.scene ? "H    Настройки       1-9    Стенды       Tab    Сетка       Пробел    "
                        "Пауза       ПКМ    Обзор"
                      : "ЛКМ    Потянуть       F    Крупный план       B    Сменить подвес       H "
                        "   Параметры       Tab    Сетка",
              20, paper);
        label(1182, 843, TextFormat("Ветер   %s       %.1f с", w.s.air ? "вкл." : "выкл.", w.time),
              19, gold);
        if (paused || fault) {
            label(1170, 35, fault ? "Сбой    /    R для сброса" : "Пауза", 26, gold);
        }
        return;
    }
    auto box = [](Rectangle r, Color c) { DrawRectangleRec(r, c); };
    bool click = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    auto hit = [&](Rectangle r) { return CheckCollisionPointRec(mouse, r); };
    auto button = [&](float x, float y, float width, const char* title, bool on = false) {
        Rectangle r{x, y, width, 34};
        box(r, on ? mint : hit(r) ? Color{64, 79, 113, 255} : panel);
        float pos = x + (width - MeasureTextEx(bold, title, 17, .5).x) * .5f;
        label(pos, y + 8, title, 17, on ? ink : paper, &bold);
        return click && hit(r);
    };
    Stats m(w);
    DrawRectangle(1080, 0, 360, 900, ink);
    DrawRectangle(1079, 0, 1, 900, {93, 115, 157, 120});
    box({22, 22, 386, 94}, Fade(ink, .88f));
    label(42, 33, "DEADLINE", 24, gold, &serif);
    label(42, 65, TextFormat("%02d    %s", w.scene, names[w.scene]), 25, paper, &bold);
    label(1104, 23, "Физическая модель", 26, paper, &bold);
    label(1104, 62, "Выбор стенда", 15, dim, &bold);
    for (int i = 0; i < 10; i++) {
        if (button(1104 + i % 5 * 64, 88 + i / 5 * 40, 57, TextFormat("%d", i), w.scene == i)) {
            reset(i);
        }
    }
    if (w.scene) {
        if (button(1104, 172, 49, w.variant ? "B" : "A", true)) {
            reset(w.scene, !w.variant);
        }
        label(1165, 180, hints[w.scene], w.scene == 6 ? 13 : 15);
    } else {
        if (button(1104, 172, 150, "Левый  /  канат", w.selected == 0)) {
            select(0);
        }
        if (button(1264, 172, 152, "Правый  /  цепь", w.selected == 1)) {
            select(1);
        }
    }
    const char* tabs[] = {w.scene ? "Верёвка" : "Подвес", "Ткань", "Среда", "Опора"};
    for (int i = 0; i < (w.scene ? 3 : 4); i++) {
        int dx = w.scene ? 107 : 80;
        if (button(1104 + dx * i, 221, dx - 6, tabs[i], tab == i)) {
            tab = i;
        }
    }
    float y = 274;
    int id = 0;
    if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
        active = -1;
    }
    auto slider = [&](const char* title, auto& v, double lo, double hi, double inc,
                      bool restart = false) {
        Rectangle area{1104, y + 19, 312, 23};
        if (click && hit(area)) {
            active = id;
        }
        if (active == id) {
            double t = std::clamp((mouse.x - 1104.) / 312., 0., 1.);
            double q = std::clamp(lo + inc * std::round(t * (hi - lo) / inc), lo, hi);
            if (q != v) {
                v = q;
                if (restart) {
                    reset();
                }
            }
        }
        label(1104, y, title, 17);
        label(1352, y, TextFormat("%.4g", double(v)), 18, mint, &bold);
        float len = 312 * (v - lo) / (hi - lo);
        DrawRectangle(1104, y + 29, 312, 3, panel);
        DrawRectangle(1104, y + 29, len, 3, mint);
        DrawCircle(1104 + len, y + 30, hit(area) ? 7 : 5, paper);
        y += 47;
        id++;
    };
    auto& s = w.s;
    auto& rig = w.rigs[w.selected];
    auto& line = rig.line;
    if (!w.scene && tab == 0) {
        label(1104, y, line.chain ? "Стальная цепь    DIN 763" : "Полиэфир    /    три пряди", 19,
              gold, &bold);
        y += 30;
        int oldSize = line.size;
        auto changeSize = [&](int direction) {
            int next = std::clamp(oldSize + direction, 0, line.chain ? 3 : 5);
            if (oldSize == next) {
                return;
            }
            line.selectSize(next);
            if (line.size != oldSize && line.chain) {
                rig.buildLine(s);
            }
        };
        if (button(1104, y, 36, "-")) {
            changeSize(-1);
        }
        if (button(1380, y, 36, "+")) {
            changeSize(1);
        }
        label(1156, y + 7,
              TextFormat(line.chain ? "Пруток   %.0f мм" : "Диаметр   %.0f мм",
                         line.diameter() * 1000),
              19, paper, &bold);
        y += 47;
        if (line.chain) {
            int links = line.segments;
            slider("Число звеньев", links, line.linkLimit(4.10, false), line.linkLimit(5, true), 2);
            if (links != line.segments) {
                line.links(links);
                rig.buildLine(s);
            }
            auto link = steel[line.size];
            label(1104, y, TextFormat("Шаг %d мм      Ширина %d мм", link.pitch, link.width), 17,
                  dim);
            y += 28;
            label(1104, y, TextFormat("Длина цепи     %.3f м", line.length), 18, mint, &bold);
            y += 43;
        } else {
            double length = line.length;
            slider("Длина покоя, м", line.length, 4.1, 5, .01);
            if (length != line.length) {
                rig.buildLine(s);
            }
            slider("Жёсткость EA, кН", line.eaKN, 5, 800, 1);
            if (button(1104, y, 312, TextFormat("Оценка EA     %.1f кН", line.catalogueEA()))) {
                line.eaKN = line.catalogueEA();
            }
            y += 43;
        }
        slider("Масса персонажа, кг", line.load, .5, 12, .1);
        slider("Затухание, 1/с", line.drag, 0, 3, .01);
        label(1104, 582, TextFormat("%.3f кг/м      Масса %.3f кг", line.linearMass(), line.mass()),
              18, paper);
        label(1104, 608, TextFormat("Макс. натяжение   %.1f Н", rig.tension), 18, gold, &bold);
        label(1104, 634,
              TextFormat("Удлинение   %.3f мм",
                         std::abs(rig.extension) < .0000005 ? 0 : rig.extension * 1000),
              17, dim);
        if (button(1104, 660, 312, closeUp ? "F    Общий вид" : "F    Рассмотреть подвес",
                   closeUp)) {
            closeUp = !closeUp;
            home();
        }
    } else if (tab == 3) {
        slider("Сдвиг опоры X, м", line.anchor.x, 0, .8, .01);
        slider("Сдвиг опоры Y, м", line.anchor.y, -.6, .6, .01);
        slider("Сдвиг опоры Z, м", line.anchor.z, -.6, .6, .01);
        slider("Предел тяги, Н", rig.grip.limit, 20, 250, 5);
        slider("Захват, Н/м", rig.grip.stiffness, 50, 600, 10);
        if (!line.chain) {
            int n = line.segments;
            slider("Сегменты", line.segments, 20, 100, 2);
            if (n != line.segments) {
                rig.buildLine(s);
            }
        }
        slider("Итерации XPBD", line.passes, 2, 12, 1);
        label(1104, y + 4, "ЛКМ    Тянуть за персонажа", 18, gold, &bold);
        label(1104, y + 32, "Колесо    Изменить глубину", 17, dim);
        label(1104, y + 56, "Отпустите ЛКМ для броска", 17, dim);
    } else if (tab == 0) {
        slider("Сегменты", s.segments, 20, 100, 2, true);
        slider("Длина, м", s.length, 4, 5, .02, true);
        slider("Масса верёвки, кг", s.ropeMass, .3, 3, .1);
        slider("Груз, кг", s.load, 0, 6, .1);
        slider("Итерации PBD", s.iterations, 1, 64, 1);
        slider("Демпфирование, 1/с", s.drag, 0, 4, .1);
        slider("Сдвиг опоры X, м", s.anchor.x, 0, 1.4, .02);
        slider("Сдвиг опоры Y, м", s.anchor.y, -1, 1, .02);
        slider("Сдвиг опоры Z, м", s.anchor.z, -1, 1, .02);
    } else if (tab == 1) {
        slider("Масса ткани, кг", s.clothMass, .2, 1, .01);
        slider("Растяжение, Н/м", s.k[0], 30, 220, 1);
        slider("Сдвиг, Н/м", s.k[1], 5, 140, 1);
        slider("Изгиб, Н/м", s.k[2], 0, 50, 1);
        slider("Демпфирование, 1/с", s.damping, 0, 6, .1);
        if (button(1104, y, 312, s.corners ? "Крепление за углы" : "Крепление за край")) {
            s.corners = !s.corners;
            reset();
        }
    } else {
        slider("Ускорение g, м/с²", s.gravity, 0, 20, .01);
        slider("Ветер, Н", s.wind, 0, 5, .1);
        slider("Направление, град.", s.angle, -180, 180, 1);
        slider("Частота шагов, Гц", s.hz, 30, 240, 10);
        slider("Подшаги", s.substeps, 1, 10, 1);
        if (button(1104, y, 312, s.air ? "V    Ветер включён" : "V    Штиль", s.air)) {
            s.air = !s.air;
        }
        label(1104, y + 50,
              TextFormat("Фактически   %d  ×  %.2f мс", w.subdivisions(),
                         1000 * s.dt() / w.subdivisions()),
              17, dim);
    }
    if (button(1104, 705, 150, paused ? "Пуск" : "Пауза", paused)) {
        paused = !paused;
    }
    if (button(1264, 705, 152, "N    Один шаг")) {
        paused = true;
        step();
    }
    if (button(1104, 747, 150, "R    Заново")) {
        reset();
    }
    if (button(1264, 747, 152, "T    ×0.25", slow)) {
        slow = !slow;
    }
    if (button(1104, 789, 312, "Tab    Инженерный режим", debug)) {
        debug = !debug;
    }
    label(1104, 842, "Backspace   Исходные параметры", 16, dim);
    label(1104, 867,
          w.scene ? "H   Скрыть панель      B   Сравнить"
                  : "H   Скрыть панель      B   Сменить подвес",
          16, dim);
    box({22, 777, 1035, 101}, Fade(ink, .94f));
    auto value = [&](int x, const char* title, const char* str, Color color = paper) {
        label(x, 792, title, 15, dim);
        label(x, 817, str, 22, color, &bold);
    };
    value(41, "Время", TextFormat("%.2f с", w.time), mint);
    value(152, "Шаг", TextFormat("%.3f мс", w.ms));
    value(284, "Провис", TextFormat("%.3f м", m.sag));
    value(405, w.scene ? "Ошибка max" : "Деформация", TextFormat("%.3f%%", 100 * m.peak), gold);
    value(543, "Удлинение", TextFormat("%.3f%%", 100 * m.stretch));
    value(674, "Ткань max", TextFormat("%.2f%%", 100 * m.strain));
    label(820, 792, "Отклонение Z   /   7.3 с", 15, dim);
    DrawLine(821, 832, 1040, 832, panel);
    for (int i = 1; i < 220; i++) {
        auto h = [&](int k) {
            return 832 - int(24 * std::clamp(graph[(cursor + k) % 220], -1.f, 1.f));
        };
        DrawLine(820 + i, h(i - 1), 821 + i, h(i), mint);
    }
    label(41, 852,
          TextFormat("%d FPS     %d частиц     %d связей     ср. откл. %.3f%%     скорость %.2f "
                     "м/с     C   CSV  %s",
                     GetFPS(), m.particles, m.links, m.mean * 100, m.speed, notice.c_str()),
          16, csv.is_open() ? gold : dim);
    label(27, 746,
          !w.scene ? "ЛКМ   Потянуть       Колесо при захвате   Глубина       F   Крупный план     "
                     "  B   Сменить подвес"
                   : "ПКМ   Обзор       WASD / QE   Полёт       Home   Камера       V   Ветер      "
                     " Пробел   "
                     "Пауза",
          17, paper, &bold);
    if (paused || fault) {
        label(439, 43, fault ? "Расходимость   /   R для сброса" : "ПАУЗА", 23, gold, &bold);
    }
    if (debug) {
        box({22, 129, 212, 251}, Fade(ink, .86f));
        const char* key[] = {"Растяжение",  "Сдвиг",     "Изгиб",
                             "Фиксатор",    "Скорость",  "Сила",
                             "Ошибка > 1%", "Коллайдер", "M   Треугольники"};
        Color colors[] = {mint, SKYBLUE, VIOLET, gold, LIME, ORANGE, RED, PINK, GRAY};
        for (int i = 0; i < 9; i++) {
            DrawCircle(42, 151 + i * 25, 4, colors[i]);
            label(56, 142 + i * 25, key[i], 17);
        }
    }
}
} // namespace dl
