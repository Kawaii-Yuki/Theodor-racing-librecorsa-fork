#include "../core/steering.hpp"
#include <fstream>
#include <iostream>
using namespace taw;
int main(int argc, char **argv) {
    if (argc != 2)
        return 2;
    std::ifstream input(argv[1]);
    double peak = 0, align = 0, twist = 0;
    Twist t[2];
    for (int i = 0; i < 8000; i++) {
        double r[38];
        for (double &x : r)
            if (!(input >> x) || !std::isfinite(x))
                return 2;
        if (r[0] != i % 2)
            return 3;
        Upright u{r[1], r[2], r[3], r[4], r[5], r[6], r[7]};
        double m = u.torque({r[16], r[17], r[18]}, {r[19], r[20], r[21]}, {r[22], r[23], r[24]}, r[8],
                            r[9], r[10], r[11] + r[12], r[13]);
        double a = std::sqrt(.64 * r[25] - r[25] * r[25]);
        double z = pneumatic(r[9], a, r[26]);
        if (i < 2)
            t[i].state = r[37];
        double mt = t[i % 2].step(r[30], r[31], r[32], r[33], r[34], r[35], r[36]);
        twist = std::max(twist, std::abs(mt - r[12]));
        if (!std::isfinite(m + z + mt))
            return 4;
        peak = std::max(peak, std::abs(m - r[15]));
        align = std::max(align, std::abs(z - r[11]));
    }
    std::cout << "kingpin Nm " << peak << " pneumatic Nm " << align << " twist Nm " << twist << "\n";
    return twist > 1e-8 || peak > 1e-9 || align > 1e-9;
}
