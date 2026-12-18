#include "../core/tyre.hpp"
#include <fstream>
#include <iostream>
using namespace taw;
int main(int argc,char**argv) {
    if(argc!=2)return 2;
    std::ifstream in(argv[1]);
    for(double level:{1.,.8}){
        Tyre tyre;tyre.shape=Tyre::fit(level);
        constexpr double h=.0005,n=3000,depth=n/205000,roll=.32-depth/3;
        double w=10/roll,maxForce=0,maxSpin=0;
        int first=-1,one=-1;
        for(int j=0;j<4000;j++){
            double id,k,fx,omega;int index;
            if(!(in>>id>>index>>k>>fx>>omega)||id!=level||index!=j)return 2;
            double vy=j>=2000&&j<3000?.15:0;
            auto out=tyre.solve(h,10,vy,w,roll,n,depth,0,0,true,1);
            w+=h*(150-out.x*roll)/1.3;
            if(!std::isfinite(w+omega+out.x+fx+k))return 3;
            if(first<0&&(fx!=out.x||k!=tyre.k||omega!=w)){
                first=j;
                std::cout<<"first delta k "<<tyre.k-k<<" Fx "<<out.x-fx<<" spin "<<w-omega<<"\n";
            }
            if(one<0&&std::abs(w-omega)>1)one=j;
            maxForce=std::max(maxForce,std::abs(out.x-fx));
            maxSpin=std::max(maxSpin,std::abs(w-omega));
        }
        std::cout<<"falloff "<<level<<" first unequal "<<first<<" first >1rad/s "<<one
                 <<" max Fx N "<<maxForce<<" max spin rad/s "<<maxSpin<<"\n";
    }
}
