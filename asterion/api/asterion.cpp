#define ASTERION_NO_MAIN
#define ASTERION_EXPORTS
#include "../universe.cpp"
#include "asterion.h"
#include <cstring>

struct AstSystem {
    asterion::Universe u;
    asterion::Cell c;
    asterion::System sys;
    AstSystem(const char *seed,const char *cell,const char *star):
        u(seed),c(asterion::Cell::parse(cell)),sys(u.get(c,star)){}
};

extern "C" {
AstSystem *ast_open(const char *seed,const char *cell,const char *star){
    if(!seed || !cell || !star)return nullptr;
    try{return new AstSystem(seed,cell,star);}catch(...){return nullptr;}
}
void ast_close(AstSystem *s){delete s;}
int ast_count(const AstSystem *s){return s?s->sys.host.count:-1;}
int ast_position(const AstSystem *s,int planet,int moon,double days,double *xyz){
    if(!s || !xyz || moon < -1)return 0;
    try{
        auto p=moon==-1?s->sys.at(planet,days):s->sys.satelliteAt(planet,moon,days);
        xyz[0]=p.x;xyz[1]=p.y;xyz[2]=p.z;
        return 1;
    }catch(...){return 0;}
}
int ast_surface(const AstSystem *s,int planet,double lat,double lon,double *values){
    if(!s || !values)return -1;
    try{
        auto p=s->sys.sample(planet,lat,lon);
        values[0]=p.height;values[1]=p.temp;values[2]=p.wet;
        return p.biome;
    }catch(...){return -1;}
}
size_t ast_json(const AstSystem *s,double days,char *out,size_t cap){
    if(!s)return 0;
    try{
        std::ostringstream stream;stream.imbue(std::locale::classic());
        stream<<std::setprecision(16);
        asterion::systemJson(stream,s->u,s->c,s->sys,days,0);
        const auto body=stream.str();
        size_t n=body.size()+1;
        if(out && cap>=n)std::memcpy(out,body.c_str(),n);
        return n;
    }catch(...){return 0;}
}
}
