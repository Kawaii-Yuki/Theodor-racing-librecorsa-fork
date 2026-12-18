#pragma once
#include "session.hpp"
namespace taw {
struct Setup {
    Layout drive = Layout::rear;
    double wing = .15, bodyWidth = 1.76;
    void change(int field, int direction) {
        if (field == 0)
            drive = Layout((int(drive) + 3 + (direction > 0 ? 1 : -1)) % 3);
        if (field == 1)
            wing = std::clamp(wing + .05 * direction, 0., .8);
        if (field == 2)
            bodyWidth = std::clamp(bodyWidth + .02 * direction, 1.6, 2.);
    }
    void apply(Session &s) const {
        s.car.drive.layout = drive;
        s.car.liftArea = wing;
        s.car.dragArea = .64 * (bodyWidth / 1.76) + .18 * wing * wing;
    }
};
struct Circuit {
    // Original test loop, centreline in SI. Finish lies on the launch straight.
    static constexpr std::array<V, 9> gates{V{0, 0, 0},     {0, 0, 105},    {-40, 0, 145},
                                            {-135, 0, 145}, {-180, 0, 100}, {-130, 0, -15},
                                            {-130, 0, -75}, {-45, 0, -105}, {0, 0, -60}};
    static constexpr double width = 9;
    int next = 1, laps = 0;
    double elapsed = 0, best = 0, last = 0;
    bool invalid = false;
    static double distance(V p) {
        p.y = 0;
        double nearest = 1e20;
        for (size_t i = 0; i < gates.size(); i++) {
            V a = gates[i], d = gates[(i + 1) % gates.size()] - a;
            V e = p - a - d * std::clamp((p - a).dot(d) / d.dot(d), 0., 1.);
            nearest = std::min(nearest, e.dot(e));
        }
        return std::sqrt(nearest);
    }
    void update(V before, V after, double dt) {
        before.y = after.y = 0;
        elapsed += dt;
        if (distance(after) > width)
            invalid = true;
        V gate = gates[next], dir = (gate - gates[(next + gates.size() - 1) % gates.size()]).unit();
        double a = (before - gate).dot(dir), b = (after - gate).dot(dir);
        if (a >= 0 || b < 0)
            return;
        V cross = before + (after - before) * (-a / (b - a)) - gate;
        if (cross.dot(cross) > width * width)
            return;
        if (!next) {
            if (!invalid) {
                ++laps;
                last = elapsed;
                if (!best || last < best)
                    best = last;
            }
            elapsed = 0;
            invalid = false;
        }
        next = (next + 1) % gates.size();
    }
};
} // namespace taw
