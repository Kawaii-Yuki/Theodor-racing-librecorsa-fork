#pragma once
#include "vehicle.hpp"
namespace taw {
// 48 kHz. Original procedural sources only. Interval and strength can vary per firing.
struct Voice {
    int cylinders=4;
    double cycleRevs=2, intakeHz=335, pipeHz=112, raspHz=720;
    std::array<double,12> intervals{1,1,1,1,1,1,1,1,1,1,1,1};
    std::array<double,12> strength{1,.92,.98,.95,1,.96,1,.93,.94,1,.96,.97};
};
struct Resonator {
    double a=0,b=0;
    double band(double x,double hz,double damping){
        double f=.000130899694*hz;
        a+=f*b;
        b+=f*(x-a-damping*b);
        return b;
    }
};
struct Sound {
    Voice voice;
    std::array<double,7> gain{.8,.8,.6,.8,.55,.6,.8};
    std::array<double,7> volume{};
    struct Tread{
        Resonator scrub,grain;
        double energy=0, target=0, colour=0, hz=0, rumble=0, roll=0, rolling=0, rough=0, drift=0;
    };
    std::array<Tread,4> tread{};
    Resonator intake,pipe,rasp,metal,shiftBody;
    double frequency=0,slip=0,phase=0,pulse=0,load=0,prior=0,thump=0,air=0,insideMix=0;
    double cabin=0,limiter=1,mechanical=0,wind=0,windNoise=0,hit=0,shiftMix=0;
    int cylinder=0;
    unsigned seed=713;
    static constexpr double tau=6.283185307179586;
    double noise(){seed=1664525u*seed+1013904223u;return double(seed)/2147483648.-1;}
    static void smooth(double& state,double target,double coeff){state+=(target-state)*coeff;}
    void render(const Vehicle& c,double impact,bool inside,short* dst,int count){
        const auto& d=c.drive;
        if(d.shift>prior)thump=1;
        prior=d.shift;
        double speed=std::sqrt(c.v.dot(c.v));
        slip=0;
        for(int i=0;i<4;i++){
            auto& t=tread[i];
            auto& tyre=c.tyres[i];
            double weight=std::clamp(c.load[i]/3200.,0.,1.);
            double sx=tyre.slipSpeed,sy=tyre.vy;
            double work=std::abs(tyre.forceX*sx)+std::abs(tyre.forceY*sy);
            double drift=std::abs(sy)/(1+std::abs(sy)+std::abs(sx));
            double spin=std::clamp(sx/6.,0.,1.),lock=std::clamp(-sx/6.,0.,1.);
            double travel=.5*(speed+std::abs(c.spin[i]*c.rollingR[i]));
            double surface=c.surface[i];
            double gravel=surface>.52&&surface<.6?1.:0.;
            double kerb=surface>.8&&surface<.9?1.:0.;
            double rubber=std::clamp((surface-.49)/.51,0.,1.);
            t.rough=1-rubber+kerb*.5+gravel*.3;
            t.rolling=weight*std::clamp(travel/24.,0.,1.)*(.16+t.rough*.62);
            t.target=weight*std::sqrt(work/(work+7000.))*std::clamp(std::hypot(sx,sy)/1.4,0.,1.);
            t.hz=470+330*rubber+(i<2?180.:0.)+210*spin-155*lock+140*drift+std::min(160.,travel*4);
            slip=std::max(slip,weight*std::clamp((std::abs(c.alpha[i])-.06)*6.,0.,1.));
        }
        const double rpm=std::clamp(d.rpm,0.,12000.);
        const int cylinders=std::clamp(voice.cylinders,1,12);
        const double rate=rpm*cylinders/(60*std::max(1.,voice.cycleRevs));
        const double targetLoad=std::clamp(d.load,-1.,1.);
        for(int i=0;i<count;i++){
            for(int j=0;j<7;j++)smooth(volume[j],gain[j],.002);
            smooth(frequency,rate,.0016);
            smooth(load,targetLoad,.001);
            smooth(limiter,rpm>=6990?.17:1.,.006);
            smooth(shiftMix,d.shift>0?.22:1.,.004);
            smooth(insideMix,inside?1.:0.,.0007);
            const double n=noise();
            phase+=frequency/48000;
            if(phase>=std::max(.25,voice.intervals[cylinder])){
                phase-=std::max(.25,voice.intervals[cylinder]);
                cylinder=(cylinder+1)%cylinders;
                double gas=std::max(0.,load);
                pulse+=(.48+.75*gas)*voice.strength[cylinder]*(1+.06*n)*limiter*shiftMix;
            }
            pulse*=.974;
            smooth(air,n,.15);
            double rev=frequency/cylinders;
            double gas=std::max(0.,load);
            double overrun=std::max(0.,-load);
            double excitation=pulse*(1+.18*air)+air*(.04+.32*overrun);
            double exhaust=.63*pipe.band(excitation,voice.pipeHz+.32*frequency,.53)
                          +.24*rasp.band(excitation,voice.raspHz+frequency,.67);
            double induction=(.13+.4*gas)*intake.band(pulse+air*.38,voice.intakeHz+frequency*.72,.6);
            double tick=metal.band((n-air)*(.03+.09*gas)+pulse*.15,2350+rev*5,.5);
            double combustion=(exhaust+induction+.32*tick)*std::min(1.,frequency/18.);
            mechanical=std::fmod(mechanical+tau*(speed*11+frequency*1.8)/48000,tau);
            double gearbox=thump*(.54*shiftBody.band(n,176,.18)+.18*n)+
                .013*std::min(1.,speed/18.)*(1+load*.35)*std::sin(mechanical);
            thump*=.9988;
            double skidding=0,road=0;
            for(auto& t:tread){
                double grain=noise();
                smooth(t.energy,t.target,t.target>t.energy?.0016:.00052);
                smooth(t.drift,t.energy,.00009);
                smooth(t.colour,t.hz,.001);
                smooth(t.rumble,grain,.016+.12*t.rough);
                smooth(t.roll,t.rolling,.0008);
                double centre=t.colour*(1+.11*t.rumble+.045*t.drift);
                double scrub=t.scrub.band(grain,centre,.24-.13*t.drift);
                double raspNoise=t.grain.band(grain,centre*2.3,.7);
                skidding+=t.energy*((.31-.14*t.rough)*scrub+.13*raspNoise+.07*grain);
                road+=t.roll*(.34*t.rumble+.032*grain);
            }
            smooth(wind,std::min(1.,speed*speed/2500.),.0004);
            smooth(windNoise,n,.034);
            smooth(hit,std::clamp(impact*.15,0.,1.),.008);
            double mix=volume[1]*combustion+volume[2]*gearbox+volume[3]*skidding+
                volume[4]*road+volume[5]*wind*(.56*windNoise+.035*n)+volume[6]*hit*(.35*n+air);
            smooth(cabin,mix,.115);
            dst[i]=short(30000*std::tanh(std::lerp(mix,cabin*.88,insideMix)*volume[0]*1.6));
        }
    }
};
} // namespace taw
