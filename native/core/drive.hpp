#pragma once
#include "mechanics.hpp"
namespace taw {
enum class Layout {front,rear,all};
struct Pedals {double throttle{},brake{},steer{};};
using Wheels=std::array<double,4>;
struct Drive {
 Layout layout=Layout::rear;
 int gear=0;
 double shift=0,rpm=900;
 static constexpr std::array ratios{3.,2.,1.4,1.,.8};
 static constexpr std::array torque{215.,215.,215.,217.,220.,221.,223.,177.};
 Wheels distribute(double torqueNm,const Wheels& speed)const{
   Wheels out{};
   for(int i:{0,2}){
     double share=layout==Layout::all?.5:((i==0)==(layout==Layout::front)?1.:0.);
     if(!share)continue;
     double limit=20+.125*std::abs(torqueNm*share);
     double bias=std::clamp(8*(speed[i]-speed[i+1]),-limit,limit);
     out[i]=torqueNm*.5*share-bias;out[i+1]=torqueNm*.5*share+bias;
   }
   return out;
 }
 Wheels step(double h,double throttle,const Wheels& w){
   double mean=0;
   auto weights=distribute(1,{});
   for(int i=0;i<4;i++)mean+=weights[i]*w[i];
   double ratio=ratios[gear]*3.6;
   double road=std::max(0.,mean)*ratio*9.54929658551372;
   rpm=std::max(900.,road);
   shift=std::max(0.,shift-h);
   if(!shift){
     if(road>6500&&gear<4){gear++;shift=.1;}
     else if(road<2200&&gear>0){gear--;shift=.1;}
   }
   double gas=std::clamp(throttle,0.,1.);
   double kw=rpm<2000?.0225*rpm:rpm<6000?45+(rpm-2000)*.02375:140-(rpm-6000)*.01;
   double crank=gas*kw*9549.29658551372/rpm-(1-gas)*25*std::clamp((road-900)/800,0.,1.);
   if(shift||rpm>7000)crank=0;
   return distribute(crank*ratio*(crank>=0?.94:1.),w);
 }
 static double brake(double omega,double pedal,bool front,double h){
   double dw=1600*(front?.6:.4)*std::clamp(pedal,0.,1.)*h/1.3;
   return std::copysign(std::max(0.,std::abs(omega)-dw),omega);
 }
};
}
