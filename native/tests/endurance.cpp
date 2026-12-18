#include "../core/quay.hpp"
#include <iostream>
static taw::Pedals Driver(const taw::Vehicle& car,const taw::Circuit& track){
 using namespace taw;
 V p = car.p;
 p.y = 0;
 V goal = track.gates[track.next], next = track.gates[(track.next + 1) % track.gates.size()];
 V prev = track.gates[(track.next + track.gates.size() - 1) % track.gates.size()];
 V direction = (goal - prev).unit();
 double remaining = (goal - p).dot(direction);
 constexpr double look = 9;
 V target = remaining < look ? goal + (next - goal).unit() * (look - remaining)
                             : goal - direction * (remaining - look);
 V d = target - p, forward = car.q.rot({0, 0, 1});
 double curvature = 2 * forward.cross(d).y / std::max(1., d.dot(d));
 double speed = std::sqrt(car.v.dot(car.v));
 double demand = std::clamp((remaining - 12) * .25, 0., 7.) + 6;
 double steer = std::clamp(-std::atan(2.6 * curvature) / .48869219, -1., 1.);
 Pedals controls{std::clamp(.1 + .25 * (demand - speed), 0., 1.),
                 std::clamp(.3 * (speed - demand), 0., 1.), steer};

 return controls;
}
using namespace taw;
void prepare(Session& s){
    Setup t;t.select(1);t.apply(s);
    s.car.integration=Vehicle::Integration::Refined;
    s.car.drive.player=true;
    s.roadStep=Quay::step;
}
int main(){
    Session a,b;
    prepare(a);prepare(b);
    for(int i=0;i<600;i++)a.frame(1./60,{.47,0,.025},Device::keyboard);
    for(int i=0;i<1440;i++)b.frame(1./144,{.47,0,.025},Device::keyboard);
    if(a.ticks!=5000||a.car.p.x!=b.car.p.x||a.car.p.z!=b.car.p.z||a.car.spin!=b.car.spin)return 1;
    Session stalls;
    prepare(stalls);
    for(int i=0;i<5;i++)stalls.advance(2.,[&]{stalls.step({.47,0,.025},Device::keyboard);});
    if(stalls.clock.dropped || stalls.ticks!=a.ticks || stalls.car.spin!=a.car.spin || stalls.car.p.z!=a.car.p.z)return 3;
    Session s;
    prepare(s);
    Circuit c;
    double dist=0;
    for(int i=0;i<90000;i++){
        auto old=s.car.p;
        s.step(Driver(s.car,c),Device::wheel);
        c.update(old,s.car.p,.002);
        dist=std::max(dist,Circuit::distance(s.car.p));
        if(!std::isfinite(s.car.p.z)||!std::isfinite(s.car.drive.rpm))return 2;
    }
    std::cout<<"180s substeps="<<s.car.substeps<<" laps="<<c.laps<<" best="<<c.best<<" last="<<c.last<<" offset="<<dist<<" gate="<<c.next<<"\n";
    return s.car.substeps!=1440000||!c.laps||dist>9;
}