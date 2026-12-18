#pragma once
#include "mechanics.hpp"
namespace taw {
enum class Layout { front, rear, all };
struct Pedals {
    double throttle{}, brake{}, steer{};
};
using Wheels = std::array<double, 4>;
struct Drive {
    Layout layout = Layout::rear;
    double preload = 20, lockScale = 1;
    std::array<double,4> brakeDelta{};
    double pedal(double base, int i) const { return std::clamp(base + brakeDelta[i], 0., 1.); }
    bool player=false, manual=false, autoClutch=true, blip=true, reverse=false;
    double clutch=0, hand=0, flare=0, load=0;
    int gear = 0;
    double reduction() const {return reverse ? -10.8 : ratios[gear]*3.6;}
    bool change(int delta,double speed){
        if(!manual||shift>0||(!autoClutch && clutch<.8))return false;
        int next=(reverse?-1:gear)+delta;
        if(next< -1||next>4||((reverse||next<0)&&std::abs(speed)>1))return false;
        if(std::abs(speed)*ratios[std::max(0,next)]*3.6*9.55/.315>7000)return false;
        reverse=next<0;gear=std::max(0,next);shift=.14;
        if(delta<0 && blip && !reverse)flare=shift;
        return true;
    }
    double shift = 0, rpm = 900;
    static constexpr std::array ratios{3., 2., 1.4, 1., .8};
    static constexpr std::array torque{215., 215., 215., 217., 220., 221., 223., 177.};
    Wheels distribute(double torqueNm, const Wheels &speed) const {
        Wheels out{};
        for (int i : {0, 2}) {
            double share =
                layout == Layout::all ? .5 : ((i == 0) == (layout == Layout::front) ? 1. : 0.);
            if (!share)
                continue;
            double limit = preload + lockScale * .125 * std::abs(torqueNm * share);
            double bias = std::clamp(8 * (speed[i] - speed[i + 1]), -limit, limit);
            out[i] = torqueNm * .5 * share - bias;
            out[i + 1] = torqueNm * .5 * share + bias;
        }
        return out;
    }
    Wheels step(double h, double throttle, const Wheels &w) {
        double mean = 0;
        auto weights = distribute(1, {});
        for (int i = 0; i < 4; i++)
            mean += weights[i] * w[i];
        double ratio = reduction();
        double road = std::max(0., mean * ratio) * 9.54929658551372;
        rpm = std::max(900., road);
        shift = std::max(0., shift - h);
        flare=std::max(0.,flare-h);
        if (!shift && !manual && !reverse && clutch<.2) {
            if (road > 6500 && gear < 4) {
                gear++;
                shift = .1;
            } else if (road < 2200 && gear > 0) {
                gear--;
                if(player && blip)flare=.1;
                shift = .1;
            }
        }
        double gas = std::clamp(throttle, 0., 1.);
        if(player && layout==Layout::all){
            double freeRev=std::max(900.,engine*9.5493);
            freeRev+=h*((flare>0?1.:gas)*8500-1600);
            rpm=std::lerp(rpm,std::clamp(freeRev,900.,7100.),shift?1.:clutch);
            engine=rpm/9.5493;
        }
        double kw = rpm < 2000   ? .0225 * rpm
                    : rpm < 6000 ? 45 + (rpm - 2000) * .02375
                                 : 140 - (rpm - 6000) * .01;
        double crank =
            gas * kw * 9549.29658551372 / rpm - (1 - gas) * 25 * std::clamp((road - 900) / 800, 0., 1.);
        if (shift || rpm > 7000)
            crank = 0;
        crank*=1-clutch;
        auto output=distribute(crank * ratio * (crank >= 0 ? .94 : 1.), w);
        if(player && layout==Layout::all){shaftNm=output;load=crank/220;}
        return output;
    }
    // MIT VehiclePhysics.ts solveDrivetrain, dry single driven axle with rigid shafts.
    double engine = 0;
    Wheels shaftNm{}, brakeNm{};
    void coupled(Wheels &spin, const Wheels &predictedTorque, const Wheels &resistance, Pedals u,
                 double h) {
        int l = layout == Layout::front ? 0 : 2, r = l + 1;
        double ratio = reduction(), half = ratio * .5;
        if (engine <= 0)
            engine = std::max(900 / 9.54929658551372, half * (spin[l] + spin[r]));
        double rev = engine * 9.54929658551372;
        double power = rev < 2000   ? .0225 * rev
                       : rev < 6000 ? 45 + (rev - 2000) * .02375
                                    : 140 - (rev - 6000) * .01;
        double gas = std::max(limitedPedal(u.throttle), std::clamp((1100 - rev) / 800, 0., .15));
        if(flare>0 && rev<half*(spin[l]+spin[r])*9.5493)gas=1;
        if (rev >= 7000)
            gas = 0;
        double crank = gas * power * 1000 / std::max(50., engine) - (1 - gas) * 25;
        double t = std::clamp((rev - 1200) / 1000, 0., 1.);
        double engage = shift                                                   ? 0
                        : half * (spin[l] + spin[r]) * 9.54929658551372 >= 2200 ? 1
                                                                                : t * t * (3 - 2 * t);
        if(player){
            if(!autoClutch && !shift)engage=1;
            engage*=1-clutch;
            load=crank/220;
        }
        double maxC = 400 * h * engage;
        engine += crank * (crank > 0 ? 1 - .06 * engage : 1) * h / .23;
        double accC = 0, accD = 0, bias = .6 + .015 * u.brake;
        Wheels acc{}, limit{};
        for (int i = 0; i < 4; i++) {
            double credit =
                (i == l || i == r) && pedal(u.brake,i) > .05 ? std::max(0., -crank) * engage * half * .94 : 0;
            limit[i] =
                h * (resistance[i] + (i>=2?hand*1900:0.) + std::max(0., 1600 * pedal(u.brake,i) * (i < 2 ? bias : 1 - bias) - credit));
            spin[i] += h * predictedTorque[i] / 1.3;
        }
        for (int it = 0; it < 8; it++) {
            for (int i = 0; i < 4; i++) {
                double old = acc[i];
                acc[i] = std::clamp(old - spin[i] * 1.3, -limit[i], limit[i]);
                spin[i] += (acc[i] - old) / 1.3;
            }
            double prev = accC;
            accC = std::clamp(prev - (engine - half * (spin[l] + spin[r])) /
                                         (1 / .23 + 2 * half * half / 1.3),
                              -maxC, maxC);
            engine += (accC - prev) / .23;
            spin[l] -= half * (accC - prev) / 1.3;
            spin[r] -= half * (accC - prev) / 1.3;
            double input = -accC * ratio / h;
            double cap = h * (preload + lockScale * std::abs(input) * (input >= 0 ? 1 / std::tan(.8726646259971648)
                                                                 : .6 / std::tan(1.1344640137963142)));
            prev = accD;
            accD = std::clamp(prev - .65 * (spin[l] - spin[r]), -cap, cap);
            spin[l] += (accD - prev) / 1.3;
            spin[r] -= (accD - prev) / 1.3;
        }
        shaftNm = {};
        shaftNm[l] = shaftNm[r] = -accC * half / h;
        for (int i = 0; i < 4; i++)
            brakeNm[i] = limit[i] / h;
        engine = std::max(0., engine);
        if(player)rpm=engine*9.54929658551372;
    }
    static double limitedPedal(double v) { return std::clamp(v, 0., 1.); }
    static double brake(double omega, double pedal, bool front, double h) {
        double dw = 1600 * (front ? .6 : .4) * std::clamp(pedal, 0., 1.) * h / 1.3;
        return std::copysign(std::max(0., std::abs(omega) - dw), omega);
    }
};
} // namespace taw
