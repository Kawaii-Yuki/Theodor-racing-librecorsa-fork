#pragma once
#include "controls.hpp"
#include <cstdint>
namespace taw {
struct Sample {
    std::uint64_t tick{};
    V position, velocity;
    double rpm{}, ffb{};
    Wheels load, spin, temperature, wear;
};
struct Session {
    Vehicle car;
    void (*roadStep)(Vehicle&,bool,double&)=nullptr;
    double impact=0;
    V correction{};
    V previousPosition{0, .48, 0};
    Q previousRotation{};
    V renderPosition() const {
        return previousPosition +
               (car.p - previousPosition) * std::clamp(clock.remainder / .004, 0., 1.);
    }
    Q renderRotation() const {
        double a = std::clamp(clock.remainder / .004, 0., 1.);
        Q b = car.q;
        if (previousRotation.v.dot(b.v) + previousRotation.w * b.w < 0)
            b = {b.v * -1, -b.w};
        return Q{previousRotation.v * (1 - a) + b.v * a, (1 - a) * previousRotation.w + b.w * a}.unit();
    }
    Clock clock;
    Controls controls;
    Pedals filtered{};
    std::array<Sample, 512> log{};
    std::uint64_t ticks{};
    double ffb{};
    bool paused{};
    Session() {
        car.magic = false;
        car.thermal = true;
        car.dragArea = .64;
        car.liftArea = .15;
    }
    void step(Pedals raw, Device device) {
        filtered = controls.process(raw,device,car);
        if(car.drive.player){
            auto local=Q{car.q.v * -1,car.q.w};
            auto g=local.rot(car.specific)*(1./9.81);
            car.drive.plan(local.rot(car.v).z,filtered.throttle,g.x,
                std::max(filtered.brake,device==Device::keyboard && car.drive.reverse?raw.throttle:raw.brake),
                g.z,car.command,raw.throttle<=.01);
        }
        if(roadStep)roadStep(car,false,impact);
        car.tick(filtered, Plane{});
        V integrated=car.p;
        if(roadStep)roadStep(car,true,impact);
        correction=car.p-integrated;
        // Preview only. Sign follows the reference subframe API.
        ffb = approach(ffb, limited(-car.ffb, -1, 1), 12);
        log[ticks % log.size()] = {ticks + 1, car.p,    car.v,           car.drive.rpm, ffb,
                                   car.load,  car.spin, car.temperature, car.wear};
        ++ticks;
    }
    // Consume elapsed time in bounded chunks so the legacy safety cap never truncates a long render.
    template<class Callback> void advance(double dt, Callback run){
        if(paused || !std::isfinite(dt) || dt<=0){ffb=0;return;}
        bool first=true;
        while(dt>0){
            double chunk=std::min(dt,.08);
            clock.frame(chunk,[&]{
                if(first){previousPosition=car.p;previousRotation=car.q;}
                first=!first;
                run();
            });
            dt-=chunk;
        }
    }
    void frame(double dt, Pedals raw, Device device) {
        if (paused || !std::isfinite(dt) || dt <= 0) {
            ffb = 0;
            return;
        }
        bool first = true;
        clock.frame(dt, [&] {
            if (first) {
                previousPosition = car.p;
                previousRotation = car.q;
            }
            first = !first;
            step(raw, device);
        });
    }
};
} // namespace taw