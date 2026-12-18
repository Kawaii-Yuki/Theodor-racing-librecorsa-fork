#pragma once
#include "session.hpp"
namespace taw {
struct Setup {
    Layout drive = Layout::rear;
    double wing = .15, bodyWidth = 1.76;
    // Units: N/mm, N s/m, N/mm, degrees per wheel, Nm, multiplier.
    int preset=-1;
    std::array<double,12> values{36,36,3000,3000,9,9,0,0,0,0,20,1};
    static constexpr double minimum[]={18,18,800,800,0,0,-.4,-.4,-4,-4,0,0};
    static constexpr double maximum[]={105,105,9500,9500,40,40,.4,.4,1,1,120,3};
    static constexpr double increment[]={1,1,100,100,1,1,.02,.02,.1,.1,5,.1};
    void select(int index){
        preset=std::clamp(index,0,2);
        constexpr double frequency[]={1.85,2.18,2.58}, damping[]={.55,.65,.72};
        constexpr double sprung=Vehicle::sprungKg/4;
        double w=2*std::numbers::pi*frequency[preset];
        for(int i=0;i<2;++i){
            double k=sprung*w*w*(i?.97:1.03);
            values[i]=k/1000;
            values[i+2]=2*damping[preset]*std::sqrt(k*sprung);
            values[i+4]=k*.001*(.23+.04*preset)*(i?.9:1.1);
            values[i+6]=i?.08:.0;
            values[i+8]=(i?-.65:-.85)-.45*preset;
        }
        values[10]=10+10*preset;
        values[11]=.65+.35*preset;
    }
    void change(int field, int direction) {
        if(field==3) select((preset+3+direction)%3);
        if(field>=4 && field<16){
            int j=field-4;
            values[j]=std::clamp(values[j]+increment[j]*direction,minimum[j],maximum[j]);
        }
        if (field == 0)
            drive = Layout((int(drive) + 3 + (direction > 0 ? 1 : -1)) % 3);
        if (field == 1)
            wing = std::clamp(wing + .05 * direction, 0., .8);
        if (field == 2)
            bodyWidth = std::clamp(bodyWidth + .02 * direction, 1.6, 2.);
    }
    void apply(Session &s) const {
        for(int i=0;i<2;++i)
            s.car.axle[i]={values[i]*1000,values[i+2],values[i+4]*1000,
                values[i+6]*std::numbers::pi/180,values[i+8]*std::numbers::pi/180};
        s.car.drive.preload=values[10];
        s.car.drive.lockScale=values[11];
        s.car.bodyWidth=bodyWidth;
        s.car.drive.layout = drive;
        s.car.liftArea = wing;
        s.car.dragArea = .64 * (bodyWidth / 1.76) + .18 * wing * wing;
    }
};
struct Circuit {
    // Original test loop, centreline in SI. Finish lies on the launch straight.
    static constexpr std::array<V, 9> gates{V{0, 0, 0},     {0, 0, 105},    {-40, 0, 145},
                                            {-135, 0, 145}, {-180, 0, 100}, {-130, 0, -15},
                                            {-130, 0, -75}, {-45, 0, -105}, {0, 0, -60}};
    static constexpr double width = 9;
    int next = 1, laps = 0;
    double elapsed = 0, best = 0, last = 0;
    bool invalid = false;
    double sectorStart=0, lastSector=0;
    int sector()const{return next==0?3:(next-1)/3+1;}
    static double distance(V p) {
        p.y = 0;
        double nearest = 1e20;
        for (size_t i = 0; i < gates.size(); i++) {
            V a = gates[i], d = gates[(i + 1) % gates.size()] - a;
            V e = p - a - d * std::clamp((p - a).dot(d) / d.dot(d), 0., 1.);
            nearest = std::min(nearest, e.dot(e));
        }
        return std::sqrt(nearest);
    }
    static V at(int i){return gates[(i+9)%9];}
    static V tangent(int i){return (at(i+1)-at(i)).unit();}
    static V gateNormal(int i){return (tangent(i-1)+tangent(i)).unit();}
    static double gateSpan(int i){return width/gateNormal(i).dot(tangent(i));}
    bool off=false;
    void update(V before, V after, double dt,std::optional<bool> allOutside={}) {
        before.y = after.y = 0;
        elapsed += dt;
        off=allOutside.value_or(distance(after)>width);
        if (off)
            invalid = true;
        V gate = gates[next], dir = gateNormal(next);
        double a = (before - gate).dot(dir), b = (after - gate).dot(dir);
        if (a >= 0 || b < 0)
            return;
        V cross = before + (after - before) * (-a / (b - a)) - gate;
        double span=gateSpan(next)+(allOutside.has_value()?1.65:0.);
        if (cross.dot(cross) > span * span)
            return;
        if(next%3==0){lastSector=elapsed-sectorStart;sectorStart=next?elapsed:0;}
        if (!next) {
            if (!invalid) {
                ++laps;
                last = elapsed;
                if (!best || last < best)
                    best = last;
            }
            elapsed = 0;
            invalid = false;
        }
        next = (next + 1) % gates.size();
    }
};
} // namespace taw