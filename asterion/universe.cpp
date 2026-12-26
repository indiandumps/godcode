// Asterion 1.0 | Deterministic streaming universe | C++17, standard library only.
// Build: c++ -std=c++17 -O3 -pthread universe.cpp -o universe
// Embed: define ASTERION_NO_MAIN and include this file in ONE translation unit.
// Coordinates and numerical limits are documented in README.md. All units explicit.
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#endif
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace asterion {
using std::string;
using std::uint32_t;
using std::uint64_t;
using std::abs;
using std::sin;
using std::cos;
using std::sqrt;
using std::log;
using std::pow;
using std::exp;
using std::floor;
using std::atan2;
using std::fmod;
using std::round;

// All outer coordinates are decimal strings. Never convert them to a float.
string canonical(const string& s) {
    size_t start = (!s.empty() && (s[0]=='-' || s[0]=='+')) ? 1 : 0;
    if (s.size()<=start || s.find_first_not_of("0123456789",start)!=string::npos)
        throw std::invalid_argument("expected a signed decimal integer");
    auto nz=s.find_first_not_of('0',start);
    return nz==string::npos ? "0" : (s[0]=='-'?"-":"")+s.substr(nz);
}
string successor(string s) {
    s=canonical(s);
    if(s[0]=='-'){
        for(size_t i=s.size();i-->1;){
            if(s[i]>'0'){ --s[i]; break; }
            s[i]='9';
        }
        return canonical(s);
    }
    for(size_t i=s.size();i-->0;){
        if(s[i]<'9'){ ++s[i]; return s; }
        s[i]='0';
    }
    return "1"+s;
}
string negate(const string& s) {return s=="0" ? s : s[0]=='-' ? s.substr(1) : "-"+s;}
string predecessor(const string& s) {return negate(successor(negate(canonical(s))));}

struct Cell {
    string x="0", y="0", z="0";
    static Cell parse(const string& s) {
        size_t i=s.find(','), j=i==string::npos?i:s.find(',',i+1);
        if(j==string::npos) throw std::invalid_argument("cell must be x,y,z");
        return {canonical(s.substr(0,i)),canonical(s.substr(i+1,j-i-1)),canonical(s.substr(j+1))};
    }
    string str()const {return x+","+y+","+z;}
    bool home()const {return x=="0" && y=="0" && z=="0";}
};

// Enumerate the complete integer lattice shell by shell, with no visited set.
// Two complete z faces, then the four walls of each intermediate z slice.
string shell(const Cell& c) {
    string n="0";
    for(auto v : {c.x,c.y,c.z}) {
        if(v[0]=='-')v.erase(0,1);
        if(v.size()>n.size() || (v.size()==n.size() && v>n))n=v;
    }
    return n;
}
Cell nextCell(Cell c) {
    string n=shell(c), lo=negate(n);
    if(c.x!=n) {
        bool interiorY=c.y!=lo && c.y!=n;
        bool interiorZ=c.z!=lo && c.z!=n;
        c.x=(interiorY && interiorZ)?n:successor(c.x);
    } else if(c.y!=n) {
        c.x=lo; c.y=successor(c.y);
    } else if(c.z!=n) {
        c.x=lo; c.y=lo; c.z=successor(c.z);
    } else {
        string v=negate(successor(n));
        c={v,v,v};
    }
    return c;
}

// A two-word key is a random recipe. The full address is the identity.
// Unsigned overflow is intentional. No global PRNG, no order dependence.
using U=uint32_t;
struct Key { U a,b; };
U mix(U x) {
    x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^(x>>16);
}
Key hashText(const string& ascii) {
    U a=2166136261u, b=0x6a09e667u;
    for(unsigned char c:ascii){a=(a^c)*16777619u; b=(b+c)*0x9e3779b1u;}
    return {mix(a),mix(b)};
}
Key branch(Key k,double i) {
    U lo=static_cast<U>(fmod(i,4294967296.0));
    U hi=static_cast<U>(floor(i/4294967296.0));
    return {mix(k.a^lo^(hi*0x9e3779b9u)),mix(k.b^hi^(lo*0x85ebca6bu))};
}
double rand01(Key k,U slot) {
    return (mix((k.a+slot*0x9e3779b9u)^mix(k.b+slot*0x85ebca6bu))+0.5)/4294967296.0;
}
struct Entry {string name; double ra,dec,ly; string type; double mass;};
// Numeric facts, J2000 angles converted to degrees. Selected entries only.
// See SOURCES.md for provenance, rounded distances and limitations.
const Entry stars[] = {
    {"Sun",0,0,0,"G2V",1},
    {"Proxima Centauri",217.4291667,-62.6794444,4.2465,"M5.5Ve",0.122},
    {"Alpha Centauri A",219.9020833,-60.8338889,4.3441,"G2V",1.079},
    {"Barnard's Star",269.4520833,4.6933333,5.9629,"M4.0Ve",0.144},
    {"Wolf 359",164.1216667,7.0147222,7.856,"M6.0V",0.09},
    {"Lalande 21185",165.8341667,35.97,8.3044,"M2.0V",0.39},
    {"Sirius A",101.2870833,-16.7161111,8.7094,"A1V",2.063},
    {"Gliese 65 A",24.7554167,-17.9502778,8.77,"M5.5Ve",0.102},
    {"Ross 154",282.4558333,-23.8361111,9.7063,"M3.5Ve",0.17},
    {"Ross 248",355.4779167,44.175,10.3057,"M5.5Ve",0.136},
    {"Epsilon Eridani",53.2325,-9.4583333,10.4749,"K2V",0.82},
    {"Gliese 887",346.4666667,-35.8530556,10.7241,"M0.5V",0.486},
    {"Ross 128",176.935,0.8044444,11.0074,"M4.0Vn",0.168},
    {"EZ Aquarii A",339.6391667,-15.2991667,11.109,"M5.0Ve",0.11},
    {"61 Cygni A",316.7245833,38.7494444,11.4039,"K5.0V",0.7},
    {"Procyon A",114.8254167,5.225,11.463,"F5IV-V",1.499},
    {"Struve 2398 A",280.6945833,59.6302778,11.4908,"M3.0V",0.334},
    {"Groombridge 34 A",4.5954167,44.0230556,11.6191,"M1.5V",0.38},
    {"DX Cancri",127.45625,26.7769444,11.6797,"M6.5Ve",0.09},
    {"Epsilon Indi A",330.8404167,-56.7861111,11.867,"K5Ve",0.754},
    {"Tau Ceti",26.0170833,-15.9375,11.9118,"G8.5Vp",0.783},
    {"GJ 1061",53.99875,-44.5125,11.9839,"M5.5V",0.113},
    {"YZ Ceti",18.1275,-16.9988889,12.1222,"M4.5V",0.13},
    {"Luyten's Star",111.8520833,5.2258333,12.3485,"M3.5Vn",0.26},
    {"Teegarden's Star",43.25375,16.8813889,12.497,"M6.5V",0.08},
    {"Kapteyn's Star",77.9191667,-45.0183333,12.8308,"M1.5VI",0.281},
    {"Lacaille 8760",319.31375,-38.8675,12.9472,"M0.0V",0.6},
    {"SCR 1845-6357 A",281.2720833,-63.9633333,13.0638,"M8.5V",0.07},
    {"Kruger 60 A",336.9979167,57.6958333,13.0724,"M3.0V",0.271},
    {"DENIS J1048-3956",162.06125,-39.935,13.1932,"M8.5V",0.08},
    {"Ross 614 A",97.3475,-2.8138889,13.363,"M4.5V",0.223},
    {"Wolf 1061",247.5754167,-12.6625,14.05,"M3.0V",0.294},
    {"TZ Arietis",30.055,13.0522222,14.578,"M4.5V",0.14},
    {"Wolf 424 A",188.3216667,9.0208333,14.595,"M5.5Ve",0.143},
    {"Gliese 687",264.1079167,68.3391667,14.8395,"M3.0V",0.401},
    {"Gliese 674",262.16625,-46.8952778,14.8492,"M3.0V",0.35},
    {"LHS 292",162.0525,-11.3372222,14.8706,"M6.5V",0.08},
    {"GJ 1245 A",298.4758333,44.4152778,15.2001,"M5.5V",0.11},
    {"Gliese 876",343.3195833,-14.2636111,15.2382,"M3.5V",0.37},
    {"GJ 1002",1.6825,-7.5394444,15.806,"M5.5V",0.11},
    {"Groombridge 1618",152.8420833,49.4541667,15.8857,"K7.0V",0.67},
    {"Gliese 412 A",166.3691667,43.5266667,15.9969,"M1.0V",0.48},
    {"Gliese 832",323.3916667,-49.0088889,16.2005,"M1.5",0.45},
    {"Gliese 682",264.2654167,-44.3191667,16.3328,"M4",0.27},
    {"40 Eridani A",63.8179167,-7.6527778,16.333,"K0.5",0.84},
    {"EV Lacertae",341.7070833,44.3338889,16.4761,"M3.5",0.35},
    {"70 Ophiuchi A",271.3641667,2.4997222,16.7074,"K0",0.9},
    {"Altair",297.6958333,8.8683333,16.73,"A7",1.79},
    {"EI Cancri A",134.5633333,19.7630556,16.8,"M5.5",0.12},
    {"GJ 3379",90.0145833,2.7066667,16.9861,"M3.5",0.2312},
    {"Gliese 445",176.9225,78.6911111,17.1368,"M3.5",0.14},
    {"2MASS J15404342-5101357",235.18125,-51.0266667,17.3738,"M7",0.09},
    {"GJ 3323",75.4891667,-6.9461111,17.5309,"M4",0.1705},
    {"Gliese 526",206.4325,14.8913889,17.7263,"M1",0.28},
    {"Stein 2051 A",67.7979167,58.9769444,17.9925,"M4",0.257},
    {"Gliese 251",103.7041667,33.2680556,18.2146,"M3",0.36},
    {"LP 816-60",313.1375,-16.9747222,18.3305,"M3.5",0.224},
    {"LSR J1835+3259",278.9079167,32.9986111,18.5534,"M8.5",0.053},
    {"Gliese 205",82.8641667,-3.6772222,18.6042,"M1",0.556},
    {"Gliese 229 A",92.6441667,-21.8647222,18.7906,"M1.5",0.579},
    {"Alsafi",293.09,69.6611111,18.7993,"K0",0.85},
    {"Ross 47",85.53875,12.4891667,18.8883,"M4",0.35},
    {"Gliese 570 A",224.3666667,-21.4155556,19.1987,"K4",0.802},
    {"Gliese 693",266.635,-57.3191667,19.2078,"M3",0.26},
    {"Gliese 754",290.2,-45.5583333,19.2724,"M4",0.173},
    {"Gliese 908",357.3020833,2.4011111,19.2745,"M1",0.37},
    {"Gliese 752 A",289.2304167,5.1688889,19.2922,"M2.5",0.46},
    {"Gliese 588",233.05375,-41.2755556,19.2996,"M2.5",0.43},
    {"Eta Cassiopeiae",12.27625,57.8152778,19.3314,"G0",0.972},
    {"36 Ophiuchi",258.8370833,-26.6025,19.4185,"K1.5",0.85},
    {"YZ Canis Minoris",116.1675,3.5525,19.533,"M4",0.308},
    {"GJ 1005",3.8670833,-16.1338889,19.577,"M3.5",0.179},
    {"HR 7703",302.7997083,-36.1011111,19.609,"K2.5",0.65},
    {"82 G. Eridani",49.9820833,-43.0697222,19.7045,"G8",0.7},
    {"Gliese 268",107.5075,38.5294444,19.7414,"M4.5",0.226},
    {"Delta Pavonis",302.1816667,-66.1819444,19.893,"G8",1.051},
    {"Alpha Centauri B",219.89625,-60.8372222,4.3441,"K1V",0.909},
};
constexpr size_t nCatalog=sizeof(stars)/sizeof(stars[0]);
// JPL SSD, Approximate Positions of the Planets, Table 1 (1800-2050).
// Alternating rows of elements and rates per Julian century.
constexpr double elements[16][6]={
    {0.38709927,0.20563593,7.00497902,252.2503235,77.45779628,48.33076593},
    {3.7e-7,0.00001906,-0.00594749,149472.67411175,0.16047689,-0.12534081},
    {0.72333566,0.00677672,3.39467605,181.9790995,131.60246718,76.67984255},
    {0.0000039,-0.00004107,-0.0007889,58517.81538729,0.00268329,-0.27769418},
    {1.00000261,0.01671123,-0.00001531,100.46457166,102.93768193,0},
    {0.00000562,-0.00004392,-0.01294668,35999.37244981,0.32327364,0},
    {1.52371034,0.0933941,1.84969142,-4.55343205,-23.94362959,49.55953891},
    {0.00001847,0.00007882,-0.00813131,19140.30268499,0.44441088,-0.29257343},
    {5.202887,0.04838624,1.30439695,34.39644051,14.72847983,100.47390909},
    {-0.00011607,-0.00013253,-0.00183714,3034.74612775,0.21252668,0.20469106},
    {9.53667594,0.05386179,2.48599187,49.95424423,92.59887831,113.66242448},
    {-0.0012506,-0.00050991,0.00193609,1222.49362201,-0.41897216,-0.28867794},
    {19.18916464,0.04725744,0.77263783,313.23810451,170.9542763,74.01692503},
    {-0.00196176,-0.00004397,-0.00242939,428.48202785,0.40805281,0.04240589},
    {30.06992276,0.00859048,1.77004347,-55.12002969,44.96476227,131.78422574},
    {0.00026291,0.00005105,0.00035372,218.45945325,-0.32241464,-0.00508664},
};
constexpr double solarRadius[8]={2439.4,6051.8,6371.0084,3389.5,69911,58232,25362,24622};
constexpr double solarMass[8]={0.330103,4.86731,5.97217,0.641691,1898.125,568.317,86.8099,102.4092};
constexpr int solarKind[8]={0,1,2,3,5,5,6,6};
const string solarName[8]={"Mercury","Venus","Earth-Moon barycenter","Mars","Jupiter","Saturn","Uranus","Neptune"};
const string kinds[7]={"Rock","Lava","Temperate","Desert","Ice","Gas giant","Ice giant"};
const string morph[4]={"Spiral","Barred spiral","Elliptical","Irregular"};
const string classes[9]={"M","K","G","F","A","B","White dwarf","Neutron star","Black hole"};
const string biomes[9]={"Basalt","Magma","Ocean","Coast","Woodland","Dunes","Glacier","Mountain","Cloud bands"};

// PORT-BEGIN
// This section is ordinary C++ and is also translated at package time for
// the offline viewer. Functions are pure and use named, independent slots.
constexpr double PI=3.14159265358979323846;
constexpr double TAU=2.0*PI;
constexpr double RAD=PI/180.0;
constexpr double AU_KM=149597870.7;
constexpr double CELL_LY=3000000.0;
constexpr double YEAR=365.2568983;
constexpr double SUN_EARTH=332946.0;
constexpr double EARTH_KM=6371.0084;
struct V3 { double x; double y; double z; };
struct Galaxy { Key key; bool home; V3 offset; int type; double radius; int arms; double twist; double angle; double population; double coreMass; };
struct Star { Key key; V3 pos; double mass; double luminosity; double kelvin; int kind; int count; double age; };
struct Orbit { double a; double e; double inc; double node; double peri; double mean; double period; };
struct Planet { Key key; Orbit orbit; double radius; double mass; double temp; int kind; int moons; bool ring; double water; int life; };
struct Moon { Orbit orbit; double radius; };
struct Sample { double height; double temp; double wet; int biome; };
double lower(double a,double b){return a<b?a:b;}
double upper(double a,double b){return a>b?a:b;}
double clamp01(double a){return lower(1.0,upper(0.0,a));}
double lerp(double a,double b,double t){return a+(b-a)*t;}
double norm(V3 a){return sqrt(a.x*a.x+a.y*a.y+a.z*a.z);}
double bell(Key k,int s){return rand01(k,s)+rand01(k,s+1)+rand01(k,s+2)+rand01(k,s+3)-2.0;}
int pick(Key k,int s,int n){return int(floor(rand01(k,s)*n));}

Galaxy galaxy(Key k,bool home){
    auto r=rand01(k,0);
    auto type=home?1:(r<0.52?0:(r<0.76?1:(r<0.9?2:3)));
    auto scale=home?0.0:0.76*CELL_LY;
    auto offset=V3{scale*(rand01(k,1)-0.5),scale*(rand01(k,2)-0.5),scale*(rand01(k,3)-0.5)};
    if(home) offset=V3{0.0,0.0,0.0};
    auto radius=home?50000.0:12000.0+72000.0*rand01(k,4);
    auto pop=home?180000000000.0:floor((8.0+68.0*rand01(k,5))*radius*radius);
    auto arms=home?4:2+pick(k,6,4);
    auto twist=home?3.65:2.4+2.1*rand01(k,7);
    auto angle=home?0.1:TAU*rand01(k,8);
    auto core=home?4000000.0:pop*(0.00001+0.00065*rand01(k,9));
    return Galaxy{k,home,offset,type,radius,arms,twist,angle,pop,core};
}

// A continuous distribution in the galaxy's local frame. The radial
// coordinate is sampled directly so arbitrary indices need no history.
V3 diskPoint(Galaxy g,Key k){
    auto u=rand01(k,0);
    auto v=rand01(k,1);
    auto r=0.012+0.985*pow(u,0.84);
    auto arm=pick(k,2,g.arms);
    auto a=g.angle+arm*TAU/g.arms+g.twist*log(1.0+2.5*r);
    auto scatter=(0.095+0.036/(r+0.04))*bell(k,3);
    a=a+scatter+0.047*sin(28.0*r+arm*4.0);
    if(v<0.19) a=TAU*rand01(k,7);
    auto x=r*cos(a);
    auto y=r*sin(a);
    auto z=bell(k,8)*(0.009+0.018*r);
    if(v>0.83 || g.type==2){
        auto s=g.type==2?0.63:0.15;
        auto q=s*sqrt(u);
        x=q*bell(k,12);
        y=q*bell(k,16)*(g.type==1?0.44:0.89);
        z=q*bell(k,20)*(g.type==2?0.61:0.37);
        auto t=x*cos(g.angle)-y*sin(g.angle);
        y=x*sin(g.angle)+y*cos(g.angle);
        x=t;
    }
    if(g.type==3){
        auto group=branch(g.key,400.0+pick(k,24,9));
        x=0.41*bell(group,0)+0.31*bell(k,12);
        y=0.41*bell(group,4)+0.31*bell(k,16);
        z=0.16*bell(k,20);
    }
    x=x*g.radius;
    y=y*g.radius;
    z=z*g.radius;
    // Reserve a sphere for the nearby catalogue, even when the seed changes.
    if(g.home && norm(V3{x+26000.0,y,z})<20.0) x=x+45.0;
    return V3{x,y,z};
}
double stellarPower(double m){
    return m<0.43?0.23*pow(m,2.3):(m<2.0?pow(m,4.0):1.5*pow(m,3.5));
}
Star star(Galaxy g,double index){
    auto k=branch(g.key,index);
    auto p=diskPoint(g,k);
    auto r=rand01(k,30);
    auto kind=r<0.677?0:(r<0.83?1:(r<0.912?2:(r<0.954?3:(r<0.97?4:(r<0.975?5:(r<0.994?6:(r<0.999?7:8)))))));
    auto t=rand01(k,31);
    auto m=0.085+0.4*t;
    if(kind==1) m=0.485+0.315*t;
    if(kind==2) m=0.80+0.25*t;
    if(kind==3) m=1.05+0.35*t;
    if(kind==4) m=1.4+0.7*t;
    if(kind==5) m=2.1+7.9*t;
    if(kind==6) m=0.45+0.75*t;
    if(kind==7) m=1.2+0.9*t;
    if(kind==8) m=4.0+28.0*t;
    auto power=kind==8?0.0:(kind==7?0.0001:(kind==6?0.003:stellarPower(m)));
    auto temp=kind==8?0.0:(kind==7?600000.0:(kind==6?11000.0:5772.0*pow(power/pow(m,1.6),0.25)));
    auto age=(kind>=6?12.0:lower(12.0,10.0*m/power))*(0.04+0.96*rand01(k,32));
    auto count=kind>5?0:2+pick(k,33,9);
    return Star{k,p,m,power,temp,kind,count,age};
}
V3 equatorial(double ra,double dec,double ly){
    return V3{ly*cos(dec*RAD)*cos(ra*RAD),ly*cos(dec*RAD)*sin(ra*RAD),ly*sin(dec*RAD)};
}
V3 galacticVector(V3 p){
    auto x=-0.0548755604*p.x-0.8734370902*p.y-0.4838350155*p.z;
    auto y=0.4941094279*p.x-0.4448296300*p.y+0.7469822445*p.z;
    auto z=-0.8676661490*p.x-0.1980763734*p.y+0.4559837762*p.z;
    return V3{x,y,z};
}
V3 galactic(V3 p){
    auto q=galacticVector(p);
    return V3{q.x-26000.0,q.y,q.z};
}

// SI-like units inside a level. Orbital distances use AU and angles radians.
// E is the eccentric anomaly. Rotation is Rz(node) Rx(inc) Rz(peri).
V3 ellipse(Orbit o,double E){
    auto x=o.a*(cos(E)-o.e);
    auto y=o.a*sqrt(1.0-o.e*o.e)*sin(E);
    auto u=x*cos(o.peri)-y*sin(o.peri);
    auto v=x*sin(o.peri)+y*cos(o.peri);
    auto w=v*cos(o.inc);
    return V3{u*cos(o.node)-w*sin(o.node),u*sin(o.node)+w*cos(o.node),v*sin(o.inc)};
}
double solve(double mean,double e){
    auto m=fmod(mean,TAU);
    if(m>PI) m=m-TAU;
    if(m < -PI) m=m+TAU;
    auto E=m+e*sin(m);
    for(int j=0;j<10;j++){
        auto step=(E-e*sin(E)-m)/(1.0-e*cos(E));
        E=E-step;
        if(abs(step)<1e-14) break;
    }
    return E;
}
V3 position(Orbit o,double days){
    auto phase=o.mean+TAU*(fmod(days,o.period)/o.period);
    return ellipse(o,solve(phase,o.e));
}
double coefficient(int i,int j,double t){return elements[i*2][j]+elements[i*2+1][j]*t;}
Orbit solarOrbit(int i,double days){
    auto t=days/36525.0;
    auto a=coefficient(i,0,t);
    auto e=coefficient(i,1,t);
    auto inc=coefficient(i,2,t)*RAD;
    auto L=coefficient(i,3,t);
    auto w=coefficient(i,4,t);
    auto node=coefficient(i,5,t)*RAD;
    auto mean=fmod(L-w,360.0)*RAD;
    auto period=360.0*36525.0/elements[i*2+1][3];
    return Orbit{a,e,inc,node,w*RAD-node,mean,period};
}
Planet solarPlanet(int i,double days){
    auto k=branch(Key{67391,893218},i);
    auto o=solarOrbit(i,days);
    auto temp=278.3/sqrt(o.a);
    return Planet{k,o,solarRadius[i],solarMass[i]/5.97217,temp,solarKind[i],0,i>=4,i==2?0.71:0.0,i==2?2:0};
}

// The same system plane, spacings and object seeds are used for every query.
// Avoid orbit crossings; this model does not integrate long-term resonances.
double axis(Star s,int i){
    auto a=upper(0.032,0.16*sqrt(s.luminosity))*(0.9+rand01(s.key,35));
    for(int j=1;j<=i;j++) a=a*(1.57+0.58*rand01(s.key,40+j));
    return a;
}
Planet planet(Star s,int i){
    auto k=branch(s.key,1000.0+i);
    auto a=axis(s,i);
    auto e=0.006+0.114*rand01(k,1);
    auto period=YEAR*sqrt(a*a*a/s.mass);
    auto o=Orbit{a,e,0.071*bell(k,2),TAU*rand01(k,6),TAU*rand01(k,7),TAU*rand01(k,8),period};
    auto flux=s.luminosity/(a*a);
    auto temp=278.3*pow(flux,0.25);
    auto volatiles=rand01(k,9);
    auto giant=rand01(k,10)<(temp<210.0?0.47:0.09);
    auto r=rand01(k,11);
    auto mass=giant?12.0*pow(66.0,r):0.055*pow(175.0,r);
    auto rad=giant?(mass<60.0?3.1+mass*0.065:10.8+1.7*bell(k,12)):pow(mass,0.276);
    auto water=clamp01(volatiles*1.1-0.07)*clamp01((480.0-temp)/185.0);
    auto mild=temp>=223.0 && temp<=337.0 && water>0.18 && mass>0.22;
    auto kind=giant?(mass>=60.0?5:6):(temp>690.0?1:(temp<215.0?4:(mild?2:(mass<0.22?0:3))));
    auto life=0;
    if(kind==2 && s.age>0.7 && rand01(k,16)<0.34) life=s.age>3.4 && rand01(k,17)<0.4?2:1;
    auto radius=rad*EARTH_KM;
    auto hill=a*(1.0-e)*pow(mass/(3.0*s.mass*SUN_EARTH),1.0/3.0);
    auto limit=hill*0.34*AU_KM/radius;
    auto n=pick(k,18,giant?10:4);
    auto moons=0;
    for(int j=0;j<n;j++){
        if(5.2*pow(1.85,j)>limit) break;
        moons=moons+1;
    }
    auto rings=giant && rand01(k,19)<0.49 && limit>4.0;
    return Planet{k,o,radius,mass,temp,kind,moons,rings,giant?0.0:water,life};
}
Moon moon(Planet p,int j){
    auto k=branch(p.key,400.0+j);
    auto a=(4.15+0.7*rand01(k,0))*pow(1.85,j)*p.radius/AU_KM;
    auto period=YEAR*sqrt(a*a*a*SUN_EARTH/p.mass);
    auto o=Orbit{a,0.034*rand01(k,1),0.12*rand01(k,2),TAU*rand01(k,3),TAU*rand01(k,4),TAU*rand01(k,5),period};
    auto radius=lower(2800.0,0.19*p.radius)*pow(rand01(k,6),2.0)+3.0;
    return Moon{o,radius};
}
// An exterior debris belt. Debris is sampled by index just like stars.
Orbit rock(Star s,double i){
    auto k=branch(s.key,1000000.0+i);
    auto a=axis(s,s.count-1)*(1.54+0.47*rand01(k,0));
    return Orbit{a,0.11*rand01(k,1),0.16*bell(k,2),TAU*rand01(k,6),TAU*rand01(k,7),TAU*rand01(k,8),YEAR*sqrt(a*a*a/s.mass)};
}
int beltCount(Star s){return s.count==0?0:600+pick(s.key,78,4200);}

// 3D value noise evaluated on a unit sphere avoids a longitude seam.
double smooth(double x){return x*x*x*(x*(x*6.0-15.0)+10.0);}
double lattice(Key k,int x,int y,int z){
    auto n=(x+2048)+(y+2048)*4096.0+(z+2048)*16777216.0;
    return rand01(branch(k,n),0)*2.0-1.0;
}
double plane(Key k,int x,int y,int z,double u,double v){
    auto a=lerp(lattice(k,x,y,z),lattice(k,x+1,y,z),u);
    auto b=lerp(lattice(k,x,y+1,z),lattice(k,x+1,y+1,z),u);
    return lerp(a,b,v);
}
double noise(Key k,double x,double y,double z){
    auto i=int(floor(x));
    auto j=int(floor(y));
    auto h=int(floor(z));
    auto u=smooth(x-i);
    auto v=smooth(y-j);
    return lerp(plane(k,i,j,h,u,v),plane(k,i,j,h+1,u,v),smooth(z-h));
}
Sample terrain(Planet p,V3 v){
    auto k=branch(p.key,789);
    auto f=2.8;
    auto amp=0.62;
    auto h=0.0;
    for(int i=0;i<6;i++){
        h=h+amp*noise(k,v.x*f,v.y*f,v.z*f);
        f=f*2.07;
        amp=amp*0.53;
    }
    auto rain=clamp01(0.46+noise(p.key,v.x*3.7,v.y*3.7,v.z*3.7)*0.66);
    auto elevation=h+(0.52-p.water)*1.28;
    auto local=p.temp*(1.12-0.32*abs(v.z))-upper(0.0,elevation)*23.0;
    auto b=0;
    if(p.kind>=5){
        elevation=0.52*sin(32.0*v.z+2.6*h)+0.22*sin(83.0*v.z+3.0*h)+0.32*h;
        b=8;
    } else if(p.kind==1) b=h<0.035?1:0;
    else if(p.kind==4 || (p.kind==2 && local<241.0)) b=6;
    else if(p.kind==2 && elevation<=0.0) b=2;
    else if(p.kind==2 && elevation<0.045) b=3;
    else if(elevation>0.68) b=7;
    else if(p.kind==2 || p.kind==3) b=(p.life==2 && rain>0.4)?4:5;
    return Sample{elevation,local,rain,b};
}
// PORT-END

string title(Key k) {
    static const char *head[]={"Ae","Ar","Bel","Cael","Cor","Cy","Del","El","Er","Fa","Gal","Hal","Ith","Io","Jun","Ka","Lys","Mer","Ny","Or","Phe","Qua","Rin","Sol","Tal","Ul","Ves","Wyn","Xa","Ys","Zen","Oph"};
    static const char *mid[]={"la","re","vi","n","th","s","di","ta","ra","ve","to","mi","lu","ca","ni","ri"};
    static const char *tail[]={"is","on","a","ar","os","ion","us","ea","um","ai","en","ae","ora","an","io","ix"};
    return string(head[pick(k,91,32)])+mid[pick(k,92,16)]+tail[pick(k,93,16)];
}
string galaxyName(const Galaxy &g){return g.home?"Milky Way":title(g.key);}
string label(const Star &s){return title(s.key)+" "+std::to_string(100+pick(s.key,94,900));}
string planetName(const Star &s,int index){return label(s)+" "+char('b'+index);}
constexpr double firstDay=-73048.5; // 1800-01-01 00:00
constexpr double endDay=18627.5;    // 2051-01-01 00:00, exclusive

struct System {
    Galaxy parent;
    Star host;
    string id, name, spectral;
    int catalog=-1;
    bool solar() const {return catalog==0;}
    bool fictional() const {return catalog<0;}
    void checkDate(double t)const{
        if(!std::isfinite(t) || abs(t)>1e12) throw std::out_of_range("day must be finite and within +/-1e12");
        if(solar() && (t<firstDay || t>=endDay)) throw std::out_of_range("JPL Table 1 is limited to 1800-2050");
    }
    Planet body(int i,double t=0.0)const{
        checkDate(t);
        if(i<0 || i>=host.count)throw std::out_of_range("planet index out of range");
        return solar()?solarPlanet(i,t):planet(host,i);
    }
    V3 at(int i,double t) const {
        return position(body(i,t).orbit,solar()?0.0:t);
    }
    string bodyName(int i)const{
        if(i<0 || i>=host.count)throw std::out_of_range("planet index out of range");
        return solar()?solarName[i]:planetName(host,i);
    }
    // Return a moon relative to its planet, in the same axes and units.
    V3 satelliteAt(int i,int j,double t)const{
        auto p=body(i,t);
        if(j<0 || j>=p.moons)throw std::out_of_range("moon index out of range");
        return position(moon(p,j).orbit,t);
    }
    Sample sample(int i,double lat,double lon)const{
        if(!fictional()) throw std::invalid_argument("surface samples are limited to generated planets");
        if(!std::isfinite(lat)||!std::isfinite(lon)||abs(lat)>90||abs(lon)>180)
            throw std::out_of_range("invalid latitude or longitude");
        return terrain(body(i),equatorial(lon,lat,1.0));
    }
};

uint64_t natural(const string& v) {
    string n=canonical(v);
    if(n[0]=='-') throw std::invalid_argument("expected a nonnegative integer");
    return std::stoull(n);
}
struct Universe {
    string seed;
    explicit Universe(const string& s="42"):seed(canonical(s)){}
    Galaxy at(const Cell& c)const {
        return galaxy(hashText("ast1/"+seed+"/"+c.str()),c.home());
    }
    System get(const Cell& c,const string& id)const {
        if(id.size()<2 || (id[0]!='s' && id[0]!='c')) throw std::invalid_argument("use s0, s1, ... or c0, c1, ...");
        auto i=natural(id.substr(1));
        auto g=at(c);
        if(id[0]=='s'){
            if(i>=static_cast<uint64_t>(g.population)) throw std::out_of_range("system index exceeds galaxy population");
            auto a=star(g,double(i));
            return {g,a,"s"+std::to_string(i),label(a),classes[a.kind],-1};
        }
        if(!c.home() || i>=nCatalog) throw std::out_of_range("catalog stars exist only in cell 0,0,0; check index");
        const auto &e=stars[i];
        auto pos=galactic(equatorial(e.ra,e.dec,e.ly));
        auto kind=string("MKGFAB").find(e.type[0]);
        Star a{hashText("catalog/"+std::to_string(i)),pos,e.mass,i==0?1.0:stellarPower(e.mass),i==0?5772.0:0.0,
               int(kind),i==0?8:0,0.0};
        return {g,a,"c"+std::to_string(i),e.name,e.type,int(i)};
    }
};

// The stream holds one galaxy and one system at a time. Each interval
// generates real stars, orbital states and satellites, then releases them.
struct Report {
    uint64_t systems=0, planets=0, moons=0, temperate=0, biospheres=0, remnants=0, debris=0;
    double signature=0.0;
};
Report survey(const Galaxy &g, uint64_t first, uint64_t count, double day) {
    if(!std::isfinite(day)||abs(day)>1e12) throw std::out_of_range("invalid simulation day");
    auto total=static_cast<uint64_t>(g.population);
    if(first>=total || count>total-first) throw std::out_of_range("invalid survey range");
    Report r;
    for(uint64_t index=first;index<first+count;++index){
        auto s=star(g,double(index));
        ++r.systems;
        r.remnants+=s.kind>=6;
        r.signature+=s.pos.x+s.pos.y+s.pos.z;
        r.debris+=beltCount(s);
        for(int i=0;i<s.count;++i){
            auto p=planet(s,i);
            auto v=position(p.orbit,day);
            ++r.planets;
            r.temperate+=p.kind==2;
            r.biospheres+=p.life>0;
            r.signature+=v.x+v.y+v.z;
            for(int j=0;j<p.moons;j++){
                auto q=position(moon(p,j).orbit,day);
                r.signature+=q.x+q.y+q.z;
                ++r.moons;
            }
        }
    }
    return r;
}

// JSON exporters use a classic locale. Names are trusted ASCII data.
void vectorJson(std::ostream& o,V3 v){o<<"["<<v.x<<","<<v.y<<","<<v.z<<"]";}
void orbitJson(std::ostream& o,Orbit b,double t) {
    o<<"{\"a_au\":"<<b.a<<",\"e\":"<<b.e<<",\"i_rad\":"<<b.inc<<",\"node_rad\":"<<b.node
     <<",\"argument_rad\":"<<b.peri<<",\"mean_rad\":"<<b.mean+TAU*fmod(t,b.period)/b.period
     <<",\"period_days\":"<<b.period<<",\"xyz_au\":";
    vectorJson(o,position(b,t)); o<<"}";
}
void galaxyJson(std::ostream& o,const Cell &c,const Galaxy &g){
    o<<"{\"cell\":\""<<c.str()<<"\",\"name\":\""<<galaxyName(g)<<"\",\"origin\":\""<<(g.home?"modeled Milky Way":"generated")
     <<"\",\"shape\":\""<<morph[g.type]<<"\",\"offset_ly\":";
    vectorJson(o,g.offset);
    o<<",\"radius_scale_ly\":"<<g.radius<<",\"generated_slots\":"<<uint64_t(g.population)
     <<",\"central_black_hole_model_solar_mass\":"<<g.coreMass<<"}";
}
void catalogJson(std::ostream& o,size_t i){
    const auto &e=stars[i];
    o<<"{\"id\":\"c"<<i<<"\",\"name\":\""<<e.name<<"\",\"spectral\":\""<<e.type
     <<"\",\"distance_ly\":"<<e.ly<<",\"ra_deg\":"<<e.ra<<",\"dec_deg\":"<<e.dec<<",\"mass_solar\":"<<e.mass
     <<",\"equatorial_j2000_ly\":";
    vectorJson(o,equatorial(e.ra,e.dec,e.ly));o<<"}";
}
void systemJson(std::ostream& o,const Universe &u,const Cell &c,const System &sys,double day,int rocks){
    sys.checkDate(day);
    const auto &s=sys.host;
    auto debris=sys.fictional()?beltCount(s):0;
    o<<"{\"version\":1,\"seed\":\""<<u.seed<<"\",\"galaxy\":";
    galaxyJson(o,c,sys.parent);
    o<<",\"day_from_j2000\":"<<day<<",\"star\":{\"id\":\""<<sys.id<<"\",\"name\":\""<<sys.name
     <<"\",\"origin\":\""<<(sys.fictional()?"generated":"catalog")<<"\",\"spectral\":\""<<sys.spectral
     <<"\",\"mass_solar\":"<<s.mass<<",\"galaxy_local_ly\":";
    vectorJson(o,s.pos);
    if(!sys.fictional()){o<<",\"reference\":";catalogJson(o,size_t(sys.catalog));}
    else o<<",\"luminosity_solar\":"<<s.luminosity<<",\"temperature_K\":"<<s.kelvin<<",\"age_Gyr\":"<<s.age;
    o<<"},\"orbit_frame\":\""<<(sys.solar()?"heliocentric J2000 ecliptic, JPL approximate":(sys.fictional()?"local to host, generated":"no planetary data loaded"))
     <<"\",\"planets\":[";
    for(int i=0;i<s.count;++i){
        auto p=sys.body(i,day);
        if(i)o<<",";
        o<<"{\"index\":"<<i<<",\"name\":\""<<sys.bodyName(i)<<"\",\"radius_km\":"<<p.radius<<",\"mass_earth\":"<<p.mass
         <<",\"orbit\":";
        orbitJson(o,p.orbit,sys.solar()?0:day);
        if(sys.fictional()){
            o<<",\"type\":\""<<kinds[p.kind]<<"\",\"temperature_proxy_K\":"<<p.temp<<",\"rings\":"<<(p.ring?"true":"false")
             <<",\"water_parameter\":"<<p.water<<",\"fictional_life_stage\":"<<p.life<<",\"moons\":[";
            for(int j=0;j<p.moons;j++){
                auto m=moon(p,j);
                if(j)o<<",";
                o<<"{\"index\":"<<j<<",\"radius_km\":"<<m.radius<<",\"planet_relative\":";
                orbitJson(o,m.orbit,day); o<<"}";
            }
            o<<"]";
        }
        o<<"}";
    }
    o<<"],\"debris_count\":"<<debris<<",\"debris_sample\":[";
    for(int i=0;i<std::min(rocks,debris);i++){
        if(i)o<<",";
        orbitJson(o,rock(s,i),day);
    }
    o<<"]}\n";
}
void summaryJson(std::ostream& o,const Universe& u,const Cell& c,const Galaxy& g,uint64_t start,double day,const Report& r){
    o<<"{\"seed\":\""<<u.seed<<"\",\"galaxy\":";
    galaxyJson(o,c,g);
    o<<",\"day_from_j2000\":"<<day<<",\"first\":"<<start<<",\"systems\":"<<r.systems<<",\"planets\":"<<r.planets
     <<",\"moons\":"<<r.moons<<",\"temperate\":"<<r.temperate<<",\"fictional_biospheres\":"<<r.biospheres
     <<",\"remnants\":"<<r.remnants<<",\"debris_slots\":"<<r.debris<<",\"checksum\":"<<r.signature<<"}\n";
}

#ifndef ASTERION_NO_MAIN
// Convert an arbitrarily long reference list one row at a time. A caller
// supplies a unique ID, two J2000 angles (degrees) and distance in ly.
void projectCatalog(std::istream &in,std::ostream &out){
    string line;
    uint64_t n=0;
    while(std::getline(in,line)){
        ++n;
        auto start=line.find_first_not_of(" \t\r");
        if(start==string::npos || line[start]=='#')continue;
        std::istringstream row(line);
        row.imbue(std::locale::classic());
        string id,extra;
        double ra=0,dec=0,ly=0;
        if(!(row>>id>>ra>>dec>>ly) || (row>>extra) ||
           id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._+-")!=string::npos ||
           !std::isfinite(ra)||!std::isfinite(dec)||!std::isfinite(ly)||
           ra<0||ra>=360||abs(dec)>90||ly<0||ly>std::numeric_limits<double>::max()/4)
            throw std::invalid_argument("bad catalog row "+std::to_string(n)+": expected ID RA_deg Dec_deg distance_ly");
        auto p=equatorial(ra,dec,ly);
        out<<"{\"id\":\""<<id<<"\",\"origin\":\"user-supplied\",\"distance_ly\":"<<ly<<",\"equatorial_j2000_ly\":";
        vectorJson(out,p);
        out<<",\"galactic_axes_from_sun_ly\":";
        vectorJson(out,galacticVector(p));
        out<<"}\n";
        if(!out)throw std::runtime_error("catalog output failed");
    }
    if(in.bad())throw std::runtime_error("catalog input failed");
}

struct Options {
    string command="stream", seed="42", id="s0", save, resume;
    Cell cell;
    uint64_t first=0,count=32,steps=0,delay=200,rocks=0,planetIndex=0;
    double day=0, lat=0,lon=0;
    bool ownCell=false,ownSeed=false,ownDay=false,ownRange=false,full=false;
};
double real(const string& s) {
    size_t pos=0;
    double v=std::stod(s,&pos);
    if(pos!=s.size() || !std::isfinite(v)) throw std::invalid_argument("expected a finite number");
    return v;
}
Options parse(int argc,char** argv){
    Options a;
    if(argc>1)a.command=argv[1];
    if(a.command=="--help" || a.command=="-h") a.command="help";
    if(a.command=="solar")a.id="c0";
    for(int i=2;i<argc;i++){
        string key=argv[i];
        if(++i>=argc)throw std::invalid_argument("missing value for "+key);
        string v=argv[i];
        if(key=="--seed"){a.seed=canonical(v);a.ownSeed=true;}
        else if(key=="--cell"){a.cell=Cell::parse(v);a.ownCell=true;}
        else if(key=="--star" && a.command!="solar")a.id=v;
        else if(key=="--first"){a.first=natural(v);a.ownRange=true;}
        else if(key=="--count"){a.count=natural(v);a.ownRange=true;}
        else if(key=="--format" && a.command=="stream" && (v=="systems" || v=="summary"))a.full=v=="systems";
        else if(key=="--days"){a.day=real(v);a.ownDay=true;}
        else if(key=="--steps")a.steps=natural(v);
        else if(key=="--delay")a.delay=natural(v);
        else if(key=="--planet")a.planetIndex=natural(v);
        else if(key=="--rocks")a.rocks=natural(v);
        else if(key=="--lat")a.lat=real(v);
        else if(key=="--lon")a.lon=real(v);
        else if(key=="--save" && a.command=="stream")a.save=v;
        else if(key=="--resume" && a.command=="stream")a.resume=v;
        else throw std::invalid_argument("unknown or unsupported option "+key);
    }
    if(a.resume.size()){
        if(a.ownSeed || a.ownCell || a.ownDay || a.ownRange)throw std::invalid_argument("resume restores seed, cell, range and day");
        std::ifstream f(a.resume);string tag,seed,cellStr,day,begin,length,extra;
        if(!(f>>tag>>seed>>cellStr>>day>>begin>>length) || tag!="ASTERION1" || (f>>extra))throw std::runtime_error("invalid or missing checkpoint");
        a.cell=Cell::parse(cellStr);a.seed=canonical(seed);a.day=real(day);
        a.first=natural(begin);a.count=natural(length);
        if(a.save.empty())a.save=a.resume;
    }
    if(!a.save.empty() && a.save!=a.resume && std::ifstream(a.save).good())
        throw std::invalid_argument("checkpoint path already exists; use --resume or choose a new name");
    if(!a.save.empty() && std::ifstream(a.save+".tmp").good())
        throw std::invalid_argument("inspect the existing .tmp checkpoint before continuing");
    if(a.delay>60000 || a.count<1 || a.count>1000000 || a.rocks>5000 || a.planetIndex>=10 ||
       abs(a.day)>1e12 || abs(a.lat)>90 || abs(a.lon)>180)
        throw std::out_of_range("option outside supported range; see help");
    return a;
}
void checkpoint(const string& file,const Options& a){
    if(file.empty())return;
    string temp=file+".tmp";
    std::ofstream f(temp,std::ios::trunc);
    f<<"ASTERION1 "<<a.seed<<" "<<a.cell.str()<<" "<<std::setprecision(17)<<a.day<<" "<<a.first<<" "<<a.count<<"\n";
    f.close();
    if(!f)throw std::runtime_error("checkpoint write failed");
#ifdef _WIN32
    bool failed=!MoveFileExA(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
#else
    bool failed=std::rename(temp.c_str(),file.c_str())!=0;
#endif
    if(failed)throw std::runtime_error("cannot replace checkpoint; new state is in "+temp);
}
volatile std::sig_atomic_t stopping=0;
void stop(int){stopping=1;}

void test(){
    auto check=[](bool ok,const string& msg){if(!ok)throw std::runtime_error("test failed: "+msg);};
    check(successor("-1000")=="-999" && successor("-1")=="0" && successor("0999")=="1000","carry");
    check(Cell::parse("-00,+002,000").str()=="0,2,0","canonical cell");
    string many(200,'9');
    check(successor(many)=="1"+string(200,'0') && predecessor("-"+many)=="-1"+string(200,'0'),"200-digit expansion");
    Cell c;
    std::array<int,21*21*21> seen{};
    for(size_t i=0;i<seen.size();i++){
        int x=std::stoi(c.x),y=std::stoi(c.y),z=std::stoi(c.z);
        check(abs(x)<=10 && abs(y)<=10 && abs(z)<=10,"shell bounds");
        check(++seen[(x+10)*441+(y+10)*21+z+10]==1,"shell uniqueness");
        c=nextCell(c);
    }
    check(c.str()=="-11,-11,-11","shell rollover");
    Universe u;
    for(size_t i=0;i<nCatalog;i++){
        auto e=stars[i];
        auto q=equatorial(e.ra,e.dec,e.ly);
        check(abs(norm(q)-e.ly)<1e-10 && e.ra>=0 && e.ra<360 && abs(e.dec)<=90,"catalog");
        auto p=galactic(q);
        check(abs(norm({p.x+26000,p.y,p.z})-e.ly)<1e-7,"reference frame");
    }
    auto sol=u.get({},"c0");
    auto earth=sol.at(2,0);
    check(abs(earth.x+0.17717)<0.00015 && abs(earth.y-0.96721)<0.00015,"J2000 Earth-Moon barycenter");
    auto mars=sol.at(3,0);
    check(abs(mars.x-1.3907)<0.001 && abs(mars.y+0.0134)<0.001 && abs(mars.z+0.0345)<0.001,"J2000 Mars");
    bool rejected=false;
    try{sol.at(0,endDay);}catch(const std::out_of_range&){rejected=true;}
    check(rejected,"ephemeris date range");
    for(int j=0;j<8;j++)for(double t:{firstDay,0.0,9500.0,endDay-0.01}){
        auto p=sol.body(j,t);
        auto distance=norm(sol.at(j,t));
        check(distance>=p.orbit.a*(1-p.orbit.e)-1e-9 && distance<=p.orbit.a*(1+p.orbit.e)+1e-9,"solar orbit");
    }
    auto a=u.at({many,"-3","5"});
    auto b=u.at({many,"-3","5"});
    check(a.key.a==b.key.a && a.key.b==b.key.b,"repeatability");
    check(star(a,0).pos.x!=star(a,4294967296.0).pos.x,"high bits");
    check(u.at({}).key.a!=Universe("43").at({}).key.a,"seed variation");
    int num=0, ns=0,nm=0;
    for(int m=0;m<12;m++){
        auto g=u.at(c);
        for(int j=0;j<350;j++){
            auto s=star(g,j);
            check(s.mass>0 && std::isfinite(norm(s.pos)),"stellar state");
            double apo=0.0;
            ns++;
            for(int i=0;i<s.count;i++){
                auto p=planet(s,i);
                auto o=p.orbit;
                check(o.a*(1-o.e)>apo,"planet separation");
                apo=o.a*(1+o.e);
                auto v=position(o,-0.153*o.period);
                auto w=position(o,0.847*o.period);
                check(norm({v.x-w.x,v.y-w.y,v.z-w.z})<1e-10*o.a,"periodicity");
                auto E=solve(o.mean,o.e);
                check(abs(std::remainder(E-o.e*sin(E)-o.mean,TAU))<1e-11,"Kepler residual");
                double previous=3.0*p.radius/AU_KM;
                double hill=o.a*(1-o.e)*std::cbrt(p.mass/(3*s.mass*SUN_EARTH));
                for(int f=0;f<p.moons;f++){
                    auto r=moon(p,f).orbit;
                    check(r.a*(1-r.e)>previous && r.a*(1+r.e)<0.34*hill,"moon limits");
                    previous=r.a*(1+r.e);nm++;
                }
                if(j<3){
                    auto sample=terrain(p,{1,0,0});
                    check(sample.biome>=0 && sample.biome<=8 && std::isfinite(sample.height),"terrain");
                }
                num++;
            }
            if(s.count>0){
                auto r=rock(s,0);
                check(r.a*(1-r.e)>apo,"belt clearance");
            }
        }
        c=nextCell(c);
    }
    auto r=survey(a,0,512,530.0);
    survey(u.at(c),99,40,365.0);
    check(r.signature==survey(b,0,512,530.0).signature,"order independent regeneration");
    std::cout<<"PASS | 9261 unique cells | "<<nCatalog<<" catalog entries | "<<ns<<" stars | "<<num<<" planets | "<<nm<<" moons | orbital and seed checks\n";
}
void usage(){
    std::cout<<R"(Asterion 1.0  |  C++17 universe engine
  universe                           Keep generating until Ctrl+C
  universe stream [--steps N] [--delay MS] [--save PATH | --resume PATH]
  universe stream --format systems          Emit full system JSON rows
  universe survey [--first N] [--count N]    Summarize one star range
  universe system --star s0 [--rocks N]      Full JSON for one star
  universe solar [--days T]                   JPL approximation, 1800-2050
  universe catalog                            J2000 reference sample (JSONL)
  universe project < catalog.txt             ID RA_deg Dec_deg distance_ly
  universe surface --star s0 --planet 0 --lat 20 --lon -80
  universe test                               Built-in checks
  universe help
Address flags: --seed 42 --cell 0,0,0 --days 0
Cell axes and seed are signed decimal integers. sN is generated, cN is
catalogued in 0,0,0 only. c0 is the Sun. All indices start at zero.
Day 0 = Julian date 2451545.0 TDB. Stream keeps the chosen epoch fixed.
Defaults: first 0, count 32 (1..1000000), delay 200 (0..60000 ms),
steps 0 (unlimited), rocks 0 (0..5000), latitude [-90,90], longitude [-180,180].
)";
}
int run(Options a){
    auto& o=std::cout;
    o.imbue(std::locale::classic());o<<std::setprecision(16);
    Universe u(a.seed);
    if(a.command=="help"){usage();return 0;}
    if(a.command=="test"){test();return 0;}
    if(a.command=="project"){projectCatalog(std::cin,o);return 0;}
    if(a.command=="catalog"){
        for(size_t i=0;i<nCatalog;i++){catalogJson(o,i);o<<"\n";}return 0;
    }
    if(a.command=="solar" || a.command=="system"){
        systemJson(o,u,a.cell,u.get(a.cell,a.id),a.day,int(a.rocks));return 0;
    }
    if(a.command=="surface"){
        auto sys=u.get(a.cell,a.id);
        auto v=sys.sample(int(a.planetIndex),a.lat,a.lon);
        o<<"{\"origin\":\"generated\",\"biome\":\""<<biomes[v.biome]<<"\",\"relative_height\":"<<v.height
         <<",\"temperature_proxy_K\":"<<v.temp<<",\"moisture\":"<<v.wet<<"}\n";return 0;
    }
    if(a.command!="stream" && a.command!="survey")throw std::invalid_argument("unknown command; try help");
    std::signal(SIGINT,stop);std::signal(SIGTERM,stop);
    if(a.command=="survey")a.steps=1;
    for(uint64_t j=0;!stopping && (!a.steps || j<a.steps);++j){
        auto g=u.at(a.cell);
        auto total=uint64_t(g.population);
        if(a.first>=total || a.count>total-a.first)throw std::out_of_range("range exceeds galaxy population");
        if(a.full){
            // The checkpoint advances only when the full batch has been emitted.
            for(uint64_t k=0;k<a.count;++k){
                if(stopping)return 0;
                auto sys=u.get(a.cell,"s"+std::to_string(a.first+k));
                systemJson(o,u,a.cell,sys,a.day,int(a.rocks));
                if(!o)throw std::runtime_error("output stream failed");
            }
        }else{
            auto r=survey(g,a.first,a.count,a.day);
            summaryJson(o,u,a.cell,g,a.first,a.day,r);
        }
        o.flush();
        if(!o)throw std::runtime_error("output stream failed");
        a.cell=nextCell(a.cell);
        checkpoint(a.save,a);
        if(a.steps && j+1==a.steps)break;
        for(uint64_t ms=a.delay;ms && !stopping;){
            auto slice=std::min<uint64_t>(ms,50);
            std::this_thread::sleep_for(std::chrono::milliseconds(slice));ms-=slice;
        }
    }
    return 0;
}
#endif
} // namespace asterion
#ifndef ASTERION_NO_MAIN
int main(int argc,char** argv){
    try{return asterion::run(asterion::parse(argc,argv));}
    catch(const std::exception &e){std::cerr<<"Asterion: "<<e.what()<<"\n";return 1;}
}
#endif

