#pragma once
#include "steering.hpp"
// Analytical planar hinge specialisation for the synthetic eight-point fixture.
// Derived from MIT suspension-kinematics.ts, KhazP 2026.
namespace taw {
struct Link {
 Upright kp;
 double lean;
 V patchRate,hubRate;
};
inline Link solveLink(double bump,double rack,double sign,double radius){
 double z=std::clamp(bump,-.08,.08),span=std::sqrt(.45*.45-z*z);
 V lower{.5-span,-.1+z,0},upper{},du{};
 double theta=std::asin(z/.34);
 for(int j=0;j<=4;j++){
   double c=std::cos(theta),s=std::sin(theta);
   upper={.42-.34*c+.02*s,.14+.34*s+.02*c,0};
   du={.34*s+.02*c,.34*c-.02*s,0};
   V axis=upper-lower;
   if(j<4)theta=std::clamp(theta-(axis.dot(axis)-.0685)/(2*axis.dot(du)),-.5,.5);
 }
 V axis=upper-lower,k=axis.unit();
 double kpi=std::atan2(axis.x,axis.y);
 double tilt=std::atan2(.03,.26)-kpi;
 Q align{{0,0,std::sin(tilt/2)},std::cos(tilt/2)};
 V arm=align.rot({0,.1,-.12}),base=lower-V{.5+sign*rack,0,-.12};
 double parallel=k.dot(arm)*k.dot(base);
 double p=base.dot(arm)-parallel,q=base.dot(k.cross(arm));
 double rhs=.5*(.45*.45-base.dot(base)-arm.dot(arm))-parallel;
 double phase=std::atan2(q,p),spread=std::acos(std::clamp(rhs/std::hypot(p,q),-1.,1.));
 auto wrap=[](double v){return std::atan2(std::sin(v),std::cos(v));};
 double a=wrap(phase+spread),b=wrap(phase-spread),psi=std::abs(a)<std::abs(b)?a:b;
 Q turn{k*std::sin(psi*.5),std::cos(psi*.5)};
 V tie=turn.rot(arm),spin=(turn*align).rot({1,0,0}),hub=(turn*align).rot({-.05,.1,0});
 V contact=hub+(spin*spin.y-V{0,1,0}).unit()*radius;
 V vb{z/span,1,0},dv=du*(axis.dot(vb)/axis.dot(du))-vb;
 V om=axis.cross(dv)*(1/axis.dot(axis));
 V rod=base+tie;
 double den=rod.dot(k.cross(tie));
 if(std::abs(den)>1e-9)om=om-k*(rod.dot(vb+om.cross(tie))/den);
 V vh=vb+om.cross(hub),vc=vb+om.cross(contact);
 double inv=std::abs(vh.y)>.2?1/vh.y:1;
 return {{sign,sign*std::atan2(-spin.z,spin.x),radius,kpi,0,contact.y*axis.x/axis.y-contact.x,-contact.z},
   std::asin(std::clamp(spin.y,-1.,1.)),vc*inv,vh*inv};
}
inline Link linkage(double d,double command,double side,double radius){
 static const double ratio=.001/solveLink(0,.001,-1,.33).kp.angle;
 return solveLink(d,ratio*command,side,radius);
}
}
