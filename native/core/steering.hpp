#pragma once
// Adapted from steering-torque.ts and VehiclePhysics.ts, KhazP 2026 MIT.
#include "mechanics.hpp"
namespace taw {
struct Upright {
    double inward, angle, radius, kpi, caster, scrub, trail;
    // All directions in body axes (+X left,+Y up,+Z forward).
    double torque(V n, V f, V left, double fx, double fy, double fz, double mz, double mx) const {
        V k = V{inward * std::tan(kpi), 1, -std::tan(caster)}.unit();
        Q turn{k * std::sin(angle * .5), std::cos(angle * .5)};
        V centre = turn.rot({-inward * scrub, radius, -trail});
        V axle = turn.rot({1, 0, 0});
        V contact = centre + (axle * axle.dot(n) - n).unit() * radius;
        return k.dot(contact.cross(f * fx + left * fy + n * fz) + n * mz + f * mx);
    }
};
inline double pneumatic(double fy, double a, double slip) {
    return -fy * (a / 3) * std::max(0., 1 - slip);
}
struct Twist {
    double state{}, prev{};
    double step(double h, double psi, double speed, double a, double capacity, double ca, double ck) {
        constexpr double b = .42 * .22;
        a = std::max(.005, a);
        double d = std::hypot(a, b);
        double arm = (2 * a * b * d + a * a * a * std::asinh(b / a) + b * b * b * std::asinh(a / b)) /
                     (6 * a * b);
        double tread = ca * (a * a + b * b) / (3 * a),
               carcass = (ca * a * a / .3 + ck * b * b / .25) / 3;
        if (!(tread > 0 && carcass > 0)) {
            state = 0;
            return 0;
        }
        double stiffness = tread * carcass / (tread + carcass), limit = arm * capacity;
        state =
            std::clamp((state + h * psi) / (1 + h * speed / a), -limit / stiffness, limit / stiffness);
        return -std::clamp(stiffness * (state + .03 * (psi - speed * state / a)), -limit, limit);
    }
};
} // namespace taw
