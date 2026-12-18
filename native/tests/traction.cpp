#include "../core/quay.hpp"
#include <iostream>
using namespace taw;
#define CHECK(x) do{if(!(x)){std::cerr<<"failure "<<__LINE__<<" "<<#x<<"\n";return 1;}}while(false)
int main(){
    for(auto mode:{Drive::Mode::Normal,Drive::Mode::Sport,Drive::Mode::Race}){
        Drive d;d.player=true;d.setMode(mode);d.paddleSeconds=1;
        d.blip=d.match=d.protect=false;
        CHECK(!d.change(-1,0)&&d.change(1,12)&&d.mode==mode&&!d.manual);
        d.shift=0;
        for(int i=0;i<499;i++){d.plan(12,1,0);CHECK(d.gear==1);}
        d.plan(12,1,0);CHECK(d.gear==0);
        d.shift=0;d.gear=1;
        CHECK(!d.change(-1,25)&&d.change(-1,12)&&d.flare>0);
        d.shift=0;d.plan(12,1,0);CHECK(d.change(1,12)&&d.paddleLeft==1);
        d.setMode(Drive::Mode::Manual);CHECK(!d.paddleLeft);
    }
    for(auto layout:{Layout::front,Layout::rear,Layout::all}){
        Session s;auto& c=s.car;
        c=Vehicle(0,Vehicle::Integration::Refined);
        c.drive.player=true;c.magic=false;c.drive.layout=layout;
        s.controls.profiles[0].select(1);
        auto key=[&](double w,double back){s.step({w,back,0},Device::keyboard);};
        for(int i=0;i<700;i++)key(1,0);
        CHECK(c.v.z>2&&c.drive.change(1,c.v.z));
        key(0,1);CHECK(!c.drive.reverse&&s.filtered.brake>0&&!s.filtered.throttle);
        for(int i=0;i<1800&&!c.drive.reverse;i++){
            double v=c.v.z;key(0,1);CHECK(!c.drive.reverse||std::abs(v)<.12);
        }
        CHECK(c.drive.reverse&&!c.drive.paddleLeft&&!c.drive.change(1,0));
        for(int i=0;i<650;i++)key(0,1);
        CHECK(c.v.z< -1);
        key(1,0);CHECK(c.drive.reverse&&s.filtered.brake>0&&!s.filtered.throttle);
        for(int i=0;i<1800&&c.drive.reverse;i++){
            double v=c.v.z;key(1,0);CHECK(c.drive.reverse||std::abs(v)<.12);
        }
        CHECK(!c.drive.reverse&&c.drive.gear==0);
        for(int i=0;i<650;i++)key(1,0);
        CHECK(c.v.z>1);
        for(int i=0;i<1200;i++)key(1,1);
        CHECK(!c.drive.reverse&&!s.filtered.throttle);
        c.drive.setMode(Drive::Mode::Manual);
        for(int i=0;i<200;i++)key(0,1);
        CHECK(!c.drive.reverse);
    }
    std::cout<<"layout,scenario,level,meanSlip,meanSlipMS,endMS,peakBetaDeg,meanCut,meanBrakeNm,maxCut,meanDriveNm,meanAx,slipFL,slipFR,slipRL,slipRR,steadySlipMS\n";
    for(auto l:{Layout::front,Layout::rear,Layout::all})for(int road=0;road<4;road++){
        double baseline=0;
        for(int level=0;level<=5;level++){
            Session s;
            auto& c=s.car;
            c=Vehicle(road==3?11:0,Vehicle::Integration::Refined);
            c.magic=false;c.thermal=true;c.drive.player=true;
            Setup setup;setup.drive=l;setup.select(1);setup.apply(s);
            auto& p=s.controls.profiles[2];p.setTcs(level);
            if(road==1)c.surface.fill(.32);
            if(road==2)c.surface={.25,1,.25,1};
            if(road==3)c.surface.fill(.72);
            Wheels byWheel{};
            double delivered=0,steady=0;
            double ratio=0,speed=0,beta=0,cut=0,brake=0,peak=0;
            constexpr int ticks=1250;
            for(int t=0;t<ticks;t++){
                double turn=road==3?.22*std::clamp((800.-t)/500.,0.,1.):0.;
                s.step({road==3&&t<180?.15:1.,0,turn},Device::wheel);
                auto v=Q{c.q.v*-1,c.q.w}.rot(c.v);
                CHECK(std::isfinite(v.z));
                beta=std::max(beta,std::abs(std::atan2(v.x,std::max(1.,v.z)))*57.29578);
                cut+=s.controls.tcsAmount;peak=std::max(peak,s.controls.tcsAmount);
                for(int i=0;i<4;++i){
                    if(l!=Layout::all && (i<2)!=(l==Layout::front))continue;
                    byWheel[i]+=std::max(0.,c.ratio[i]);
                    delivered+=c.drive.shaftNm[i];
                    double w=l==Layout::all?.25:.5;
                    ratio+=w*std::max(0.,c.ratio[i]);
                    if(t>=ticks-500)steady+=w*std::max(0.,c.tyres[i].slipSpeed);
                    speed+=w*std::max(0.,c.tyres[i].slipSpeed);
                    brake+=s.controls.wheelBrake[i]*(i<2?960:640);
                }
            }
            std::cout<<int(l)<<','<<road<<','<<level<<','<<ratio/ticks<<','<<speed/ticks<<','<<std::sqrt(c.v.dot(c.v))<<','<<beta<<','<<cut/ticks<<','<<brake/ticks<<','<<peak<<','<<delivered/ticks<<','<<(std::sqrt(c.v.dot(c.v))-(road==3?11.:0.))/2.5;
            for(double value:byWheel)std::cout<<','<<value/ticks;
            std::cout<<','<<steady/500<<'\n';
            if(!level){baseline=speed;CHECK(!cut&&!brake);}
            if(level>0&&(road==1||road==2))CHECK(speed<baseline);
            if(level==3&&road==2)CHECK(brake>0&&beta<5);
            if(level==3&&road==3&&l==Layout::rear)CHECK(beta<6&&speed<baseline);
            CHECK(c.substeps==16*ticks);
        }
    }
}