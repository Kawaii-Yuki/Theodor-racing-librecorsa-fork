#include "../core/race.hpp"
using namespace taw;
int main() {
    Circuit c;
    c.update({0, 0, 1}, {}, 1);
    if (c.next != 1 || c.laps)
        return 1;
    auto lap = [&] {
        for (size_t i = 0; i < c.gates.size(); i++) {
            V a = c.gates[i], d = c.gates[(i + 1) % c.gates.size()] - a;
            for (int k = 0; k < 20; k++)
                c.update(a + d * (k / 20.), a + d * ((k + 1) / 20.), .05);
        }
    };
    lap();
    if (c.laps != 1 || std::abs(c.best - 10) > 1e-8)
        return 2;
    c.update({}, {100, 0, 0}, .5);
    lap();
    if (c.laps != 1 || c.invalid)
        return 3;
    lap();
    if (c.laps != 2 || std::abs(c.best - 9) > 1e-8)
        return 4;
    Setup s;
    Session session;
    s.change(0, 1);
    for (int i = 0; i < 50; i++) {
        s.change(1, 1);
        s.change(2, -1);
    }
    s.apply(session);
    return !(session.car.drive.layout == Layout::all && s.wing == .8 && s.bodyWidth == 1.6);
}
