#include "../core/mechanics.hpp"
#include "../core/sweep.hpp"
#include "../core/linkage.hpp"
#include <fstream>
#include <iostream>
using namespace taw;
int main(int argc, char **argv) {
    if (argc != 2)
        return 2;
    std::ifstream in(argv[1]);
    Q q = Q{{1, 2, 3}, 4}.unit();
    V a{1, 3, 5};
    V delta = q.rot(a).ue() - q.ue().rot(a.ue());
    if (delta.dot(delta) > 1e-24 || Q{{}, 0}.unit().w != 1 || lut(toe, -1) != toe.front() ||
        lut(toe, 20) != toe.back())
        return 1;
    if (patch([](V) -> std::optional<double> { return {}; }, {}, {0, 0, 1}))
        return 1;
    if (friction(1, 0, 0).x != 0 || friction(1, 0, 6000).x >= 6000)
        return 1;
    double e[5]{};
    auto check = [&](int n, double err) {
        e[n] = std::isfinite(err) ? std::max(e[n], std::abs(err)) : INFINITY;
    };
    for (int i = 0; i < 55; i++) {
        char type;
        double x, y, z, b, c;
        if (!(in >> type >> x >> y >> z))
            return 2;
        if (i < 33 && type == 'K' && in >> b) {
            auto l = linkage(x, 0, -1, .306);
            if (!(std::abs(l.lean - y) < 1e-10 && std::abs(l.kp.angle - z) < 1e-10))
                return 8;
            check(0, lut(camber, x * 100 + 8) - y);
            check(1, lut(toe, x * 100 + 8) - z);
            check(2, lut(rollHeight, x * 100 + 8) - b);
        } else if (i >= 33 && i < 51 && type == 'T' && in >> b) {
            V f = friction(x, y, 3000);
            check(3, f.x / 3000 - z);
            check(3, f.z / 3000 - b);
        } else if (i >= 51 && type == 'P' && in >> b >> c) {
            auto h = patch([](V p) -> std::optional<double> { return .03 * p.x + (p.z >= 0 ? .05 : 0); },
                           {0, 0, x}, {0, 0, 1});
            if (!h)
                return 1;
            check(4, h->h - y);
            check(4, h->n.x - z);
            check(4, h->n.y - b);
            check(4, h->n.z - c);
        } else
            return 2;
    }
    for (double v : e)
        std::cout << v << " ";
    std::cout << "\n";
    return !(e[0] < .0001 && e[1] < .0001 && e[2] < .005 && e[3] < 1e-12 && e[4] < 1e-12);
}
