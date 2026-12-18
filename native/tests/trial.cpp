#include "../core/vehicle.hpp"
#include <fstream>
#include <string>
#include <iostream>
using namespace taw;
int main(int argc, char **argv) {
    if (argc != 2 && argc != 3)
        return 2;
    const std::string mode = argc == 3 ? argv[2] : "";
    const bool refined = mode == "--resolution=16" || mode == "--refined-scenarios";
    const int steps = mode == "--resolution=8" ? 8 : refined ? 16 : mode == "--resolution=32" ? 32 : 4;
    if (steps == 4 && argc == 3 && std::string(argv[2]) != "--scenarios" &&
        std::string(argv[2]) != "--finite-shape")
        return 2;
    std::ifstream csv(argv[1]);
    Vehicle rest, air, run(10), fine(10), coarse(10), kerb(10), circle(12);
    if (refined)
        for (auto *car : {&run, &coarse, &fine, &air, &rest, &kerb, &circle})
            car->integration = Vehicle::Integration::Refined;
    if (argc == 3 && std::string(argv[2]) == "--finite-shape") {
        for (auto *car : {&run, &fine, &coarse})
            for (auto &tyre : car->tyres)
                tyre.shape = Tyre::fit(.8);
    }
    if (refined)
        run.settle(10);
    else
        run.settle(10, steps);
    coarse.settle(10, steps);
    fine.settle(10, steps);
    Clock clock;
    int ticks = 0;
    for (int i = 0; i < 60; i++)
        clock.frame(1. / 60, [&] { ticks++; });
    if (ticks != 500 || clock.frame(1, [] {}) != 25)
        return 3;
    int fw = -1, ff = -1, iw = -1, tf = -1, tw = -1;
    double maxP = 0, maxV = 0, maxW = 0, maxQ = 0, maxF = 0, peak = 0;
    for (int i = 0; i < 1000; i++) {
        rest.tick({}, Plane{});
        if (i < 50)
            air.tick({}, [](V) -> std::optional<double> { return {}; });
        kerb.tick({},
                  [](V p) -> std::optional<double> { return p.x > 0 && p.z > 5 && p.z < 6 ? .04 : 0.; });
        peak = std::max(peak, kerb.load[0]);
        Pedals u{i < 500 ? .4 : 0., i >= 750 ? .35 : 0., i >= 500 && i < 750 ? .08 : 0.};
        if (refined)
            run.tick(u, Plane{});
        else
            run.tick(u, Plane{}, steps);
        fine.tick(u, Plane{}, steps * 2);
        coarse.tick(u, Plane{}, steps / 2);
        double r[15];
        for (int j = 0; j < 15; j++) {
            if (!(csv >> r[j]) || !std::isfinite(r[j]) || (j < 14 && csv.get() != ','))
                return 2;
        }
        auto error = [](V a) { return std::sqrt(a.dot(a)); };
        maxP = std::max(maxP, error(run.p - V{r[0], r[1], r[2]}));
        maxV = std::max(maxV, error(run.v - V{r[3], r[4], r[5]}));
        maxQ = std::max(maxQ, 2 * std::acos(std::min(
                                      1., std::abs(run.q.v.dot({r[6], r[7], r[8]}) + run.q.w * r[9]))));
        for (int j = 0; j < 4; j++) {
            double e = std::abs(run.spin[j] - r[10 + j]);
            if (e > 1 && fw < 0)
                fw = i;
            if (e > maxW) {
                tw = i;
                iw = j;
                maxW = e;
            }
        }
        if (std::abs(run.ffb - r[14]) > maxF)
            tf = i;
        if (std::abs(run.ffb - r[14]) > .5 && ff < 0)
            ff = i;
        maxF = std::max(maxF, std::abs(run.ffb - r[14]));
        if (i == 499 || i == 749 || i == 999)
            std::cout << i << " x,z,vz " << run.p.x << " " << run.p.z << " " << run.v.z << "\n";
        if (!std::isfinite(run.p.dot(run.p) + run.v.dot(run.v) + run.ffb + run.q.w +
                           run.q.v.dot(run.q.v)))
            return 7;
        if (std::abs(run.q.w * run.q.w + run.q.v.dot(run.q.v) - 1) > 1e-10)
            return 7;
        for (double speed : run.spin)
            if (!std::isfinite(speed))
                return 7;
        if (i == 499 && !(run.v.z > 10))
            return 4;
    }
    csv >> std::ws;
    if (!csv.eof())
        return 2;
    for (int i = 0; i < 3000; i++)
        circle.tick({.08, 0, .12}, Plane{});
    auto dist = [](V a) { return std::sqrt(a.dot(a)); };
    double e1 = dist(coarse.p - run.p), e2 = dist(run.p - fine.p);
    std::cout << "first wheel/ffb " << fw << " " << ff << " peaks tick/wheel " << tw << "/" << iw
              << " ffb tick " << tf << "\n";
    std::cout << "max p v q w ffbNorm " << maxP << " " << maxV << " " << maxQ << " " << maxW << " "
              << maxF << " convergence " << e1 << " " << e2 << " kerb " << peak << " yaw rate "
              << circle.omega.y << "\n";
    if (!(dist(rest.v) < 1e-10 && air.load[0] == 0 && air.v.y < 0 && peak > 3500 &&
          std::abs(kerb.p.y - .48) < .02 && circle.omega.y < -.05 && e2 < e1 && run.p.x < 0 &&
          run.v.z < 10))
        return 5;
    if (mode == "--scenarios" || mode == "--refined-scenarios")
        return 0;
    return maxP > .05 || maxV > .1 || maxQ > .01 || maxW > 1 || maxF > .5 ? 6 : 0;
}
