#include "../core/quay.hpp"
#include "../core/sound.hpp"
#include <iostream>
using namespace taw;
int main(){
    Guide guide;
    Vehicle car;
    guide.build(car);
    double slow=100,fast=0;
    for(int i=0;i<Guide::N;i++){
        auto n=guide.path[i],b=guide.path[(i+1)%Guide::N];
        slow=std::min(slow,n.speed);fast=std::max(fast,n.speed);
        if(!(n.speed>0 && n.ds>.01 && b.speed*b.speed-n.speed*n.speed<=20*n.ds))return 1;
        for(int j=0;j<10;j++)if(Circuit::distance(n.pos+(b.pos-n.pos)*(j*.1))>8)return 2;
    }
    std::cout<<"guide "<<slow<<" to "<<fast<<" m/s\n";
    if(fast-slow<5)return 3;
    for(auto l:{Layout::front,Layout::rear,Layout::all}){
        Session s;
        s.car=Vehicle(18,Vehicle::Integration::Refined);
        s.car.magic=false;
        auto& d=s.car.drive;d.player=d.manual=true;d.layout=l;
        if(!d.change(1,18)||d.gear!=1)return 4;
        d.hand=1;
        for(int i=0;i<150;++i)s.step({},Device::wheel);
        if(!(std::abs(s.car.spin[2])<std::abs(s.car.spin[0])*.5))return 5;
        d.autoClutch=false;
        if(d.change(-1,9))return 6;
        d.clutch=1;
        if(!d.change(-1,9)||!d.flare)return 7;
        Session r;r.car.integration=Vehicle::Integration::Refined;
        auto& rd=r.car.drive;rd.layout=l;rd.manual=rd.player=true;
        if(!rd.change(-1,0))return 8;
        for(int i=0;i<500;i++)r.step({.45,0,0},Device::wheel);
        if(!(r.car.v.z<-.1))return 9;
    }
    double impact=0;
    car.p={15.4,.48,50};car.v.x=8;Quay::step(car,true,impact);
    if(!(impact>0 && car.v.x<8))return 10;
    Sound a;short buf[4800];
    car.load.fill(3200);car.alpha[0]=.3;car.drive.rpm=6000;
    a.render(car,0,false,buf,4800);
    if(a.frequency<199||a.slip<.8||*std::max_element(buf,buf+4800)<100)return 11;
    Circuit c;
    for(int i=1;i<=9;i++){
        auto p=Quay::point(i),v=Quay::dir(i-1);
        c.update(p-v,p+v,1);
    }
    if(c.laps!=1||c.last!=9||c.lastSector!=3)return 12;
    return 0;
}
