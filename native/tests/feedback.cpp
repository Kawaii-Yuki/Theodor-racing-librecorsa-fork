#include "../core/vehicle.hpp"
#include <fstream>
#include <iomanip>
#include <iostream>
using namespace taw;
int main(int argc, char **argv) {
    if (argc != 3)
        return 2;
    std::ifstream ts(argv[1]);
    std::ofstream out(argv[2]);
    if (!ts || !out)
        return 2;
    constexpr const char *names[] = {"vx",    "vy",    "load",  "roll",  "vs",    "k",
                                     "a",     "slip",  "fx",    "fy",    "align", "twist",
                                     "state", "omega", "shaft", "brake", "ffb"};
    constexpr int n = 17;
    using Row = std::array<double, n>;
    Row minimum, maximum, peak{};
    minimum.fill(1e30);
    maximum.fill(-1e30);
    int steps = 0, first[17]{}, mismatch[5]{}, counts[5]{};
    bool bad = false;
    out << "substep,wheel";
    for (auto name : names)
        out << ",ts_" << name << ",cpp_" << name;
    out << "\n" << std::setprecision(17);
    auto sample = [&](int, const Vehicle &v) {
        int j = steps++ - 1200;
        for (int i = 0; i < 4; i++) {
            auto &t = v.tyres[i];
            Row a{}, b{t.vx,
                       t.vy,
                       v.load[i],
                       v.rollingR[i],
                       t.slipSpeed,
                       t.k,
                       t.a,
                       t.slipNorm,
                       t.forceX,
                       t.forceY,
                       t.aligning,
                       t.torsion,
                       t.twist.state,
                       v.spin[i],
                       v.drive.shaftNm[i],
                       v.drive.brakeNm[i],
                       std::clamp(v.rack / 600., -1., 1.)};
            for (double &x : a)
                if (!(ts >> x)) {
                    bad = true;
                    return;
                }
            out << j << "," << i;
            for (int l = 0; l < n; l++) {
                if (!std::isfinite(a[l] + b[l]))
                    bad = true;
                out << "," << a[l] << "," << b[l];
                double delta = std::abs(a[l] - b[l]);
                if (j >= 0) {
                    minimum[l] = std::min(minimum[l], a[l]);
                    maximum[l] = std::max(maximum[l], a[l]);
                    if (delta > 1e-6 && !first[l])
                        first[l] = j + 1;
                    peak[l] = std::max(peak[l], delta);
                }
            }
            out << "\n";
            auto flags = [](Row x) {
                return std::array{std::abs(x[0]) < 4, x[2] <= 0, x[7] <= 1e-6, std::abs(x[16]) >= 1,
                                  x[7] >= 1};
            };
            auto f = flags(a), g = flags(b);
            if (j >= 0)
                for (int k = 0; k < 5; k++) {
                    counts[k] += f[k];
                    if (f[k] != g[k] && !mismatch[k])
                        mismatch[k] = j + 1;
                }
        }
    };
    Vehicle v(10);
    v.settle(10, sample);
    for (int i = 0; i < 1000; i++)
        v.tickObserved({i < 500 ? .4 : 0., i >= 750 ? .35 : 0., i >= 500 && i < 750 ? .08 : 0.}, Plane{},
                       4, sample);
    if (bad || steps != 5200 || !(ts >> std::ws).eof() || !out.flush())
        return 2;
    for (int i = 0; i < n; i++)
        std::cout << names[i] << " " << minimum[i] << ".." << maximum[i] << " first>1e-6 "
                  << first[i] - 1 << " peak " << peak[i] << "\n";
    for (int i = 0; i < 5; i++)
        std::cout << "branch " << i << " reference rows " << counts[i] << " first mismatch "
                  << mismatch[i] - 1 << "\n";
}
