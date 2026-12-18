#include "../core/race.hpp"
#include <iostream>
using namespace taw;
static void init(Session &s, int preset, double speed) {
    Setup t;
    if (preset >= 0)
        t.select(preset);
    s.car = Vehicle(speed, Vehicle::Integration::Refined);
    s.car.magic = false;
    s.car.thermal = true;
    t.apply(s);
}
int main() {
    Vehicle v(20);
    Controls c;
    auto a = c.process({1, 1, 1}, Device::keyboard, v);
    if (!(a.steer > 0 && a.steer < .01 && a.throttle < .01 && a.brake <= .01))
        return 1;
    for (int i = 0; i < 500; ++i)
        a = c.process({1, 0, 1}, Device::keyboard, v);
    if (std::abs(a.steer - 1 / 2.2) > 1e-10)
        return 2;
    if (c.process({}, Device::keyboard, v).steer >= a.steer - .01)
        return 3;
    if (c.process({1, 0, .04}, Device::pad, v).steer != 0)
        return 4;
    if (c.process({1, 0, .04}, Device::wheel, v).steer != .04)
        return 5;
    v.v.x = -3;
    v.omega.y = .6;
    v.ratio = {-.4, 0, .4, .4};
    v.load.fill(3000);
    a = c.process({1, 1, 0}, Device::keyboard, v);
    if (!(a.steer > 0 && c.traction < 1 && c.pressure[0] < 1 && v.drive.brakeDelta[1] > 0))
        return 6;
    c.profiles[0] = {1, 1, 0, 1, 1, 0, false};
    a = c.process({1, 1, -1}, Device::keyboard, v);
    if (a.steer != -1 || a.throttle != 1 || a.brake != 1 || v.drive.brakeDelta != Wheels{})
        return 7;
    for(auto layout:{Layout::front,Layout::rear,Layout::all}){
        Session test;
        init(test,1,15);
        test.car.drive.layout=layout;
        for(int i=0;i<1000;++i)test.step({i<500?1.:0.,i>=500?1.:0.,.1},Device::keyboard);
        if(!std::isfinite(test.car.p.z)||test.car.substeps!=16000)return 16;
    }
    double prior = 1;
    for (int j = -1; j < 3; ++j) {
        Session s;
        init(s, j, 20);
        double roll = 0, travel = 0, peakG = 0;
        for (int i = 0; i < 1500; ++i) {
            s.step({.15, 0, i >= 250 && i < 750 ? .095 : 0}, Device::wheel);
            auto &car = s.car;
            roll = std::max(roll, std::abs(car.q.rot({0, 1, 0}).x));
            for (double x : car.travel)
                travel = std::max(travel, std::abs(x));
            peakG = std::max(peakG, std::abs(Q{car.q.v * -1, car.q.w}.rot(car.specific).x) / 9.81);
            if (!std::isfinite(car.p.z) || !std::isfinite(car.alpha[0]))
                return 8;
        }
        std::cout << "preset " << j << " peak roll deg " << std::asin(roll) * 57.29578 << " mm "
                  << travel * 1000 << " lateral G " << peakG << "\n";
        if (!roll || (j > 0 && roll >= prior) || s.car.substeps != 24000)
            return 9;
        prior = roll;
    }
    double oldYaw=0, oldSlide=0, openSlip=0;
    for (int mode = 0; mode < 3; ++mode) {
        Session s;
        init(s, 1, 27.77778);
        if (mode == 0)
            s.controls.profiles[0] = {2.5, 5, .0015, 4, 7, 0};
        if (mode == 1)
            s.controls.profiles[0] = {1.65, 5.5, .003, 2.8, 5, 0};
        double yaw = 0, angle = 0, slide = 0;
        for (int i = 0; i < 1000; ++i) {
            double key = i >= 100 && i < 175 ? 1. : i >= 300 && i < 375 ? -1. : 0.;
            s.step({0, 0, key}, Device::keyboard);
            yaw = std::max(yaw, std::abs(s.car.omega.y));
            angle = std::max(angle, std::abs(s.car.command));
            auto local = Q{s.car.q.v * -1, s.car.q.w}.rot(s.car.v);
            slide = std::max(slide, std::abs(std::atan2(local.x, local.z)));
        }
        std::cout << "keyboard " << mode << " peak deg " << angle * 57.29578 << " yaw deg/s "
                  << yaw * 57.29578 << " slip deg " << slide * 57.29578 << " lateral m " << s.car.p.x
                  << "\n";
        if (!std::isfinite(s.car.p.x) || !(angle > 0))
            return 12;
        if(!mode){oldYaw=yaw;oldSlide=slide;}
        else if(yaw>=oldYaw || slide>=oldSlide) return 13;
    }
    for (bool worn : {false, true})
        for (bool enabled : {false, true}) {
            Session s;
            init(s, 1, 27.77778);
            if (worn) {
                s.car.wear.fill(1);
                s.car.temperature.fill(180);
            }
            s.controls.profiles[0].absOn = enabled;
            int locked = 0;
            for (int i = 0; i < 4000 && s.car.v.z > 1; ++i) {
                s.step({0, 1, 0}, Device::keyboard);
                if (s.car.v.z > 4 && *std::min_element(s.car.ratio.begin(), s.car.ratio.end()) < -.8)
                    ++locked;
            }
            std::cout << "worn " << worn << " ABS " << enabled << " 100 to 3.6 km/h m " << s.car.p.z
                      << " lock s " << locked * .002 << "\n";
            if (!(s.car.v.z <= 1 && s.car.p.z > 0))
                return 10;
            if(worn && (enabled ? locked!=0 : locked==0)) return 14;
            if (worn)
                continue;
            Session launch;
            init(launch, 1, 0);
            launch.controls.profiles[0].tcs = enabled;
            double slip = 0;
            for (int i = 0; i < 2000; ++i) {
                launch.step({1, 0, 0}, Device::keyboard);
                slip = std::max(slip, launch.car.ratio[2]);
            }
            std::cout << "TCS " << enabled << " 4s km/h " << launch.car.v.z * 3.6 << " peak slip "
                      << slip << "\n";
            if (!(launch.car.v.z > 0))
                return 11;
            if(!enabled)openSlip=slip;
            else if(slip>=openSlip)return 15;
        }
}
