#pragma once
#include "race.hpp"
namespace taw {
struct Quay {
    static constexpr auto nodes=Circuit::gates;
    static V point(int i){return nodes[(i+9)%9];}
    static V dir(int i){return (point(i+1)-point(i)).unit();}
    static V normal(int i){return V{0,1,0}.cross(dir(i));}
    static V edge(int i,double d){
        V n=normal(i)+normal(i-1);
        return point(i)+n*(d/n.dot(normal(i)));
    }
    struct Hit {int index; double offset; V along, side;};
    static Hit sample(V p){
        Hit best{0,1e6,{},{}};
        for(int i=0;i<9;i++){
            V a=dir(i);
            if((p-point(i)).dot(a+dir(i-1)) < -1e-8 || (p-point(i+1)).dot(a+dir(i+1))>1e-8)continue;
            V n=normal(i);
            double d=(p-point(i)).dot(n);
            if(std::abs(d)<std::abs(best.offset))best={i,d,a,n};
        }
        return best;
    }
    static bool outside(const Vehicle& c){
        // Check the centre and both shoulders of every tread against the rendered road bands.
        for(int i=0;i<4;i++){
            V centre=c.p+c.q.rot({i%2?-.8:.8,0,i<2?1.3:-1.3});
            V shoulder=c.q.rot({std::cos(c.heading[i]),0,-std::sin(c.heading[i])})*.12;
            for(auto p:{centre,centre+shoulder,centre-shoulder})
                if(std::abs(sample(p).offset)<=Circuit::width)return false;
        }
        return true;
    }
    static double mu(double d){
        d=std::abs(d);
        return d<=9?1:d<10?.84:d<12?.68:d<14?.49:.56;
    }
    static void step(Vehicle& c,bool post,double& impact){
        if(!post){
            for(int i=0;i<4;i++)
                c.surface[i]=mu(sample(c.p+c.q.rot({i%2?-.8:.8,0,i<2?1.3:-1.3})).offset);
            return;
        }
        impact*=.98;
        // Four footprint corners, normal impulse including yaw inertia.
        for(int i=0;i<4;i++){
            V arm=c.q.rot({(i%2?-.5:.5)*c.bodyWidth,0,i<2?2.12:-2.12});
            auto hit=sample(c.p+arm);
            double depth=std::abs(hit.offset)-16;
            if(depth<=0||depth>50)continue;
            V n=hit.side*(hit.offset>0?-1.:1.);
            c.p=c.p+n*depth;
            double lever=arm.cross(n).y;
            double vn=c.v.dot(n)+lever*c.omega.y;
            if(vn>=0)continue;
            double impulse=-1.12*vn/(1./Vehicle::totalKg+lever*lever/1800.);
            c.v=c.v+n*(impulse/Vehicle::totalKg);
            c.omega.y+=impulse*lever/1800;
            impact=std::max(impact,-vn);
        }
    }
};
struct Guide {
    static constexpr int N=216;
    struct Node { V pos; double curve{},speed{},ds{}; };
    std::array<Node,N> path{};
    int nearest(V p)const{
        int index=0;double best=1e30;
        for(int i=0;i<N;i++){V d=p-path[i].pos;if(d.dot(d)<best){best=d.dot(d);index=i;}}
        return index;
    }
    void build(const Vehicle& car){
        for(int i=0;i<N;i++){
            int k=i/24;
            double t=(i%24)/24.;
            auto turn=[](int j){return std::clamp(Quay::dir(j-1).cross(Quay::dir(j)).y*3.,-1.,1.);};
            double side=std::lerp(turn(k),turn(k+1),t);
            double offset=side*(.5+5.4*std::cos(t*2*std::numbers::pi));
            path[i].pos=Quay::edge(k,offset)*(1-t)+Quay::edge(k+1,offset)*t;
        }
        for(int pass=0;pass<20;pass++){
            auto prev=path;
            for(int i=0;i<N;i++){
                V p=prev[i].pos*.5+(prev[(i+1)%N].pos+prev[(i+N-1)%N].pos)*.25;
                if(std::abs(Quay::sample(p).offset)<7.3 && Circuit::distance(p)<7.3)path[i].pos=p;
            }
        }
        const double mass=Vehicle::totalKg;
        double grip=1;
        for(int i=0;i<4;i++)grip=std::min(grip,std::clamp(1-.002*std::abs(car.temperature[i]-70)-.2*car.wear[i],.6,1.));
        double balance=std::abs(car.axle[0].bar-car.axle[1].bar)/100000;
        double mu=grip*.87/(1+balance+.48/1.6*.1);
        for(int i=0;i<N;i++){
            auto& n=path[i];
            V a=n.pos-path[(i+N-1)%N].pos,b=path[(i+1)%N].pos-n.pos;
            n.ds=std::sqrt(b.dot(b));
            n.curve=2*std::abs(a.unit().cross(b.unit()).y)/std::max(.01,std::sqrt((a+b).dot(a+b)));
            double local=mu*Quay::mu(Quay::sample(n.pos).offset);
            n.speed=std::sqrt(local*9.81/std::max(.002,n.curve-local*.6*car.liftArea/mass));
        }
        for(int pass=0;pass<4;pass++)for(int sign:{1,-1})for(int j=0;j<N;j++){
            int i=sign>0?j:N-1-j;
            auto& n=path[i]; auto& other=path[(i+N+sign)%N];
            double v=n.speed, drag=.6*car.dragArea*v*v/mass;
            double traction=mu*(9.81+.6*car.liftArea*v*v/mass);
            double share=car.drive.layout==Layout::all?1:car.drive.layout==Layout::rear?.57:.43;
            double acc=sign>0?std::min(traction*share,131600/(mass*std::max(1.,v)))-drag:
                std::min(.91*traction,3200/(mass*.32))+drag;
            other.speed=std::min(other.speed,std::sqrt(v*v+2*std::max(0.,acc)*(sign>0?n.ds:other.ds)));
        }
    }
};
} // namespace taw