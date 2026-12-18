#include "../core/quay.hpp"
#include <fstream>
#include <iostream>
using namespace taw;
void prepare(Session &s,Layout l,double speed){
 s.car=Vehicle(speed,Vehicle::Integration::Refined);
 s.car.magic=false;s.car.thermal=true;s.car.drive.player=true;
 Setup t;t.drive=l;t.select(1);t.apply(s);
 s.controls.profiles[0].select(1);
}
int main(int argc,char** argv){
 if(argc!=2)return 1;
 std::ofstream csv(argv[1]);
 csv<<"layout,key,t,rawSteer,steer,leftDeg,rightDeg,rawGas,gas,speed,yawDegS,betaDeg,alphaFL,alphaRR,slipLF,slipLR,abs,tcs,esc,counter,rpm,gear\n";
 for(auto l:{Layout::front,Layout::rear,Layout::all})for(int key:{-1,1}){
  Session s;prepare(s,l,0);
  double peak=0,beta=0,peakCut=0,yaw2=0;int esc=0;
  for(int i=0;i<2000;i++){
   s.step({1,0,double(key)},Device::keyboard);
   auto& c=s.car;auto& ctrl=s.controls;
   V v=Q{c.q.v * -1,c.q.w}.rot(c.v);
   double slip=std::atan2(v.x,std::max(1.,v.z))*57.29578;
   double yaw=c.omega.y*57.29578;
   double absLevel=1-*std::min_element(ctrl.pressure.begin(),ctrl.pressure.end());
   double tc=1-ctrl.traction,stability=std::max(0.,*std::max_element(c.drive.brakeDelta.begin(),c.drive.brakeDelta.end()));
   double counter=s.filtered.steer-ctrl.intent.steer;
   if(i<1000){
    peakCut=std::max(peakCut,tc);
    if(stability>0)esc++;
    yaw2=std::max(yaw2,std::abs(yaw));
   }
   beta=std::max(beta,std::abs(slip));peak=std::max(peak,std::abs(yaw));
   csv<<int(l)<<','<<key<<','<<(i+1)*.002<<','<<key<<','<<s.filtered.steer<<','<<-c.heading[0]*57.29578<<','<<-c.heading[1]*57.29578<<",1,"<<s.filtered.throttle<<','<<std::sqrt(c.v.dot(c.v))<<','<<yaw<<','<<slip<<','<<c.alpha[0]<<','<<c.alpha[3]<<','<<c.ratio[0]<<','<<c.ratio[2]<<','<<absLevel<<','<<tc<<','<<stability<<','<<counter<<','<<c.drive.rpm<<','<<c.drive.gear+1<<'\n';
  }
  std::cout<<int(l)<<" key "<<key<<" first2s: maxCut "<<peakCut<<" ESCs "<<esc*.002<<" yaw "<<yaw2<<" 4s: yaw "<<peak<<" beta "<<beta<<"\n";
 }
 for(double gas:{.35,1.}){
  Session s;prepare(s,Layout::rear,0);
  int gear=0;double time=0;
  for(int i=0;i<12000;i++){
   double rpm=s.car.drive.rpm;
   s.step({gas,0,0},Device::wheel);
   if(s.car.drive.gear!=gear){
    std::cout<<"gas "<<gas<<" t "<<i*.002<<" gear "<<s.car.drive.gear+1<<" from rpm "<<rpm<<" speed "<<s.car.v.z*3.6<<"\n";
    gear=s.car.drive.gear;
   }
   if(!time&&s.car.v.z>=100/3.6)time=(i+1)*.002;
  }
  std::cout<<"100 time "<<time<<" final "<<s.car.v.z*3.6<<"\n";
 }
}