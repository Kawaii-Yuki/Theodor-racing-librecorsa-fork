#include "../core/session.hpp"
#include <chrono>
#include <iostream>
using namespace taw;
int main() {
    Session a, b;
    for (int i = 0; i < 60; i++)
        a.frame(1. / 60, {1, 0, 0}, Device::keyboard);
    for (int i = 0; i < 250; i++)
        b.frame(.004, {1, 0, 0}, Device::keyboard);
    if (a.ticks != 500 || a.car.p.z != b.car.p.z || !(a.car.v.z > 0))
        return 1;
    auto mid = a.renderPosition();
    if (!(mid.z <= a.car.p.z && mid.z >= a.previousPosition.z))
        return 6;
    a.frame(.002, {}, Device::pad);
    if (std::abs(a.renderPosition().z - .5 * (a.car.p.z + a.previousPosition.z)) > 1e-9)
        return 7;
    auto q = a.renderRotation();
    if (std::abs(q.v.dot(q.v) + q.w * q.w - 1) > 1e-10)
        return 8;
    a.paused = true;
    a.frame(.2, {}, Device::wheel);
    if (a.ticks != 500 || a.ffb)
        return 2;
    b.step({0, 0, .05}, Device::pad);
    if (b.filtered.steer)
        return 3;
    b.step({NAN, 0, -.7}, Device::wheel);
    if (b.filtered.steer != -.7 || b.filtered.throttle)
        return 4;
    std::array<double, 2000> times;
    for (auto &ms : times) {
        double old = b.ffb;
        auto start = std::chrono::steady_clock::now();
        b.frame(.004, {.65, 0, .2}, Device::pad);
        ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        if (!(std::abs(b.ffb - old) <= .0480001 && std::abs(b.ffb) <= 1 && std::isfinite(b.car.p.z)))
            return 5;
    }
    std::sort(times.begin(), times.end());
    std::cout << "4ms physics batch ms median=" << times[999] << " p99=" << times[1979]
              << " temperature=" << b.car.temperature[0] << "\n";
    auto &last = b.log[(b.ticks - 1) % 512];
    return !(last.tick == 4502 && last.temperature[0] > 25 && last.wear[0] > 0);
}
