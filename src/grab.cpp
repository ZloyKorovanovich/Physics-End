#include "view.hpp"
namespace dl {
static V point(Vector3 a) {
    return {a.x, a.y, a.z};
}
void View::release() {
    for (auto& r : w.rigs) {
        r.grip.release();
    }
    grabbed = hover = -1;
}
void View::select(int index) {
    release();
    w.selected = index;
    cursor = 0;
    std::fill_n(graph, 220, 0);
    if (closeUp) {
        home();
    }
}
void View::drag(bool pressed, bool down, float wheel) {
    if (!down && grabbed >= 0) {
        release();
    }
    if (fault) {
        release();
        return;
    }
    // Use the logical render target dimensions, including when letterboxed.
    Ray ray = GetScreenToWorldRayEx(mouse, cam, W, H);
    V from = point(ray.position), direction = point(ray.direction).unit();
    hover = -1;
    if (grabbed < 0) {
        if (mouse.x < 0 || mouse.y < 0 || mouse.x >= (visible ? 1080 : W) || mouse.y >= H) {
            return;
        }
        double best = 1e6;
        for (int i = 0; i < int(w.rigs.size()); i++) {
            auto& r = w.rigs[i];
            if (r.rope.p.empty() || (!r.worn && r.mass <= 0)) {
                continue;
            }
            auto hitSphere = [&](V c, double radius) {
                V d = c + r.shift - from;
                double t = d.dot(direction),
                       disc = radius * radius - (d - direction * t).dot(d - direction * t);
                if (disc >= 0 && t > 0 && t - std::sqrt(disc) < best) {
                    best = t - std::sqrt(disc);
                    hover = i;
                }
            };
            if (r.worn) {
                // Local volumes cover the head, clothing, arms and legs, including tilted poses.
                auto hit = [&](V offset, double radius) {
                    hitSphere(r.root() + r.pose().rotate(offset), radius);
                };
                hit({0, -.50, 0}, .34);
                hit({0, -1.03, 0}, .50);
                for (int sign : {-1, 1}) {
                    hit({sign * .22, -1.54, 0}, .30);
                    hit({sign * .42, -1.13, 0}, .26);
                }
                if (debug) {
                    hitSphere(r.root(), .13);
                }
            } else {
                hitSphere(r.root(), .22);
            }
        }
        if (!pressed || !down || hover < 0) {
            return;
        }
        int choice = hover;
        if (w.selected != choice) {
            select(choice);
        }
        grabbed = choice;
        auto& r = w.rigs[choice];
        planeNormal = (point(cam.target) - point(cam.position)).unit();
        planeOrigin = from + direction * best;
        grabOffset = planeOrigin - (r.loadPoint().x + r.shift);
        r.grip.active = true;
    }
    auto& r = w.rigs[grabbed];
    double dot = direction.dot(planeNormal);
    if (dot < .08) {
        release();
        return;
    }
    planeOrigin = planeOrigin - planeNormal * (wheel * .14);
    double distance = (planeOrigin - from).dot(planeNormal) / dot;
    if (distance < .1) {
        release();
        return;
    }
    r.grip.target = from + direction * distance - grabOffset - r.shift;
}
void View::drawGrip() {
    int index = grabbed >= 0 ? grabbed : hover;
    if (index < 0) {
        return;
    }
    const auto& r = w.rigs[index];
    Vector2 origin = GetWorldToScreenEx(vec(r.loadPoint().x + r.shift), cam, W, H);
    DrawRing(origin, 8, 10, 0, 360, 32, gold);
    if (grabbed < 0) {
        return;
    }
    Vector2 target = GetWorldToScreenEx(vec(r.grip.target + r.shift), cam, W, H);
    DrawLineEx(origin, target, 2, Fade(gold, .84f));
    DrawRing(target, 4, 6, 0, 360, 24, gold);
    float x = std::clamp(mouse.x + (index ? -258 : 20), 8.f, visible ? 824.f : 1184.f),
          y = std::clamp(mouse.y - 86, 10.f, 696.f);
    DrawRectangle(x, y, 238, 45, Fade(ink, .94f));
    label(x + 12, y + 10,
          TextFormat("Тяга  %.1f Н    /    %.2f м/с", r.grip.force.len(), r.loadPoint().v.len()),
          19, gold, &bold);
}
} // namespace dl
