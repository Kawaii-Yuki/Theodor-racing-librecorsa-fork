#include "../core/quay.hpp"
#include <iostream>
using namespace taw;
#define CHECK(x) do{if(!(x)){std::cerr<<"failure "<<__LINE__<<" "<<#x<<"\n";return 1;}}while(false)
static void init(Session& s,double v,int gear){
    s.car=Vehicle(v,Vehicle::Integration::Refined);
    s.car.magic=false;s.car.thermal=true;s.car.drive.player=true;
    Setup setup;setup.drive=Layout::rear;setup.select(1);setup.apply(s);
    s.car.drive.gear=gear;
}
int main(){
    std::cout<<"road,abs,distanceM,lockWheelSeconds,meanSlip,peakYaw,peakBetaDeg,downs,ups,stopTime,offsetM\n";
    for(int road=0;road<4;road++)for(int level=0;level<=5;level++){
        Session s;init(s,100/3.6,1);
        auto& c=s.car;
        s.controls.profiles[2].setAbs(level);
        if(road==1)c.surface.fill(.35);
        if(road==2)c.surface={.3,1,.3,1};
        if(road==3)c.surface.fill(.7);
        int down=0,up=0,t=0,count=0;
        double distance=0,lock=0,slip=0,yaw=0,beta=0;
        while(t++<9000){
            auto before=c.p;int gear=c.drive.gear;
            s.step({0,1,road==3 && t>40 && t<480?.10:0.},Device::wheel);
            auto v=Q{c.q.v*-1,c.q.w}.rot(c.v);
            down+=c.drive.gear<gear;up+=c.drive.gear>gear;
            distance+=std::hypot(c.p.x-before.x,c.p.z-before.z);
            if(std::hypot(v.x,v.z)<.25)break;
            if(v.z>2){
                for(double x:c.ratio){slip+=std::max(0.,-x);lock+=x<-.95?.002:0.;++count;}
                yaw=std::max(yaw,std::abs(c.omega.y));
                beta=std::max(beta,std::abs(std::atan2(v.x,v.z))*57.29578);
            }
        }
        std::cout<<road<<','<<level<<','<<distance<<','<<lock<<','<<slip/count<<','<<yaw<<','<<beta<<','<<down<<','<<up<<','<<t*.002<<','<<c.p.x<<'\n';
        CHECK(t<9000 && up==0 && std::isfinite(distance));
        if(level && road>0)CHECK(lock<.1);
        if(level && road==2)CHECK(beta<4 && yaw<.2 && std::abs(c.p.x)<.5);
        if(level && road==3)CHECK(yaw>.1 && beta<15);
    }
    for(auto m:{Drive::Mode::Normal,Drive::Mode::Sport,Drive::Mode::Race}){
        Drive guard;guard.player=true;guard.setMode(m);guard.gear=1;guard.rpm=6990;
        for(int i=0;i<500;i++){
            guard.plan(32,.7,0,1,-.6);CHECK(guard.gear==1);
            guard.plan(32,0,0);CHECK(guard.gear==1);
        }
        guard.rpm=4600;guard.plan(21,1,.55,.35,-.3,.06);
        for(int i=0;i<180;i++){guard.plan(21,1,0);CHECK(guard.gear==1);}
        Session bend;init(bend,22,1);
        auto& b=bend.car.drive;b.setMode(m);
        auto& profile=bend.controls.profiles[2];profile.setAbs(4);profile.setTcs(3);
        int inBend=0;
        for(int i=0;i<2000;++i){
            int before=b.gear;
            bend.step({i>350?.85:0.,i<350?.6:0.,i<950?.085:0.},Device::wheel);
            if(b.cornerHold>0)inBend+=b.gear!=before;
        }
        CHECK(!inBend && std::isfinite(bend.car.v.z));
        Session s;init(s,30/3.6,0);auto& c=s.car;auto& d=c.drive;
        d.setMode(m);s.controls.profiles[2].setAbs(4);
        for(int cycle=0;cycle<2;cycle++){
            int count=0,up=0,down=0,wrong=0;
            while(c.v.z<200/3.6 && count++<40000){
                int g=d.gear;s.step({1,0,0},Device::wheel);up+=d.gear>g;
            }
            double acceleration=count*.002,peak=c.v.z*3.6;
            CHECK(c.v.z>=200/3.6);
            count=0;
            while(c.v.z>30/3.6 && count++<5000){
                int g=d.gear;s.step({0,1,0},Device::wheel);
                down+=d.gear<g;wrong+=d.gear>g;
                if(g!=d.gear)std::cout<<"shift,"<<int(m)<<','<<cycle<<','<<count*.002<<','<<g+1<<','<<d.gear+1<<','<<c.v.z*3.6<<','<<d.rpm<<'\n';
            }
            std::cout<<"cycle,"<<int(m)<<','<<cycle<<','<<acceleration<<','<<peak<<','<<up<<','<<count*.002<<','<<down<<','<<wrong<<'\n';
            CHECK(!wrong&&down&&count<5000);
        }
        Session cruise;init(cruise,25,2);auto& box=cruise.car.drive;box.setMode(m);
        int shifts=0,reversals=0,prior=0;
        for(int i=0;i<6000;i++){
            int old=box.gear;
            double gas=std::clamp(.19+.15*(25-cruise.car.v.z),0.,.45);
            cruise.step({gas,0,0},Device::wheel);
            if(old!=box.gear){
                ++shifts;
                int direction=box.gear-old;reversals+=prior*direction<0;prior=direction;
            }
        }
        std::cout<<"cruise,"<<int(m)<<','<<shifts<<','<<cruise.car.v.z<<'\n';
        CHECK(shifts<=2 && !reversals);
    }
}