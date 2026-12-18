#include "../core/vehicle.hpp"
#include <fstream>
#include <iostream>
#include <iomanip>
#include <bit>
#include <cstdint>
using namespace taw;
int main(int argc, char **argv) {
    if (argc != 2 && argc != 3)
        return 2;
    std::ifstream in(argv[1]);
    Vehicle car(10);
    if (argc == 3)
        for (auto &t : car.tyres)
            t.shape = Tyre::fit(.8);
    bool found[12]{}, bad = false;
    std::cout << std::setprecision(14);
    auto observe = [&](int j, const Vehicle &s) {
        if (j < 2) {
            std::cout << j << " pose " << s.p.y << " " << s.v.y << " " << s.v.z << " angular "
                      << s.omega.x << " " << s.omega.y << " " << s.omega.z << "\n";
            for (int k = 0; k < 4; k++)
                std::cout << k << " " << s.spin[k] << " " << s.vertical[k] << " " << s.tyres[k].vx << " "
                          << s.load[k] << "\n";
        }
        for (int i = 0; i < 2; i++) {
            double r[38]{};
            for (auto &x : r)
                if (!(in >> x) || !std::isfinite(x)) {
                    bad = true;
                    return;
                }
            auto g = s.contact[i];
            double a[] = {g.steer,   g.radius, g.fx,   g.fy,   g.fz,     g.mz,
                          g.kingpin, g.depth,  g.slip, g.spin, g.height, g.psi};
            double b[] = {r[2],  r[3],  r[8],  r[9],  r[10], r[11] + r[12],
                          r[15], r[25], r[26], r[27], r[28], r[31]};
            const char *names[] = {"steer",   "radius", "Fx",   "Fy",   "Fz",     "Mz",
                                   "kingpin", "depth",  "slip", "spin", "height", "psi"};
            for (int n = 0; n < 12; n++) {
                if (i == 0 && j <= 1 && a[n] != b[n]) {
                    auto x = std::bit_cast<std::uint64_t>(a[n]), y = std::bit_cast<std::uint64_t>(b[n]);
                    std::cout << "initial LF step " << j << " " << names[n] << " abs "
                              << std::abs(a[n] - b[n]);
                    if (std::signbit(a[n]) == std::signbit(b[n]))
                        std::cout << " ULP " << (x > y ? x - y : y - x);
                    std::cout << "\n";
                }
                if (!std::isfinite(a[n]))
                    bad = true;
                if (!found[n] && std::abs(a[n] - b[n]) > 1e-10) {
                    found[n] = true;
                    std::cout << names[n] << " step " << j << " wheel " << i << " cpp " << a[n] << " ts "
                              << b[n] << " delta " << a[n] - b[n] << "\n";
                }
            }
        }
    };
    car.settle(10, observe);
    std::cout << "release " << car.p.y << " " << car.v.x << " " << car.q.v.x << "\n";
    for (bool &v : found)
        v = false;
    for (int j = 0; j < 4000; j++) {
        int i = j / 4;
        Pedals p{i < 500 ? .4 : 0., i >= 750 ? .35 : 0., i >= 500 && i < 750 ? .08 : 0.};
        if (j % 4 == 0) {
            double cmd = -28 * std::numbers::pi / 180 * p.steer;
            car.steerRate = (cmd - car.command) / .002;
            car.command = cmd;
        }
        car.sub(.0005, p, Plane{});
        observe(j + 1200, car);
        if (j % 4 == 3)
            car.updateWear();
    }
    return bad ? 2 : 0;
}
