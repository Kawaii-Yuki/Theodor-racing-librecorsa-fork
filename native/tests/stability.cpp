#include "../core/tyre.hpp"
#include <iostream>
using namespace taw;
constexpr double I = 1.3, Fz = 3000, depth = Fz / 205000, R = .32 - depth / 3, L = .25;
constexpr double pi = std::numbers::pi;
struct Pair {
    double k, w;
};
// Local tangent matrix at steady rolling. Fixed road speed and normal load.
// The tyre relaxes against old wheel speed. Reaction torque uses the new slip.
Pair advance(Pair p, double dt, double speed) {
    Tyre t;
    t.k = p.k;
    auto out = t.solve(dt, speed, 0, p.w + speed / R, R, Fz, depth, 0, 0, true, 1);
    return {t.k, p.w - dt * R * out.x / I};
}
double radius(double trace, double determinant) {
    double discriminant = trace * trace - 4 * determinant;
    return discriminant < 0 ? std::sqrt(determinant) : .5 * (std::abs(trace) + std::sqrt(discriminant));
}
int main() {
    double C = Tyre::fit(1), K = Fz * C * std::tan(pi / (2 * C)) / .1;
    std::cout << "K=" << K << " N/slip, critical dt ms "
              << 1000 * (I * 10 + std::sqrt(I * I * 100 + 4 * R * R * K * I * L)) / (R * R * K) << "\n";
    for (double h : {.0005, .00025, .000125, .0000625}) {
        double a = L / (L + 10 * h), b = h * R / (L + 10 * h), c = h * R * K / I;
        double rho = radius(1 + a - b * c, a);
        constexpr double e = 1e-9;
        auto u = advance({e, 0}, h, 10), v = advance({0, e}, h, 10);
        double actual = radius((u.k + v.w) / e, (u.k * v.w - v.k * u.w) / (e * e));
        std::cout << "dt=" << h << " analytic=" << rho << " numeric=" << actual << "\n";
        if (!(std::abs(actual - rho) < .0001 && (rho > 1) == (h > .00026)))
            return 1;
    }
    // Same slip through zero speed, the fade boundary and reverse. No division by vx.
    for (double speed : {-4.00000001, -4., -3.99999999, -1e-9, 0., 1e-9, 3.99999999, 4., 4.00000001}) {
        auto fixed = advance({0, 0}, .000125, speed);
        if (!(std::abs(fixed.w) < 1e-10 && std::abs(fixed.k) < 1e-12))
            return 2;
        auto plus = advance({0, .0001}, .000125, speed), minus = advance({0, -.0001}, .000125, -speed);
        if (!(plus.k > 0 && plus.w < .0001 && std::abs(plus.w + minus.w) < 1e-10))
            return 3;
    }
    for (double threshold : {1e-6, 1.}) {
        double fx[2];
        for (int j = 0; j < 2; j++) {
            Tyre t;
            t.k = .1 * threshold * (j ? 1 + 1e-10 : 1 - 1e-10);
            auto out = t.solve(.000125, 0, 0, 0, R, Fz, depth, 0, 0, true, 1);
            fx[j] = out.x;
            if (!std::isfinite(out.x + out.y + out.mz))
                return 4;
        }
        std::cout << "normalised slip " << threshold << " force jump N " << fx[1] - fx[0] << "\n";
    }
    Tyre free;
    free.k = .2;
    free.twist.state = .02;
    auto air = free.solve(.000125, 0, 0, 30, R, 0, 0, 0, 0, true, 1);
    if (air.x || air.y || air.mz || free.twist.state)
        return 5;
    return 0;
}
