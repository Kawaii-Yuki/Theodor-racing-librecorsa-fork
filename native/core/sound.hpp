#pragma once
#include "vehicle.hpp"
namespace taw {
struct Sound {
    std::array<double,7> gain{.8,.8,.6,.8,.55,.6,.8};
    double phase=0,whine=0,squeal=0,low=0,hiss=0,thump=0,prior=0,frequency=0,slip=0;
    unsigned seed=713;
    void render(const Vehicle& c,double impact,bool inside,short* dst,int count){
        auto& d=c.drive;
        if(d.shift>prior)thump=.85;
        prior=d.shift;
        double speed=std::sqrt(c.v.dot(c.v)),rough=0,spin=0,lock=0;
        slip=0;
        for(int i=0;i<4;i++){
            double weight=std::clamp(c.load[i]/3200.,0.,1.);
            rough+=weight*(1-c.surface[i]);
            spin=std::max(spin,weight*std::clamp(c.ratio[i]-.1,0.,1.));
            lock=std::max(lock,weight*std::clamp(-c.ratio[i]-.12,0.,1.));
            slip=std::max(slip,weight*std::clamp((std::abs(c.alpha[i])-.06)*6.,0.,1.));
        }
        double rev=std::max(0.,d.rpm),power=std::clamp(d.load,-1.,1.);
        double wind=std::min(1.,speed*speed/2500.),roll=std::min(1.,speed/18.);
        constexpr double tau=6.283185307179586;
        for(int i=0;i<count;i++){
            frequency+=(rev/30-frequency)*.004;
            phase=std::fmod(phase+tau*frequency/48000,tau*2);
            whine=std::fmod(whine+tau*(speed*12+rev*.065)/48000,tau);
            squeal=std::fmod(squeal+tau*(780+spin*360-lock*200+85*std::sin(phase))/48000,tau);
            seed=1664525u*seed+1013904223u;
            double noise=double(seed)/2147483648.-1;
            low+=.06*(noise-low);
            double engine=(.17+.22*std::abs(power))*(std::sin(phase)+.44*std::sin(phase*2)+
                .24*std::sin(phase*.5)+(.1+.31*power)*std::sin(phase*3));
            if(rev>6900)engine*=.48+noise*.45;
            if(power<0)engine+=low*.18;
            double mix=gain[1]*engine+gain[2]*(.055*roll*std::sin(whine)+thump*(low+noise*.3))+
                gain[3]*((slip+spin+lock)*(.13*std::sin(squeal)+noise*.12))+
                gain[4]*roll*((.13+.4*std::min(2.,rough))*low+rough*.05*noise)+
                gain[5]*wind*(.6*low+.12*noise)+gain[6]*std::min(1.,impact*.15)*(noise*.38+low);
            thump*=.998;
            hiss+=(inside?.21:.86)*(mix-hiss);
            dst[i]=short(28000*std::tanh(hiss*gain[0]));
        }
    }
};
}
