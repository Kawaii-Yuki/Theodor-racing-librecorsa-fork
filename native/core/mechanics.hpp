#pragma once
// Patch and brush adapted from LibreCorsa MIT, Copyright (c) 2026 KhazP.
// See root LICENSE. Synthetic dry tyre, no falloff.
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
namespace taw {
struct V {
    double x{}, y{}, z{};
    V operator+(V b) const { return {x + b.x, y + b.y, z + b.z}; }
    V operator-(V b) const { return {x - b.x, y - b.y, z - b.z}; }
    V operator*(double k) const { return {x * k, y * k, z * k}; }
    double dot(V b) const { return x * b.x + y * b.y + z * b.z; }
    V cross(V b) const { return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x}; }
    V unit() const {
        double n = std::sqrt(dot(*this));
        return n > 1e-12 ? *this * (1 / n) : V{};
    }
    V ue() const { return {z, -x, y}; }
};
struct Q {
    V v{};
    double w = 1;
    Q operator*(Q b) const { return {b.v * w + v * b.w + v.cross(b.v), w * b.w - v.dot(b.v)}; }
    Q unit() const {
        double n = std::sqrt(v.dot(v) + w * w);
        return n > 1e-12 ? Q{v * (1 / n), w / n} : Q{};
    }
    V rot(V a) const { return a + v.cross(a * w + v.cross(a)) * 2; }
    Q ue() const { return {v.ue() * -1, w}; }
    Q integrate(V local, double h) const { return (*this * Q{local * (h * .5), 1}).unit(); }
};
template <size_t N> double lut(const std::array<double, N> &a, double i) {
    static_assert(N > 1);
    if (!std::isfinite(i))
        return NAN;
    i = std::clamp(i, 0., double(N - 1));
    auto j = std::min(size_t(i), N - 2);
    return std::lerp(a[j], a[j + 1], i - j);
}
struct Hit {
    double h;
    V n;
};
// Query returns optional height in metres. f is a unit XZ vector.
template <class Ground> std::optional<Hit> patch(Ground &&ground, V p, V f) {
    constexpr double l = .1, b = .08, r = .32;
    V side{f.z, 0, -f.x};
    auto c = ground(p);
    if (!c)
        return {};
    double cam = r - std::sqrt(r * r - l * l);
    auto axis = [&](V dir, double span) {
        auto a = ground(p + dir * span), d = ground(p - dir * span);
        double u = a ? *a - *c : d ? *c - *d : 0, v = d ? *d - *c : -u;
        double s = u * v < 0 ? std::copysign(std::min(std::abs(u), std::abs(v)), u) : 0;
        u = std::max(-cam, u - s);
        v = std::max(-cam, v + s);
        return std::array{(s + (u - v) * .5) / span, (u + v) * .5, std::max(u, v) - cam};
    };
    auto a = axis(f, l), d = axis(side, b);
    V g = f * a[0] + side * d[0];
    if (g.dot(g) > 1)
        g = g.unit();
    return Hit{*c + std::max({0., a[1], a[2], d[1]}), (V{0, 1, 0} - g).unit()};
}
inline V friction(double k, double a, double load) {
    if (load <= 0)
        return {};
    double rolling = std::max(.001, 1 + k), x = k / rolling, y = a / rolling, s = std::hypot(x, y);
    if (s < 1e-9)
        return {};
    auto curve = [&](double peak) {
        double u = std::max(0., 1 - s / peak);
        return 1 - u * u * u;
    };
    double cap = load * std::pow(load / 3000., -.1);
    return {cap * curve(.1) * x / s, 0, cap * curve(.12) * y / s};
}
} // namespace taw
