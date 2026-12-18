#include "../core/quay.hpp"
#include "../core/sound.hpp"
#include <iostream>
#include <fstream>
#include <vector>
using namespace taw;
#define CHECK(expr) do { if(!(expr)){std::cerr<<"failed "<<__LINE__<<" "<<#expr<<"\n";return 1;} } while(false)
static void init(Session& s,Layout l,double v=0){
 s.car=Vehicle(v,Vehicle::Integration::Refined);
 s.car.magic=false;s.car.thermal=true;s.car.drive.player=true;
 s.controls.profiles[0].select(1);
 Setup setup;setup.drive=l;setup.select(1);setup.apply(s);
}
int main(int argc,char** argv){
 using M=Drive::Mode;
 for(int i=0;i<9;i++)for(double side:{-1.,1.}){
   Circuit t;t.next=i;
   V point=Quay::edge(i,side*8.99),f=Circuit::gateNormal(i);
   t.update(point-f,point+f,.002,false);
   CHECK(t.next==(i+1)%9 && !t.invalid);
 }
 Vehicle v;
 v.p={9.90,.48,50};CHECK(!Quay::outside(v));
 Circuit lap;lap.update(v.p,v.p,.002,Quay::outside(v));CHECK(!lap.invalid);
 v.p.x=9.94;CHECK(Quay::outside(v));lap.update(v.p,v.p,.002,Quay::outside(v));CHECK(lap.invalid);
 for(auto l:{Layout::front,Layout::rear,Layout::all}){
   for(double sign:{-1.,1.}){
     Session s;init(s,l);
     double yaw=0;
     for(int i=0;i<2000;i++){
       s.step({1,0,sign},Device::keyboard);
       CHECK(std::isfinite(s.car.v.z));
       yaw=std::max(yaw,std::abs(s.car.omega.y));
       if(i<1000)CHECK(!s.controls.counterAmount && !s.controls.escAmount && s.controls.traction>.5);
     }
     CHECK(yaw<1 && s.car.omega.y*sign<0 && s.car.substeps==32000);
     Session parking;init(parking,l,2);
     for(int i=0;i<300;i++)parking.step({0,0,sign},Device::keyboard);
     CHECK(std::abs(parking.car.command)>.45);
     for(int i=0;i<55;i++)parking.step({0,0,-sign},Device::keyboard);
     CHECK(parking.filtered.steer*sign<0);
   }
   Session u;init(u,l,4);
   int turnTick=0;
   for(int i=0;i<3500;i++){
      u.step({.17,0,turnTick?0.:1.},Device::keyboard);
      if(!turnTick&&u.car.q.rot({0,0,1}).z<-.995)turnTick=i+1;
   }
   CHECK(turnTick>0);
   std::cout<<"180 deg seconds "<<turnTick*.002<<" ";
   std::cout<<"U turn "<<int(l)<<" headingZ "<<u.car.q.rot({0,0,1}).z<<"\n";
   CHECK(u.car.q.rot({0,0,1}).z<0);
   Session h;init(h,l,27.77778);h.car.drive.gear=2;
   double maxYaw=0;
   for(int i=0;i<2200;i++){
     double steering=(i%400<70?1.:i%400>=200&&i%400<270?-1.:0.);
     h.step({.15,0,steering},Device::keyboard);
     maxYaw=std::max(maxYaw,std::abs(h.car.omega.y));
     CHECK(std::isfinite(h.car.v.z));
   }
   std::cout<<"slalom "<<int(l)<<" peak yaw "<<maxYaw<<"\n";
   CHECK(maxYaw>.01&&maxYaw<1);
   Session drift;init(drift,l,17);
   drift.controls.profiles[0].select(3);
   double rearSlip=0,slide=0;
   for(int i=0;i<700;i++){
      bool hand=i>=150&&i<420;
      drift.car.drive.hand=hand?1:0;
      drift.step({.35,0,.55},Device::keyboard);
      if(hand){
        CHECK(!drift.controls.counterAmount&&!drift.controls.escAmount&&!drift.controls.tcsAmount);
        rearSlip=std::max(rearSlip,-drift.car.ratio[2]);
        slide=std::max(slide,std::abs(drift.car.alpha[2]));
      }
   }
   std::cout<<"hand "<<int(l)<<" slip "<<rearSlip<<" slide "<<slide<<"\n";
   CHECK(rearSlip>.8&&slide>.1);
 }
 Drive d;d.player=true;d.gear=4;d.plan(16,1,0);
 CHECK(d.gear==0&&d.shift>0&&d.flare>0);
 d.shift=0;d.plan(18,.2,0);CHECK(d.gear==0);
 d.dwell=0;d.plan(18,.2,.8);CHECK(d.gear==0);
 d.setMode(M::ManualClutch);CHECK(!d.change(1,12));
 d.clutch=1;CHECK(d.change(1,12));d.shift=0;
 CHECK(!d.change(-1,28));d.protect=false;CHECK(d.change(-1,28));
 d.shift=0;d.clutch=0;d.plan(28,1,0);CHECK(d.gear==0);
 d.setMode(M::Manual);CHECK(!d.change(-1,2));CHECK(d.change(-1,0)&&d.reverse);
 d.shift=0;CHECK(d.change(1,0)&&!d.reverse);
 for(double throttle:{.35,1.})for(auto mode:{M::Normal,M::Sport,M::Race}){
   Session s;init(s,Layout::rear);
   auto& box=s.car.drive;box.setMode(mode);
   int prior=0,count=0;double first=0,t100=0;
   for(int i=0;i<13000;i++){
     double rpm=box.rpm;
     s.step({throttle,0,0},Device::wheel);
     if(box.gear!=prior){
        if(!count)first=rpm;
        CHECK(box.gear>prior && box.shift>0 && std::abs(box.shaftNm[2])<1e-6);
        count++;prior=box.gear;
     }
     if(s.car.v.z>=100/3.6 && !t100)t100=.002*(i+1);
   }
   std::cout<<"AT "<<int(mode)<<" throttle "<<throttle<<" first "<<first<<" count "<<count<<" 0-100 "<<t100<<"\n";
   CHECK(count>0 && first<7000);
   if(throttle==1)CHECK(first>6000&&t100>0);
   if(throttle<.5 && mode==M::Normal)CHECK(first<3500);
 }
 Session raw;init(raw,Layout::rear);raw.controls.profiles[0].select(0);
 raw.step({.8,.2,-1},Device::keyboard);
 CHECK(raw.filtered.steer==-1&&raw.filtered.throttle==.8&&raw.filtered.brake==.2);
 for(int i=0;i<4;i++){
    raw.controls.profiles[0].select(i);raw.step({.4,0,.64},Device::wheel);
    CHECK(raw.filtered.steer==.64);
 }
 Sound tone;Vehicle c;c.drive.rpm=3000;c.load.fill(3000);c.ratio.fill(2);
 std::vector<short> buf(48000);
 tone.render(c,0,false,buf.data(),48000);
 CHECK(std::abs(tone.frequency-100)<.01 && tone.tread[0].energy==0);
 c.tyres[0].slipSpeed=5;c.tyres[0].forceX=2800;
 Sound other=tone;tone.render(c,0,false,buf.data(),48000);
 CHECK(tone.tread[0].energy>.7 && tone.tread[1].energy==0);
 std::vector<short> chunks(48000);
 for(int j=0;j<100;j++)other.render(c,0,false,chunks.data()+j*480,480);
 CHECK(chunks==buf);
 if(argc==2){
   std::ofstream pcm(argv[1],std::ios::binary);
   Session s;init(s,Layout::rear);Sound sound;
   for(int i=0;i<6000;i++){
     s.car.drive.hand=(i>=4000 && i<4300)?1.:0.;
     s.step({i>=400 && i<3900?1.:0.,i>4500?.85:0.,i>3750&&i<4250?.42:0.},Device::keyboard);
     sound.render(s.car,0,false,buf.data(),96);
     pcm.write(reinterpret_cast<char*>(buf.data()),192);
   }
 }
}