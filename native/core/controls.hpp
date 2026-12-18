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
    int preset=-1, tcsLevel=3,absLevel=4;
    void setAbs(int level){absOn=level>0;if(absOn)absLevel=std::clamp(level,1,5);}
    void setTcs(int value){
        tcs=value>0;
        if(tcs)tcsLevel=std::clamp(value,1,5);
    }
    void select(int index){
        switch(index){
            case 0:*this={1000,1000,0,500,500,0,false};break;
            case 1:*this={2.25,6.5,.0016,2.65,6,0,true,false,true,true,false,.35,.9,.65,.35,10,.28};break;
            case 2:*this={1.85,5.5,.0024,2.4,5,0,true,true,true,true,true,.5,1,.8,.55,9,.36};break;
            default:*this={1.55,5,.0032,2.15,4.5,0,true,true,true,true,true,.85,1,1,.85,8,.45};break;
        }
        preset=index;
        absLevel=index==3?5:4;
        tcsLevel=index==3?5:index==2?4:3;
    }
};
struct Controls {
    std::array<Profile, 3> profiles{{{1.65, 5.5, .003, 2.8, 5, 0, true, true, true, true, true},
                                     {4, 7, .0015, 500, 500, .08, true, false, true, true, false},
                                     {1000, 1000, 0, 500, 500, 0, false}}};
    Pedals intent{},raw{};
    double counterAmount=0,escAmount=0,absAmount=0,tcsAmount=0,tractionLimit=1;
    Wheels pressure{1, 1, 1, 1},brakingSlip{},lastSlip{},absTarget{};
    double splitHeading=0;
    void antiLock(const Vehicle& car,int i,double request,int level,double yawError){
        const auto& t=car.tyres[i];
        double v=std::abs(t.vx);
        double dir=car.drive.reverse?-1.:1.;
        double slip=-dir*t.slipSpeed/std::hypot(v,.65);
        brakingSlip[i]=slip;
        double n=std::max(1.,car.load[i]);
        double cap=t.contactGrip*n*std::pow(n/3000.,-.1);
        double lateral=limited(std::abs(t.forceY)/std::max(1.,cap),0.,1.);
        double peak=car.magic?.1:.10/(1.+dir*.1);
        double goal=peak*(1.45-.11*level)*std::sqrt(std::max(.25,1-lateral*lateral));
        absTarget[i]=goal;
        // Predict lock over the hydraulic reaction interval, then release, hold or rebuild.
        double predicted=slip+limited(4*(slip-lastSlip[i]),-.035,.08);
        lastSlip[i]=slip;
        double error=predicted-goal;
        double rate=error>.006?-std::min(65.,5+error*(250+35*level)):
                     error<-.006?std::min(12.,1-error*100):0.;
        double torque=request*(i<2?960.:640.);
        double limit=limited(cap*Drive::tyreRadius/std::max(1.,torque)*1.12,0.,1.);
        // Split friction creates a yaw moment even when neither tyre locks.
        // Limit the stronger side by the opposite tyre's capacity and yaw error.
        int j=i^1;
        if(t.contactGrip>car.tyres[j].contactGrip+.08 && request>0){
            double other=std::max(1.,car.load[j]);
            double peer=car.tyres[j].contactGrip*other*std::pow(other/3000.,-.1);
            double signedYaw=(i%2?-1.:1.)*dir*yawError;
            double heading=(i%2?-1.:1.)*dir*splitHeading;
            double margin=limited(.04-4*signedYaw-22*heading,-.6,.8);
            limit=std::min(limit,peer*(1+margin)*Drive::tyreRadius/std::max(1.,torque));
        }
        pressure[i]=limited(pressure[i]+rate*.002,0.,limit);
        pressure[i]=std::max(pressure[i],limited((1.5-v)/.85,0.,1.));
    }
    double traction = 1;
    Wheels slipTarget{},wheelBrake{},errorK{};
    double correction=0,brakeActivity=0;
    int stoppedTicks=0;
    void directionKeys(Pedals& u,Vehicle& car,V local,bool keyboard){
        auto& d=car.drive;
        // Direction switching applies to digital key states only. Preserve analogue pedal pairs.
        if(!keyboard || d.manual || (u.throttle>0 && u.throttle<1) || (u.brake>0 && u.brake<1)){stoppedTicks=0;return;}
        if(d.reverse)std::swap(u.throttle,u.brake);
        if(u.brake<=0){stoppedTicks=0;return;}
        // Both keys brake. Hold an unopposed direction through standstill for 150 ms.
        bool requested=u.throttle==0 && !d.hand && !d.shift;
        u.throttle=intent.throttle=0;
        if(!requested || std::hypot(local.z,local.x)>.12){stoppedTicks=0;return;}
        if(++stoppedTicks<75)return;
        stoppedTicks=0;
        d.reverse=!d.reverse;
        d.gear=0;d.shift=.14;d.dwell=.6;d.paddleLeft=d.flare=0;
        intent.brake=0;
    }
    // Brush saturation starts at k/(1+k)=0.10. Reserve force for lateral demand.
    void regulate(Vehicle& car,int level){
        auto& drive=car.drive;
        const double strength=level/5., sign=drive.reverse?-1.:1.;
        double worst=-1, available=0;
        Wheels capacity{};
        for(int i=0;i<4;++i){
            const auto& tyre=car.tyres[i];
            double n=std::max(1.,car.load[i]);
            double cap=n*std::pow(n/3000.,-.1)*tyre.contactGrip;

            double lateral=limited(std::abs(tyre.forceY)/std::max(1.,cap),0.,1.);
            double reserve=std::sqrt(std::max(.04,1-lateral*lateral));
            capacity[i]=cap*Drive::tyreRadius*std::lerp(1.,reserve,limited((std::abs(tyre.vx)-6.)/4.,0.,1.));
            double peak=car.magic?.10:.10/(1.-sign*.10);
            slipTarget[i]=peak*(1.45-.65*strength)*reserve;
            // Contact relaxation remains defined at rest. Blend in measured slip velocity
            // before the carcass has accumulated its full longitudinal deflection.
            double measured=tyre.slipSpeed/std::hypot(tyre.vx,2.);
            double k=sign*std::lerp(tyre.k,measured,.65);
            errorK[i]=k-slipTarget[i];
            if(sign*tyre.slipSpeed<=0)errorK[i]=-slipTarget[i];
        }
        for(int i=0;i<4;++i){
            if(drive.layout!=Layout::all && (i<2)!=(drive.layout==Layout::front))continue;
            int j=i^1;
            available+=capacity[i];
            double excess=std::max(0.,errorK[i]-std::max(0.,errorK[j])-.018);
            // Only brake differential wheelspin. Account for torque already transferred by LSD.
            double shaft=std::abs(drive.shaftNm[i]);
            double bias=std::min(8.*std::max(0.,sign*(car.spin[i]-car.spin[j])),
                drive.preload+drive.lockScale*shaft*(drive.layout==Layout::all?.25:1.68));
            double imbalance=std::max(0.,capacity[j]-capacity[i]);
            double brake=limited((excess*(500+850*strength)+limited(excess*12,0.,1.)*imbalance*.5-bias)/(i<2?960.:640.),0.,.48);
            wheelBrake[i]=approach(wheelBrake[i],brake,brake>wheelBrake[i]?9:16);
            drive.brakeDelta[i]=std::max(drive.brakeDelta[i],wheelBrake[i]);
            brakeActivity=std::max(brakeActivity,wheelBrake[i]);
            double split=limited(imbalance/std::max(1.,capacity[j]),0.,1.);
            double pairError=std::min(errorK[i],errorK[j]);
            double individual=errorK[i]-.15*wheelBrake[i];
            if(drive.layout==Layout::all && individual>pairError)
                individual=std::lerp(individual,pairError,split*(1-wheelBrake[i]));
            worst=std::max(worst,individual);
        }
        double e=limited(worst,-.15,.3);
        // Bound windup by the axle torque required to keep the tyres loaded.
        double budget=available/(223*Drive::efficiency*std::abs(drive.reduction()));
        double maxCut=1-limited(budget*.86,.05,.62);
        correction=limited(correction+.002*(5+15*strength)*e,0.,maxCut);
        double cut=limited(correction+(1+2*strength)*e,0.,maxCut);
        traction=approach(traction,1-cut,cut>1-traction?22:8);
    }
    Device last = Device::keyboard;
    Pedals process(Pedals u, Device device, Vehicle &car) {
        const auto &p = profiles[int(device)];
        if (last != device) {
            intent = {};
            pressure.fill(1);
            traction = tractionLimit = 1;
            correction=0;wheelBrake.fill(0);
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
        directionKeys(u,car,local,keys);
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
        bool splitRoad=std::abs(car.tyres[0].contactGrip-car.tyres[1].contactGrip)>.08 ||
                       std::abs(car.tyres[2].contactGrip-car.tyres[3].contactGrip)>.08;
        splitHeading=splitRoad && p.absOn && out.brake>0 && speed>1 ?
            limited(splitHeading+.002*error,-.04,.04):0;
        double excess = 0;
        for (int i = 0; i < 4; ++i) {
            bool driven =
                car.drive.layout == Layout::all || (i < 2) == (car.drive.layout == Layout::front);
            if (!refined && driven && car.load[i] > 100)
                excess = std::max(excess,car.ratio[i]);
            double request = out.brake;
            // Left (+X) braking gives positive yaw. Use outer front for oversteer.
            int wheel = (error * car.omega.y > 0 ? 0 : 2) + (error > 0 ? 1 : 0);
            if (unstable && i == wheel)
                request = std::max(request,escAmount);
            if(refined && p.absOn && !(hand && i>=2) && request>0)
                antiLock(car,i,request,p.absLevel,error);
            else if(!refined && p.absOn && !(hand && i>=2) && local.z>2 && request>0)
                pressure[i]=limited(pressure[i]+.002*limited((car.ratio[i]+.18)*160,-32.,10.),0.,1.);
            else{
                pressure[i]=1;
                lastSlip[i]=brakingSlip[i]=absTarget[i]=0;
            }
            double relief=request*(1-pressure[i])*(refined?1.:p.absGain);
            absAmount=std::max(absAmount,relief);
            car.drive.brakeDelta[i]=request-relief-out.brake;
        }
        brakeActivity=0;
        if(refined){
            if(p.tcs && !hand && !car.drive.shift && out.throttle>0 && out.brake==0)
                regulate(car,p.tcsLevel);
            else{
                correction=0;traction=1;wheelBrake.fill(0);
            }
        }else if(p.tcs && !hand && local.z>=0 && out.throttle>0){
            double cap=excess>.14?0.:1.;
            tractionLimit=approach(tractionLimit,cap,cap<tractionLimit?12.:2.);
            traction=1-(1-tractionLimit)*p.tcsGain;
        }else traction=tractionLimit=1;
        double escCut=refined?.8*escAmount:(unstable?.45:0.);
        tcsAmount=std::max(0.,1-traction-escCut);
        out.throttle*=1-std::max(1-traction,escCut);
        return out;
    }
};
} // namespace taw