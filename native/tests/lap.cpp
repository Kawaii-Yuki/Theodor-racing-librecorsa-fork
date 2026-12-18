#include "../core/race.hpp"
#include <iostream>
#include <fstream>
using namespace taw;
// Feedback driver exercises physical acceleration, steering and timing. No state injection.
int main(int argc, char **argv) {
    std::ofstream file;
    if (argc == 2) {
        file.open(argv[1]);
        if (!file)
            return 2;
        file << "layout,tick,x_m,z_m,speed_ms,steer,throttle,brake,ffb_norm,rpm,gate,error_m,temp_lf_C,"
                "wear_lf\n";
    }
    for (auto drive : {Layout::rear, Layout::front, Layout::all}) {
        Session sim;
        Setup setup;
        setup.drive = drive;
        setup.apply(sim);
        Circuit track;
        double peak = 0;
        for (int i = 0; i < 60000 && !track.laps; i++) {
            auto &car = sim.car;
            V p = car.p;
            p.y = 0;
            V goal = track.gates[track.next], next = track.gates[(track.next + 1) % track.gates.size()];
            V prev = track.gates[(track.next + track.gates.size() - 1) % track.gates.size()];
            V direction = (goal - prev).unit();
            double remaining = (goal - p).dot(direction);
            constexpr double look = 9;
            V target = remaining < look ? goal + (next - goal).unit() * (look - remaining)
                                        : goal - direction * (remaining - look);
            V d = target - p, forward = car.q.rot({0, 0, 1});
            double curvature = 2 * forward.cross(d).y / std::max(1., d.dot(d));
            double speed = std::sqrt(car.v.dot(car.v));
            double demand = std::clamp((remaining - 12) * .25, 0., 7.) + 6;
            double steer = std::clamp(-std::atan(2.6 * curvature) / .48869219, -1., 1.);
            Pedals controls{std::clamp(.1 + .25 * (demand - speed), 0., 1.),
                            std::clamp(.3 * (speed - demand), 0., 1.), steer};
            sim.step(controls, Device::wheel);
            track.update(p, car.p, .002);
            double e = track.distance(car.p);
            peak = std::max(peak, e);
            if (file.is_open() && i % 10 == 0)
                file << int(drive) << ',' << sim.ticks << ',' << car.p.x << ',' << car.p.z << ','
                     << speed << ',' << steer << ',' << controls.throttle << ',' << controls.brake << ','
                     << sim.ffb << ',' << car.drive.rpm << ',' << track.next << ',' << e << ','
                     << car.temperature[0] << ',' << car.wear[0] << '\n';
            if (track.invalid || !std::isfinite(speed + e)) {
                std::cerr << "invalid " << i << " gate " << track.next << " error " << e << " speed "
                          << speed << "\n";
                return 3;
            }
        }
        std::cout << "layout " << int(drive) << " lap " << track.best << " s max offset " << peak
                  << " m gate " << track.next << "\n";
        if (!track.laps || !(track.best > 0))
            return 4;
    }
}
