#pragma once
#include "drive.hpp"
#include "tyre.hpp"
#include "sweep.hpp"
namespace taw {
struct Plane {
 std::optional<double> operator()(V)const{return 0.;}
};
struct Vehicle {
 static constexpr double radius=.32, hubRest=radius-300*9.81/205000;
 V p{0,.48,0},v{},omega{}; Q q{};
 Drive drive{};
 Wheels spin{},hub{hubRest,hubRest,hubRest,hubRest},vertical{},load{};
 std::array<Tyre,4> tyres{};
 bool magic=true,rough=false,thermal=false;
 Wheels temperature{25,25,25,25},wear{};
 double command{},steerRate{};
 double rack{},ffb{},dragArea=0,liftArea=0;
 explicit Vehicle(double speed=0){v.z=speed;spin.fill(speed/(radius-(radius-hubRest)/3));}
 template<class Ground> void sub(double dt,Pedals u,const Ground& road){
   auto prior=spin; auto torques=drive.step(dt,u.throttle,spin);
   V up=q.rot({0,1,0}),forward=q.rot({0,0,1});
   V force=v*(-.6*dragArea*std::sqrt(v.dot(v)))-up*(.6*liftArea*std::pow(v.dot(forward),2));
   V moment{},wheelMomentum{};rack=0;
   Wheels bump{},rate{};
   std::array<V,4> arms;
   for(int i=0;i<4;i++){
     arms[i]=q.rot({i%2?-.8:.8,0,i<2?1.3:-1.3});
     bump[i]=hub[i]-hubRest+.48-p.y-arms[i].y;
     rate[i]=vertical[i]-v.y-q.rot(omega).cross(arms[i]).y;
   }
   for(int i=0;i<4;i++){
     bool front=i<2;
     double d=bump[i];
     double spring=265*9.81+36000*d+3000*rate[i]+9000*(d-bump[i^1])
       +90000*std::max(0.,d-.06)+120000*std::min(0.,d+.09);
     V arm=arms[i]; auto& rubber=tyres[i];
     double angle=(front?-.48869219*std::clamp(u.steer,-1.,1.):0)+(i%2?-1:1)*lut(toe,d*100+8);
     V f=q.rot({std::sin(angle),0,std::cos(angle)});
     auto hit=patch(road,p+arm,V{f.x,0,f.z}.unit());
     V micro=rough?texture(p+arm,rubber.length):V{};
     V patchVel=v+q.rot(omega).cross(arm);
     double depth=hit?hit->h+micro.y+radius-hub[i]:0;
     V foot{arm.x,hit?hit->h-p.y:hub[i]-radius-p.y,arm.z};
     double n=load[i]=depth>0?std::max(0.,205000*depth-1300*(vertical[i]-micro.x*patchVel.x-micro.z*patchVel.z)):0;
     double rolling=std::max(.2,radius-std::max(0.,depth)/3); V tire{};
     double fx=0;
     double sign=i%2?1.:-1.;
     double own=-sign*lut(toe,d*100+8);
     if(n>0){
       V side=hit->n.cross(f).unit(); f=side.cross(hit->n);
       V speed=v+q.rot(omega).cross(foot);
       double psi=(front?steerRate:0)+(own-rubber.twist.prev)/dt+q.rot(omega).dot(hit->n);
       double lean=-sign*lut(camber,d*100+8)+std::asin(std::clamp(up.dot(side),-1.,1.));
       double grip=thermal?std::clamp(1-.002*std::abs(temperature[i]-70)-.2*wear[i],.6,1.):1;
       auto g=rubber.solve(dt,f.dot(speed),side.dot(speed),spin[i],rolling,n,depth,lean,psi,magic,grip);
       if(thermal){
         double slipPower=std::abs(g.x*(spin[i]*rolling-f.dot(speed)))+std::abs(g.y*side.dot(speed));
         temperature[i]+=dt*(.45*slipPower-(12+std::abs(rubber.vx))*(temperature[i]-25))/4500;
         wear[i]=std::min(1.,wear[i]+dt*slipPower/5e7);
       }
       fx=g.x;
       tire=f*fx+side*g.y+hit->n*n;
       moment=moment+hit->n*g.mz;
       if(front){
         Q inv{q.v*-1,q.w};
         double kpi=std::atan(.03/.26)-lut(camber,d*100+8);
         Upright upright{sign,angle,radius-depth,kpi,0,.05-(rubber.lastRadius-.1)*std::tan(kpi),0};
         rack-=1.3*spin[i]*q.rot(omega).dot(f);
         rack+=upright.torque(inv.rot(hit->n),inv.rot(f),inv.rot(side),fx,g.y,n,g.mz,g.mx);
       }
     }else rubber.solve(dt,0,0,0,rolling,0,0,0,0,magic,1);
     rubber.lastRadius=radius-std::max(0.,depth);
     rubber.twist.prev=own;
     double roll=.012*n*rolling*std::clamp(spin[i],-1.,1.);
     double demand=u.brake;
     if(demand>.05 && torques[i]<0 && spin[i]>0)
       demand=std::max(0.,demand+.94*torques[i]/(1600*(front?.6:.4)));
     spin[i]=Drive::brake(spin[i]+(torques[i]-fx*rolling-roll)*dt/1.3,demand,front,dt);
     wheelMomentum=wheelMomentum+V{std::cos(angle),0,-std::sin(angle)}*(1.3*spin[i]);
     vertical[i]+=(tire.y-spring-35*9.81)*dt/35;
     hub[i]+=vertical[i]*dt;
     tire.y=spring;
     force=force+tire;
     moment=moment+foot.cross(tire);
   }
   // Project the coupled speed increment onto the crank inertia under lock.
   if(!drive.shift && drive.rpm>2200){
     auto weights=drive.distribute(1,{});
     double ds=0,norm=0;
     for(int i=0;i<4;i++){ds+=weights[i]*(spin[i]-prior[i]);norm+=weights[i]*weights[i];}
     double reflected=.23*std::pow(3.6*drive.ratios[drive.gear],2);
     for(int i=0;i<4;i++)spin[i]-=weights[i]*ds*reflected/(1.3+norm*reflected);
   }
   v=v+V{force.x/1200,force.y/1060-9.81,force.z/1200}*dt;
   p=p+v*dt;
   V t=Q{q.v*-1,q.w}.rot(moment)-omega.cross(wheelMomentum+V{1600*omega.x,1800*omega.y,520*omega.z});
   omega=omega+V{t.x/1600,t.y/1800,t.z/520}*dt;
   q=q.integrate(omega,dt);
 }
 void settle(double speed){
   rough=true;
   for(int j=0;j<1200;j++){
     V z=q.rot({0,0,1});v.x=speed*z.x;v.z=speed*z.z;
     for(int i=0;i<4;i++)spin[i]=(j?std::max(0.,tyres[i].vx):speed)/std::max(.2,radius-(radius-tyres[i].lastRadius)/3);
     sub(.0005,{},Plane{});
     p.x=p.z=0;omega.y=0;
   }
   V z=q.rot({0,0,1});v=V{z.x,0,z.z}.unit()*speed;omega={};
   for(int i=0;i<4;i++){auto& t=tyres[i];t.a=t.k=0;spin[i]=speed/std::max(.2,radius-(radius-t.lastRadius)/3);}
 }
 template<class Ground> void tick(Pedals input,const Ground& ground,int count=4){
   double target=-.48869219*std::clamp(input.steer,-1.,1.);
   steerRate=(target-command)/.002;command=target;
   ffb=0; for(int i=0;i<count;i++){sub(.002/count,input,ground);ffb+=std::clamp(rack/600.,-1.,1.)/count;}
 }
};
struct Clock {
 double remainder{},dropped{};
 template<class Step> int frame(double seconds,Step step){
   if(!std::isfinite(seconds)||seconds<=0)return 0;
   dropped+=std::max(0.,seconds-.1);
   remainder+=std::min(.1,seconds);
   int n=0;
   while(remainder+1e-12>=.004){step();step();remainder-=.004;++n;}
   remainder=std::max(0.,remainder);
   return n;
 }
};
}
