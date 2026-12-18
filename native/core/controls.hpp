#pragma once
#include "vehicle.hpp"
namespace taw {
enum class Device { keyboard, pad, wheel };
inline double limited(double x, double lo, double hi) {
    return std::isfinite(x) ? std::clamp(x, lo, hi) : 0;
}
inline double approach(double old, double value, double rate) {
    return old + std::clamp(value - old, -rate * .002, rate * .002);
}
struct Profile {
    double rise, release, speedGain, throttle, brake, dead;
    bool smooth = true, counter = false, absOn = false, tcs = false, esc = false;
};
struct Controls {
    std::array<Profile, 3> profiles{{{1.65, 5.5, .003, 2.8, 5, 0, true, true, true, true, true},
                                     {4, 7, .0015, 500, 500, .08, true, false, true, true, false},
                                     {1000, 1000, 0, 500, 500, 0, false}}};
    Pedals intent{};
    Wheels pressure{1, 1, 1, 1};
    double traction = 1;
    Device last = Device::keyboard;
    Pedals process(Pedals u, Device device, Vehicle &car) {
        const auto &p = profiles[int(device)];
        if (last != device) {
            intent = {};
            pressure.fill(1);
            traction = 1;
            last = device;
        }
        V local = Q{car.q.v * -1, car.q.w}.rot(car.v);
        double speed = std::abs(local.z);
        u = {limited(u.throttle, 0, 1), limited(u.brake, 0, 1), limited(u.steer, -1, 1)};
        if (p.smooth) {
            double target =
                std::copysign(std::max(0., std::abs(u.steer) - p.dead) / (1 - p.dead), u.steer);
            target /= 1 + p.speedGain * speed * speed;
            bool returning = intent.steer * target < 0 || std::abs(target) < std::abs(intent.steer);
            intent.steer = approach(intent.steer, target, returning ? p.release : p.rise);
            intent.throttle = approach(intent.throttle, u.throttle, p.throttle);
            intent.brake = approach(intent.brake, u.brake, p.brake);
        } else
            intent = u;
        Pedals out = intent;
        const double desired = std::clamp(-intent.steer * .48869219 * speed / 2.6,
                                          -9. / std::max(speed, 1.), 9. / std::max(speed, 1.));
        const double error = car.omega.y - desired;
        const bool moving = local.z > 4;
        if (p.counter && moving && error * car.omega.y > 0) {
            const double slide = std::atan2(-local.x, speed);
            if (std::abs(slide) > .035 && slide * error > 0)
                out.steer = limited(out.steer + limited(1.6 * slide, -.42, .42), -1, 1);
        }
        const bool unstable = p.esc && moving && std::abs(error) > .18;
        double excess = 0;
        for (int i = 0; i < 4; ++i) {
            bool driven =
                car.drive.layout == Layout::all || (i < 2) == (car.drive.layout == Layout::front);
            if (driven && car.load[i] > 100)
                excess = std::max(excess, car.ratio[i]);
            double request = out.brake;
            // Left (+X) braking gives positive yaw. Use outer front for oversteer.
            int wheel = (error * car.omega.y > 0 ? 0 : 2) + (error > 0 ? 1 : 0);
            if (unstable && i == wheel)
                request = std::max(request, std::min(.55, (std::abs(error) - .18) * 1.5));
            if (p.absOn && local.z > 2 && request > 0)
                pressure[i] = limited(
                    pressure[i] + .002 * limited((car.ratio[i] + .18) * 160, -32., 10.), 0., 1.);
            else
                pressure[i] = 1;
            car.drive.brakeDelta[i] = request * pressure[i] - out.brake;
        }
        if (p.tcs && local.z >= 0 && out.throttle > 0)
            traction = approach(traction, excess > .14 ? 0. : 1., excess > .14 ? 12. : 2.);
        else
            traction = 1;
        out.throttle *= traction * (unstable ? .55 : 1.);
        return out;
    }
};
} // namespace taw
