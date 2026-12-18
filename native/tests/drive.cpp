#include "../core/drive.hpp"
#include <numeric>
using namespace taw;
int main() {
    for (Layout mode : {Layout::front, Layout::rear, Layout::all}) {
        Drive d{mode};
        Wheels w{20, 30, 40, 50};
        for (double t : {-500., 0., 500.}) {
            auto a = d.distribute(t, w);
            if (std::abs(std::accumulate(a.begin(), a.end(), 0.) - t) > 1e-10)
                return 1;
            if (mode == Layout::rear && (a[0] || a[1]))
                return 2;
            if (mode == Layout::front && (a[2] || a[3]))
                return 3;
            for (int i : {0, 2})
                if ((a[i] - a[i + 1]) * (w[i] - w[i + 1]) > 0)
                    return 4;
        }
        auto drive = d.step(.0005, 1, w);
        double watts = std::inner_product(w.begin(), w.end(), drive.begin(), 0.);
        if (!(watts > 0 && watts <= d.rpm / 9.54929658 * lut(Drive::torque, d.rpm * .001)))
            return 5;
        d.step(.0005, 1, {70, 70, 70, 70});
        if (d.gear != 1 || !d.shift)
            return 6;
        for (int i = 0; i < 210; i++)
            d.step(.0005, 0, {});
        if (d.gear != 0)
            return 7;
    }
    for (double w : {-20., -.01, 0., .01, 20.}) {
        double b = Drive::brake(w, 1, true, .0005);
        if (b * w < 0 || std::abs(b) > std::abs(w) || (w && b == w))
            return 8;
    }
}
