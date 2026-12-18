#pragma once
#include "vehicle.hpp"
#include <cstdint>
namespace taw {
enum class Device { keyboard, pad, wheel };
inline double limited(double x, double lo, double hi) {
    return std::isfinite(x) ? std::clamp(x, lo, hi) : 0;
}
struct Sample {
    std::uint64_t tick{};
    V position, velocity;
    double rpm{}, ffb{};
    Wheels load, spin, temperature, wear;
};
struct Session {
    Vehicle car;
    V previousPosition{0, .48, 0};
    Q previousRotation{};
    V renderPosition() const {
        return previousPosition +
               (car.p - previousPosition) * std::clamp(clock.remainder / .004, 0., 1.);
    }
    Q renderRotation() const {
        double a = std::clamp(clock.remainder / .004, 0., 1.);
        Q b = car.q;
        if (previousRotation.v.dot(b.v) + previousRotation.w * b.w < 0)
            b = {b.v * -1, -b.w};
        return Q{previousRotation.v * (1 - a) + b.v * a, (1 - a) * previousRotation.w + b.w * a}.unit();
    }
    Clock clock;
    Pedals filtered{};
    std::array<Sample, 512> log{};
    std::uint64_t ticks{};
    double ffb{};
    bool paused{};
    Session() {
        car.magic = false;
        car.thermal = true;
        car.dragArea = .64;
        car.liftArea = .15;
    }
    void step(Pedals raw, Device device) {
        double speed = std::sqrt(car.v.dot(car.v));
        double target = limited(raw.steer, -1, 1);
        if (device == Device::pad)
            target = std::copysign(std::max(0., std::abs(target) - .08) / .92, target);
        if (device != Device::wheel)
            target /= 1 + .0015 * speed * speed;
        auto approach = [](double old, double value, double rate) {
            return old + std::clamp(value - old, -rate * .002, rate * .002);
        };
        filtered.steer =
            device == Device::wheel ? target : approach(filtered.steer, target, target == 0 ? 5 : 2.5);
        filtered.throttle = approach(filtered.throttle, limited(raw.throttle, 0, 1),
                                     device == Device::keyboard ? 4 : 500);
        filtered.brake =
            approach(filtered.brake, limited(raw.brake, 0, 1), device == Device::keyboard ? 7 : 500);
        car.tick(filtered, Plane{});
        // Preview only. Sign follows the reference subframe API.
        ffb = approach(ffb, limited(-car.ffb, -1, 1), 12);
        log[ticks % log.size()] = {ticks + 1, car.p,    car.v,           car.drive.rpm, ffb,
                                   car.load,  car.spin, car.temperature, car.wear};
        ++ticks;
    }
    void frame(double dt, Pedals raw, Device device) {
        if (paused || !std::isfinite(dt) || dt <= 0) {
            ffb = 0;
            return;
        }
        bool first = true;
        clock.frame(dt, [&] {
            if (first) {
                previousPosition = car.p;
                previousRotation = car.q;
            }
            first = !first;
            step(raw, device);
        });
    }
};
} // namespace taw
