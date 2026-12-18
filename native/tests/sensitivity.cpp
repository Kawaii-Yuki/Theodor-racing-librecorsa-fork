#include "../core/vehicle.hpp"
#include <iostream>
using namespace taw;
// Compare two independent runs. Diagnostic only, does not replace reference comparison.
int main() {
    for (int steps : {4, 8, 16, 32})
        for (double falloff : {1., .8}) {
            Vehicle car(10);
            for (auto &t : car.tyres)
                t.shape = Tyre::fit(falloff);
            car.settle(10);
            auto other = car;
            other.v.x += 1e-12;
            int iw = -1, ifb = -1;
            double mw = 0, mf = 0;
            for (int i = 0; i < 1000; i++) {
                Pedals u{i < 500 ? .4 : 0., i >= 750 ? .35 : 0., i >= 500 && i < 750 ? .08 : 0.};
                car.tick(u, Plane{}, steps);
                other.tick(u, Plane{}, steps);
                for (int j = 0; j < 4; j++) {
                    double w = std::abs(car.spin[j] - other.spin[j]);
                    if (!std::isfinite(w))
                        return 2;
                    if (w > 1 && iw < 0)
                        iw = i;
                    mw = std::max(mw, w);
                }
                double f = std::abs(car.ffb - other.ffb);
                if (!std::isfinite(f))
                    return 2;
                if (f > .5 && ifb < 0)
                    ifb = i;
                mf = std::max(mf, f);
            }
            std::cout << "steps " << steps << " falloff " << falloff << " first wheel " << iw
                      << " first ffb " << ifb << " peak " << mw << " " << mf << "\n";
        }
}
