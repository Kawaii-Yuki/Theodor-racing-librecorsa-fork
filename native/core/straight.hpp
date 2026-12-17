#pragma once
// Synthetic longitudinal fixture. Brush law adapted from LibreCorsa brush-tyre.ts.
// Copyright (c) 2026 KhazP. MIT, see repository LICENSE.
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace taw {
struct State {
    double distance = 0, speed = 10;
    std::array<double,4> omega{10/.31,10/.31,10/.31,10/.31};
};

// Pure longitudinal slip, no falloff, fixed load, positive speed only.
inline double brush(double kappa) {
    const double slip = kappa / std::max(.001, 1.0 + kappa);
    if (std::abs(slip) < 1e-9) return 0;
    const double free = std::max(0.0, 1.0 - std::abs(slip)/.1);
    return std::copysign(1.0 - free*free*free, slip);
}

inline void advance(State& s, double wheel_torque_nm, unsigned subdivisions=4) {
    if (!subdivisions || !std::isfinite(wheel_torque_nm))
        throw std::invalid_argument("invalid step");
    const double dt = .002/subdivisions;
    for (unsigned j=0; j<subdivisions; ++j) {
        if (!(s.speed>0)) throw std::domain_error("forward motion required");
        double total=0;
        for (auto& w: s.omega) {
            const double force = (1200*9.81/4)*.95*brush((w*.31-s.speed)/s.speed);
            w += (wheel_torque_nm-force*.31)*dt/1.6;
            total += force;
        }
        s.speed += total*dt/1200;
        s.distance += s.speed*dt;
    }
}
}
