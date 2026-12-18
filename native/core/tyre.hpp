#pragma once
#include "steering.hpp"
#include <numbers>
namespace taw {
// Dry synthetic subset of MIT VehiclePhysics.ts. No outside tyre tables.
struct Tyre {
    double shape = 1.0001;
    static double fit(double falloff) {
        double lo = 1.0001, hi = 1.99;
        for (int i = 0; i < 60; i++) {
            double c = .5 * (lo + hi);
            if (std::sin(c * std::atan(3 * std::tan(std::numbers::pi / (2 * c)))) > falloff)
                lo = c;
            else
                hi = c;
        }
        return .5 * (lo + hi);
    }
    double contactGrip=1;
    double vy{}, slipSpeed{}, aligning{}, torsion{}, forceX{}, forceY{};
    double slipNorm{}, k{}, a{}, length{}, vx{}, lastRadius = .32;
    Twist twist;
    struct Output {
        double x, y, mz, mx;
    };
    Output solve(double h, double speed, double lateral, double spin, double roll, double n,
                 double depth, double lean, double rate, bool magic, double grip) {
        contactGrip=grip;
        vx = speed;
        vy = lateral;
        slipSpeed = spin * roll - speed;
        forceX = forceY = torsion = aligning = 0;
        if (n <= 0) {
            k *= .9;
            a *= .9;
            twist.state = 0;
            slipNorm = length = 0;
            return {};
        }
        double x = std::max(.05, n / 3000), loadFactor = 5 * x / (4 + x * x),
               cap = std::pow(x, .9 - 1.) * grip * n;
        double absV = std::abs(speed), vs = spin * roll - speed;
        k = std::clamp((k + h * vs / .25) / (1 + h * absV / .25), -5., 5.);
        double ry = .3 * loadFactor;
        a = std::clamp((a + h * lateral / ry) / (1 + h * absV / ry), -5., 5.);
        constexpr double pi = std::numbers::pi;
        double peak0 = std::tan(7 * pi / 180),
               peak = peak0 * std::pow(x, .9 - 1.) * std::max(150., n) / (3000 * loadFactor);
        double sx = k / .1, sy = a / peak, s = std::hypot(sx, sy);
        // fitMagicFormula(1) converges to its lower boundary.
        const double C = shape;
        double B = std::tan(pi / (2 * C)), cf = C * B;
        double scale = s > 1e-6 ? std::sin(C * std::atan(B * s)) / s : cf;
        double fx = cap * (sx * scale), fy = -cap * (sy * scale);
        if (!magic) {
            V out = friction(k, -a, n) * grip;
            fx = out.x;
            fy = out.z;
            cf = 3;
            peak0 = .12;
            s = std::hypot(k, a) / (.12 * std::max(.001, 1 + k));
        }
        slipNorm = s;
        double fade = .3 * cap * std::max(0., 1 - absV / 4);
        double limit = std::max(cap, std::hypot(fx, fy));
        fx += fade * vs;
        fy -= fade * lateral;
        double div = std::max(1., std::hypot(fx, fy) / limit);
        fx /= div;
        fy /= div;
        depth = std::clamp(depth, 0., .32);
        length = std::sqrt(.64 * depth - depth * depth);
        double mt = twist.step(h, rate, absV, length, cap, cap * cf / peak0, cap * cf / .1);
        double mx = n * std::clamp(-.077 * std::sin(lean) + fy / std::max(500., n) * .018, -.099, .099);
        forceX = fx;
        forceY = fy;
        aligning = pneumatic(fy, length, s);
        torsion = mt;
        return {fx, fy, aligning + torsion, mx};
    }
};
inline V texture(V p, double length) {
    V result{};
    constexpr double pi = std::numbers::pi;
    auto sinc = [](double t) { return t == 0 ? 1 : std::sin(t) / t; };
    const double ratio = std::pow(25., .2), half = std::sqrt(ratio);
    for (int i = 0; i < 6; i++) {
        double n = 1 / (5 / std::pow(ratio, i)), angle = (i + .5) * (pi * (3 - std::sqrt(5.)));
        double k = 2 * pi * n, x = k * std::cos(angle), z = k * std::sin(angle);
        double u = k * length * 1024 / 12, j = std::floor(u);
        double amp = std::sqrt(2 * (4e-6 * std::pow(.1 / n, 2)) * (n * (half - 1 / half))) *
                     std::lerp(sinc(j * 12 / 1024), sinc((j + 1) * 12 / 1024), u - j);
        double arg = p.x * x + p.z * z + 2 * pi * std::fmod(i * std::sqrt(2.), 1.);
        double c = amp * std::cos(arg);
        result = result + V{x * c, amp * std::sin(arg), z * c};
    }
    return result;
}
} // namespace taw