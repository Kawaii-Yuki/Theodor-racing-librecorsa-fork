#pragma once
#include "vehicle.hpp"
namespace taw {
enum class Device { keyboard, pad, wheel };
inline double limited(double x, double lo, double hi) {
    return std::isfinite(x) ? std::clamp(x, lo, hi) : 0;
}
inline double approach(double old, double value, double rate) {
    return old + std::clamp(value - old, -rate * .002, rate * .002);
}
struct Profile {
    double rise, release, speedGain, throttle, brake, dead;
    bool smooth = true, counter = false, absOn = false, tcs = false, esc = false;
    double counterGain=1, absGain=1, tcsGain=1, escGain=1, reversal=8, launch=.25;
    int preset=-1;
    void select(int index){
        switch(index){
            case 0:*this={1000,1000,0,500,500,0,false};break;
            case 1:*this={2.25,6.5,.0016,2.65,6,0,true,false,true,true,false,.35,.9,.65,.35,10,.28};break;
            case 2:*this={1.85,5.5,.0024,2.4,5,0,true,true,true,true,true,.5,1,.8,.55,9,.36};break;
            default:*this={1.55,5,.0032,2.15,4.5,0,true,true,true,true,true,.85,1,1,.85,8,.45};break;
        }
        preset=index;
    }
};
struct Controls {
    std::array<Profile, 3> profiles{{{1.65, 5.5, .003, 2.8, 5, 0, true, true, true, true, true},
                                     {4, 7, .0015, 500, 500, .08, true, false, true, true, false},
                                     {1000, 1000, 0, 500, 500, 0, false}}};
    Pedals intent{},raw{};
    double counterAmount=0,escAmount=0,absAmount=0,tcsAmount=0,tractionLimit=1;
    Wheels pressure{1, 1, 1, 1};
    double traction = 1;
    Device last = Device::keyboard;
    Pedals process(Pedals u, Device device, Vehicle &car) {
        const auto &p = profiles[int(device)];
        if (last != device) {
            intent = {};
            pressure.fill(1);
            traction = tractionLimit = 1;
            last = device;
        }
        V local = Q{car.q.v * -1, car.q.w}.rot(car.v);
        double speed = std::abs(local.z);
        u = {limited(u.throttle, 0, 1), limited(u.brake, 0, 1), limited(u.steer, -1, 1)};
        raw=u;
        counterAmount=escAmount=absAmount=tcsAmount=0;
        const bool refined=car.drive.player;
        const bool keys=refined && device==Device::keyboard;
        const bool hand=car.drive.hand>0;
        if (p.smooth) {
            double target =
                std::copysign(std::max(0., std::abs(u.steer) - p.dead) / (1 - p.dead), u.steer);
            double scaled=keys?std::max(0.,speed-5.):speed;
            target /= 1 + p.speedGain * scaled * scaled;
            if(keys && !hand){
                // Full parking lock is available off throttle. Blend out the launch cap with speed.
                double speedWeight=limited(speed/3.,0.,1.);
                double turnDemand=u.throttle*(.65+.35*speedWeight);
                double limit=1-p.launch*turnDemand*limited((18-speed)/9,0.,1.);
                // At speed, constrain full lock by front axle curvature rather than
                // commanding parking geometry at full longitudinal acceleration.
                double gBudget=car.drive.layout==Layout::rear?.63:car.drive.layout==Layout::all?.76:.71;
                double curve=std::atan(2.6*9.81*gBudget/std::max(1.,speed*speed))/.48869219;
                double blend=limited((speed-4)/5,0.,1.);
                double parkYaw=std::atan(2.6*.62/std::max(1.,speed))/.48869219;
                double lock=std::min(limit,std::lerp(1.,parkYaw,limited(u.throttle*p.launch/.28,0.,1.)));
                double high=limited((speed-14)/11.,0.,1.);
                lock=std::min(lock,std::lerp(1.,curve+(1-blend)*.10+high*.075,limited(p.speedGain/.0016,0.,1.)));
                target=limited(target*limit,-lock,lock);
            }
            bool returning = intent.steer * target < 0 || std::abs(target) < std::abs(intent.steer);
            intent.steer = approach(intent.steer, target, keys && intent.steer*target<0?p.reversal:returning ? p.release : p.rise);
            intent.throttle = approach(intent.throttle, u.throttle, p.throttle);
            intent.brake = approach(intent.brake, u.brake, p.brake);
        } else
            intent = u;
        Pedals out = intent;
        const double desired = std::clamp(-intent.steer * .48869219 * speed / 2.6,
                                          -9. / std::max(speed, 1.), 9. / std::max(speed, 1.));
        const double error = car.omega.y - desired;
        const bool moving = !hand && local.z > (refined?7:4);
        double authority=refined?limited((speed-7)/6.,0.,1.):1;
        if (p.counter && moving && error * car.omega.y > 0) {
            const double slide = std::atan2(-local.x, speed);
            if (std::abs(slide) > .035 && slide * error > 0)
                out.steer = limited(out.steer + authority*p.counterGain*limited(1.6 * slide, -.42, .42), -1, 1);
        }
        counterAmount=out.steer-intent.steer;
        const double threshold=refined?.28:.18;
        const bool unstable=p.esc && moving && std::abs(error)>threshold && (!refined||counterAmount==0);
        if(unstable)escAmount=p.escGain*authority*std::min(.55,(std::abs(error)-threshold)*1.5);
        double excess = 0;
        for (int i = 0; i < 4; ++i) {
            bool driven =
                car.drive.layout == Layout::all || (i < 2) == (car.drive.layout == Layout::front);
            if (driven && car.load[i] > 100)
                excess = std::max(excess, refined?
                    car.tyres[i].slipSpeed/std::max(5.,std::abs(car.tyres[i].vx)):car.ratio[i]);
            double request = out.brake;
            // Left (+X) braking gives positive yaw. Use outer front for oversteer.
            int wheel = (error * car.omega.y > 0 ? 0 : 2) + (error > 0 ? 1 : 0);
            if (unstable && i == wheel)
                request = std::max(request,escAmount);
            if (p.absOn && !(hand && i>=2) && local.z > 2 && request > 0)
                pressure[i] = limited(
                    pressure[i] + .002 * limited((car.ratio[i] + .18) * 160, -32., 10.), 0., 1.);
            else
                pressure[i] = 1;
            double relief=request*(1-pressure[i])*p.absGain;
            absAmount=std::max(absAmount,relief);
            car.drive.brakeDelta[i]=request-relief-out.brake;
        }
        const double onset=refined?(car.drive.layout==Layout::front?.125:car.drive.layout==Layout::all?.16:.145):.14;
        if(p.tcs && !hand && local.z>=0 && out.throttle>0){
            double cap=refined?limited(1-(car.drive.layout==Layout::rear?3.2:2.)*(excess-onset),.27,1.):(excess>onset?0.:1.);
            if(refined && car.drive.layout==Layout::rear){
                double rearSlide=std::max(std::abs(car.alpha[2]),std::abs(car.alpha[3]));
                double reserve=limited((rearSlide-.035)*8.,0.,.68)*limited((speed-4)/3.,0.,1.);
                cap=std::min(cap,1-reserve);
            }
            tractionLimit=approach(tractionLimit,cap,cap<tractionLimit?12.:refined?4.:2.);
        }else tractionLimit=1;
        traction=1-(1-tractionLimit)*p.tcsGain;
        double escCut=refined?.8*escAmount:(unstable?.45:0.);
        tcsAmount=std::max(0.,1-traction-escCut);
        out.throttle*=1-std::max(1-traction,escCut);
        return out;
    }
};
} // namespace taw