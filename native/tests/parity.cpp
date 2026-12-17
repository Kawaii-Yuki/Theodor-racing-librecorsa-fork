#include "../core/straight.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

int main(int argc, char** argv) {
    if (argc!=2) return 2;
    std::ifstream input(argv[1]);
    if (!input) return 2;
    taw::State state;
    std::string line;
    double worst=0;
    for (int tick=0; tick<500; ++tick) {
        if (!std::getline(input,line)) return 2;
        std::istringstream row(line);
        taw::advance(state,tick<100 ? 0 : tick<300 ? 350 : -250);
        const auto& w=state.omega;
        const double actual[]={state.distance,state.speed,w[0],w[1],w[2],w[3]};
        for (int i=0;i<6;++i) {
            double expected;
            if ((i && row.get()!=',') || !(row>>expected) || !std::isfinite(expected)) return 2;
            const double error=std::abs(actual[i]-expected);
            if (!std::isfinite(error) || error>1e-9+1e-10*std::abs(expected)) {
                std::cerr<<"tick "<<tick+1<<" column "<<i<<" error "<<error<<'\n';
                return 1;
            }
            worst=std::max(worst,error);
        }
        if (!(row>>std::ws).eof()) return 2;
    }
    if (std::getline(input,line)) return 2;
    std::cout<<"500 ticks, max absolute difference "<<worst<<'\n';
}
