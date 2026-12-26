// Build this example alone. No dependencies on the executable or shared library.
#define ASTERION_NO_MAIN
#include "../universe.cpp"

int main(){
    using namespace asterion;
    Universe game("42");
    Cell here=Cell::parse("0,0,0");
    System system=game.get(here,"s88");
    // Place a game location on the fourth planet. Coordinates use degrees.
    auto site=system.sample(3,19.076,72.878);
    std::cout<<system.bodyName(3)<<"  "<<biomes[site.biome]<<"  "<<site.temp<<" K (model)\n";
    // Keep local vectors separate as you descend into the hierarchy.
    // At 60 fps advance one simulated day each real second.
    for(int frame=0;frame<=120;frame++){
        double days=frame/60.0;
        V3 p=system.at(6,days);              // parent planet relative to star
        V3 m=system.satelliteAt(6,0,days);   // satellite relative to planet
        if(frame%60==0){
            std::cout<<"Day "<<days<<"  planet x (AU) "<<p.x
                     <<"  moon orbit radius (km) "<<norm(m)*AU_KM<<"\n";
        }
    }
}
