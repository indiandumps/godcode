/*
    G O D C O D E    |    A programmable particle universe
    One C++17 source, two targets. No packages needed for native builds.

    g++ -std=c++17 -O3 Godcode.cpp -o godcode
    ./godcode --test
    ./godcode --help
    ./godcode --source 1 > universe.gc
    ./godcode --run universe.gc my-world.ppm 4.5
    ./godcode --eval "fn f(x){if(x<=1){return 1;}return x*f(x-1);} print(f(10));"
    ./godcode --sector 42 7 -3   (one Endless Universe sector; deterministic)
    ./godcode --milky-way        (researched Milky Way structure catalogue)
    ./godcode --solar-system     (researched Solar System catalogue)
    ./godcode --nearest-stars    (nearest stars + known exoplanets catalogue)
    ./godcode --nebulae          (famous nebulae + clusters catalogue)
    ./godcode --magellanic-clouds (LMC + SMC neighbouring galaxies)
    ./godcode --andromeda        (M31, nearest large galaxy + satellites)
    ./godcode --triangulum       (M33, third-largest Local Group galaxy)
    ./godcode --local-group      (our galaxy group as a whole)

    Optional offline browser build (tested with Zig 0.14.1 as C++ compiler)
    zig c++ --target=wasm32-freestanding -std=c++17 -O3 -nostdlib -fno-exceptions -fno-rtti -Wl,--no-entry -Wl,--strip-all -o godcode.wasm Godcode.cpp
    ./godcode --bundle godcode.wasm Godcode.html

    The native and web editions run the same compiler, VM, laws and renderer.
    The embedded HTML provides controls, file I/O and a canvas for the pixels.
    See --guide for language details. Examples are stored near the end.
*/
#if defined(__wasm__)
# define API(x) extern "C" __attribute__((export_name(#x)))
using Size = __SIZE_TYPE__;
extern "C" void* memset(void* out, int value, Size n) {
    auto* p = static_cast<volatile unsigned char*>(out);
    while (n--) *p++ = static_cast<unsigned char>(value);
    return out;
}
extern "C" void* memcpy(void* out, const void* in, Size n) {
    auto* p = static_cast<volatile unsigned char*>(out);
    auto* q = static_cast<const unsigned char*>(in);
    while (n--) *p++ = *q++;
    return out;
}
#else
# include <algorithm>
# include <cmath>
# include <cstdint>
# include <cstdlib>
# include <cstring>
# include <fstream>
# include <iomanip>
# include <iostream>
# include <sstream>
# include <string>
# include <stdexcept>
# define API(x) extern "C"
#endif

#if defined(__wasm__)
extern "C" __attribute__((import_module("math"),import_name("atan2"))) double gc_atan2(double,double);
#else
# define gc_atan2 __builtin_atan2
#endif
#if defined(__wasm__)
extern "C" __attribute__((import_module("math"),import_name("acos"))) double gc_acos(double);
#else
# define gc_acos __builtin_acos
#endif
#if defined(__wasm__)
extern "C" __attribute__((import_module("math"),import_name("asin"))) double gc_asin(double);
#else
# define gc_asin __builtin_asin
#endif
#if defined(__wasm__)
extern "C" __attribute__((import_module("math"),import_name("pow"))) double gc_pow(double,double);
#else
# define gc_pow __builtin_pow
#endif

namespace cosmos {
using u32 = unsigned int;
using u8 = unsigned char;
static_assert(sizeof(u32)==4, "32-bit unsigned int required");
constexpr double pi=3.14159265358979323846, tau=2*pi;
constexpr int SourceSize=32768, MaxStars=100000, Cells=16384, MaxPrint=256;
constexpr int Codes=8192, Symbols=512, StackSize=8192, Depth=256;
constexpr int MaxEvents=256, Pixels=2560*1600, MaxSide=4096;
template<typename T> inline T low(T a,T b){return a<b?a:b;}
template<typename T> inline T high(T a,T b){return a>b?a:b;}
template<typename T> inline T clip(T x,T a,T b){return low(high(a,x),b);}
inline bool valid(double x){return __builtin_isfinite(x);}
inline float root(float x){return __builtin_sqrtf(x);}
inline double absolute(double x){return __builtin_fabs(x);}
inline double sine(double x){return __builtin_sin(x);}
inline double cosine(double x){return __builtin_cos(x);}

// Fast periodic approximation for rendering. The scripting VM uses libm.
inline float waveSin(float x){
    x*=float(1/tau);
    x-=__builtin_floorf(x+0.5f);
    float y=8*x*(1-2*__builtin_fabsf(x));
    return y*(0.775f+0.225f*__builtin_fabsf(y));
}
inline float waveCos(float x){return waveSin(x+float(pi/2));}

struct RNG {
    u32 state;
    u32 next(){
        u32 x=state;
        x^=x<<13; x^=x>>17; x^=x<<5;
        return state=x;
    }
    double unit(){return (double(next())+0.5)/4294967296.;}
    double bell(){return (unit()+unit()+unit()+unit()-2)*1.732050807568877;}
};
// ---------------------------------------------------------------------------
// Endless Universe, phase EU-1: the deterministic sector generator.
//
// Space is an infinite integer grid of sectors (sectorX, sectorY) — negative
// and positive, with no edges. Nothing about a sector is stored: a hash of
// (worldSeed, sectorX, sectorY) seeds a small PRNG, so the same coordinates
// always regenerate the identical galaxies and field stars, on every device,
// forever. Later phases (camera, galaxy/star/planet detail) build on the
// stable per-galaxy seed handed out here.
using u64 = unsigned long long;
static_assert(sizeof(u64)==8, "64-bit unsigned long long required");

// SplitMix64 finalizer: a strong avalanche mix, so neighbouring sectors and
// neighbouring seeds produce uncorrelated universes.
inline u64 mix64(u64 x){
    x^=x>>30; x*=0xbf58476d1ce4e5b9ULL;
    x^=x>>27; x*=0x94d049bb133111ebULL;
    x^=x>>31;
    return x;
}
inline u64 sectorHash(u64 worldSeed,long long sectorX,long long sectorY){
    u64 h=mix64(worldSeed+0x9e3779b97f4a7c15ULL);
    h=mix64(h^u64(sectorX)*0xbf58476d1ce4e5b9ULL);
    h=mix64(h^u64(sectorY)*0x94d049bb133111ebULL);
    return h;
}
struct RNG64 {
    u64 state;
    u64 next(){return state=mix64(state+0x9e3779b97f4a7c15ULL);}
    double unit(){return double(next()>>11)*(1.0/9007199254740992.0);} // [0,1)
    double range(double a,double b){return a+(b-a)*unit();}
    int below(int n){return int(next()%u64(n));}
};

enum GalaxyType { GalaxySpiral=0, GalaxyElliptical=1, GalaxyIrregular=2 };
constexpr int MaxGalaxiesPerSector=3, MaxFieldStarsPerSector=96;
struct Galaxy {
    float x,y;        // centre inside the sector, each in [0,1)
    float radius;     // in sector units
    float rotation;   // radians, [0,tau)
    float brightness; // 0..1, relative
    float hue;        // 0..1 colour position (cool blue .. warm gold)
    int type;         // GalaxyType
    int arms;         // spiral arms (2..5); 0 for elliptical/irregular
    int spin;         // +1 or -1, rotation direction
    u64 seed;         // stable identity: star systems derive from this
};
struct FieldStar {
    float x,y;        // inside the sector, each in [0,1)
    float brightness; // 0..1, relative
    float hue;        // 0..1 colour position (blue-hot .. red-cool)
};
struct Sector {
    long long x,y;
    u64 hash;
    int galaxyCount, starCount;
    Galaxy galaxies[MaxGalaxiesPerSector];
    FieldStar stars[MaxFieldStarsPerSector];
};

// Generate one sector from scratch. Pure function of (worldSeed, x, y):
// calling it again — tomorrow, on another device — returns the same sector.
inline Sector generateSector(u64 worldSeed,long long sectorX,long long sectorY){
    Sector s{}; s.x=sectorX; s.y=sectorY;
    s.hash=sectorHash(worldSeed,sectorX,sectorY);
    RNG64 rng{s.hash};
    // Galaxy density: most of space is empty, clusters are rare.
    // P(0)=0.35, P(1)=0.40, P(2)=0.17, P(3)=0.08  (mean 0.98 per sector).
    double roll=rng.unit();
    s.galaxyCount=roll<0.35?0:roll<0.75?1:roll<0.92?2:3;
    for(int i=0;i<s.galaxyCount;++i){
        Galaxy& g=s.galaxies[i];
        g.seed=mix64(s.hash+0x9e3779b97f4a7c15ULL*u64(i+1));
        RNG64 gr{g.seed};
        g.radius=float(gr.range(0.06,0.22));
        double margin=g.radius*0.55;
        g.x=float(gr.range(margin,1-margin));
        g.y=float(gr.range(margin,1-margin));
        // Morphology mix, roughly the observed one: spirals dominate.
        double kind=gr.unit();
        g.type=kind<0.60?GalaxySpiral:kind<0.85?GalaxyElliptical:GalaxyIrregular;
        g.arms=g.type==GalaxySpiral?2+gr.below(4):0;
        g.rotation=float(gr.range(0,tau));
        g.spin=gr.unit()<0.5?-1:1;
        g.brightness=float(gr.range(0.35,1.0));
        // Ellipticals skew warm/old, spirals and irregulars skew blue/young.
        g.hue=float(g.type==GalaxyElliptical?gr.range(0.55,0.95)
                                            :gr.range(0.0,0.6));
    }
    // Background field stars fill even the empty sectors.
    s.starCount=24+rng.below(73); // 24..96
    for(int i=0;i<s.starCount;++i){
        FieldStar& st=s.stars[i];
        st.x=float(rng.unit());
        st.y=float(rng.unit());
        double b=rng.unit();
        st.brightness=float(0.08+0.92*b*b); // many faint, few bright
        st.hue=float(rng.unit());
    }
    return s;
}

// ---------------------------------------------------------------------------
// Researched universe, piece 1: the Milky Way (2026-12-26).
//
// Komal's corrected direction: research first, build slowly, real names and
// real structure only — no random blurry nonsense. This catalogue is the
// data foundation the Living Universe renders from, kept in the engine so
// every target (native, web, Android) shares one sourced set of numbers.
// Sources and uncertainties: docs/MILKY_WAY.md. In short:
//   * Sun-Galactic Centre distance 8.277 kpc and Sagittarius A* mass
//     4.297 million Suns: GRAVITY Collaboration (2022), from stellar orbits.
//   * Arm mean radii / pitch angles: Gaia DR3 kinematic tracers
//     (Bobylev & Bajkova 2023, arXiv:2308.14021), a schematic four-arm
//     pattern plus the local Orion arm. Arm connections are still debated;
//     the table is ordered by mean Galactocentric radius, which is why the
//     Norma-Outer arm (whose inner Norma segment starts near the bar) sits
//     outermost by mean radius.
//   * Disc ~100,000 ly across, thin disc ~1,000 ly thick, central bar
//     ~30,000 ly end to end, 100-400 billion stars, ~160 known globular
//     clusters in the stellar halo: round researched values, stated as
//     approximations wherever they are shown.
constexpr double LightYearsPerKiloparsec=3261.563777;
inline double kiloparsecsToLightYears(double kpc){return kpc*LightYearsPerKiloparsec;}

struct SpiralArm {
    const char* name;
    double meanRadiusKpc; // mean Galactocentric radius of the traced arm
    double pitchDegrees;  // negative: trailing arms, as observed
    bool major;           // false for the local Orion arm/spur
};
constexpr int MilkyWayArmCount=5;
inline const SpiralArm& milkyWayArm(int i){
    static const SpiralArm arms[MilkyWayArmCount]={
        {"Scutum-Centaurus",  5.493,-12.04,true },
        {"Sagittarius-Carina",6.878,-12.07,true },
        {"Orion (Local)",     8.719,-12.43,false},
        {"Perseus",          10.470,-12.07,true },
        {"Norma-Outer",      12.289,-12.43,true },
    };
    return arms[i<0?0:(i>=MilkyWayArmCount?MilkyWayArmCount-1:i)];
}
constexpr int SunArmIndex=2; // the Sun sits in the Orion (Local) arm
constexpr double SunGalactocentricKpc=8.277;      // GRAVITY 2022
constexpr double SagittariusAMassSolar=4.297e6;   // GRAVITY 2022
constexpr double MilkyWayDiscDiameterLy=100000;   // approximate, no sharp edge
constexpr double MilkyWayThinDiscThicknessLy=1000;
constexpr double MilkyWayBarLengthLy=30000;       // approximate, still debated
constexpr double MilkyWayStarsLow=100e9, MilkyWayStarsHigh=400e9;
constexpr int MilkyWayGlobularClusters=160;       // known, approximate
inline double sunGalactocentricLy(){return kiloparsecsToLightYears(SunGalactocentricKpc);}
inline double milkyWayArmRadiusLy(int i){return kiloparsecsToLightYears(milkyWayArm(i).meanRadiusKpc);}

// ---------------------------------------------------------------------------
// Researched universe, piece 2: the Solar System proper (2026-12-27).
//
// The Sun, the eight planets in real order, the five IAU dwarf planets and
// the two great belts, as sourced data in the engine — the same catalogue
// the Living Universe chapter renders from. Sources and uncertainties:
// docs/SOLAR_SYSTEM.md. In short:
//   * Diameters, rotation/orbital periods, moon counts: NASA NSSDCA
//     Planetary Fact Sheet (metric), moon counts as listed there in
//     late 2026. Small-moon counts keep growing as surveys confirm more;
//     the catalogue states the count it uses instead of pretending finality.
//   * Semi-major axes in AU (1 AU = 149,597,870.7 km exactly, IAU 2012).
//     Orbital periods obey Kepler's third law, T^2 proportional to a^3;
//     the test suite checks every planet against it.
//   * Negative rotation = retrograde spin (Venus, Uranus). All four giant
//     planets have rings; Saturn's are simply the bright ones.
//   * Dwarf planets are the five IAU-recognised ones; many more candidates
//     exist and are not listed as confirmed.
constexpr double KilometresPerAU=149597870.7; // exact by IAU definition
inline double astronomicalUnitsToKm(double au){return au*KilometresPerAU;}
// Kepler's third law around the Sun: period in years from semi-major axis.
inline double keplerPeriodYears(double semiMajorAU){
    return semiMajorAU<=0?0:__builtin_sqrt(semiMajorAU*semiMajorAU*semiMajorAU);
}

constexpr double SunDiameterKm=1392000;      // NASA fact sheet (mean)
constexpr double SunSurfaceKelvin=5778;      // effective temperature
constexpr double SunMassSharePercent=99.86;  // of all Solar System mass
constexpr double SunAgeBillionYears=4.6;     // approximate

struct Planet {
    const char* name;
    const char* kind;          // terrestrial / gas giant / ice giant
    double semiMajorAU;        // mean distance from the Sun
    double orbitalPeriodDays;  // one year on this planet, in Earth days
    double diameterKm;         // equatorial diameter
    double rotationHours;      // sidereal spin; negative = retrograde
    double axialTiltDegrees;
    int knownMoons;            // NASA fact sheet, late 2026; still growing
    const char* majorMoons;    // named majors, "" when none
    bool rings;
};
constexpr int PlanetCount=8;
inline const Planet& planet(int i){
    static const Planet planets[PlanetCount]={
        {"Mercury","terrestrial", 0.387,   88.0,  4879,  1407.6,  0.0,  0,"",false},
        {"Venus",  "terrestrial", 0.723,  224.7, 12104, -5832.5,177.4,  0,"",false},
        {"Earth",  "terrestrial", 1.000,  365.2, 12756,    23.9, 23.4,  1,"Moon",false},
        {"Mars",   "terrestrial", 1.524,  687.0,  6792,    24.6, 25.2,  2,"Phobos, Deimos",false},
        {"Jupiter","gas giant",   5.203, 4331.0,142984,     9.9,  3.1, 95,
         "Io, Europa, Ganymede, Callisto",true},
        {"Saturn", "gas giant",   9.537,10747.0,120536,    10.7, 26.7,274,
         "Titan, Enceladus, Rhea, Iapetus",true},
        {"Uranus", "ice giant",  19.191,30589.0, 51118,   -17.2, 97.8, 28,
         "Titania, Oberon, Umbriel, Ariel, Miranda",true},
        {"Neptune","ice giant",  30.069,59800.0, 49528,    16.1, 28.3, 16,
         "Triton, Proteus, Nereid",true},
    };
    return planets[i<0?0:(i>=PlanetCount?PlanetCount-1:i)];
}
constexpr int EarthIndex=2;

struct DwarfPlanet {
    const char* name;
    double semiMajorAU;
    double orbitalPeriodYears;
    double diameterKm;   // approximate for the most distant ones
    int knownMoons;
    const char* note;
};
constexpr int DwarfPlanetCount=5; // the IAU-recognised five
inline const DwarfPlanet& dwarfPlanet(int i){
    static const DwarfPlanet dwarfs[DwarfPlanetCount]={
        {"Ceres",   2.77,  4.60, 940,0,"largest body in the asteroid belt"},
        {"Pluto",  39.48,247.94,2377,5,"Kuiper belt; largest moon Charon"},
        {"Haumea", 43.22,284.12,1632,2,"fast-spinning elongated Kuiper belt world"},
        {"Makemake",45.43,305.34,1430,1,"bright Kuiper belt world"},
        {"Eris",   67.78,557.50,2326,1,"scattered disc; moon Dysnomia"},
    };
    return dwarfs[i<0?0:(i>=DwarfPlanetCount?DwarfPlanetCount-1:i)];
}
// The two belts, in AU from the Sun (approximate inner/outer edges).
constexpr double AsteroidBeltInnerAU=2.2, AsteroidBeltOuterAU=3.2; // Mars..Jupiter
constexpr double KuiperBeltInnerAU=30.0,  KuiperBeltOuterAU=50.0;  // beyond Neptune

// ---------------------------------------------------------------------------
// Researched universe, piece 3: the nearest stars and their exoplanets
// (2026-12-28).
//
// Every known stellar system out to Ross 128 (11.0 ly), in real distance
// order, plus the best-known confirmed exoplanets around them and one
// famous further system (TRAPPIST-1). Sources and uncertainties:
// docs/NEAREST_STARS.md. In short:
//   * Distances are parallax distances (Gaia / RECONS-style compilations),
//     rounded to the precision shown; stars move, so these are present-day
//     values. Temperatures and masses are approximate catalogue values.
//   * Two of the nearest "systems" are not stars at all: Luhman 16 and
//     WISE 0855-0714 are brown dwarfs, too light to fuse hydrogen. Sirius B
//     is a white dwarf, the dense remnant of a dead star. They are flagged
//     mainSequence=false instead of being quietly called stars.
//   * Most neighbours are dim red dwarfs (spectral type M). The Sun-like
//     exception is Alpha Centauri A (G2V, like the Sun).
//   * Exoplanet masses from radial velocity are minimum masses (m sin i):
//     the true mass is that value or larger. "Habitable zone" means only
//     that starlight there could allow liquid water with a suitable
//     atmosphere; it does not mean habitable, and no atmosphere has been
//     measured for Proxima b or Ross 128 b. Proxima c is disputed and is
//     flagged confirmed=false, never counted as a known planet.
//   * Exoplanet years obey Kepler's third law around their own star,
//     T^2 proportional to a^3 / M_star; the test suite checks every entry.
inline double lightYearsToParsecs(double ly){return ly/(LightYearsPerKiloparsec/1000);}
// Kepler's third law around any star: period in years from semi-major axis
// in AU and host mass in Suns. Around the Sun it reduces to keplerPeriodYears.
inline double keplerPeriodYearsAround(double semiMajorAU,double hostMassSolar){
    return (semiMajorAU<=0||hostMassSolar<=0)?0
        :__builtin_sqrt(semiMajorAU*semiMajorAU*semiMajorAU/hostMassSolar);
}
// Cruise time to a star at a fraction of light speed, in years (no
// acceleration, no relativity corrections: an honest lower bound).
inline double yearsAtLightFraction(double distanceLy,double fractionOfC){
    return fractionOfC<=0?0:distanceLy/fractionOfC;
}

struct NearbyStar {
    const char* name;
    const char* spectral;     // spectral type, e.g. M5.5V, G2V, DA (white dwarf)
    const char* kind;         // red dwarf / Sun-like / brown dwarf / ...
    double distanceLy;        // present-day parallax distance
    double massSolar;         // primary component, approximate
    double temperatureK;      // surface temperature, approximate
    int confirmedPlanets;     // known confirmed planets, late 2026
    bool mainSequence;        // false: brown dwarf or white dwarf
    const char* note;
};
constexpr int NearbyStarCount=16;
inline const NearbyStar& nearbyStar(int i){
    static const NearbyStar stars[NearbyStarCount]={
        {"Proxima Centauri","M5.5V","red dwarf",4.2465,0.122,3042,2,true,
         "nearest star to the Sun; Alpha Centauri C, a flare star"},
        {"Alpha Centauri A","G2V","Sun-like star",4.344,1.10,5790,0,true,
         "near-twin of the Sun; no confirmed planet yet"},
        {"Alpha Centauri B","K1V","orange dwarf",4.344,0.907,5260,0,true,
         "orbits A every ~80 years; no confirmed planet yet"},
        {"Barnard's Star","M4V","red dwarf",5.963,0.162,3134,4,true,
         "fastest-moving star across our sky; four sub-Earth planets"},
        {"Luhman 16 A/B","L7.5+T0.5","brown-dwarf pair",6.503,0.032,1310,0,false,
         "two brown dwarfs, too light to fuse hydrogen: not true stars"},
        {"WISE 0855-0714","Y4","brown dwarf",7.43,0.006,250,0,false,
         "coldest known neighbour, near room temperature"},
        {"Wolf 359","M6V","red dwarf",7.856,0.11,2800,0,true,
         "dim flare star; planet candidates only, none confirmed"},
        {"Lalande 21185","M2V","red dwarf",8.31,0.39,3547,2,true,
         "brightest red dwarf in northern skies; super-Earth + Neptune-like"},
        {"Sirius A","A1V","white main-sequence star",8.60,2.06,9940,0,true,
         "brightest star in Earth's night sky"},
        {"Sirius B","DA","white dwarf",8.60,1.02,25200,0,false,
         "Earth-sized remnant of a dead star, as heavy as the Sun"},
        {"Luyten 726-8 (UV Ceti)","M5.5V+M6V","red-dwarf pair",8.73,0.10,2670,0,true,
         "famous flare-star pair"},
        {"Ross 154","M3.5V","red dwarf",9.69,0.17,3340,0,true,
         "young, active flare star"},
        {"Ross 248","M5.5V","red dwarf",10.31,0.14,2950,0,true,
         "will be the nearest star in ~33,000 years as it drifts closer"},
        {"Epsilon Eridani","K2V","orange dwarf",10.48,0.82,5084,1,true,
         "young Sun-like system with a Jupiter analogue and debris discs"},
        {"Lacaille 9352","M1.5V","red dwarf",10.72,0.48,3688,2,true,
         "two confirmed super-Earths (GJ 887 b and c)"},
        {"Ross 128","M4V","red dwarf",11.01,0.168,3192,1,true,
         "quiet red dwarf with a temperate Earth-mass planet"},
    };
    return stars[i<0?0:(i>=NearbyStarCount?NearbyStarCount-1:i)];
}
constexpr int ProximaIndex=0;

struct Exoplanet {
    const char* name;
    const char* host;
    double hostDistanceLy;    // distance of the host system from the Sun
    double hostMassSolar;
    double semiMajorAU;       // mean distance from its star
    double orbitalPeriodDays; // one year on this planet, in Earth days
    double massEarth;         // minimum mass (m sin i) unless noted
    bool habitableZone;       // starlight could allow liquid water; not "habitable"
    bool confirmed;           // false: disputed candidate, not a known planet
    const char* note;
};
constexpr int ExoplanetCount=12;
inline const Exoplanet& exoplanet(int i){
    static const Exoplanet planets[ExoplanetCount]={
        {"Proxima Centauri d","Proxima Centauri",4.2465,0.122,0.02881,5.123,0.260,false,true,
         "sub-Earth, the lightest planet of the nearest star"},
        {"Proxima Centauri b","Proxima Centauri",4.2465,0.122,0.04848,11.185,1.055,true,true,
         "nearest exoplanet; temperate zone, atmosphere unknown, flares a risk"},
        {"Proxima Centauri c","Proxima Centauri",4.2465,0.122,1.489,1928,7.0,false,false,
         "DISPUTED candidate: signal may be stellar activity, not a planet"},
        {"Barnard's Star d","Barnard's Star",5.963,0.162,0.0188,2.340,0.263,false,true,
         "innermost of four sub-Earths, all too hot for liquid water"},
        {"Barnard's Star b","Barnard's Star",5.963,0.162,0.0229,3.154,0.299,false,true,
         "first of the four found (ESPRESSO, 2024)"},
        {"Barnard's Star c","Barnard's Star",5.963,0.162,0.0274,4.124,0.335,false,true,
         "heaviest of the Barnard four, still a third of Earth"},
        {"Barnard's Star e","Barnard's Star",5.963,0.162,0.0381,6.739,0.193,false,true,
         "among the lightest planets ever found by radial velocity"},
        {"Lalande 21185 b","Lalande 21185",8.31,0.39,0.07879,12.946,2.69,false,true,
         "super-Earth closer to its star than the habitable zone"},
        {"Lalande 21185 c","Lalande 21185",8.31,0.39,2.94,2946,13.6,false,true,
         "Neptune-mass world on an ~8-year orbit"},
        {"Epsilon Eridani b","Epsilon Eridani",10.48,0.82,3.52,2662,289,false,true,
         "Jupiter analogue (true mass ~0.91 Jupiter), nearest of its kind"},
        {"Ross 128 b","Ross 128",11.01,0.168,0.0496,9.866,1.35,true,true,
         "temperate Earth-mass planet around a quiet star; atmosphere unknown"},
        {"TRAPPIST-1 e","TRAPPIST-1",40.7,0.0898,0.0293,6.101,0.692,true,true,
         "further away but famous: 1 of 7 Earth-sized planets, 3 in the zone"},
    };
    return planets[i<0?0:(i>=ExoplanetCount?ExoplanetCount-1:i)];
}


// ---------------------------------------------------------------------------
// Researched universe, piece 4: famous nebulae and star clusters of the
// Milky Way (2026-12-29).
//
// Fourteen named objects in real distance order, from the Pleiades
// (444 ly) to the Great Hercules Cluster (24,200 ly), covering every
// nebula kind: emission (star-forming), planetary (dying Sun-like star;
// nothing to do with planets), supernova remnant, dark, reflection, plus
// open and globular clusters. Sources and uncertainties: docs/NEBULAE.md.
// In short:
//   * Nebula distances are much harder than star parallaxes: most come
//     from the stars embedded in or near the gas, and good sources often
//     disagree by 10-20% (Orion 1,267-1,500 ly, Carina 7,500-8,500 ly,
//     Ring 2,000-2,600 ly). Values here are the commonly adopted middle,
//     rounded; docs/NEBULAE.md gives the ranges.
//   * "Diameter" is the approximate visible extent, longest dimension.
//     Nebulae fade out gradually, so where the edge is drawn changes the
//     number (the Helix main ring is ~3 ly, its faint halo far larger).
//   * Globular-cluster distances follow Baumgardt & Vasiliev (2021).
//     Omega Centauri may not be a true globular cluster at all: it is
//     likely the stripped core of a captured dwarf galaxy.
//   * The Pillars of Creation are one small part of the Eagle Nebula:
//     each pillar is ~4-5 ly tall inside a ~56 ly cloud. The Tarantula
//     Nebula is deliberately absent: it sits in the Large Magellanic
//     Cloud, a neighbouring galaxy, not the Milky Way.
// Apparent size on our sky from physical size and distance, in arcminutes
// (the full Moon is ~31 arcminutes across). Exact: 2*atan((d/2)/distance).
inline double angularDiameterArcmin(double diameterLy,double distanceLy){
    return (diameterLy<=0||distanceLy<=0)?0
        :2*gc_atan2(diameterLy/2,distanceLy)*(180/pi)*60;
}
constexpr double FullMoonArcmin=31;
inline double fullMoonsAcross(double diameterLy,double distanceLy){
    return angularDiameterArcmin(diameterLy,distanceLy)/FullMoonArcmin;
}

enum NebulaKind {EmissionNebula,PlanetaryNebula,SupernovaRemnant,
                 DarkNebula,OpenCluster,GlobularCluster};
struct Nebula {
    const char* name;
    const char* catalogue;    // Messier / NGC designation
    NebulaKind kind;
    const char* constellation;
    double distanceLy;        // adopted distance, approximate (see docs)
    double diameterLy;        // visible extent, longest dimension, approx.
    bool nakedEye;            // visible without a telescope from a dark site
    const char* note;
};
constexpr int NebulaCount=14;
inline const Nebula& nebula(int i){
    static const Nebula objects[NebulaCount]={
        {"Pleiades","M45",OpenCluster,"Taurus",444,17,true,
         "Seven Sisters: young blue stars lighting dust they are passing through"},
        {"Helix Nebula","NGC 7293",PlanetaryNebula,"Aquarius",655,3,false,
         "one of the nearest planetary nebulae; a dying Sun-like star's shell"},
        {"Orion Nebula","M42",EmissionNebula,"Orion",1344,24,true,
         "nearest region of massive star formation; Trapezium cluster inside"},
        {"Horsehead Nebula","Barnard 33",DarkNebula,"Orion",1400,3.5,false,
         "dark dust silhouette against glowing gas; ~3.5 ly tall"},
        {"Ring Nebula","M57",PlanetaryNebula,"Lyra",2300,1.3,false,
         "textbook planetary nebula; central white dwarf still glowing"},
        {"Veil Nebula","NGC 6960/6992",SupernovaRemnant,"Cygnus",2400,130,false,
         "Cygnus Loop: debris of a star that exploded ~10,000-20,000 years ago"},
        {"Lagoon Nebula","M8",EmissionNebula,"Sagittarius",4100,110,true,
         "giant star-forming cloud toward the galactic centre, 110 x 50 ly"},
        {"Rosette Nebula","NGC 2237",EmissionNebula,"Monoceros",5200,130,false,
         "rose-shaped ring; central cluster NGC 2244 blew the hollow out"},
        {"Eagle Nebula","M16",EmissionNebula,"Serpens",5700,56,false,
         "home of the Pillars of Creation, each pillar ~4-5 ly tall"},
        {"Crab Nebula","M1",SupernovaRemnant,"Taurus",6500,11,false,
         "remnant of the supernova seen in 1054; pulsar at its centre"},
        {"Carina Nebula","NGC 3372",EmissionNebula,"Carina",8500,300,true,
         "among the largest star-forming clouds known; holds Eta Carinae"},
        {"47 Tucanae","NGC 104",GlobularCluster,"Tucana",14700,120,true,
         "second-brightest globular cluster; millions of ancient stars"},
        {"Omega Centauri","NGC 5139",GlobularCluster,"Centaurus",17700,172,true,
         "largest globular cluster, ~10 million stars; likely a stripped dwarf-galaxy core"},
        {"Great Hercules Cluster","M13",GlobularCluster,"Hercules",24200,168,true,
         "finest northern globular cluster, hundreds of thousands of stars"},
    };
    return objects[i<0?0:(i>=NebulaCount?NebulaCount-1:i)];
}
constexpr int PleiadesIndex=0, OrionIndex=2, EagleIndex=8, CrabIndex=9,
              CarinaIndex=10, OmegaCentauriIndex=12;

// ---------------------------------------------------------------------------
// Researched universe, piece 5: the Magellanic Clouds (2026-12-30).
//
// Our two famous neighbouring galaxies, built one or two galaxies at a
// time as directed: the Large Magellanic Cloud (LMC) and the Small
// Magellanic Cloud (SMC), gas-rich dwarf satellites of the Milky Way in
// the southern sky, both naked-eye from dark southern sites. Sources and
// uncertainties: docs/MAGELLANIC_CLOUDS.md. In short:
//   * Distances are among the best measured beyond the Milky Way, from
//     eclipsing binary stars: LMC 49.59 kpc (Pietrzynski et al. 2019,
//     ~1% precision), SMC 62.44 kpc (Graczyk et al. 2020, <2%).
//   * Diameter is the D25 isophotal diameter (where surface brightness
//     falls to 25 mag/arcsec^2 in blue light), the standard catalogue
//     size. The bright body people actually see is smaller: ~14,000 ly
//     for the LMC, ~7,000 ly for the SMC. Galaxies have no sharp edge.
//   * Stellar masses and star counts are order-of-magnitude: most stars
//     are faint red dwarfs no survey counts one by one. Total mass
//     including dark matter is far larger and far less certain (the LMC
//     halo may hold ~1.4e11 solar masses), so it is discussed in the
//     docs, not stored as a fake-precise number here.
//   * Both Clouds are poor in heavy elements versus the Sun (roughly
//     half solar for the LMC, a fifth for the SMC), so their star
//     formation resembles conditions in young galaxies long ago.
//   * Whether they are long-term satellites or on first infall past the
//     Milky Way is still debated; their mutual interaction is not: the
//     Magellanic Bridge of gas joins them and the Magellanic Stream
//     trails ~150 degrees across the sky behind them.
// True separation of two objects from their distances and the angle
// between them on our sky (law of cosines), in light-years.
inline double separationLy(double distanceA,double distanceB,
                           double angularDegrees){
    if(distanceA<=0||distanceB<=0||angularDegrees<0||angularDegrees>180)
        return 0;
    double c=cosine(angularDegrees*pi/180);
    return __builtin_sqrt(distanceA*distanceA+distanceB*distanceB
                          -2*distanceA*distanceB*c);
}

struct NeighbourGalaxy {
    const char* name;
    const char* catalogue;    // NGC / ESO designation
    const char* type;         // morphological classification
    const char* constellation;
    double distanceKpc;       // eclipsing-binary distance, centre
    double diameterLy;        // D25 isophotal diameter, approximate
    double stellarMassSolar;  // mass in stars, order of magnitude
    double stars;             // approximate star count
    double metallicitySolar;  // heavy-element share, Sun = 1, approximate
    bool nakedEye;            // visible without a telescope, dark southern sky
    const char* famousFeature;
    const char* note;
};
constexpr int NeighbourGalaxyCount=2;
inline const NeighbourGalaxy& neighbourGalaxy(int i){
    static const NeighbourGalaxy galaxies[NeighbourGalaxyCount]={
        {"Large Magellanic Cloud","ESO 56-115","SB(s)m Magellanic barred spiral",
         "Dorado",49.59,32200,3.0e9,20e9,0.5,true,
         "Tarantula Nebula (30 Doradus), the Local Group's most active star-forming region",
         "fourth-largest Local Group galaxy; hosted Supernova 1987A, the nearest in ~400 years"},
        {"Small Magellanic Cloud","NGC 292","dwarf irregular (disrupted barred spiral?)",
         "Tucana",62.44,18900,4.0e8,3e9,0.2,true,
         "NGC 346, its brightest young star cluster; Henrietta Leavitt found the Cepheid period-luminosity law here",
         "elongated and stretched by the LMC's tides; gas bridge joins it to the LMC"},
    };
    return galaxies[i<0?0:(i>=NeighbourGalaxyCount?NeighbourGalaxyCount-1:i)];
}
constexpr int LargeMagellanicIndex=0, SmallMagellanicIndex=1;
// Angle between the two Clouds on our sky, and their true separation
// derived from it: about 77,700 ly (23.8 kpc), matching the literature.
constexpr double MagellanicAngularSeparationDegrees=20.8;
inline double neighbourGalaxyDistanceLy(int i){
    return kiloparsecsToLightYears(neighbourGalaxy(i).distanceKpc);
}
inline double magellanicSeparationLy(){
    return separationLy(neighbourGalaxyDistanceLy(LargeMagellanicIndex),
                        neighbourGalaxyDistanceLy(SmallMagellanicIndex),
                        MagellanicAngularSeparationDegrees);
}

// ---------------------------------------------------------------------------
// Researched universe, piece 6: the Andromeda Galaxy (2026-12-31).
//
// The nearest large galaxy to the Milky Way and the largest member of
// the Local Group, added as the next neighbouring galaxy after the
// Magellanic Clouds. Sources and uncertainties: docs/ANDROMEDA.md.
// In short:
//   * Distance ~778 kpc (~2.54 million ly): Cepheid, tip-of-the-red-
//     giant-branch and eclipsing-binary methods agree within a few
//     percent, so the light we see tonight left before Homo sapiens
//     existed. It is still the most distant object most people can see
//     with the naked eye (magnitude ~3.4, dark sky).
//   * Size depends on the definition, as with the Clouds: the D25
//     catalogue diameter is ~152,000 ly, while the faint extended disc
//     is traced to ~220,000 ly. Both are stored; neither is an edge.
//   * ~1 trillion stars (order of magnitude; faint red dwarfs are
//     counted statistically), more than 460 known globular clusters
//     (Mayall II the most massive, possibly a stripped galaxy core),
//     at least 35 known satellite dwarfs, and a central black hole of
//     roughly 100-140 million solar masses -- about 25-30x Sagittarius
//     A*, stored here as ~120 million.
//   * Andromeda approaches the Milky Way at ~110 km/s (it is one of
//     the few blueshifted galaxies). At that speed alone the gap would
//     take ~6.9 billion years to close, but gravity accelerates the
//     fall and the sideways motion is hard to measure: the 2012 Hubble
//     head-on-merger-in-~4-billion-years picture was revised by a 2025
//     Hubble+Gaia study to roughly a 50% chance of merging within
//     10 billion years. The merger is a possibility, not a certainty,
//     and the docs say so.
struct AndromedaGalaxy {
    const char* name;
    const char* catalogue;       // Messier + NGC designations
    const char* type;            // morphological classification
    const char* constellation;
    double distanceKpc;          // centre, approximate
    double d25DiameterLy;        // D25 isophotal diameter, approximate
    double extendedDiameterLy;    // faint extended disc, approximate
    double stars;                // approximate star count
    double centralBlackHoleSolar;// order of magnitude
    int globularClusters;        // known, a lower bound
    int satelliteGalaxies;       // known dwarfs, a lower bound
    double inclinationDegrees;   // disc tilt to our line of sight
    double apparentMagnitude;    // integrated, approximate
    double approachKmPerSecond;  // toward the Milky Way, approximate
    bool nakedEye;               // dark sky, no telescope
};
inline const AndromedaGalaxy& andromeda(){
    static const AndromedaGalaxy galaxy={
        "Andromeda Galaxy","M31 / NGC 224","SA(s)b barred spiral",
        "Andromeda",778,152000,220000,1e12,1.2e8,460,35,77,3.44,110,true};
    return galaxy;
}
inline double andromedaDistanceLy(){
    return kiloparsecsToLightYears(andromeda().distanceKpc);
}
// Years to close a gap at a constant speed. A teaching helper, not an
// orbit integration: real galaxies accelerate under gravity and drift
// sideways, which is exactly why the merger forecast is uncertain.
inline double yearsToCloseAtSpeed(double distanceLy,double kmPerSecond){
    if(distanceLy<=0||kmPerSecond<=0)return 0;
    constexpr double LightSpeedKmPerSecond=299792.458;
    return distanceLy/(kmPerSecond/LightSpeedKmPerSecond);
}
inline double andromedaClosingYearsAtCurrentSpeed(){
    return yearsToCloseAtSpeed(andromedaDistanceLy(),
                               andromeda().approachKmPerSecond);
}
// The four brightest known satellites, in apparent-brightness order.
// Dozens of fainter dwarfs (Andromeda I, II, ... ) are known; these
// four are the ones a small telescope can actually show.
struct AndromedaSatellite {
    const char* name;
    const char* type;
    double apparentMagnitude;
    int discoveredYear;
    const char* note;
};
constexpr int AndromedaSatelliteCount=4;
inline const AndromedaSatellite& andromedaSatellite(int i){
    static const AndromedaSatellite satellites[AndromedaSatelliteCount]={
        {"M32","compact dwarf elliptical",8.1,1749,
         "small, dense companion close to M31's disc; may be the stripped core of a larger galaxy"},
        {"M110 (NGC 205)","dwarf elliptical / spheroidal",8.5,1773,
         "largest and brightest satellite; shows dust and young stars, unusual for its kind"},
        {"NGC 185","dwarf elliptical / spheroidal",10.1,1787,
         "has young central stars and dust clouds; once formed stars recently"},
        {"NGC 147","dwarf elliptical / spheroidal",10.5,1829,
         "old, quiet companion; paired on the sky with NGC 185"},
    };
    return satellites[i<0?0:(i>=AndromedaSatelliteCount
                             ?AndromedaSatelliteCount-1:i)];
}

// ---------------------------------------------------------------------------
// Researched universe, piece 7: the Triangulum Galaxy (2027-01-01).
//
// The Local Group's third-largest galaxy and its smallest spiral, added
// after Andromeda. Sources and uncertainties: docs/TRIANGULUM.md.
// In short:
//   * Distance adopted ~840 kpc (~2.74 million ly); published estimates
//     span roughly 730-940 kpc, so this is less tightly pinned than M31.
//     At magnitude ~5.7 spread over more than a full Moon of sky, it is
//     a hard naked-eye object even from a truly dark site -- low surface
//     brightness, not faintness of total light, is the problem.
//   * D25 diameter ~61,100 ly (18.74 kpc): about 60% of the Milky Way's
//     disc and well under half of Andromeda's D25 size, with only
//     ~40 billion stars. Third-largest in the Local Group, but a distant
//     third behind M31 and the Milky Way.
//   * A "pure disc" galaxy: type SA(s)cd, no bar, no classical central
//     bulge, and NO detected supermassive black hole -- dynamics limit
//     any central black hole to roughly <=1,500 solar masses, thousands
//     of times lighter than Sagittarius A*. Stored as an upper limit,
//     never as a detection.
//   * Gas-rich and busy: NGC 604 is one of the largest H II star-forming
//     regions in the Local Group (~1,500 ly across, 200+ hot young
//     stars), dwarfing the Orion Nebula. M33 may be a satellite of
//     Andromeda or rebounding from it; the engine derives their true
//     separation (~0.75 million ly) from the two distances and their
//     ~15-degree separation on our sky, reusing separationLy().
struct TriangulumGalaxy {
    const char* name;
    const char* catalogue;       // Messier + NGC designations
    const char* type;            // morphological classification
    const char* constellation;
    double distanceKpc;          // centre, adopted (see uncertainties)
    double d25DiameterLy;        // D25 isophotal diameter, approximate
    double stars;                // approximate star count
    double massSolar;            // total mass, order of magnitude
    double centralBlackHoleUpperLimitSolar; // NOT a detection
    double inclinationDegrees;   // disc tilt to our line of sight
    double apparentMagnitude;    // integrated, approximate
    double heliocentricRadialVelocityKmPerSecond; // negative = approaching
    bool nakedEye;               // exceptional dark sky only
    bool hasBar;
    bool hasClassicalBulge;
};
inline const TriangulumGalaxy& triangulum(){
    static const TriangulumGalaxy galaxy={
        "Triangulum Galaxy","M33 / NGC 598","SA(s)cd unbarred spiral",
        "Triangulum",840,61120,4e10,5e10,1500,54,5.72,-179,true,false,false};
    return galaxy;
}
inline double triangulumDistanceLy(){
    return kiloparsecsToLightYears(triangulum().distanceKpc);
}
// M31 and M33 sit ~15 degrees apart on our sky; with both distances
// known, the law of cosines gives their true separation in space.
constexpr double AndromedaTriangulumAngularSeparationDegrees=15.0;
inline double triangulumAndromedaSeparationLy(){
    return separationLy(andromedaDistanceLy(),triangulumDistanceLy(),
                        AndromedaTriangulumAngularSeparationDegrees);
}
// Named features worth knowing, largest star-forming region first.
struct TriangulumFeature {
    const char* name;
    const char* kind;
    double diameterLy;           // 0 when size is not the point
    const char* note;
};
constexpr int TriangulumFeatureCount=4;
inline const TriangulumFeature& triangulumFeature(int i){
    static const TriangulumFeature features[TriangulumFeatureCount]={
        {"NGC 604","giant H II region",1500,
         "one of the largest star-forming regions in the Local Group; 200+ hot young stars, dozens of times wider than the Orion Nebula"},
        {"NGC 595","giant H II region",0,
         "another of M33's brightest star-forming complexes, in its spiral arms"},
        {"M33 X-7","stellar black-hole binary",0,
         "eclipsing binary with a ~15.7 solar-mass black hole, among the most massive known stellar black holes"},
        {"Pisces VII (Triangulum III)","ultra-faint dwarf candidate",0,
         "possible satellite of M33, found in 2021 by an amateur astronomer in public survey data; membership still being confirmed"},
    };
    return features[i<0?0:(i>=TriangulumFeatureCount
                             ?TriangulumFeatureCount-1:i)];
}

// ---------------------------------------------------------------------------
// Researched universe, piece 8: the Local Group as a whole (2027-01-02).
//
// Pieces 5-7 added the neighbours one by one; this piece joins them into
// the gravitationally bound family they belong to. Sources and
// uncertainties: docs/LOCAL_GROUP.md. In short:
//   * 134+ galaxies are known within 1 Mpc of the group's centre, most
//     of them dwarfs, and the exact census is unknown -- the Milky Way's
//     own disc hides part of the sky, and ultra-faint dwarfs keep being
//     found. The count is stored as a lower bound, never as a total.
//   * Only three members are spirals: Andromeda, the Milky Way and
//     Triangulum. The group is two lobes -- the Milky Way plus its
//     satellites, Andromeda plus its satellites (Triangulum and IC 10
//     possibly among them) -- with a scattering of isolated field
//     dwarfs such as Barnard's Galaxy between and around them.
//   * The barycentre (centre of mass) lies ~447 +/- 26 kpc from the
//     Milky Way in the direction of Andromeda, a little closer to M31
//     than to us: one line of evidence that M31 is the heavier of the
//     pair. A 2025 Hubble-flow study puts the mass ratio
//     M_MW / M_M31 at 0.74 +/- 0.10 and our Galaxy's speed toward the
//     barycentre at ~62.6 km/s.
//   * Total binding mass ~(2.47 +/- 0.15)e12 solar masses from the same
//     study's "frozen outskirts" Hubble flow; other methods give
//     roughly 1.6-2.5e12, so the docs give the range, not just the
//     adopted value. Practically all of it sits in the two big
//     galaxies' dark halos -- the other 130+ members are rounding.
//   * Size depends on the definition, so two are stored and labelled:
//     the zero-velocity radius (~0.96 Mpc, where the group's gravity
//     cancels cosmic expansion) gives a bound diameter of ~6.3 million
//     ly; the 5.11 Mpc "major axis" sometimes quoted is the Local
//     Sheet potential surface, a much larger structure, NOT the bound
//     group. Confusing the two inflates the group ~2.7x.
//   * Parent structures: the Local Sheet, the Virgo Supercluster (its
//     heart, the Virgo Cluster, is ~16.5 Mpc away -- far outside the
//     group and never to be reached) and the Laniakea basin of
//     attraction. The Local Group is bound; the superclusters are not.
struct LocalGroup {
    const char* name;
    const char* parentStructure;   // immediate parent
    const char* largerStructure;   // supercluster context
    int knownMembers;              // lower bound within 1 Mpc of centre
    int spiralGalaxies;            // M31, Milky Way, M33 -- the rest dwarfs
    double barycentreDistanceKpc;  // from the Milky Way, toward Andromeda
    double barycentreUncertaintyKpc;
    double zeroVelocityRadiusMpc;  // gravity cancels cosmic expansion here
    double bindingMassSolar;       // adopted total, dark matter included
    double bindingMassUncertaintySolar;
    double milkyWayToAndromedaMassRatio; // M_MW / M_M31, approximate
    double milkyWayVelocityToBarycentreKmPerSecond;
    double localSheetMajorAxisMpc; // potential surface, NOT bound diameter
    double virgoClusterDistanceMpc;// heart of the Virgo Supercluster
    bool exactMemberCountKnown;    // false: census still growing
};
inline const LocalGroup& localGroup(){
    static const LocalGroup group={
        "Local Group","Local Sheet",
        "Virgo Supercluster, within the Laniakea basin of attraction",
        134,3,447,26,0.96,2.47e12,0.15e12,0.74,62.6,5.11,16.5,false};
    return group;
}
inline double localGroupBarycentreDistanceLy(){
    return kiloparsecsToLightYears(localGroup().barycentreDistanceKpc);
}
// Diameter of the gravitationally bound group: twice the zero-velocity
// radius. Galaxies inside it fall toward the barycentre or orbit it;
// outside it, cosmic expansion wins and they recede forever.
inline double localGroupBoundDiameterLy(){
    return kiloparsecsToLightYears(
        2*localGroup().zeroVelocityRadiusMpc*1000);
}
// The barycentre sits roughly on the Milky Way-Andromeda line, so its
// distance from M31 is approximately the pair separation minus its
// distance from us (~331 kpc: closer to M31, the heavier galaxy).
inline double localGroupBarycentreToAndromedaKpcApprox(){
    return andromeda().distanceKpc-localGroup().barycentreDistanceKpc;
}
// Mass shares of the two dominant galaxies from their mass ratio:
// if M_MW / M_M31 = r, the Milky Way holds r/(1+r) of the pair's mass.
inline double milkyWayShareOfPairMass(){
    double r=localGroup().milkyWayToAndromedaMassRatio;
    return r/(1+r);
}
inline double andromedaShareOfPairMass(){
    return 1-milkyWayShareOfPairMass();
}
inline double virgoClusterDistanceLy(){
    return kiloparsecsToLightYears(
        localGroup().virgoClusterDistanceMpc*1000);
}
// Representative members in distance order from the Milky Way: the
// three spirals, the two Clouds, and two field/outlier dwarfs that
// show the group is more than its two lobes. Distances for the Clouds,
// M31 and M33 are cross-checked against their own catalogues in tests.
struct LocalGroupMember {
    const char* name;
    const char* type;
    const char* subgroup;
    double distanceKpc;            // from the Milky Way, approximate
    const char* note;
};
constexpr int LocalGroupMemberCount=7;
inline const LocalGroupMember& localGroupMember(int i){
    static const LocalGroupMember members[LocalGroupMemberCount]={
        {"Milky Way","barred spiral","Milky Way subgroup (home)",0,
         "our galaxy; second-largest member, possibly the most massive -- the ranking is still argued"},
        {"Large Magellanic Cloud","Magellanic barred spiral",
         "Milky Way subgroup",49.59,
         "fourth-largest member; Tarantula Nebula and Supernova 1987A"},
        {"Small Magellanic Cloud","dwarf irregular",
         "Milky Way subgroup",62.44,
         "where Leavitt found the Cepheid period-luminosity law"},
        {"NGC 6822 (Barnard's Galaxy)","barred dwarf irregular",
         "field dwarf, neither lobe",500,
         "isolated dwarf whose Cepheids helped Hubble prove galaxies lie beyond the Milky Way"},
        {"IC 10","dwarf irregular / blue compact dwarf",
         "Andromeda subgroup (outlier)",750,
         "the Local Group's only known starburst galaxy; distance uncertain (roughly 660-820 kpc)"},
        {"Andromeda Galaxy (M31)","barred spiral",
         "Andromeda subgroup (anchor)",778,
         "largest member; 460+ globular clusters, 35+ satellite dwarfs"},
        {"Triangulum Galaxy (M33)","unbarred spiral",
         "possibly Andromeda subgroup",840,
         "third-largest member and smallest spiral; pure disc, no detected central black hole"},
    };
    return members[i<0?0:(i>=LocalGroupMemberCount
                          ?LocalGroupMemberCount-1:i)];
}
inline double localGroupMemberDistanceLy(int i){
    return kiloparsecsToLightYears(localGroupMember(i).distanceKpc);
}

struct Vec {
    float x,y,z;
    Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};}
    Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};}
    Vec operator*(float a)const{return {x*a,y*a,z*a};}
    float length2()const{return x*x+y*y+z*z;}
};
struct Star {
    Vec p,osc;
    float color,light,angular,freq,phase;
};
struct Style {
    float tilt,roll,zoom,core,hole;
    int palette;
};
struct Event {float at; int kind; Vec center;};
struct World {
    Star stars[MaxStars];
    int count;
    Style view;
    double mem[Cells], globals[Symbols], console[MaxPrint];
    int printed;
    RNG random;
    void reset(u32 seed) {
        count=printed=0; view={0,0,1,0,0,0};
        for(double& x:mem)x=0;
        for(double& x:globals)x=0;
        random.state=seed ? seed : 0x72b29f91;
        for(int i=0;i<5;++i)random.next();
    }
};
static char source[SourceSize+1];
static const char* errorText="";
static int errorLine=0;
void clearError(){errorText="";errorLine=0;}
void fail(const char* why,int line){
    if(!errorLine){errorText=why;errorLine=high(line,1);}
}
bool same(const char* a,const char* b){
    while(*a && *a==*b){++a;++b;}
    return *a==*b;
}
enum Builtin {
    BSin,BCos,BTan,BAtan2,BAsin,BAcos,BSqrt,BAbs,BFloor,BCeil,BRound,BMin,BMax,
    BPow,BLog,BExp,BClamp,BMix,BRand,BNormal,BLoad,BStore,BPrint,
    BStar,BOrbit,BWave,BView,BPalette,BCore,BHole
};
struct Primitive{const char* name;int argc;Builtin op;};
constexpr Primitive primitives[]={
    {"sin",1,BSin},{"cos",1,BCos},{"tan",1,BTan},{"atan2",2,BAtan2},
    {"asin",1,BAsin},{"acos",1,BAcos},{"sqrt",1,BSqrt},{"abs",1,BAbs},
    {"floor",1,BFloor},{"ceil",1,BCeil},{"round",1,BRound},{"min",2,BMin},
    {"max",2,BMax},{"pow",2,BPow},{"log",1,BLog},{"exp",1,BExp},
    {"clamp",3,BClamp},{"mix",3,BMix},{"rand",0,BRand},{"normal",0,BNormal},
    {"load",1,BLoad},{"store",2,BStore},{"print",1,BPrint},{"star",5,BStar},
    {"orbit",1,BOrbit},{"wave",5,BWave},{"view",3,BView},{"palette",1,BPalette},
    {"core",1,BCore},{"hole",1,BHole}
};

// A small bytecode compiler. Names are slices into the input while compiling.
// After compilation, instructions and functions contain no source pointers.
enum Op {
    Num,Get,Set,GetG,SetG,Add,Sub,Mul,Div,Mod,Neg,Not,Bool,
    Lt,Le,Gt,Ge,Eq,Ne,Jump,Jz,Jnz,Call,Ret,Native,Pop,End
};
struct Ins {Op op; int arg,line; double value;};
struct Function {int start,arity,slots;};
struct Program {
    Ins code[Codes];Function functions[Symbols];int frame;
};
enum Token {Id=256,Number,LessEq,GreaterEq,Equal,Unequal,And,Or};
struct Name {
    const char* s; int n;
    bool is(const char* p)const{
        int i=0;while(i<n && p[i] && p[i]==s[i])++i;
        return i==n && p[i]==0;
    }
    bool matches(Name r)const{
        if(n!=r.n)return false;
        for(int i=0;i<n;++i)if(s[i]!=r.s[i])return false;
        return true;
    }
};
bool digit(char c){return c>='0' && c<='9';}
bool alpha(char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';}
struct Scanner {
    const char* p;Name name;
    int tok,line;double number;
    void next(){
        if(errorLine){tok=0;return;}
        for(;;){
            while(*p==' '||*p=='\t'||*p=='\r'||*p=='\n'){if(*p=='\n')++line;++p;}
            if(*p=='#'||(*p=='/'&&p[1]=='/')){while(*p && *p!='\n')++p;}
            else break;
        }
        if(!*p){tok=0;return;}
        const char* a=p; char c=*p++;
        if(alpha(c)){
            while(alpha(*p)||digit(*p))++p;
            name={a,int(p-a)}; tok=Id;return;
        }
        if(digit(c)||(c=='.'&&digit(*p))){
            p=a; double v=0;
            while(digit(*p))v=10*v+(*p++-'0');
            if(*p=='.'){
                ++p;double scale=0.1;
                while(digit(*p)){v+=(*p++-'0')*scale;scale*=0.1;}
            }
            if(*p=='e'||*p=='E'){
                ++p;int sign=1,e=0;
                if(*p=='-'||*p=='+')sign=(*p++=='-'?-1:1);
                if(!digit(*p))fail("Expected an exponent",line);
                while(digit(*p))e=low(e*10+*p++-'0',1000);
                v*=gc_pow(10.,double(sign*e));
            }
            if(!valid(v))fail("Number is too large",line);
            number=v;tok=Number;return;
        }
        tok=(unsigned char)c;
        if(*p=='=' && (c=='<'||c=='>'||c=='='||c=='!')){
            ++p;tok=c=='<'?LessEq:c=='>'?GreaterEq:c=='='?Equal:Unequal;
        }else if(c=='&'&&*p=='&'){++p;tok=And;}
        else if(c=='|'&&*p=='|'){++p;tok=Or;}
    }
    bool take(int t){if(tok!=t)return false;next();return true;}
    bool word(const char* id){if(tok!=Id||!name.is(id))return false;next();return true;}
    void need(int t,const char* why){if(!take(t))fail(why,line);}
    Name ident(){Name n=name;need(Id,"Expected a name");return n;}
};
struct Compiler : Scanner {
    struct Variable {Name name;int slot,level;bool global;};
    Variable vars[Symbols];Name names[Symbols];
    Program* prog;
    int nv,nf,pc,level,nesting,fn,slots,globalSlots;
    int emit(Op op,int arg=0,double v=0,int ln=0){
        if(pc>=Codes-1){fail("Program exceeds the instruction capacity",line);return 0;}
        prog->code[pc]={op,arg,ln?ln:line,v};return pc++;
    }
    void patch(int at){prog->code[at].arg=pc;}
    void constant(double x){emit(Num,0,x);}
    int variable(Name n){
        for(int i=nv-1;i>=0;--i)if(vars[i].name.matches(n))return i;
        fail("Unknown variable",line);return 0;
    }
    int fresh(){
        int& k=fn<0?globalSlots:slots;
        if(k>=Symbols){fail("Too many variables",line);return 0;}
        return k++;
    }
    int declare(Name n){
        for(int i=nv-1;i>=0&&vars[i].level==level;--i)
            if(vars[i].name.matches(n))fail("Name already declared in this block",line);
        if(nv>=Symbols){fail("Too many names",line);return 0;}
        if(n.is("pi")||n.is("tau"))fail("pi and tau are constants",line);
        int slot=fresh();vars[nv++]={n,slot,level,fn<0};return slot;
    }
    void access(bool put, int slot, bool global){emit(put?(global?SetG:Set):(global?GetG:Get),slot);}
    static int precedence(int t){
        switch(t){
            case Or:return 1;case And:return 2;
            case Equal:case Unequal:return 3;
            case '<':case '>':case LessEq:case GreaterEq:return 4;
            case '+':case '-':return 5;
            case '*':case '/':case '%':return 6;
            default:return 0;
        }
    }
    void call(Name n,int ln){
        int argc=0;
        if(!take(')')){
            do{expression();++argc;}while(take(',')&&!errorLine);
            need(')',"Expected ')' after arguments");
        }
        for(auto& b:primitives)if(n.is(b.name)){
            if(b.argc!=argc)fail("Wrong number of built-in arguments",ln);
            emit(Native,int(&b-primitives),0,ln);return;
        }
        for(int i=0;i<nf;++i)if(n.matches(names[i])){
            if(prog->functions[i].arity!=argc)fail("Wrong number of function arguments",ln);
            emit(Call,i,0,ln);return;
        }
        fail("Unknown function. Define it before calling it",ln);
    }
    void expression(int minPrec=1){
        if(errorLine)return;
        if(++nesting>80){fail("Expression nesting is too deep",line);--nesting;return;}
        int ln=line;
        if(tok==Number){constant(number);next();}
        else if(take('(')){expression();need(')',"Expected ')'");}
        else if(take('-')){expression(7);emit(Neg);}
        else if(take('!')){expression(7);emit(Not);}
        else if(take('+'))expression(7);
        else if(tok==Id){
            Name n=ident();
            if(take('('))call(n,ln);
            else if(n.is("pi"))constant(pi);
            else if(n.is("tau"))constant(tau);
            else {auto v=vars[variable(n)];access(false,v.slot,v.global);}
        }else fail("Expected a value or expression",line);
        while(!errorLine && precedence(tok)>=minPrec){
            int op=tok,prec=precedence(op);ln=line;next();
            if(op==And||op==Or){
                int skip=emit(op==And?Jz:Jnz);expression(prec+1);emit(Bool);
                int done=emit(Jump);patch(skip);constant(op==Or);patch(done);
            }else{
                expression(prec+1);
                emit(op=='+'?Add:op=='-'?Sub:op=='*'?Mul:op=='/'?Div:op=='%'?Mod:
                     op=='<'?Lt:op=='>'?Gt:op==LessEq?Le:op==GreaterEq?Ge:op==Equal?Eq:Ne,0,0,ln);
            }
        }
        --nesting;
    }
    void block(){
        need('{',"Expected '{'");
        if(level>=48){fail("Blocks are nested too deeply",line);return;}
        int old=nv;++level;
        while(tok&&tok!='}'&&!errorLine)statement();
        need('}',"Expected '}'");nv=old;--level;
    }
    void function(){
        if(level||fn>=0){fail("Functions belong at the top level",line);return;}
        if(nf>=Symbols){fail("Too many functions",line);return;}
        Name n=ident();
        for(auto& b:primitives)if(n.is(b.name))fail("Built-in name already in use",line);
        for(int i=0;i<nf;++i)if(n.matches(names[i]))fail("Duplicate function",line);
        int old=nv,skip=emit(Jump);
        fn=nf++;names[fn]=n;slots=0;
        need('(',"Expected '('");++level;
        if(!take(')')){
            do{declare(ident());}while(take(',')&&!errorLine);
            need(')',"Expected ')' after parameters");
        }
        auto& f=prog->functions[fn]; f={pc,slots,0};
        if(n.is("frame")){
            if(slots!=1)fail("Use fn frame(t) with one parameter",line);
            prog->frame=fn;
        }
        block();constant(0);emit(Ret);f.slots=slots;
        --level;nv=old;fn=-1;patch(skip);
    }
    void statement(){
        if(take(';'))return;
        if(word("fn")){function();return;}
        if(word("if")){
            expression();int end=emit(Jz);block();
            if(word("else")){int nextIf=emit(Jump);patch(end);block();patch(nextIf);}
            else patch(end);
            return;
        }
        if(word("while")){
            int loop=pc;expression();int end=emit(Jz);
            block();emit(Jump,loop);patch(end);return;
        }
        if(word("for")){
            Name n=ident();if(!word("in"))fail("Use for i in count { ... }",line);
            int old=nv;bool g=fn<0;
            expression();int bound=fresh();emit(Native,int(BFloor));access(true,bound,g);
            ++level;int idx=declare(n);constant(0);access(true,idx,g);
            int loop=pc;access(false,idx,g);access(false,bound,g);emit(Lt);int end=emit(Jz);
            block();access(false,idx,g);constant(1);emit(Add);access(true,idx,g);
            emit(Jump,loop);patch(end);--level;nv=old;return;
        }
        if(word("let")){
            Name n=ident();need('=',"Expected '=' after variable name");expression();
            int dest=declare(n);access(true,dest,fn<0);
        }else if(word("return")){
            if(fn<0)fail("Return outside function",line);
            if(tok==';')constant(0);else expression();
            emit(Ret);
        }else{
            Scanner save=*this;bool assigned=false;
            if(tok==Id){
                Name n=ident();
                if(take('=')){
                    auto dst=vars[variable(n)];
                    expression();access(true,dst.slot,dst.global);assigned=true;
                }else static_cast<Scanner&>(*this)=save;
            }
            if(!assigned){expression();emit(Pop);}
        }
        need(';',"Expected ';' after statement");
    }
    bool compile(Program& target){
        clearError();
        prog=&target;prog->frame=-1;pc=nv=nf=level=slots=globalSlots=nesting=0;fn=-1;
        p=source;line=1;name={"",0};number=0;next();
        while(tok&&!errorLine)statement();
        emit(End);return !errorLine;
    }
};
static_assert(BFloor==8 && primitives[BFloor].op==BFloor,"primitive order");


// The VM has no host I/O. Each invocation receives its own instruction budget.
struct Machine {
    struct Record {int pc,base,top;};
    Record records[Depth];double stack[StackSize],locals[StackSize];
    World* w;
    double native(Builtin b,double* x,int ln){
        switch(b){
            case BSin:return sine(x[0]);case BCos:return cosine(x[0]);
            case BTan:return __builtin_tan(x[0]);case BAtan2:return gc_atan2(x[0],x[1]);
            case BAsin:return gc_asin(x[0]);case BAcos:return gc_acos(x[0]);
            case BSqrt:return __builtin_sqrt(x[0]);case BAbs:return absolute(x[0]);
            case BFloor:return __builtin_floor(x[0]);case BCeil:return __builtin_ceil(x[0]);
            case BRound:return __builtin_round(x[0]);case BMin:return low(x[0],x[1]);
            case BMax:return high(x[0],x[1]);case BPow:return gc_pow(x[0],x[1]);
            case BLog:return __builtin_log(x[0]);case BExp:return __builtin_exp(x[0]);
            case BClamp:return clip(x[0],x[1],x[2]);
            case BMix:return x[0]+(x[1]-x[0])*x[2];
            case BRand:return w->random.unit();case BNormal:return w->random.bell();
            case BLoad:case BStore:{
                if(x[0]<0||x[0]>=Cells||__builtin_floor(x[0])!=x[0]){
                    fail("Memory index must be an integer from 0 to 16383",ln);return 0;
                }
                auto& cell=w->mem[int(x[0])];
                if(b==BStore)cell=x[1];
                return cell;
            }
            case BPrint:
                if(w->printed<MaxPrint)w->console[w->printed++]=x[0];
                return x[0];
            case BStar:{
                if(w->count==MaxStars){fail("Scene exceeds 100000 stars",ln);return 0;}
                for(int i=0;i<3;++i)if(absolute(x[i])>10000){
                    fail("Star coordinate outside +/-10000",ln);return 0;
                }
                int i=w->count++;
                w->stars[i]={{float(x[0]),float(x[1]),float(x[2])},{0,0,0},
                         float(clip(x[3],0.,1.)),float(clip(x[4],0.,250.)),0,0,0};
                return i;
            }
            case BOrbit:case BWave:{
                if(!w->count){fail("Create a star first",ln);return 0;}
                Star& s=w->stars[w->count-1];
                if(b==BOrbit)s.angular=float(clip(x[0],-100.,100.));
                else {
                    s.osc={float(clip(x[0],-100.,100.)),float(clip(x[1],-100.,100.)),
                           float(clip(x[2],-100.,100.))};
                    s.freq=float(clip(x[3],-100.,100.));
                    s.phase=float(__builtin_fmod(x[4],tau));
                }
                return 0;
            }
            case BView:
                w->view.tilt=float(clip(x[0],-360.,360.));
                w->view.roll=float(clip(x[1],-360.,360.));
                w->view.zoom=float(clip(x[2],0.12,6.));return 0;
            case BPalette:w->view.palette=int(clip(x[0],0.,5.));return 0;
            case BCore:w->view.core=float(clip(x[0],0.,2.));return 0;
            case BHole:w->view.hole=float(clip(x[0],0.,1.));return 0;
        }
        return 0;
    }
    bool run(const Program& prog,World& world,bool frame=false,double time=0){
        int pc=0,sp=0,base=0,top=0,depth=0;
        int gas=frame?5000000:24000000;
        w=&world;
        if(frame){
            if(prog.frame<0)return true;
            auto f=prog.functions[prog.frame];pc=f.start;top=f.slots;locals[0]=time;
        }
        while(!errorLine){
            const Ins& i=prog.code[pc++];
            if(--gas<0){fail("Instruction budget reached. Check your loops",i.line);break;}
            if(sp>=StackSize-1){fail("Operand stack is full",i.line);break;}
            int a=i.arg;
            switch(i.op){
                case Num:stack[sp++]=i.value;break;
                case Get:stack[sp++]=locals[base+a];break;
                case GetG:stack[sp++]=w->globals[a];break;
                case Set:locals[base+a]=stack[--sp];break;
                case SetG:w->globals[a]=stack[--sp];break;
                case Pop:--sp;break;
                case Neg:stack[sp-1]=-stack[sp-1];break;
                case Not:stack[sp-1]=!stack[sp-1];break;
                case Bool:stack[sp-1]=(stack[sp-1]!=0);break;
                case Jump:pc=a;break;
                case Jz:if(!stack[--sp])pc=a;break;
                case Jnz:if(stack[--sp])pc=a;break;
                case Call:{
                    auto f=prog.functions[a];
                    if(depth==Depth||top+f.slots>StackSize){
                        fail("Call stack is full. Check recursion",i.line);break;
                    }
                    records[depth++]={pc,base,top};base=top;top+=f.slots;
                    sp-=f.arity;
                    for(int j=0;j<f.arity;++j)locals[base+j]=stack[sp+j];
                    pc=f.start;break;
                }
                case Ret:{
                    if(!depth)return true;
                    auto r=records[--depth];pc=r.pc;base=r.base;top=r.top;break;
                }
                case Native:{
                    auto b=primitives[a];sp-=b.argc;
                    double v=native(b.op,stack+sp,i.line);
                    if(!valid(v))fail("Math domain or overflow error",i.line);
                    stack[sp++]=v;break;
                }
                case End:return true;
                default:{
                    double y=stack[--sp];double& x=stack[sp-1];
                    if((i.op==Div||i.op==Mod)&&y==0){fail("Division by zero",i.line);break;}
                    switch(i.op){
                        case Add:x+=y;break;case Sub:x-=y;break;case Mul:x*=y;break;
                        case Div:x/=y;break;case Mod:x=__builtin_fmod(x,y);break;
                        case Lt:x=x<y;break;case Gt:x=x>y;break;
                        case Le:x=x<=y;break;case Ge:x=x>=y;break;
                        case Eq:x=x==y;break;case Ne:x=x!=y;break;
                        default:fail("Invalid bytecode",i.line);
                    }
                    if(!valid(x))fail("Arithmetic overflow",i.line);
                }
            }
        }
        return false;
    }
};
struct Snapshot {
    double mem[Cells],globals[Symbols];
    int count,printed;Style view;RNG random;
    void save(const World& w){
        memcpy(mem,w.mem,sizeof mem);memcpy(globals,w.globals,sizeof globals);
        count=w.count;printed=w.printed;view=w.view;random=w.random;
    }
    void restore(World& w) const {
        memcpy(w.mem,mem,sizeof mem);memcpy(w.globals,globals,sizeof globals);
        w.count=count;w.printed=printed;w.view=view;w.random=random;
    }
};
// Double buffering makes syntax errors and startup errors transactional.
static Compiler compiler;
static Machine vm;
static Program programs[2];
static World worlds[2];
static Snapshot snapshots[2];
static int active=0,eventCount=0;
static Event events[MaxEvents];
static Style camera={0,0,1,0,0,0};
static float yaw=0,gravity=1,spin=1,chaos=0;
static bool hasWorld=false;
static World& world(){return worlds[active];}

bool evaluateFrame(int idx,double time){
    Program& prog=programs[idx];
    if(prog.frame<0)return true;
    World& w=worlds[idx];auto& snap=snapshots[idx];
    snap.restore(w);
    // Animation modifiers applied before a frame's first star must not alter
    // a star from the static layer, even when seeking time backwards.
    Star last{}; if(snap.count)last=w.stars[snap.count-1];
    bool ok=vm.run(prog,w,true,time);
    if(snap.count)w.stars[snap.count-1]=last;
    return ok;
}
API(build) int build(u32 seed){
    int idx=1-active;
    if(!compiler.compile(programs[idx]))return 0;
    World& w=worlds[idx];w.reset(seed);
    if(!vm.run(programs[idx],w))return 0;
    if(programs[idx].frame>=0){
        snapshots[idx].save(w);
        if(!evaluateFrame(idx,0))return 0;
    }
    active=idx;hasWorld=true;
    camera=world().view;gravity=spin=1;chaos=yaw=0;eventCount=0;
    return 1;
}
API(input) char* input(){return source;}
API(message) const char* message(){return errorText;}
API(line) int line(){return errorLine;}
API(stars) int stars(){return world().count;}
API(printed) int printed(){return world().printed;}
API(output) double output(int index){return index>=0&&index<world().printed?world().console[index]:0;}
API(setting) double setting(int key){
    switch(key){
        case 0:return camera.tilt;case 1:return camera.roll;case 2:return camera.zoom;
        case 3:return camera.palette;case 4:return yaw;case 5:return gravity;
        case 6:return spin;case 7:return chaos;default:return 0;
    }
}
API(setView) void setView(double tilt,double roll,double zoom,int palette,double azimuth){
    if(!(valid(tilt)&&valid(roll)&&valid(zoom)&&valid(azimuth)))return;
    camera.tilt=float(clip(tilt,-3600.,3600.));camera.roll=float(clip(roll,-3600.,3600.));
    camera.zoom=float(clip(zoom,.12,6.));camera.palette=clip(palette,0,5);
    yaw=float(clip(azimuth,-3600.,3600.));
}
API(laws) void laws(double g,double s,double c){
    if(valid(g)&&valid(s)&&valid(c)){
        gravity=float(clip(g,0.,2.));spin=float(clip(s,-3.,3.));chaos=float(clip(c,0.,1.));
    }
}

struct Transform {
    float a,b,c,d,e,f;
    Transform(){
        a=float(sine(yaw*pi/180));b=float(cosine(yaw*pi/180));
        c=float(sine(camera.tilt*pi/180));d=float(cosine(camera.tilt*pi/180));
        e=float(sine(camera.roll*pi/180));f=float(cosine(camera.roll*pi/180));
    }
    Vec project(Vec p)const{
        float x=p.x*b-p.y*a, y=p.x*a+p.y*b;
        float yy=y*d-p.z*c,zz=y*c+p.z*d;
        return {x*f-yy*e, x*e+yy*f,zz};
    }
    Vec inverse(float x,float y,float z=0)const{
        float xx=x*f+y*e,yy=-x*e+y*f;
        float h=yy*d+z*c;
        return {xx*b+h*a,-xx*a+h*b,-yy*c+z*d};
    }
};
API(eventSize) int eventSize(){return eventCount;}
API(eventAt) double eventAt(int index,int field){
    if(index<0||index>=eventCount)return 0;
    const auto& e=events[index];
    switch(field){
        case 0:return e.at;case 1:return e.kind;case 2:return e.center.x;
        case 3:return e.center.y;default:return e.center.z;
    }
}
API(clearEvents) void clearEvents(){eventCount=0;}
API(insertEvent) int insertEvent(double time,int kind,double x,double y,double z){
    if(!valid(time)||time<0||time>86400||kind<1||kind>3||
       !valid(x)||!valid(y)||!valid(z)||absolute(x)>100||absolute(y)>100||absolute(z)>100)
        return 0;
    if(eventCount==MaxEvents){
        for(int j=1;j<MaxEvents;++j)events[j-1]=events[j];
        --eventCount;
    }
    events[eventCount++]={float(time),kind,{float(x),float(y),float(z)}};return 1;
}
API(pulse) int pulse(double time,int kind,double x,double y){
    if(!valid(x)||!valid(y)||absolute(x)>50||absolute(y)>50)return 0;
    Vec v=Transform().inverse(float(x)/camera.zoom,float(y)/camera.zoom);
    return insertEvent(time,kind,v.x,v.y,v.z);
}

// Floating-point light accumulation followed by two bloom passes and a
// rational tone curve. A software renderer keeps the browser GPU optional.
constexpr Vec palettes[6][5]={
    {{1,.17f,.028f},{1,.49f,.15f},{.68f,.53f,1},{.115f,.43f,1},{.42f,.10f,1}},
    {{1,.78f,.25f},{1,.39f,.055f},{1,.135f,.03f},{.96f,.045f,.19f},{.42f,.10f,.62f}},
    {{1,.51f,.77f},{1,.17f,.39f},{.70f,.14f,1},{.32f,.17f,1},{.15f,.66f,1}},
    {{.24f,1,.58f},{.02f,.88f,.86f},{.12f,.56f,1},{.18f,.20f,1},{.48f,.15f,.98f}},
    {{1,.90f,.31f},{.55f,1,.39f},{.16f,1,.72f},{.02f,.67f,.67f},{.08f,.35f,1}},
    {{1,.96f,.9f},{.82f,.9f,1},{.57f,.71f,.97f},{.38f,.52f,.87f},{.24f,.31f,.69f}}
};
static Vec radiance[Pixels];
constexpr int LevelSize=Pixels/16+MaxSide;
static Vec small[LevelSize],medium[LevelSize],temp[LevelSize];
static u32 rgba[Pixels];
static int W,H,BW,BH;
static float scale,exposure;
static Vec colors[256];
inline Vec rgb(int p,float u){
    u=clip(u,0.f,1.f)*4;
    int i=low(3,int(u));float k=u-i;
    return palettes[p][i]*(1-k)+palettes[p][i+1]*k;
}
inline void add(Vec& dest,Vec src,float v){
    dest.x+=src.x*v;dest.y+=src.y*v;dest.z+=src.z*v;
}
inline void scatter(Vec* p,int stride,float a,float b,Vec c){
    add(p[0],c,(1-a)*(1-b));add(p[1],c,a*(1-b));
    add(p[stride],c,(1-a)*b);add(p[stride+1],c,a*b);
}
inline void dot(float x,float y,Vec color,float energy,bool glow=true){
    if(x<1||x>=W-2||y<1||y>=H-2)return;
    int ix=int(x),iy=int(y);Vec* p=radiance+iy*W+ix;
    Vec flux=color*energy;
    scatter(p,W,x-ix,y-iy,flux);
    if(glow){
        float fx=x*.25f,fy=y*.25f;
        scatter(small+int(fy)*BW+int(fx),BW,fx-int(fx),fy-int(fy),flux*.0625f);
    }
    if(energy>1.35f){
        add(p[-1],flux,.047f);add(p[2],flux,.038f);
        add(p[-W],flux,.049f);add(p[W*2],flux,.037f);
        if(energy>5){
            int radius=low(15,int(root(energy)*1.85f));
            if(ix<=radius||ix>=W-radius||iy<=radius||iy>=H-radius)return;
            for(int i=1;i<=radius;++i){
                float q=.17f/(i*i+.4f);
                add(p[i],flux,q);add(p[-i],flux,q);
                add(p[W*i],flux,q);add(p[-W*i],flux,q);
            }
        }
    }
}
void blur(Vec* dst,int r){
    float inv=1.f/float(1+2*r);
    for(int y=0;y<BH;++y){
        int row=y*BW;Vec sum{};
        for(int x=0;x<r&&x<BW;++x)sum=sum+dst[row+x];
        for(int x=0;x<BW;++x){
            if(x+r<BW)sum=sum+dst[row+x+r];
            if(x>r)sum=sum-dst[row+x-r-1];
            temp[row+x]=sum*inv;
        }
    }
    for(int x=0;x<BW;++x){
        Vec sum{};
        for(int y=0;y<r&&y<BH;++y)sum=sum+temp[y*BW+x];
        for(int y=0;y<BH;++y){
            if(y+r<BH)sum=sum+temp[(y+r)*BW+x];
            if(y>r)sum=sum-temp[(y-r-1)*BW+x];
            dst[y*BW+x]=sum*inv;
        }
    }
}
inline Vec sample(const Vec* p,float a,float b){
    Vec x=p[0]*(1-a)+p[1]*a, y=p[BW]*(1-a)+p[BW+1]*a;
    return x*(1-b)+y*b;
}
inline u32 tone(float x,float floor){
    x=high(0.f,x);
    return u32(floor+(255.f-floor)*(x/(x+.74f)));
}
float normalizedScale(int width,int height){
    return low(width*.451f,height*.617f);
}
API(screenScale) double screenScale(int width,int height){return normalizedScale(width,height);}
struct Pulse {Vec center;float strength,spread,age;int kind;};
void background(float time){
    RNG rng{0x079a4eb1u};
    int n=int(0.0048f*float(W*H));
    for(int i=0;i<n;++i){
        float a=float(rng.unit()),b=float(rng.unit()),d=float(rng.unit());
        float x=a+.00012f*yaw*(.3f+d),y=b+.00008f*camera.tilt*d;
        x=(x-__builtin_floorf(x))*W;y=(y-__builtin_floorf(y))*H;
        float k=float(rng.unit());
        float v=(.027f+.62f*k*k*k*k*k*k*k*k)*(1+.22f*waveSin(time*d+i));
        if(i%83==0)v=1.8f;
        dot(x,y,{.67f+.32f*d,.74f+.18f*d,1},v,false);
    }
}
void nova(Vec pos,float age,int index,const Transform& rot){
    RNG rnd{u32(92323+index*14301)};
    float u=1-age/4.f, radius=(1-u*u*u)*.73f;
    float amp=u*u*exposure;
    for(int j=0;j<1400;++j){
        float a=float(tau*rnd.unit()),h=float(rnd.unit()*2-1);
        float r=radius*float(.24+.76*rnd.unit()),z=root(high(0.f,1-h*h));
        Vec pt=pos+Vec{waveCos(a)*z,waveSin(a)*z,h}*r;
        Vec screen=rot.project(pt);
        dot(W*.5f+scale*screen.x,H*.5f+scale*screen.y,
            colors[(j*13)&255],amp*(j%53==0?8.f:1.25f));
    }
}
void paintStars(float time){
    const World& w=world();
    Transform rot;
    Pulse live[MaxEvents];int n=0;
    for(int j=0;j<eventCount;++j){
        auto& ev=events[j];float age=time-ev.at;
        if(age<-.00001f||age>4)continue;
        age=high(age,0.f);
        float u=1-age*.25f;float strength=u*u*(1.f-.68f/(1+age*16.f));
        if(ev.kind==3)nova(ev.center,age,j,rot);
        live[n++]={ev.center,strength,.10f+low(age,.65f)*.115f,age,ev.kind};
    }
    float t=time*spin*root(.15f+.85f*gravity);
    float center=W*.5f,mid=H*.5f;
    for(int i=0;i<w.count;++i){
        const Star& s=w.stars[i];Vec p=s.p;
        if(s.freq!=0||s.phase!=0)p=p+s.osc*waveSin(s.phase+time*s.freq);
        float r2=p.length2();
        if(s.angular!=0){
            float angle=t*s.angular,ca=waveCos(angle),sa=waveSin(angle);
            p={p.x*ca-p.y*sa,p.y*ca+p.x*sa,p.z};
        }
        if(gravity!=1)p=p*high(.12f,1.f+(.29f*(1-gravity))/(.39f+r2));
        if(chaos>0){
            float q=chaos*(.02f+.125f*chaos);
            float ph=float(i%223)*3.71f;
            p=p+Vec{waveSin(p.y*8.f+time*1.4f+ph),waveCos(p.x*8.f-time*1.21f+ph),
                   waveCos(p.z*13.f+time*1.5f+ph*2)}*q;
        }
        for(int j=0;j<n;++j){
            const Pulse& f=live[j];
            Vec delta=p-f.center;float d2=delta.length2();
            float falloff=f.spread/(f.spread+d2);
            float k=f.strength*falloff*falloff;
            if(f.kind==1)p=p-delta*(1.78f*k);
            else p=p+delta*((f.kind==3?4.8f:3.35f)*k);
        }
        Vec v=rot.project(p);
        float energy=s.light*exposure*clip(1+v.z*.27f,.45f,1.7f);
        if(s.light>1.7f)energy*=.88f+.22f*waveSin(float(i%235)+1.4f*time);
        dot(center+v.x*scale,mid+v.y*scale,colors[int(s.color*255.f)],energy);
    }
}
void composite(){
    float core=world().view.core, hole=world().view.hole;
    Vec tint=colors[36];
    float inv=1.f/scale;
    for(int y=0;y<H;++y){
        float dy=(y-H*.5f)*inv, blendY=.25f*(y&3);
        const int row=(y>>2)*BW;
        for(int x=0;x<W;++x){
            int p=y*W+x,idx=row+(x>>2);
            float u=(x&3)*.25f,dx=(x-W*.5f)*inv;
            Vec v=radiance[p];
            add(v,sample(small+idx,u,blendY),1.22f);
            add(v,sample(medium+idx,u,blendY),1.17f);
            float r2=dx*dx+dy*dy;
            if(core>0){
                float shine=core*.0037f/(.00038f+r2);
                add(v,tint,shine);add(v,{1,.96f,.88f},shine*shine*.19f);
            }
            if(hole>0){
                float dist=root(r2)-hole;
                float q=.000051f/(dist*dist+.000008f);
                v=v*clip(dist*245.f+.05f,0.f,1.f);
                add(v,tint,q);add(v,{1,.91f,.68f},q*q*.033f);
            }
            float haze=1.f/(1.f+r2*1.9f);
            rgba[p]=0xff000000u|tone(v.x,4+3*haze)|(tone(v.y,6+3*haze)<<8)|(tone(v.z,13+10*haze)<<16);
        }
    }
}
API(render) u32* render(int width,int height,double seconds){
    clearError();
    if(!hasWorld||width<16||height<16||width>MaxSide||height>MaxSide||
       width*height>Pixels||!valid(seconds)||seconds<0||seconds>86400){
        fail("Invalid image size, time or empty world",1);return nullptr;
    }
    if(!evaluateFrame(active,seconds))return nullptr;
    W=width;H=height;BW=(W+3)/4+2;BH=(H+3)/4+2;
    if(BW*BH>LevelSize){fail("Image dimensions exceed bloom storage",1);return nullptr;}
    for(int i=0;i<W*H;++i)radiance[i]={};
    for(int i=0;i<BW*BH;++i)small[i]={};
    for(int i=0;i<256;++i)colors[i]=rgb(camera.palette,i/255.f);
    float ref=normalizedScale(W,H);
    scale=ref*camera.zoom;
    exposure=clip((ref/350.f)*(ref/350.f),.017f,7.f)*clip(camera.zoom,.45f,1.7f)*1.6f;
    background(float(seconds));paintStars(float(seconds));
    int radius=clip(int(ref*.006f+.5f),1,8);
    blur(small,radius);blur(small,radius);
    for(int i=0;i<BW*BH;++i)medium[i]=small[i];
    int big=clip(int(ref*.023f),2,32);
    blur(medium,big);blur(medium,big);
    composite();
    return rgba;
}


// Each scene below is an ordinary user program. None needs a private opcode.
constexpr int SceneCount=6;
struct Example {const char *title,*label,*code;};
constexpr Example examples[SceneCount]={
{"Spiral Galaxy","Galaxy",R"gc(// Wind five arms around a hot core.
view(53, -18, 1.14);
palette(0);
core(0.84);
let arms = 4;
let twist = 7.3;

for i in 61000 {
  let r = 0.025 + pow(rand(), 1.12);
  let a = tau * (i % arms) / arms;
  a = a + twist * sqrt(r + 0.02);
  a = a + normal() * 0.17;
  if (i % 5 == 0) { a = tau * rand(); }

  let x = r * cos(a) + normal() * 0.023;
  let y = r * sin(a) + normal() * 0.023;
  let z = normal() * (0.022 + 0.035*r);
  let c = 0.07 + 0.97*r + normal()*0.12;
  let light = (1.38-r) * (0.065 + rand()*0.54);
  if (i % 57 == 0) { light = rand()*2.8; }
  if (i % 733 == 0) { light = 5+rand()*9; }
  star(x, y, z, c, light);
  orbit(0.078 + 0.029/(r+0.2));
}

// Young stars in small clusters
for j in 95 {
  let r = 0.37 + rand()*0.6;
  let a = tau*(j%arms)/arms;
  a = a + twist*sqrt(r+0.02);
  let h = rand()*0.014 + 0.007;
  for k in 50 {
    let x = r*cos(a) + normal()*h;
    let y = r*sin(a) + normal()*h;
    star(x, y, normal()*h, 0.68, 0.65);
    orbit(0.078 + 0.029/(r+0.2));
  }
}
)gc"},
{"Event Horizon","Eclipse",R"gc(// A luminous ring and a tilted disk
view(73, -13, 1.09);
palette(1);
hole(0.285);
for i in 62000 {
  let r = 0.3 + pow(rand(), 1.68)*0.77;
  let a = rand()*tau;
  let band = sin(162*r + sin(a*3 + r*7));
  let c = 0.16 + (r-0.28)*0.91;
  let b = (1.12-r)*(0.20 + band*0.19);
  if (i%83 == 0) { b = rand()*2; }
  star(r*cos(a), r*sin(a), normal()*0.023, c, b);
  orbit(0.22/(r+0.06));
}

// A halo in the plane of the camera
for j in 17000 {
  let a = rand()*tau;
  let r = 0.292 + 0.19*pow(rand(), 3);
  let y = r*sin(a);
  let light = (0.49-r)*(1.1-sin(a));
  star(r*cos(a), y*0.292, -y*0.956,
       0.13 + (r-0.28)*2, light);
  wave(0.004,0,0.009,1.5,a*4);
}
)gc"},
{"Stellar Bloom","Bloom",R"gc(// A flower made of folded ribbons
view(20, -12, 0.86);
palette(2);
core(0.3);
let petals = 8;
for i in 56000 {
  let u = rand();
  let a = tau * rand();
  let phase = petals*a + 3*u;
  let fold = cos(phase);
  let r = (0.19 + 0.77*u)*(0.74 + 0.29*fold);
  let z = sin(phase)*0.17*u;
  let b = 0.24 + 0.6*pow(u, 6);
  if (i%107 == 0) { b = 3*rand(); }
  star(r*cos(a), r*sin(a), z, u, b);
  orbit(0.11);
  wave(0, 0, 0.16*u, 1.2, phase);
}
)gc"},
{"Quantum Sea","Waves",R"gc(// Two waves crossing a grid
view(60, -9, 0.86);
palette(3);
let n = 210;
for row in n {
  let y = 2*row/n - 1;
  for col in n {
    let x = 2.32*col/n - 1.16;
    let z = 0.102*cos(x*6 + y*3);
    let c = 0.49 + 0.39*x - 0.18*y;
    let b = 0.66;
    if (row%8 == 0) { b = 1.1; }
    star(x, y, z, c, b);
    orbit(0.022);
    wave(0, 0, 0.19, 1.45, 5*y-3*x);
  }
}
)gc"},
{"Double Helix","Helix",R"gc(// Two strands joined by fine bridges
view(0, -27, 1.03);
palette(4);
fn frame(t) {
 for i in 18500 {
  let x = 2*rand()-1;
  let a = x*8.4;
  let r = 0.252 + 0.024*normal();
  let c = 0.18;
  let b = 0.87;
  if (i%2 == 0) { r = -r; c = 0.84; }
  if (i%4 == 0) {
    x = round(x*18)/18;
    a = x*8.4;
    r = rand()*0.5-0.25;
    c = 0.46;
    b = 0.36;
  }
  a = a + 1.05*t;
  star(x+normal()*0.008, r*sin(a),
       r*cos(a), c, b*(1+0.58*cos(a)));
  orbit(0.034);
 }
}
)gc"},
{"Lorenz Attractor","Lorenz",R"gc(// Numerically integrate the Lorenz system
view(16, -8, 1.0);
palette(0);
let x = 0.2;
let y = 0.8;
let z = 0.1;
let dt = 0.004;

for i in 62000 {
  let dx = 10*(y-x);
  let dy = x*(28-z)-y;
  let dz = x*y - (8/3)*z;
  x = x + dt*dx;
  y = y + dt*dy;
  z = z + dt*dz;
  if (i>800) {
    star(x/19, (26-z)/28, y/24,
         0.5+x/36, 0.33);
    orbit(0.065);
    wave(0,0,0.034,1.6,i*0.005);
  }
}
)gc"}
};
API(example) const char* example(int i,int field){
    if(i<0||i>=SceneCount)return "";
    return field==0?examples[i].title:field==1?examples[i].label:examples[i].code;
}
constexpr const char* sampleCode=R"gc(// Edit this program and press Run.
// Every time is independent, even in reverse.
fn frame(t) {
  let n = 5500;
  for i in n {
    let a = i*tau/n;
    let r = 0.6 + 0.2*sin(7*a + 2*t);
    let z = 0.2*cos(5*a - t);
    star(r*cos(a), r*sin(a), z, i/n, 1.2);
    orbit(0.18);
  }
}
view(35, 0, 1);
palette(2);
print(6*7);
)gc";
API(starter) const char* starter(){return sampleCode;}


constexpr const char* language=R"GC(
Each world is a numeric program. The top-level code runs once. If you supply
fn frame(t) { ... } it runs again from the same snapshot for each display
time t in seconds. Its stars are added to the static layer for that frame.
Memory, variables, output and the random stream reset to their post-setup
state on every frame. A function must be declared before its first use.

  let x = 2; x = x*3;
  for i in 10 { print(i); }       // 0 through 9
  while x > 0 { x = x-1; }
  if x == 0 { print(1); } else { print(2); }
  fn square(v) { return v*v; }
  store(3, square(9)); print(load(3));

Arithmetic  + - * / %    Comparison  == != < <= > >=    Logic  ! && ||
Constants   pi tau       Comments    // or #
Math        sin cos tan asin acos atan2(y,x) abs sqrt pow(a,b) log exp
            floor ceil round min(a,b) max(a,b) clamp(x,lo,hi) mix(a,b,u)
Random      rand() gives a uniform value between 0 and 1
            normal() approximates a bell curve using four uniform draws
Coordinates x right, y down, z depth. Start with x and y near -1 to 1.
star(x,y,z,color,light)    color in 0..1, light in 0..250
orbit(rate)                rotate the last star about z in radians per second
wave(dx,dy,dz,rate,phase)  add a sine motion to the last star before rotation
view(tilt,roll,zoom)       set initial camera angles in degrees and zoom
palette(id)                0 cosmic, 1 solar, 2 orchid, 3 tidal, 4 aurora, 5 ice
core(strength)             central glow from 0 to 2
hole(radius)               dark central disk with a bright rim, 0 to 1
print(x)                   append a number to the console and return it

Use view and palette in setup. Apply orbit or wave directly after star in
the same layer. To repeat an effect, use the same seed, camera and time.
Gravity is an artistic radial warp and orbital speed control. These are
visual models, not predictions of real astronomical trajectories.

Resource limits in this build
32 KiB source, 8191 instructions, 512 variable slots per scope group,
256 call levels, 16384 memory cells, 256 printed values, 100000 stars,
24 million instructions during initialization and 5 million per frame.
The browser remembers the most recent 256 pointer events. Time spans
0 to 86400 seconds. Increase the constants in this file to experiment.
)GC";
API(guide) const char* guide(){return language;}
} // namespace cosmos

#if !defined(__wasm__)
namespace cli {
using namespace cosmos;

std::string readFile(const std::string& path, size_t limit){
    std::ifstream f(path,std::ios::binary|std::ios::ate);
    if(!f)throw std::runtime_error("Cannot open "+path);
    auto n=f.tellg();
    if(n<0||size_t(n)>limit)throw std::runtime_error("Input file is too large");
    std::string s(size_t(n),'\0');f.seekg(0);
    if(!f.read(s.data(),n))throw std::runtime_error("Cannot read "+path);
    return s;
}
bool load(const std::string& s,u32 seed=7531){
    if(s.size()>SourceSize||s.find('\0')!=std::string::npos)
        throw std::runtime_error("Provide up to 32768 bytes of plain-text code");
    std::memcpy(input(),s.c_str(),s.size()+1);
    return build(seed);
}
void check(bool result){
    if(!result)throw std::runtime_error("Line "+std::to_string(line())+"  "+message());
}
int sceneId(const std::string& s){
    for(int i=0;i<SceneCount;++i)if(s==std::to_string(i+1))return i;
    throw std::runtime_error("Select a world numbered 1 to 6");
}
double seconds(const std::string& s){
    size_t end=0;double t=std::stod(s,&end);
    if(end!=s.size()||!valid(t)||t<0||t>86400)throw std::runtime_error("Time must be between 0 and 86400 seconds");
    return t;
}
void writePPM(const std::string& path,int w,int h){
    std::ofstream f(path,std::ios::binary);
    if(!f)throw std::runtime_error("Cannot create "+path);
    f<<"P6\n"<<w<<" "<<h<<"\n255\n";
    std::string row(3*w,0);
    for(int y=0;y<h;++y){
        for(int x=0;x<w;++x){
            u32 px=rgba[y*w+x];
            for(int k=0;k<3;++k)row[3*x+k]=char((px>>(8*k))&255);
        }
        f.write(row.data(),row.size());
    }
    if(!f.flush())throw std::runtime_error("Image write failed");
}
std::string base64(const std::string& bytes){
    const char* table="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    u32 accu=0;int bits=0;std::string out;
    for(unsigned char c:bytes){
        accu=(accu<<8)|c;bits+=8;
        while(bits>=6){bits-=6;out+=table[(accu>>bits)&63];}
    }
    if(bits)out+=table[(accu<<(6-bits))&63];
    while(out.size()%4)out+='=';
    return out;
}
const char* page();
void bundle(const std::string& wasmPath,const std::string& dest){
    std::string wasm=readFile(wasmPath,4194304);
    if(wasm.size()<8||wasm.compare(0,4,"\0asm",4))throw std::runtime_error("Expected a WebAssembly module");
    std::string html=page(),needle="__EMBED_MODULE__";
    html.replace(html.find(needle),needle.size(),base64(wasm));
    std::ofstream f(dest,std::ios::binary);
    if(!(f<<html).flush())throw std::runtime_error("Cannot write "+dest);
    std::cout<<"Created "<<dest<<" ("<<html.size()<<" bytes)\n";
}
void list(){
    for(int i=0;i<SceneCount;++i)std::cout<<"  "<<i+1<<"   "<<example(i,0)<<"\n";
}
void help(){
    std::cout<<R"help(GODCODE   /   C++17 particle universe

  --render N image.ppm [seconds]   Render a built-in world at 1600 x 1000
  --source N                       Print a world's editable program
  --run file.gc [image.ppm] [t]    Run a script and optionally render at t
  --eval "print(6*7);"             Evaluate a program from the command line
  --guide                          Show the language reference
  --sector [seed x y]              Show one Endless Universe sector (deterministic)
  --milky-way                      Show the researched Milky Way catalogue
  --solar-system                   Show the researched Solar System catalogue
  --nearest-stars                  Show the nearest stars + known exoplanets
  --nebulae                        Show famous nebulae + clusters of the Milky Way
  --magellanic-clouds              Show the LMC + SMC neighbouring galaxies
  --andromeda                      Show M31, the nearest large galaxy
  --triangulum                     Show M33, third-largest Local Group galaxy
  --local-group                    Show the Local Group as a whole
  --test                           Run the built-in tests
  --tour                           Stream 1024 x 640 RGBA video at 30 fps to stdout
  --bundle app.wasm output.html    Embed the compiled C++ engine offline

)help";
    list();
}
void showSector(u64 seed,long long x,long long y){
    Sector s=generateSector(seed,x,y);
    const char* kinds[]={"spiral","elliptical","irregular"};
    std::cout<<"Sector ("<<x<<", "<<y<<")  seed "<<seed
             <<"  hash "<<std::hex<<s.hash<<std::dec<<"\n";
    std::cout<<s.galaxyCount<<(s.galaxyCount==1?" galaxy, ":" galaxies, ")
             <<s.starCount<<" field stars\n";
    for(int i=0;i<s.galaxyCount;++i){
        const Galaxy& g=s.galaxies[i];
        std::cout<<"  galaxy "<<i+1<<": "<<kinds[g.type]
                 <<" at ("<<std::fixed<<std::setprecision(3)<<g.x<<", "<<g.y<<")"
                 <<" radius "<<g.radius<<" arms "<<g.arms
                 <<" spin "<<(g.spin>0?"+":"-")
                 <<" brightness "<<g.brightness
                 <<" seed "<<std::hex<<g.seed<<std::dec<<"\n";
    }
    std::cout<<"Same seed + coordinates always regenerate this exact sector.\n";
}
void showMilkyWay(){
    std::cout<<"Milky Way — barred spiral, researched catalogue\n"
             <<"  disc ~"<<std::fixed<<std::setprecision(0)<<MilkyWayDiscDiameterLy
             <<" ly across, thin disc ~"<<MilkyWayThinDiscThicknessLy<<" ly thick\n"
             <<"  central bar ~"<<MilkyWayBarLengthLy<<" ly end to end (approximate)\n"
             <<"  Sagittarius A* "<<std::setprecision(3)<<SagittariusAMassSolar/1e6
             <<" million solar masses at the centre\n"
             <<"  Sun "<<std::setprecision(3)<<SunGalactocentricKpc<<" kpc ("
             <<std::setprecision(0)<<sunGalactocentricLy()
             <<" ly) from the centre, in the Orion (Local) arm\n"
             <<"  stars "<<std::setprecision(0)<<MilkyWayStarsLow/1e9<<"-"
             <<MilkyWayStarsHigh/1e9<<" billion, ~"<<MilkyWayGlobularClusters
             <<" known globular clusters in the halo\n"
             <<"  spiral arms by mean Galactocentric radius (Gaia DR3):\n";
    for(int i=0;i<MilkyWayArmCount;++i){
        const SpiralArm& a=milkyWayArm(i);
        std::cout<<"    "<<a.name<<(a.major?"":" (minor)")
                 <<": mean radius "<<std::setprecision(3)<<a.meanRadiusKpc
                 <<" kpc ("<<std::setprecision(0)<<milkyWayArmRadiusLy(i)
                 <<" ly), pitch "<<std::setprecision(2)<<a.pitchDegrees<<" deg"
                 <<(i==SunArmIndex?"  <- Sun":"")<<"\n";
    }
    std::cout<<"  Arm connections are still debated; see docs/MILKY_WAY.md.\n";
}
void showSolarSystem(){
    std::cout<<"Solar System — researched catalogue\n"
             <<"  Sun: G-type star, "<<std::fixed<<std::setprecision(0)<<SunDiameterKm
             <<" km across, surface "<<SunSurfaceKelvin<<" K, "
             <<std::setprecision(2)<<SunMassSharePercent
             <<"% of the system's mass, ~"<<std::setprecision(1)
             <<SunAgeBillionYears<<" billion years old\n"
             <<"  eight planets in real order (1 AU = "
             <<std::setprecision(0)<<KilometresPerAU<<" km):\n";
    for(int i=0;i<PlanetCount;++i){
        const Planet& p=planet(i);
        double years=p.orbitalPeriodDays/365.25;
        std::cout<<"    "<<p.name<<" ("<<p.kind<<"): "
                 <<std::setprecision(3)<<p.semiMajorAU<<" AU, year ";
        if(years<2)std::cout<<std::setprecision(0)<<p.orbitalPeriodDays<<" days";
        else std::cout<<std::setprecision(1)<<years<<" Earth years";
        std::cout<<", "<<std::setprecision(0)<<p.diameterKm<<" km across, day "
                 <<std::setprecision(1)<<absolute(p.rotationHours)<<" h"
                 <<(p.rotationHours<0?" retrograde":"")
                 <<", tilt "<<std::setprecision(1)<<p.axialTiltDegrees<<" deg, "
                 <<p.knownMoons<<(p.knownMoons==1?" moon":" moons");
        if(*p.majorMoons)std::cout<<" ("<<p.majorMoons<<")";
        if(p.rings)std::cout<<", rings";
        std::cout<<"\n";
        if(i==3)std::cout<<"    asteroid belt ~"<<std::setprecision(1)
                         <<AsteroidBeltInnerAU<<"-"<<AsteroidBeltOuterAU
                         <<" AU (dwarf planet Ceres lives here)\n";
    }
    std::cout<<"  Kuiper belt ~"<<std::setprecision(0)<<KuiperBeltInnerAU<<"-"
             <<KuiperBeltOuterAU<<" AU, home of Pluto and most dwarf planets\n"
             <<"  dwarf planets (IAU-recognised five):\n";
    for(int i=0;i<DwarfPlanetCount;++i){
        const DwarfPlanet& d=dwarfPlanet(i);
        std::cout<<"    "<<d.name<<": "<<std::setprecision(2)<<d.semiMajorAU
                 <<" AU, year "<<std::setprecision(1)<<d.orbitalPeriodYears
                 <<" Earth years, ~"<<std::setprecision(0)<<d.diameterKm
                 <<" km across, "<<d.knownMoons
                 <<(d.knownMoons==1?" moon":" moons")<<" — "<<d.note<<"\n";
    }
    std::cout<<"  Moon counts grow as surveys confirm more; see docs/SOLAR_SYSTEM.md.\n";
}

void showNearestStars(){
    std::cout<<"Nearest stars — researched catalogue (present-day distances)\n"
             <<"  every known system out to Ross 128, in real distance order:\n";
    for(int i=0;i<NearbyStarCount;++i){
        const NearbyStar& s=nearbyStar(i);
        std::cout<<"    "<<s.name<<" ("<<s.spectral<<", "<<s.kind<<"): "
                 <<std::fixed<<std::setprecision(2)<<s.distanceLy<<" ly ("
                 <<std::setprecision(2)<<lightYearsToParsecs(s.distanceLy)
                 <<" pc), "<<std::setprecision(3)<<s.massSolar
                 <<" solar masses, ~"<<std::setprecision(0)<<s.temperatureK
                 <<" K, "<<s.confirmedPlanets
                 <<(s.confirmedPlanets==1?" confirmed planet":" confirmed planets")
                 <<" — "<<s.note<<"\n";
    }
    std::cout<<"  At a tenth of light speed, Proxima Centauri is still "
             <<std::setprecision(1)<<yearsAtLightFraction(nearbyStar(ProximaIndex).distanceLy,0.1)
             <<" years away. Most neighbours are dim red dwarfs;\n"
             <<"  Luhman 16 and WISE 0855-0714 are brown dwarfs, Sirius B a white dwarf.\n"
             <<"  known exoplanets around them (minimum masses; zone = habitable zone):\n";
    for(int i=0;i<ExoplanetCount;++i){
        const Exoplanet& e=exoplanet(i);
        std::cout<<"    "<<e.name<<": "<<std::setprecision(3)<<e.semiMajorAU
                 <<" AU from its star, year ";
        if(e.orbitalPeriodDays<730)std::cout<<std::setprecision(2)<<e.orbitalPeriodDays<<" days";
        else std::cout<<std::setprecision(2)<<e.orbitalPeriodDays/365.25<<" Earth years";
        std::cout<<", at least "<<std::setprecision(2)<<e.massEarth<<" Earth masses"
                 <<(e.habitableZone?", in the habitable zone":"")
                 <<(e.confirmed?"":" [DISPUTED]")<<" — "<<e.note<<"\n";
    }
    std::cout<<"  Habitable zone does not mean habitable; see docs/NEAREST_STARS.md.\n";
}


void showNebulae(){
    const char* kinds[]={"emission nebula (star-forming)","planetary nebula",
        "supernova remnant","dark nebula","open cluster","globular cluster"};
    std::cout<<"Famous nebulae and clusters — researched catalogue\n"
             <<"  fourteen named Milky Way objects in real distance order\n"
             <<"  (distances and sizes approximate; see docs/NEBULAE.md):\n";
    for(int i=0;i<NebulaCount;++i){
        const Nebula& n=nebula(i);
        std::cout<<"    "<<n.name<<" ("<<n.catalogue<<", "<<kinds[n.kind]
                 <<", "<<n.constellation<<"): ~"<<std::fixed
                 <<std::setprecision(0)<<n.distanceLy<<" ly away, ~"
                 <<std::setprecision(n.diameterLy<10?1:0)<<n.diameterLy
                 <<" ly across, appears "
                 <<std::setprecision(1)<<angularDiameterArcmin(n.diameterLy,n.distanceLy)
                 <<" arcmin wide ("<<std::setprecision(2)
                 <<fullMoonsAcross(n.diameterLy,n.distanceLy)
                 <<" full Moons)"<<(n.nakedEye?", naked-eye":"")
                 <<" — "<<n.note<<"\n";
    }
    std::cout<<"  Planetary nebulae have nothing to do with planets; the Pillars\n"
             <<"  of Creation are one small part of the Eagle Nebula. The Tarantula\n"
             <<"  Nebula is not here: it belongs to the Large Magellanic Cloud.\n";
}

void showMagellanicClouds(){
    std::cout<<"Magellanic Clouds — neighbouring galaxies, researched catalogue\n"
             <<"  our two famous dwarf-galaxy neighbours, in real distance order\n"
             <<"  (diameter = D25 catalogue size; see docs/MAGELLANIC_CLOUDS.md):\n";
    for(int i=0;i<NeighbourGalaxyCount;++i){
        const NeighbourGalaxy& g=neighbourGalaxy(i);
        double distance=neighbourGalaxyDistanceLy(i);
        std::cout<<"    "<<g.name<<" ("<<g.catalogue<<", "<<g.type
                 <<", "<<g.constellation<<"): ~"<<std::fixed
                 <<std::setprecision(0)<<distance<<" ly away ("
                 <<std::setprecision(2)<<g.distanceKpc<<" kpc), ~"
                 <<std::setprecision(0)<<g.diameterLy
                 <<" ly across, appears "
                 <<std::setprecision(1)
                 <<angularDiameterArcmin(g.diameterLy,distance)/60
                 <<" degrees wide ("<<std::setprecision(0)
                 <<fullMoonsAcross(g.diameterLy,distance)
                 <<" full Moons), ~"<<std::setprecision(1)
                 <<g.stars/1e9<<" billion stars, heavy elements ~"
                 <<std::setprecision(1)<<g.metallicitySolar*100
                 <<"% of the Sun's"<<(g.nakedEye?", naked-eye (southern sky)":"")
                 <<"\n      famous for: "<<g.famousFeature
                 <<"\n      "<<g.note<<"\n";
    }
    std::cout<<"  The Clouds sit "<<std::setprecision(1)
             <<MagellanicAngularSeparationDegrees
             <<" degrees apart on our sky, ~"<<std::setprecision(0)
             <<magellanicSeparationLy()
             <<" ly apart in space, joined by the Magellanic Bridge of gas\n"
             <<"  with the Magellanic Stream trailing behind them. Whether they\n"
             <<"  are old satellites or on first infall is still debated.\n";
}

void showAndromeda(){
    const AndromedaGalaxy& g=andromeda();
    double distance=andromedaDistanceLy();
    std::cout<<"Andromeda Galaxy — nearest large galaxy, researched catalogue\n"
             <<"  "<<g.name<<" ("<<g.catalogue<<", "<<g.type<<", "
             <<g.constellation<<"): ~"<<std::fixed<<std::setprecision(0)
             <<distance<<" ly away ("<<g.distanceKpc<<" kpc), magnitude "
             <<std::setprecision(2)<<g.apparentMagnitude
             <<", naked-eye from a dark sky\n"
             <<"  D25 size ~"<<std::setprecision(0)<<g.d25DiameterLy
             <<" ly across, faint extended disc ~"<<g.extendedDiameterLy
             <<" ly; appears ~"<<std::setprecision(1)
             <<angularDiameterArcmin(g.d25DiameterLy,distance)/60
             <<" degrees wide ("<<std::setprecision(1)
             <<fullMoonsAcross(g.d25DiameterLy,distance)
             <<" full Moons), disc tilted ~"<<std::setprecision(0)
             <<g.inclinationDegrees<<" degrees to our view\n"
             <<"  ~"<<std::setprecision(1)<<g.stars/1e12
             <<" trillion stars, central black hole ~"
             <<std::setprecision(0)<<g.centralBlackHoleSolar/1e6
             <<" million solar masses, "<<g.globularClusters
             <<"+ known globular clusters, "<<g.satelliteGalaxies
             <<"+ known satellite dwarfs\n"
             <<"  approaching the Milky Way at ~"<<g.approachKmPerSecond
             <<" km/s; at that speed alone the gap would take ~"
             <<std::setprecision(1)
             <<andromedaClosingYearsAtCurrentSpeed()/1e9
             <<" billion years to close\n"
             <<"  (gravity speeds the fall, sideways drift may avert it:\n"
             <<"  a merger within 10 billion years is roughly 50/50,\n"
             <<"  not the certainty older headlines claimed)\n"
             <<"  brightest satellites, in apparent-brightness order:\n";
    for(int i=0;i<AndromedaSatelliteCount;++i){
        const AndromedaSatellite& sat=andromedaSatellite(i);
        std::cout<<"    "<<sat.name<<" ("<<sat.type<<"): magnitude "
                 <<std::setprecision(1)<<sat.apparentMagnitude
                 <<", discovered "<<sat.discoveredYear<<" — "
                 <<sat.note<<"\n";
    }
    std::cout<<"  The light arriving tonight left ~2.5 million years ago,\n"
             <<"  before Homo sapiens existed; see docs/ANDROMEDA.md.\n";
}

void showTriangulum(){
    const TriangulumGalaxy& g=triangulum();
    double distance=triangulumDistanceLy();
    std::cout<<"Triangulum Galaxy — third-largest Local Group galaxy, researched catalogue\n"
             <<"  "<<g.name<<" ("<<g.catalogue<<", "<<g.type<<", "
             <<g.constellation<<"): ~"<<std::fixed<<std::setprecision(0)
             <<distance<<" ly away ("<<g.distanceKpc<<" kpc), magnitude "
             <<std::setprecision(2)<<g.apparentMagnitude
             <<", naked-eye only from an exceptional dark sky\n"
             <<"  D25 size ~"<<std::setprecision(0)<<g.d25DiameterLy
             <<" ly across; appears ~"<<std::setprecision(1)
             <<angularDiameterArcmin(g.d25DiameterLy,distance)
             <<" arcminutes wide ("<<std::setprecision(1)
             <<fullMoonsAcross(g.d25DiameterLy,distance)
             <<" full Moons), disc tilted ~"<<std::setprecision(0)
             <<g.inclinationDegrees<<" degrees to our view\n"
             <<"  ~"<<std::setprecision(0)<<g.stars/1e9
             <<" billion stars, total mass ~"<<std::setprecision(0)
             <<g.massSolar/1e9<<" billion solar masses\n"
             <<"  no bar, no classical bulge, and no detected supermassive\n"
             <<"  black hole: any central black hole is <= ~"
             <<std::setprecision(0)<<g.centralBlackHoleUpperLimitSolar
             <<" solar masses (an upper limit, not a detection)\n"
             <<"  radial velocity "<<std::setprecision(0)
             <<g.heliocentricRadialVelocityKmPerSecond
             <<" km/s (approaching); ~"<<std::setprecision(2)
             <<triangulumAndromedaSeparationLy()/1e6
             <<" million ly from Andromeda in space,\n"
             <<"  so it may be M31's satellite or rebounding from it\n"
             <<"  named features:\n";
    for(int i=0;i<TriangulumFeatureCount;++i){
        const TriangulumFeature& f=triangulumFeature(i);
        std::cout<<"    "<<f.name<<" ("<<f.kind<<")";
        if(f.diameterLy>0)std::cout<<", ~"<<std::setprecision(0)
                                  <<f.diameterLy<<" ly across";
        std::cout<<" — "<<f.note<<"\n";
    }
    std::cout<<"  Third-largest in the Local Group, but a distant third\n"
             <<"  behind Andromeda and the Milky Way; see docs/TRIANGULUM.md.\n";
}

void showLocalGroup(){
    const LocalGroup& g=localGroup();
    std::cout<<"Local Group — our galaxy group as a whole, researched catalogue\n"
             <<"  "<<g.knownMembers<<"+ known galaxies within 1 Mpc of the centre"
             <<" (exact census unknown:\n"
             <<"  our own disc hides part of the sky, ultra-faint dwarfs keep"
             <<" being found),\n"
             <<"  but only "<<g.spiralGalaxies<<" spirals -- Andromeda, the Milky Way"
             <<" and Triangulum;\n"
             <<"  nearly everything else is a dwarf orbiting one of the two"
             <<" big galaxies\n"
             <<"  barycentre ~"<<std::fixed<<std::setprecision(0)
             <<localGroupBarycentreDistanceLy()<<" ly from the Milky Way ("
             <<g.barycentreDistanceKpc<<" +/- "
             <<g.barycentreUncertaintyKpc<<" kpc, toward Andromeda),\n"
             <<"  ~"<<localGroupBarycentreToAndromedaKpcApprox()
             <<" kpc from Andromeda -- closer to M31, the heavier of the pair\n"
             <<"  mass ratio Milky Way / Andromeda ~"<<std::setprecision(2)
             <<g.milkyWayToAndromedaMassRatio<<" (Milky Way ~"
             <<std::setprecision(0)<<milkyWayShareOfPairMass()*100
             <<"% of the pair's mass,\n"
             <<"  Andromeda ~"<<andromedaShareOfPairMass()*100
             <<"%); our Galaxy moves toward the barycentre at ~"
             <<std::setprecision(1)
             <<g.milkyWayVelocityToBarycentreKmPerSecond<<" km/s\n"
             <<"  total binding mass ~"<<std::setprecision(2)
             <<g.bindingMassSolar/1e12<<" +/- "
             <<g.bindingMassUncertaintySolar/1e12
             <<" trillion solar masses\n"
             <<"  (other methods give roughly 1.6-2.5 trillion; nearly all of it"
             <<" is dark matter\n"
             <<"  in the two big galaxies' halos)\n"
             <<"  bound diameter ~"<<std::setprecision(1)
             <<localGroupBoundDiameterLy()/1e6
             <<" million ly (twice the ~"<<std::setprecision(2)
             <<g.zeroVelocityRadiusMpc<<" Mpc zero-velocity radius,\n"
             <<"  where group gravity cancels cosmic expansion; the "
             <<g.localSheetMajorAxisMpc<<" Mpc figure sometimes\n"
             <<"  quoted is the "<<g.parentStructure
             <<" potential surface, not the bound group)\n"
             <<"  parent: "<<g.parentStructure<<"; larger context: "
             <<g.largerStructure<<"\n"
             <<"  (the Virgo Cluster is ~"<<std::setprecision(0)
             <<virgoClusterDistanceLy()/1e6
             <<" million ly away and will never be reached)\n"
             <<"  representative members, in distance order from the Milky Way:\n";
    for(int i=0;i<LocalGroupMemberCount;++i){
        const LocalGroupMember& m=localGroupMember(i);
        std::cout<<"    "<<m.name<<" ("<<m.type<<", "<<m.subgroup<<")";
        if(m.distanceKpc>0)std::cout<<": ~"<<std::setprecision(0)
                                     <<localGroupMemberDistanceLy(i)<<" ly away";
        std::cout<<"\n      "<<m.note<<"\n";
    }
    std::cout<<"  Two lobes, three spirals, 130+ dwarfs -- and gravity holds\n"
             <<"  the whole family together against cosmic expansion;\n"
             <<"  see docs/LOCAL_GROUP.md.\n";
}

int selfTest(){
    int count=0;
    auto expect=[&](bool ok,const char* label){
        if(!ok)throw std::runtime_error(std::string("Failed test: ")+label+" "+message());
        ++count;
    };
    auto value=[&](const char* s,double result){
        expect(load(s)&&printed()==1&&absolute(output(0)-result)<1e-7,s);
    };
    value("print(1+2*3-4/2);",5);
    value("fn f(n){if n<=1{return 1;}return n*f(n-1);}print(f(10));",3628800);
    value("let x=0;for i in 30{x=x+i;}print(x);",435);
    value("let a=12;let b=9;while b!=0{let c=a%b;a=b;b=c;}print(a);",3);
    value("print(0 && 1/0 || 1 && 5);",1);
    value("let x=4;fn foo(y){let x=y;return x+1;}print(foo(8)+x);",13);
    value("store(37,2.5e2); print(load(37));",250);
    value("print(cos(pi)+sin(pi/2)+sqrt(9)+pow(2,3));",11);
    value("let s=0;for i in 4{for j in 3{s=s+i+j;}}print(s);",30);
    value("fn f(x){if x==0{return 6;}else{return x+1;}}print(f(0)+f(1));",8);
    value("let a=3;fn k(n){a=a+n;}k(7);print(a);",10);
    value("print(1 || load(99999));",1);
    for(auto s:{"let x=;","if 1 {","print(foo);","break;","fn z(){return z();}z();",
                "print(1/0);","print(log(-2));","load(-1);","store(1.2,1);",
                "orbit(1);","print(1,2);","fn frame(){}","return 2;","while 1 {}",
                "for i in 100001{star(0,0,0,0,1);}","let x=3;let x=4;","fn sin(y){}"}){
        expect(!load(s)&&line()!=0&&*message(),s);
    }
    expect(load("let q=3;fn frame(t){q=q+t;print(q);store(1,load(1)+t);print(load(1));}"),"frame init");
    expect(render(160,103,4)&&output(0)==7&&output(1)==4,"time based execution");
    expect(render(160,103,2)&&output(0)==5&&output(1)==2,"independent timeline");
    expect(load(starter())&&stars()==5500&&output(0)==42,"starter");
    expect(load("fn frame(t){print(1/(2-t));}"),"valid initial frame");
    expect(!render(80,80,2)&&line()==1,"deferred frame error");
    expect(render(80,80,1)&&output(0)==1,"recovery after frame error");
    for(int i=0;i<SceneCount;++i){
        expect(load(example(i,2))&&stars()>5000,"example builds");
        expect(render(253,171,2.125)!=nullptr,"example renders");
        std::string a((const char*)rgba,253*171*4);
        expect(render(253,171,6.25)&&std::memcmp(a.data(),rgba,a.size()),"motion");
        expect(render(253,171,2.125)&&!std::memcmp(a.data(),rgba,a.size()),"rewind");
        pulse(1.9,3,.12,.23);
        expect(render(253,171,2.125)&&std::memcmp(a.data(),rgba,a.size()),"nova");
        expect(!load("this is invalid")&&eventSize()==1,"failed build keeps world");
        clearEvents();
        expect(render(253,171,2.125)&&!std::memcmp(a.data(),rgba,a.size()),"restore after error");
    }
    expect(!render(1,1,0)&&!render(4096,4096,1),"pixel bounds");
    expect(base64("Man")=="TWFu"&&base64("Hi")=="SGk=","base64");
    // Endless Universe EU-1: deterministic sector generator.
    {
        Sector a=generateSector(42,7,-3), b=generateSector(42,7,-3);
        bool same=a.hash==b.hash&&a.galaxyCount==b.galaxyCount&&a.starCount==b.starCount;
        for(int i=0;i<a.galaxyCount;++i)
            same=same&&a.galaxies[i].seed==b.galaxies[i].seed
                     &&a.galaxies[i].x==b.galaxies[i].x&&a.galaxies[i].y==b.galaxies[i].y
                     &&a.galaxies[i].type==b.galaxies[i].type
                     &&a.galaxies[i].radius==b.galaxies[i].radius;
        for(int i=0;i<a.starCount;++i)
            same=same&&a.stars[i].x==b.stars[i].x&&a.stars[i].y==b.stars[i].y;
        expect(same,"sector determinism: same seed+coords, identical sector");
        expect(generateSector(42,8,-3).hash!=a.hash,"neighbouring sector differs");
        expect(generateSector(43,7,-3).hash!=a.hash,"different world seed differs");
        expect(generateSector(42,-1000000,1000000).hash!=a.hash,"far negative sector differs");
        // Bounds and validity across a wide sweep, negatives included.
        bool valid=true; long galaxies=0,stars=0,empty=0,types[3]={0,0,0};
        for(long long y=-50;y<50;++y)for(long long x=-50;x<50;++x){
            Sector s=generateSector(2026,x,y);
            valid=valid&&s.galaxyCount>=0&&s.galaxyCount<=MaxGalaxiesPerSector
                       &&s.starCount>=24&&s.starCount<=MaxFieldStarsPerSector;
            galaxies+=s.galaxyCount; stars+=s.starCount;
            if(!s.galaxyCount)++empty;
            for(int i=0;i<s.galaxyCount;++i){
                const Galaxy& g=s.galaxies[i]; ++types[g.type];
                valid=valid&&g.x>=0&&g.x<1&&g.y>=0&&g.y<1
                           &&g.radius>=0.06f&&g.radius<=0.22f
                           &&g.type>=0&&g.type<=2&&(g.spin==1||g.spin==-1)
                           &&(g.type!=GalaxySpiral||(g.arms>=2&&g.arms<=5))
                           &&(g.type==GalaxySpiral||g.arms==0)
                           &&g.brightness>=0.35f&&g.brightness<=1.0f;
            }
            for(int i=0;i<s.starCount;++i)
                valid=valid&&s.stars[i].x>=0&&s.stars[i].x<1
                           &&s.stars[i].y>=0&&s.stars[i].y<1
                           &&s.stars[i].brightness>0&&s.stars[i].brightness<=1.0f;
        }
        expect(valid,"sector bounds and validity over 10000 sectors");
        double meanGalaxies=galaxies/10000.0, emptyFrac=empty/10000.0;
        expect(meanGalaxies>0.85&&meanGalaxies<1.12,"galaxy density near 0.98/sector");
        expect(emptyFrac>0.28&&emptyFrac<0.42,"empty-sector fraction near 0.35");
        expect(stars/10000.0>52&&stars/10000.0<68,"field-star density near 60/sector");
        expect(types[0]>types[1]&&types[1]>types[2],"morphology order spiral>elliptical>irregular");
        expect(types[0]/double(galaxies)>0.5&&types[0]/double(galaxies)<0.7,
               "spiral share near 60%");
    }

    // Researched Milky Way catalogue: order, proportions, sourced values.
    {
        bool ordered=true, trailing=true;
        for(int i=0;i<MilkyWayArmCount;++i){
            if(i)ordered=ordered&&milkyWayArm(i).meanRadiusKpc>milkyWayArm(i-1).meanRadiusKpc;
            trailing=trailing&&milkyWayArm(i).pitchDegrees<-10&&milkyWayArm(i).pitchDegrees>-15;
        }
        expect(MilkyWayArmCount==5&&ordered,"Milky Way arms ordered by mean radius");
        expect(trailing,"Milky Way arms are trailing, pitch near -12 degrees");
        expect(!milkyWayArm(SunArmIndex).major
               &&milkyWayArm(SunArmIndex-1).major&&milkyWayArm(SunArmIndex+1).major,
               "Orion is the minor local arm between Sagittarius-Carina and Perseus");
        expect(absolute(SunGalactocentricKpc-milkyWayArm(SunArmIndex).meanRadiusKpc)<0.6,
               "Sun sits near the Orion arm mean radius");
        expect(absolute(kiloparsecsToLightYears(1)-3261.563777)<1e-6
               &&sunGalactocentricLy()>26000&&sunGalactocentricLy()<28000,
               "kpc to light-year conversion and Sun distance");
        expect(milkyWayArmRadiusLy(MilkyWayArmCount-1)<MilkyWayDiscDiameterLy/2,
               "outermost traced arm lies inside the disc radius");
        expect(MilkyWayBarLengthLy<MilkyWayDiscDiameterLy
               &&MilkyWayThinDiscThicknessLy<MilkyWayBarLengthLy,
               "Milky Way proportions: thin disc < bar < disc diameter");
        expect(SagittariusAMassSolar>4e6&&SagittariusAMassSolar<4.6e6,
               "Sagittarius A* mass near 4.3 million Suns");
        expect(MilkyWayStarsLow==100e9&&MilkyWayStarsHigh==400e9
               &&MilkyWayGlobularClusters>=150&&MilkyWayGlobularClusters<=170,
               "Milky Way star-count range and globular clusters");
        expect(milkyWayArm(-1).meanRadiusKpc==milkyWayArm(0).meanRadiusKpc
               &&milkyWayArm(99).meanRadiusKpc==milkyWayArm(MilkyWayArmCount-1).meanRadiusKpc,
               "arm lookup clamps out-of-range indices");
    }
    // Researched Solar System catalogue: order, Kepler, sourced values.
    {
        bool ordered=true, kepler=true, giantsRinged=true;
        for(int i=0;i<PlanetCount;++i){
            const Planet& p=planet(i);
            if(i)ordered=ordered&&p.semiMajorAU>planet(i-1).semiMajorAU
                                &&p.orbitalPeriodDays>planet(i-1).orbitalPeriodDays;
            double years=p.orbitalPeriodDays/365.25;
            double ratio=years/keplerPeriodYears(p.semiMajorAU);
            kepler=kepler&&ratio>0.98&&ratio<1.02; // Kepler's third law, T^2 ~ a^3
            if(i>=4)giantsRinged=giantsRinged&&p.rings;
            else giantsRinged=giantsRinged&&!p.rings;
        }
        expect(PlanetCount==8&&ordered,"eight planets ordered by distance and year length");
        expect(kepler,"every planet obeys Kepler's third law within 2%");
        expect(planet(EarthIndex).semiMajorAU==1.0
               &&absolute(astronomicalUnitsToKm(1)-149597870.7)<1e-6
               &&absolute(keplerPeriodYears(1)-1)<1e-12,
               "Earth defines 1 AU and the one-year Kepler anchor");
        expect(planet(4).diameterKm>planet(5).diameterKm
               &&planet(0).diameterKm<planet(3).diameterKm
               &&SunDiameterKm>100*planet(EarthIndex).diameterKm,
               "Jupiter largest planet, Mercury smallest, Sun over 100 Earths wide");
        expect(planet(1).rotationHours<0&&planet(6).rotationHours<0
               &&planet(6).axialTiltDegrees>90&&planet(1).axialTiltDegrees>90,
               "Venus and Uranus spin retrograde; Uranus rolls on its side");
        expect(planet(0).knownMoons==0&&planet(1).knownMoons==0
               &&planet(2).knownMoons==1&&planet(3).knownMoons==2
               &&planet(5).knownMoons>planet(4).knownMoons
               &&planet(4).knownMoons>planet(6).knownMoons
               &&planet(6).knownMoons>planet(7).knownMoons,
               "moon counts: none for Mercury/Venus, Saturn leads the giants");
        expect(giantsRinged,"all four giant planets have rings, terrestrials do not");
        bool dwarfOrder=true;
        for(int i=1;i<DwarfPlanetCount;++i)
            dwarfOrder=dwarfOrder&&dwarfPlanet(i).semiMajorAU>dwarfPlanet(i-1).semiMajorAU;
        expect(DwarfPlanetCount==5&&dwarfOrder
               &&dwarfPlanet(1).semiMajorAU>planet(7).semiMajorAU
               &&dwarfPlanet(0).semiMajorAU>AsteroidBeltInnerAU
               &&dwarfPlanet(0).semiMajorAU<AsteroidBeltOuterAU,
               "five dwarf planets ordered; Pluto beyond Neptune, Ceres in the belt");
        expect(AsteroidBeltInnerAU>planet(3).semiMajorAU
               &&AsteroidBeltOuterAU<planet(4).semiMajorAU
               &&absolute(KuiperBeltInnerAU-planet(7).semiMajorAU)<1
               &&KuiperBeltOuterAU>dwarfPlanet(1).semiMajorAU,
               "asteroid belt between Mars and Jupiter; Kuiper belt starts at Neptune");
        expect(SunMassSharePercent>99.8&&SunMassSharePercent<99.9
               &&SunSurfaceKelvin>5700&&SunSurfaceKelvin<5850
               &&SunAgeBillionYears>4.5&&SunAgeBillionYears<4.7,
               "Sun holds 99.86% of the mass at 5778 K, ~4.6 billion years old");
        expect(planet(-1).semiMajorAU==planet(0).semiMajorAU
               &&planet(99).semiMajorAU==planet(PlanetCount-1).semiMajorAU
               &&dwarfPlanet(99).semiMajorAU==dwarfPlanet(DwarfPlanetCount-1).semiMajorAU,
               "planet and dwarf-planet lookups clamp out-of-range indices");
        expect(absolute(keplerPeriodYears(planet(7).semiMajorAU)-164.8)<3
               &&keplerPeriodYears(0)==0,
               "Kepler predicts Neptune's ~165-year orbit");
    }

    // Researched nearest-stars + exoplanets catalogue.
    {
        bool ordered=true; int redDwarfs=0, notMainSequence=0, knownPlanets=0;
        for(int i=0;i<NearbyStarCount;++i){
            const NearbyStar& s=nearbyStar(i);
            if(i)ordered=ordered&&s.distanceLy>=nearbyStar(i-1).distanceLy;
            if(s.spectral[0]=='M')++redDwarfs;
            if(!s.mainSequence)++notMainSequence;
            knownPlanets+=s.confirmedPlanets;
        }
        expect(NearbyStarCount==16&&ordered
               &&nearbyStar(ProximaIndex).distanceLy>4.2
               &&nearbyStar(ProximaIndex).distanceLy<4.3
               &&nearbyStar(NearbyStarCount-1).distanceLy<11.1,
               "16 nearest systems in distance order, Proxima first at 4.25 ly");
        expect(redDwarfs>=8&&notMainSequence==3,
               "most neighbours are red dwarfs; 2 brown dwarfs + 1 white dwarf flagged");
        expect(absolute(nearbyStar(1).massSolar-1.10)<0.05
               &&absolute(nearbyStar(1).temperatureK-SunSurfaceKelvin)<300
               &&nearbyStar(9).temperatureK>20000&&nearbyStar(9).massSolar>0.9,
               "Alpha Centauri A is Sun-like; Sirius B is a hot, Sun-heavy white dwarf");
        expect(knownPlanets>=12&&nearbyStar(3).confirmedPlanets==4
               &&nearbyStar(ProximaIndex).confirmedPlanets==2,
               "Barnard's Star has 4 confirmed planets, Proxima 2 (c disputed)");
        expect(absolute(lightYearsToParsecs(3.261563777)-1)<1e-9
               &&absolute(yearsAtLightFraction(4.2465,0.1)-42.465)<1e-9
               &&yearsAtLightFraction(4.2465,0)==0,
               "parsec conversion and 0.1c cruise time to Proxima (~42 years)");
        bool kepler=true, hostOrdered=true; int zone=0, disputed=0;
        for(int i=0;i<ExoplanetCount;++i){
            const Exoplanet& e=exoplanet(i);
            double ratio=(e.orbitalPeriodDays/365.25)
                        /keplerPeriodYearsAround(e.semiMajorAU,e.hostMassSolar);
            kepler=kepler&&ratio>0.97&&ratio<1.03;
            if(i)hostOrdered=hostOrdered&&e.hostDistanceLy>=exoplanet(i-1).hostDistanceLy;
            if(e.habitableZone)++zone;
            if(!e.confirmed)++disputed;
        }
        expect(ExoplanetCount==12&&kepler,
               "every exoplanet year obeys Kepler T^2 ~ a^3/M_star within 3%");
        expect(hostOrdered&&exoplanet(0).hostDistanceLy==nearbyStar(ProximaIndex).distanceLy,
               "exoplanets ordered by host distance, nearest around Proxima");
        expect(zone==3&&exoplanet(1).habitableZone&&exoplanet(10).habitableZone
               &&exoplanet(11).habitableZone,
               "three habitable-zone worlds: Proxima b, Ross 128 b, TRAPPIST-1 e");
        expect(disputed==1&&!exoplanet(2).confirmed,
               "exactly one disputed candidate: Proxima c, never counted as known");
        bool barnard=true;
        for(int i=3;i<=6;++i)
            barnard=barnard&&exoplanet(i).massEarth<1
                   &&exoplanet(i).orbitalPeriodDays<7&&!exoplanet(i).habitableZone;
        expect(barnard,"Barnard's four are sub-Earth, under a week, none in the zone");
        expect(exoplanet(9).massEarth>250&&exoplanet(1).massEarth>1
               &&exoplanet(1).massEarth<1.2&&exoplanet(0).massEarth<0.3,
               "Epsilon Eridani b is Jupiter-mass; Proxima b ~Earth, d sub-Earth");
        expect(nearbyStar(-1).distanceLy==nearbyStar(0).distanceLy
               &&nearbyStar(99).distanceLy==nearbyStar(NearbyStarCount-1).distanceLy
               &&exoplanet(99).semiMajorAU==exoplanet(ExoplanetCount-1).semiMajorAU
               &&keplerPeriodYearsAround(1,1)==keplerPeriodYears(1)
               &&keplerPeriodYearsAround(1,0)==0,
               "nearest-star lookups clamp; Kepler-around reduces to the Sun case");
    }

    // Researched famous-nebulae + clusters catalogue.
    {
        bool ordered=true; int emission=0,planetary=0,remnants=0,globular=0,
            naked=0; double widestMoons=0; int widest=-1;
        for(int i=0;i<NebulaCount;++i){
            const Nebula& n=nebula(i);
            if(i)ordered=ordered&&n.distanceLy>nebula(i-1).distanceLy;
            if(n.kind==EmissionNebula)++emission;
            if(n.kind==PlanetaryNebula)++planetary;
            if(n.kind==SupernovaRemnant)++remnants;
            if(n.kind==GlobularCluster)++globular;
            if(n.nakedEye)++naked;
            double moons=fullMoonsAcross(n.diameterLy,n.distanceLy);
            if(moons>widestMoons){widestMoons=moons;widest=i;}
        }
        expect(NebulaCount==14&&ordered
               &&nebula(PleiadesIndex).distanceLy==444
               &&nebula(NebulaCount-1).distanceLy>20000,
               "14 nebulae/clusters in distance order, Pleiades first at 444 ly");
        expect(emission==5&&planetary==2&&remnants==2&&globular==3,
               "5 emission, 2 planetary, 2 supernova remnants, 3 globular clusters");
        expect(nebula(OrionIndex).diameterLy==24&&nebula(OrionIndex).nakedEye
               &&nebula(EagleIndex).diameterLy>50,
               "Orion is 24 ly and naked-eye; Eagle cloud dwarfs its Pillars");
        expect(nebula(CarinaIndex).diameterLy==300
               &&nebula(CarinaIndex).diameterLy>10*nebula(OrionIndex).diameterLy,
               "Carina at ~300 ly is more than ten Orion Nebulae across");
        expect(nebula(OmegaCentauriIndex).kind==GlobularCluster
               &&nebula(OmegaCentauriIndex).diameterLy>nebula(11).diameterLy
               &&nebula(OmegaCentauriIndex).diameterLy>nebula(13).diameterLy,
               "Omega Centauri is the largest globular cluster in the catalogue");
        expect(absolute(angularDiameterArcmin(24,1344)-61)<3
               &&absolute(angularDiameterArcmin(110,4100)-92)<4,
               "apparent sizes match the sky: Orion ~61, Lagoon ~92 arcminutes");
        expect(widest==5&&widestMoons>5&&widestMoons<7,
               "the Veil spans ~6 full Moons, widest apparent object here");
        expect(angularDiameterArcmin(130,2400)>3*angularDiameterArcmin(24,1344)
               &&angularDiameterArcmin(1.3,2300)<3,
               "Veil looks 3x wider than Orion; the Ring is a tiny 2 arcminutes");
        expect(fullMoonsAcross(17,444)>4&&fullMoonsAcross(17,444)<4.5,
               "Pleiades span about four full Moons in our sky");
        expect(nebula(CrabIndex).kind==SupernovaRemnant
               &&nebula(CrabIndex).distanceLy==6500
               &&nebula(3).kind==DarkNebula,
               "Crab is the 1054 supernova remnant; Horsehead is dark, not glowing");
        expect(naked>=6&&!nebula(4).nakedEye&&!nebula(3).nakedEye,
               "at least six are naked-eye; Ring and Horsehead need a telescope");
        expect(nebula(-1).distanceLy==nebula(0).distanceLy
               &&nebula(99).distanceLy==nebula(NebulaCount-1).distanceLy
               &&angularDiameterArcmin(10,0)==0&&angularDiameterArcmin(0,100)==0
               &&fullMoonsAcross(31,3438)>0.99&&fullMoonsAcross(31,3438)<1.01,
               "nebula lookups clamp; angular helpers guard bad input, Moon scale sane");
    }

    // Researched Magellanic Clouds (neighbouring galaxies) catalogue.
    {
        const NeighbourGalaxy& lmc=neighbourGalaxy(LargeMagellanicIndex);
        const NeighbourGalaxy& smc=neighbourGalaxy(SmallMagellanicIndex);
        expect(NeighbourGalaxyCount==2
               &&neighbourGalaxyDistanceLy(0)<neighbourGalaxyDistanceLy(1)
               &&absolute(neighbourGalaxyDistanceLy(0)-161700)<500
               &&absolute(neighbourGalaxyDistanceLy(1)-203700)<500,
               "LMC then SMC in distance order, ~161,700 and ~203,700 ly");
        expect(same(lmc.catalogue,"ESO 56-115")&&same(smc.catalogue,"NGC 292")
               &&same(lmc.constellation,"Dorado")
               &&same(smc.constellation,"Tucana"),
               "LMC in Dorado, SMC is NGC 292 in Tucana");
        expect(lmc.diameterLy>1.6*smc.diameterLy
               &&lmc.diameterLy<MilkyWayDiscDiameterLy/2
               &&lmc.diameterLy>MilkyWayDiscDiameterLy/4,
               "LMC D25 size beats the SMC's and is about a third of the Milky Way");
        expect(lmc.stellarMassSolar>5*smc.stellarMassSolar
               &&lmc.stars>5*smc.stars&&smc.stars>=1e9,
               "LMC outweighs and outnumbers the SMC several times over");
        expect(lmc.metallicitySolar<1&&smc.metallicitySolar<lmc.metallicitySolar
               &&absolute(smc.metallicitySolar-0.2)<0.05,
               "both Clouds are metal-poor; the SMC is about a fifth solar");
        expect(absolute(angularDiameterArcmin(lmc.diameterLy,
                        neighbourGalaxyDistanceLy(0))/60-11.4)<0.5
               &&absolute(angularDiameterArcmin(smc.diameterLy,
                        neighbourGalaxyDistanceLy(1))/60-5.3)<0.5,
               "apparent sizes match the sky: LMC ~11, SMC ~5 degrees wide");
        expect(fullMoonsAcross(lmc.diameterLy,neighbourGalaxyDistanceLy(0))>20
               &&fullMoonsAcross(smc.diameterLy,neighbourGalaxyDistanceLy(1))>9,
               "each Cloud spans many full Moons, not a point of light");
        expect(magellanicSeparationLy()>70000&&magellanicSeparationLy()<85000
               &&magellanicSeparationLy()
                   >neighbourGalaxyDistanceLy(1)-neighbourGalaxyDistanceLy(0),
               "Clouds are ~77,700 ly apart in space, more than the distance gap");
        expect(absolute(separationLy(100,150,0)-50)<1e-9
               &&absolute(separationLy(100,150,180)-250)<1e-9
               &&separationLy(0,150,20)==0&&separationLy(100,150,181)==0,
               "separation helper: aligned cases exact, bad input guarded");
        expect(absolute(kiloparsecsToLightYears(lmc.distanceKpc)
                        /neighbourGalaxyDistanceLy(0)-1)<0.01
               &&lmc.distanceKpc>49&&lmc.distanceKpc<50
               &&smc.distanceKpc>62&&smc.distanceKpc<63,
               "eclipsing-binary distances: LMC 49.59 kpc, SMC 62.44 kpc");
        expect(lmc.nakedEye&&smc.nakedEye
               &&lmc.diameterLy>0&&smc.diameterLy>0
               &&*lmc.famousFeature&&*smc.famousFeature,
               "both Clouds are naked-eye southern galaxies with named features");
        expect(neighbourGalaxy(-1).distanceKpc==lmc.distanceKpc
               &&neighbourGalaxy(99).distanceKpc==smc.distanceKpc,
               "neighbour-galaxy lookups clamp to the catalogue ends");
    }

    // Researched Andromeda Galaxy (M31) catalogue.
    {
        const AndromedaGalaxy& m31=andromeda();
        expect(absolute(andromedaDistanceLy()-2537000)<10000
               &&m31.distanceKpc>750&&m31.distanceKpc<800
               &&andromedaDistanceLy()>10*neighbourGalaxyDistanceLy(0),
               "M31 is ~778 kpc / ~2.54 million ly away, far beyond the Clouds");
        expect(same(m31.catalogue,"M31 / NGC 224")
               &&same(m31.constellation,"Andromeda")&&m31.nakedEye
               &&m31.apparentMagnitude>3&&m31.apparentMagnitude<4,
               "M31 / NGC 224 in Andromeda, naked-eye at magnitude ~3.4");
        expect(m31.d25DiameterLy>MilkyWayDiscDiameterLy
               &&m31.extendedDiameterLy>2*MilkyWayDiscDiameterLy
               &&m31.extendedDiameterLy>m31.d25DiameterLy,
               "M31 out-sizes the Milky Way by D25 and extended-disc measures");
        expect(m31.stars>=1e12&&m31.stars>MilkyWayStarsHigh
               &&m31.globularClusters>2*MilkyWayGlobularClusters,
               "about a trillion stars and 460+ globular clusters");
        expect(m31.centralBlackHoleSolar>20*SagittariusAMassSolar
               &&m31.centralBlackHoleSolar<40*SagittariusAMassSolar,
               "central black hole ~120 million suns, ~25-30x Sagittarius A*");
        expect(absolute(angularDiameterArcmin(m31.d25DiameterLy,
                        andromedaDistanceLy())/60-3.4)<0.4
               &&fullMoonsAcross(m31.d25DiameterLy,andromedaDistanceLy())>5,
               "apparent size matches the sky: ~3 degrees, 6+ full Moons");
        expect(m31.inclinationDegrees>70&&m31.inclinationDegrees<85
               &&m31.satelliteGalaxies>=35,
               "disc tilted ~77 degrees; at least 35 known satellite dwarfs");
        expect(m31.approachKmPerSecond>90&&m31.approachKmPerSecond<130
               &&andromedaClosingYearsAtCurrentSpeed()>6e9
               &&andromedaClosingYearsAtCurrentSpeed()<7.5e9,
               "approaching at ~110 km/s; constant-speed closing ~6.9 billion years");
        expect(absolute(yearsToCloseAtSpeed(100,299792.458)-100)<1e-9
               &&yearsToCloseAtSpeed(0,110)==0
               &&yearsToCloseAtSpeed(100,0)==0
               &&yearsToCloseAtSpeed(100,-5)==0,
               "closing-time helper: light-speed case exact, bad input guarded");
        expect(AndromedaSatelliteCount==4
               &&same(andromedaSatellite(0).name,"M32")
               &&same(andromedaSatellite(1).name,"M110 (NGC 205)"),
               "brightest satellites are M32 then M110");
        bool brightnessOrder=true;
        for(int i=1;i<AndromedaSatelliteCount;++i)
            brightnessOrder=brightnessOrder
                &&andromedaSatellite(i).apparentMagnitude
                  >andromedaSatellite(i-1).apparentMagnitude
                &&andromedaSatellite(i).discoveredYear
                  >andromedaSatellite(i-1).discoveredYear;
        expect(brightnessOrder
               &&andromedaSatellite(0).discoveredYear==1749,
               "satellites in brightness order, M32 found first in 1749");
        expect(same(andromedaSatellite(-1).name,"M32")
               &&same(andromedaSatellite(99).name,"NGC 147"),
               "satellite lookups clamp to the catalogue ends");
    }

    // Researched Triangulum Galaxy (M33) catalogue.
    {
        const TriangulumGalaxy& m33=triangulum();
        expect(absolute(triangulumDistanceLy()-2740000)<20000
               &&m33.distanceKpc>800&&m33.distanceKpc<900
               &&triangulumDistanceLy()>andromedaDistanceLy(),
               "M33 adopted ~840 kpc / ~2.74 million ly, beyond Andromeda");
        expect(same(m33.catalogue,"M33 / NGC 598")
               &&same(m33.constellation,"Triangulum")&&m33.nakedEye
               &&m33.apparentMagnitude>5.5&&m33.apparentMagnitude<6,
               "M33 / NGC 598 in Triangulum, hard naked-eye at magnitude ~5.7");
        expect(m33.d25DiameterLy>50000&&m33.d25DiameterLy<MilkyWayDiscDiameterLy
               &&m33.d25DiameterLy<andromeda().d25DiameterLy/2,
               "D25 ~61,100 ly: ~60% of the Milky Way, under half of M31");
        expect(m33.stars>=3e10&&m33.stars<=5e10
               &&m33.stars<MilkyWayStarsLow&&m33.stars<andromeda().stars/10,
               "only ~40 billion stars, a distant third in the Local Group");
        expect(!m33.hasBar&&!m33.hasClassicalBulge
               &&m33.centralBlackHoleUpperLimitSolar>0
               &&m33.centralBlackHoleUpperLimitSolar<SagittariusAMassSolar/1000,
               "pure disc: no bar, no bulge, central black hole <= ~1,500 suns");
        expect(absolute(angularDiameterArcmin(m33.d25DiameterLy,
                        triangulumDistanceLy())-70.8)<8
               &&fullMoonsAcross(m33.d25DiameterLy,triangulumDistanceLy())>2,
               "apparent size matches the sky: ~71 arcminutes, 2+ full Moons");
        expect(m33.inclinationDegrees>45&&m33.inclinationDegrees<65
               &&m33.inclinationDegrees<andromeda().inclinationDegrees,
               "disc tilted ~54 degrees, more face-on than Andromeda");
        expect(m33.heliocentricRadialVelocityKmPerSecond<-150
               &&m33.heliocentricRadialVelocityKmPerSecond>-210,
               "approaching at ~179 km/s heliocentric radial velocity");
        expect(triangulumAndromedaSeparationLy()>600000
               &&triangulumAndromedaSeparationLy()<950000
               &&triangulumAndromedaSeparationLy()<andromedaDistanceLy()/2,
               "true M31-M33 separation ~0.75 million ly from sky angle");
        expect(m33.massSolar>1e10&&m33.massSolar<1e11
               &&m33.massSolar>m33.stars,
               "total mass ~5e10 solar, above the star count alone");
        expect(TriangulumFeatureCount==4
               &&same(triangulumFeature(0).name,"NGC 604")
               &&triangulumFeature(0).diameterLy>1000
               &&*triangulumFeature(1).note&&*triangulumFeature(2).note
               &&*triangulumFeature(3).note,
               "NGC 604 first: giant H II region ~1,500 ly across");
        expect(same(triangulumFeature(-1).name,"NGC 604")
               &&same(triangulumFeature(99).name,"Pisces VII (Triangulum III)"),
               "feature lookups clamp to the catalogue ends");
    }

    // Researched Local Group catalogue (the group as a whole).
    {
        const LocalGroup& lg=localGroup();
        expect(lg.knownMembers>=134&&!lg.exactMemberCountKnown
               &&lg.spiralGalaxies==3,
               "134+ known members (lower bound), only three spirals");
        expect(absolute(localGroupBarycentreDistanceLy()-1458000)<10000
               &&lg.barycentreDistanceKpc>400
               &&lg.barycentreDistanceKpc<500
               &&lg.barycentreUncertaintyKpc>0,
               "barycentre ~447 +/- 26 kpc / ~1.46 million ly from us");
        expect(localGroupBarycentreToAndromedaKpcApprox()>250
               &&localGroupBarycentreToAndromedaKpcApprox()
                 <lg.barycentreDistanceKpc,
               "barycentre closer to Andromeda than to the Milky Way");
        expect(lg.bindingMassSolar>2e12&&lg.bindingMassSolar<3e12
               &&lg.bindingMassUncertaintySolar>0
               &&lg.bindingMassSolar>40*triangulum().massSolar,
               "binding mass ~2.47 trillion suns, dwarfing Triangulum");
        expect(absolute(localGroupBoundDiameterLy()/1e6-6.3)<0.4
               &&lg.zeroVelocityRadiusMpc>0.8
               &&lg.zeroVelocityRadiusMpc<1.2,
               "bound diameter ~6.3 million ly from zero-velocity radius");
        expect(lg.localSheetMajorAxisMpc>2*lg.zeroVelocityRadiusMpc*2,
               "Local Sheet surface (5.11 Mpc) is not the bound diameter");
        expect(lg.milkyWayToAndromedaMassRatio>0.5
               &&lg.milkyWayToAndromedaMassRatio<1
               &&milkyWayShareOfPairMass()>0.35
               &&milkyWayShareOfPairMass()<0.5
               &&absolute(milkyWayShareOfPairMass()
                          +andromedaShareOfPairMass()-1)<1e-12,
               "mass ratio ~0.74: Milky Way ~43% of the pair, shares sum to 1");
        expect(lg.milkyWayVelocityToBarycentreKmPerSecond>40
               &&lg.milkyWayVelocityToBarycentreKmPerSecond<90,
               "Milky Way moves toward the barycentre at ~62.6 km/s");
        expect(same(lg.parentStructure,"Local Sheet")
               &&virgoClusterDistanceLy()>8*localGroupBoundDiameterLy(),
               "parent Local Sheet; Virgo Cluster far outside the group");
        bool distanceOrder=true;
        for(int i=1;i<LocalGroupMemberCount;++i)
            distanceOrder=distanceOrder
                &&localGroupMember(i).distanceKpc
                  >localGroupMember(i-1).distanceKpc;
        expect(distanceOrder&&LocalGroupMemberCount==7
               &&same(localGroupMember(0).name,"Milky Way")
               &&localGroupMember(0).distanceKpc==0,
               "representative members in distance order, home first");
        expect(localGroupMember(1).distanceKpc
                 ==neighbourGalaxy(0).distanceKpc
               &&localGroupMember(2).distanceKpc
                 ==neighbourGalaxy(1).distanceKpc
               &&localGroupMember(5).distanceKpc==andromeda().distanceKpc
               &&localGroupMember(6).distanceKpc==triangulum().distanceKpc,
               "member distances match the Clouds/M31/M33 catalogues");
        expect(same(localGroupMember(-1).name,"Milky Way")
               &&same(localGroupMember(99).name,"Triangulum Galaxy (M33)")
               &&*localGroupMember(3).note&&*localGroupMember(4).note,
               "member lookups clamp; field dwarfs carry their notes");
    }
    std::cout<<"PASS  "<<count<<" checks across compiler, VM, time, renderer, endless sectors and the researched Milky Way, Solar System, nearest-stars, nebulae, Magellanic Clouds, Andromeda, Triangulum and Local Group catalogues\n";
    return 0;
}
// Optional 18-second tour. Pipe stdout to a video encoder on Linux or macOS.
// ./godcode --tour | ffmpeg -f rawvideo -pix_fmt rgba -s 1024x640 -r 30 -i - -pix_fmt yuv420p -c:v libx264 -crf 18 Godcode.mp4
int tour(){
    constexpr int width=1024,height=640,span=90,fade=13;
    static u32 tail[fade][width*height];
    static u8 out[width*height*4];
    // The last transition loops smoothly back into the first world.
    for(int k=0;k<=SceneCount;++k){
        const int order[]={0,1,2,3,4,5,0};int i=order[k];
        check(load(example(i,2)));
        Style origin=camera;
        for(int j=(k?0:fade);j<(k==SceneCount?fade:span+fade);++j){
            double u=double(j)/(span+fade),a=2*u-1,dt=double(j)/30.;
            double tilt=origin.tilt,roll=origin.roll,zoom=origin.zoom,az=0,time=dt;
            switch(i){
                case 0:tilt+=12*a;az=9*a;zoom*=1-.11*a;time+=1.3;break;
                case 1:roll+=12*a;zoom*=1.06+.16*a;time*=1.6;break;
                case 2:tilt+=22*a;roll+=10*a;zoom*=.9+.05*a;time*=1.3;break;
                case 3:tilt+=10*a;az=12*a;time*=1.15;break;
                case 4:roll+=12*a;zoom*=.95-.09*a;time*=1.32;break;
                case 5:tilt+=12*a;roll+=9*a;zoom*=.90-.04*a;time*=1.4;break;
            }
            setView(tilt,roll,zoom,origin.palette,az);
            check(render(width,height,time)!=nullptr);
            if(j>=span){std::memcpy(tail[j-span],rgba,sizeof tail[0]);continue;}
            double x=double(j+1)/(fade+1);
            unsigned mix=j<fade?unsigned(256*x*x*(3-2*x)):256;
            for(int p=0;p<width*height;++p){
                u32 b=rgba[p],old=j<fade?tail[j][p]:0;
                for(int q=0;q<3;++q){
                    unsigned v=(b>>(q*8))&255,prev=(old>>(q*8))&255;
                    out[4*p+q]=u8((v*mix+prev*(256-mix)+128)>>8);
                }
                out[4*p+3]=255;
            }
            if(!std::cout.write(reinterpret_cast<const char*>(out),sizeof out))
                throw std::runtime_error("Video stream closed");
        }
    }
    return 0;
}

int start(int argc,char** argv){
    std::string cmd=argc>1?argv[1]:"--help";
    if(cmd=="--help"||cmd=="-h"){help();return 0;}
    if(cmd=="--tour"&&argc==2)return tour();
    if(cmd=="--list"){list();return 0;}
    if(cmd=="--guide"){std::cout<<language;return 0;}
    if(cmd=="--test")return selfTest();
    if(cmd=="--milky-way"&&argc==2){showMilkyWay();return 0;}
    if(cmd=="--solar-system"&&argc==2){showSolarSystem();return 0;}
    if((cmd=="--nearest-stars"||cmd=="--nearby-stars")&&argc==2){showNearestStars();return 0;}
    if((cmd=="--nebulae"||cmd=="--nebula")&&argc==2){showNebulae();return 0;}
    if((cmd=="--magellanic-clouds"||cmd=="--neighbour-galaxies"
        ||cmd=="--neighbor-galaxies")&&argc==2){showMagellanicClouds();return 0;}
    if((cmd=="--andromeda"||cmd=="--m31")&&argc==2){showAndromeda();return 0;}
    if((cmd=="--triangulum"||cmd=="--m33")&&argc==2){showTriangulum();return 0;}
    if((cmd=="--local-group"||cmd=="--localgroup")&&argc==2){showLocalGroup();return 0;}
    if(cmd=="--sector"){
        if(argc==2){showSector(42,0,0);return 0;}
        if(argc==5){
            size_t e1=0,e2=0,e3=0;
            u64 seed=std::stoull(argv[2],&e1);
            long long x=std::stoll(argv[3],&e2),y=std::stoll(argv[4],&e3);
            if(e1!=std::string(argv[2]).size()||e2!=std::string(argv[3]).size()
               ||e3!=std::string(argv[4]).size())
                throw std::runtime_error("Usage: --sector [seed x y]");
            showSector(seed,x,y);return 0;
        }
        throw std::runtime_error("Usage: --sector [seed x y]");
    }
    if(cmd=="--bundle"&&argc==4){bundle(argv[2],argv[3]);return 0;}
    if(cmd=="--source"&&argc==3){std::cout<<example(sceneId(argv[2]),2);return 0;}
    bool isRender=cmd=="--render"&&(argc==4||argc==5);
    bool isRun=cmd=="--run"&&argc>=3&&argc<=5;
    if(isRender||isRun||(cmd=="--eval"&&argc==3)){
        if(isRender)check(load(example(sceneId(argv[2]),2)));
        else if(isRun)check(load(readFile(argv[2],SourceSize)));
        else check(load(argv[2]));
        if(argc>=4){
            check(render(1600,1000,argc==5?seconds(argv[4]):0)!=nullptr);
            writePPM(argv[3],1600,1000);
            std::cout<<"Rendered "<<stars()<<" particles to "<<argv[3]<<"\n";
        }
        std::cout<<std::setprecision(15);
        for(int i=0;i<printed();++i)std::cout<<output(i)<<"\n";
        if(argc==3&&!printed())std::cout<<stars()<<" particles\n";
        return 0;
    }
    help();return 1;
}
} // namespace cli
int main(int argc,char** argv){
    try{return cli::start(argc,argv);}
    catch(const std::exception& e){std::cerr<<"Godcode  "<<e.what()<<"\n";return 1;}
}


// The page is embedded here to keep the entire project in one source file.
const char* cli::page(){return R"LAB(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="theme-color" content="#0d0e15">
<title>GODCODE · Universe Studio</title>
<style>
:root{color-scheme:dark;--bg:#090a11;--panel:#101119;--line:#272933;--bright:#f4f3fc;--soft:#a0a3b4;--light:#c7c9d7;--purple:#baa4ff;--mono:ui-monospace,'SFMono-Regular',Consolas,'Liberation Mono',monospace;--font:Inter,-apple-system,BlinkMacSystemFont,'Segoe UI',Arial,sans-serif}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--bright);font:14px var(--font);-webkit-font-smoothing:antialiased;overflow:hidden}
h1,h2,h3,p{margin:0}button,select,textarea,input{font:inherit;color:inherit}
button,select{touch-action:manipulation;display:inline-flex;justify-content:center;align-items:center;gap:8px;cursor:pointer;border:1px solid transparent;white-space:nowrap;background:transparent;padding:0;border-radius:9px;font-size:13px;font-weight:500;min-height:36px;transition:background .16s,color .16s,border-color .16s}
button:focus-visible,select:focus-visible,input:focus-visible{outline:2px solid var(--purple);outline-offset:3px}
button:active{transform:translateY(1px)}button:disabled{opacity:.5;cursor:wait}
button:hover{color:white;background:#ffffff0b}
svg{display:block;flex:none;width:18px;height:18px;stroke-width:1.65;stroke:currentColor;fill:none;stroke-linejoin:round;stroke-linecap:round;pointer-events:none}
[hidden]{display:none!important}
.solid{background:var(--purple);color:#19132b;font-weight:600}
.solid:hover{background:#cbbcff;color:#18132b}
.outline{border-color:#333441;background:#191a24;color:#e5e5f1}
.outline:hover{background:#252633;border-color:#494b5c}
.square{width:36px;height:36px;color:var(--light);flex:none}
#app{height:100vh;height:100dvh;display:grid;grid-template-rows:66px minmax(0,1fr)}
header{background:#0e0f16;border-bottom:1px solid var(--line);display:flex;align-items:center;justify-content:space-between;padding:0 26px 0 23px}
.brand,.actions,.toolbar,.line,.pair,.transport,.scope,.chip,.sub,.heading,.tools,.deck,.guideHead,.editorActions{display:flex;align-items:center}
.brand{gap:11px}.brand>svg{width:35px;height:35px;color:var(--purple);stroke-width:1.2}
.wordmark{font-size:18px;font-weight:700;letter-spacing:2.5px}
.brand small{border-left:1px solid #323440;color:#a3a6b8;margin-left:7px;padding-left:18px;font-size:13px;line-height:20px}
.actions{gap:10px}.actions>button{padding:0 13px;height:36px}
.actions #help{color:var(--light);margin-right:5px}.actions>button svg{width:17px}
main{display:grid;grid-template-columns:minmax(0,1fr) clamp(309px,24.5vw,370px);min-height:0}
body.coding main{grid-template-columns:minmax(0,1fr) clamp(410px,34vw,580px)}
.stage{min-width:0;min-height:0;display:grid;grid-template-rows:minmax(0,1fr) 59px auto}
#viewport{position:relative;min-height:0;background:#050711;overflow:hidden;isolation:isolate}
#sky{width:100%;height:100%;display:block;touch-action:none;cursor:grab;outline:0}
#sky:active{cursor:grabbing}
#sky.tool{cursor:crosshair}
#viewport:after{content:'';position:absolute;inset:0;pointer-events:none;background:linear-gradient(160deg,#06071270,transparent 24%),linear-gradient(0deg,#05071196,transparent 13%);z-index:0}
.heading,.tools,.hint,.scope,#flash,#loading{position:absolute;z-index:1}
.heading{top:24px;left:29px;gap:9px;align-items:flex-start;flex-direction:column;pointer-events:none;text-shadow:0 1px 10px #050711}
h1{font-size:clamp(24px,2.1vw,36px);line-height:1.09;letter-spacing:-.8px;font-weight:550}
.sub{gap:10px;color:var(--soft);font-size:12px;font-variant-numeric:tabular-nums}
.chip{color:#84e3be;font:500 10px var(--mono);text-transform:uppercase;letter-spacing:1.1px;gap:7px}
.chip:before{content:'';width:6px;height:6px;border-radius:8px;background:currentColor;box-shadow:0 0 9px #82e3b768}
.chip.off{color:#dbbf93}.sub i{height:11px;width:1px;background:#494955}
.tools{right:22px;top:22px;gap:7px}
.tools button,.scope{border:1px solid #ffffff23;background:#11131ec9}
.tools button:hover{background:#262939}
.scope{border-radius:9px;bottom:17px;right:22px;gap:0}
.scope button{width:32px;min-height:30px;height:30px}
.scope svg{width:15px}.scope #zoom{font:12px var(--mono);color:#ced0de;width:50px}
.hint{left:27px;bottom:23px;color:#adb0c1;font-size:12px;display:flex;align-items:center;gap:8px;pointer-events:none;text-shadow:0 0 5px black}
.hint svg{width:16px;height:16px;color:#c6cada}
#flash,#loading{pointer-events:none;left:50%;transform:translateX(-50%);bottom:60px;background:#191a29ee;border:1px solid #383a4f;border-radius:9px;color:#ebebff;padding:10px 15px;max-width:90%;text-align:center;font-size:13px}
#loading{bottom:47%}
.transport{padding:0 23px;gap:9px;border-block:1px solid var(--line);background:#0f1018}
#play{border-radius:50%;width:35px;height:35px;min-height:35px;margin:0 3px;flex:none}
#play svg{width:17px}
#reverse svg{width:19px}
#reverse.active{color:var(--purple);background:#afa0ff1f}
.transport .square{width:30px}
#clock{font:12px var(--mono);color:#dfe0ee;margin:0 5px 0 8px;min-width:55px;text-align:center;white-space:nowrap}
input[type=range]{--fill:0%;margin:0;min-width:0;height:22px;width:100%;appearance:none;-webkit-appearance:none;cursor:pointer;background:transparent;accent-color:var(--purple);border-radius:6px}
input[type=range]::-webkit-slider-runnable-track{height:4px;background:linear-gradient(90deg,var(--purple) var(--fill),#343545 var(--fill));border-radius:8px}
input[type=range]::-moz-range-track{height:4px;background:linear-gradient(90deg,var(--purple) var(--fill),#343545 var(--fill));border-radius:8px}
input[type=range]::-webkit-slider-thumb{height:13px;width:13px;border-radius:50%;background:#d3c5ff;appearance:none;-webkit-appearance:none;margin-top:-4.5px;box-shadow:0 0 0 1px #0c0c1544}
input[type=range]::-moz-range-thumb{height:13px;width:13px;border-radius:50%;background:#d3c5ff;border:0}
input[type=range]:hover::-webkit-slider-thumb{box-shadow:0 0 0 5px #baa4ff1a;background:#e6ddff}
#seek{flex:1}#seek::-webkit-slider-thumb{height:11px;width:11px;margin-top:-3.5px}
.speed{position:relative;margin-left:9px}
.speed svg{position:absolute;top:9px;right:7px;width:14px;height:14px}
select{appearance:none;-webkit-appearance:none;background:#1b1c28;border-color:#30313e;padding:0 24px 0 11px;min-height:32px;font-size:12px}
.deck{padding:16px 23px 20px;gap:clamp(7px,1vw,15px);display:grid;grid-template-columns:repeat(6,minmax(0,1fr));background:#0d0e15}
.scene{position:relative;min-width:0;border:1px solid #2f3141;background:#080914;overflow:hidden;display:block;border-radius:10px;height:clamp(76px,11.5vh,130px);text-align:left;isolation:isolate}
.scene canvas{display:block;width:100%;height:100%;object-fit:cover;opacity:.96;transition:transform .35s;transform:translateY(-6%);pointer-events:none}
.scene:hover canvas{transform:translateY(-6%) scale(1.07)}
.scene:hover{border-color:#767692}
.scene:after{content:'';position:absolute;inset:0;background:linear-gradient(0deg,#080812 1%,#080812bd 16%,transparent 52%);pointer-events:none}
.scene span{position:absolute;left:12px;bottom:9px;font-size:12px;color:#d9dbe8;z-index:2}
.scene.active{border-color:var(--purple);box-shadow:0 0 0 1px var(--purple)}
.scene.active span{color:white;font-weight:600}
.scene.active:before{content:'';background:var(--purple);width:6px;height:6px;position:absolute;bottom:13px;right:11px;border-radius:50%;z-index:2}
aside{background:var(--panel);border-left:1px solid var(--line);min-height:0;min-width:0;display:flex;flex-direction:column}
.tabs{padding:0 19px;height:57px;display:flex;gap:15px;flex:none;border-bottom:1px solid var(--line)}
.tabs button{font-size:14px;flex:1;border-radius:0;color:var(--soft);border:0;border-bottom:2px solid transparent;position:relative;top:1px}
.tabs button.active{border-color:var(--purple);color:var(--purple);font-weight:600}
#controls{flex:1;display:flex;flex-direction:column;overflow:auto;padding:0 24px;scrollbar-width:thin}
.group{padding:clamp(18px,3.1vh,32px) 0;border-bottom:1px solid var(--line)}
.group h2,.group .title,.consoleLabel{color:var(--soft);font-weight:550;font-size:11px;letter-spacing:1.35px;text-transform:uppercase}
.group h2{margin-bottom:18px}
#brushes{display:grid;grid-template-columns:1fr 1fr;gap:9px}
#brushes button{gap:10px;color:#d1d2df;border:1px solid #2c2e3d;background:#181a25;min-height:43px;letter-spacing:.05px}
#brushes button:hover{background:#222532}
#brushes button.active{color:#cbb9ff;border-color:#8872ca;background:#262039}
.line{justify-content:space-between;gap:8px}
.control:not(:last-child){margin-bottom:13px}
.control label{font-size:14px;color:#e1e2ef}
.control output{font:12px var(--mono);color:#d2c3ff;font-variant-numeric:tabular-nums;background:#211f31;border-radius:6px;padding:4px 7px;min-width:49px;text-align:center}
.control input{margin-top:5px;display:block}
#palName{font-size:12px;color:var(--light)}
#paints{display:flex;align-items:center;justify-content:space-between;gap:4px;margin:19px 4px 2px}
#paints button{width:clamp(28px,2.29vw,35px);aspect-ratio:1;min-height:0;border-radius:100%;border:1px solid #ffffff29}
#paints button.active{box-shadow:0 0 0 3px var(--panel),0 0 0 4.5px var(--purple)}
#paints button:hover{transform:scale(1.1)}
.pair{margin-top:auto;gap:10px;padding:22px 0}
.pair button{flex:1;min-height:40px}
.pair #remix{background:#242035;color:#ccbaff;border-color:#45375f}
.pair #remix:hover{background:#312946}
#editor{min-height:0;flex:1;display:flex;flex-direction:column;padding:14px}
.editorActions{gap:8px;margin-bottom:12px}
.editorActions button{padding:0 11px;min-height:34px;font-size:12px}
#run{margin-left:auto;min-width:82px}
.codeWrap{position:relative;display:flex;flex:1;min-height:145px;background:#0a0b12;border:1px solid #2a2d3b;border-radius:9px;overflow:hidden}
.codeWrap:focus-within{border-color:#776799}
#lines,.editorBox{font:13px/1.64 var(--mono);tab-size:2;padding:13px 12px;margin:0;white-space:pre;overflow:auto;border:none;outline:none;letter-spacing:0}
#lines{width:42px;flex:none;text-align:right;color:#73758d;border-right:1px solid var(--line);overflow:hidden;padding:13px 9px 40px 0;user-select:none}
.codeField{position:relative;flex:1}
.editorBox{position:absolute;inset:0;width:100%;height:100%;border-radius:0;resize:none;overflow-wrap:normal;scrollbar-width:thin}
#code{color:transparent;caret-color:#fff;background:transparent;-webkit-text-fill-color:transparent}
#code::selection{background:#a189ff52}
#syntax{pointer-events:none;overflow:hidden;color:#e4e3ea}
.k{color:#c5a2ff}.n{color:#f4c07d}.c{color:#798499}.f{color:#75cdd5}
.consoleLabel{margin:16px 3px 8px}
#console{font:12px/1.5 var(--mono);min-height:44px;max-height:110px;overflow:auto;white-space:pre-wrap;overflow-wrap:anywhere;color:#98d8bd;margin:0 3px}
#console.error{color:#ffa5a8}
dialog{background:#141621;color:#ececf8;width:min(610px,94vw);max-height:85dvh;border:1px solid #393a4a;border-radius:16px;padding:0;box-shadow:0 12px 130px #0009}
dialog::backdrop{background:#03040abd;backdrop-filter:blur(5px)}
.guideHead{position:sticky;top:0;gap:10px;background:#141621;padding:15px 22px;border-bottom:1px solid var(--line)}
.guideHead h2{font-size:19px;margin-right:auto;letter-spacing:-.4px}
#lang{padding:0 11px}
article{padding:0 25px 25px;font-size:14px;line-height:1.65;color:#c3c7d9}
article h3{margin:20px 0 5px;font-size:15px;color:#f0edff}
article code{color:#d2c1ff}article pre{white-space:pre-wrap;color:#d0c9e4;overflow-wrap:anywhere;font:12px/1.65 var(--mono);border-radius:10px;background:#0b0c13;padding:12px}
article summary{cursor:pointer;color:#c9baff;margin-top:19px}
body.focus header,body.focus aside,body.focus .deck{display:none}
body.focus #app{display:block}body.focus main{display:block;height:100%}
body.focus .stage{height:100%;grid-template-rows:minmax(0,1fr) 56px}
body.focus{overflow:hidden}
@media (min-width:861px) and (max-height:774px){
  #app{grid-template-rows:56px minmax(0,1fr)}
  .group{padding:16px 0}.group h2{margin-bottom:12px}.control:not(:last-child){margin-bottom:8px}.control input{margin-top:2px}
  #brushes button{min-height:38px}.pair{padding:16px 0}.deck{padding-block:12px}.tabs{height:50px}
  .stage{grid-template-rows:minmax(0,1fr) 53px auto}
}
@media (max-width:1100px) and (min-width:861px){
  .deck{padding-inline:13px}.scene span{left:7px;font-size:11px}
  .scene.active:before{display:none}.transport{padding:0 14px;gap:6px}
  .heading{left:20px}.hint{left:16px;font-size:11px}
  body.coding .hint{display:none}
}
@media (max-width:860px){
  body{overflow:auto}
  #app{height:auto;display:block}
  header{height:56px;padding:0 14px}
  .brand{gap:7px}.brand>svg{width:29px;height:29px}
  .wordmark{font-size:15px;letter-spacing:2px}
  .actions{gap:6px}.actions>button{padding:0 10px;min-height:34px;height:34px}
  .actions #help{margin:0;padding:0 6px}
  .brand small{display:none}
  main,body.coding main{display:block}
  .stage{grid-template-rows:clamp(310px,47svh,560px) 52px auto}
  .heading{top:17px;left:17px;gap:7px}.tools{top:14px;right:14px}
  .tools button{width:33px;height:33px;min-height:33px}
  .sub{font-size:11px;gap:8px}.chip{font-size:9px}
  h1{font-size:22px}
  .scope{right:13px;bottom:12px}.scope #zoom{font-size:11px;width:39px}
  .scope button{width:29px;height:29px;min-height:29px}
  .hint{left:15px;bottom:19px;font-size:11px;gap:5px}
  .transport{gap:5px;padding:0 13px}.transport .square{width:26px}
  #clock{font-size:11px;margin:0 4px;min-width:48px}
  #play{width:32px;height:32px;min-height:32px;margin:0 2px}
  .speed{margin-left:5px}select{padding-left:7px;min-height:30px}
  .deck{padding:13px 14px 15px;gap:10px;overflow:auto;display:flex;scroll-snap-type:x proximity;scrollbar-width:none}
  .scene{height:75px;flex:1 0 93px;scroll-snap-align:center}
  .scene span{font-size:11px;bottom:7px;left:9px}.scene.active:before{right:9px;bottom:10px}
  aside{border-left:none;border-top:1px solid var(--line)}
  .tabs{height:50px;padding-inline:14px}#controls{padding:0 18px;overflow:visible}
  .group{padding:20px 0}.group h2{margin-bottom:14px}
  #brushes{grid-template-columns:repeat(4,1fr);gap:7px}
  #brushes button{min-height:57px;flex-direction:column;gap:5px;font-size:12px}
  .control:not(:last-child){margin-bottom:8px}
  #paints button{width:34px}
  #editor{height:65svh;min-height:445px;flex:auto}
  #lines,.editorBox{font-size:14px}
  .pair{padding-bottom:max(22px,env(safe-area-inset-bottom))}
  body.focus #app{height:100dvh}
  .guideHead{padding:10px 15px}
  article{padding:0 17px 18px}
}
@media (max-width:560px){
  .actions span.long{display:none}
  .actions>button{font-size:12px;gap:6px}
  .stage{grid-template-rows:clamp(310px,44svh,465px) 50px auto}
}
@media (max-width:370px){
  #step,.hint svg{display:none}
  .hint{font-size:10px}.brand{gap:5px}.wordmark{letter-spacing:1px}
  .actions>button{padding:0 7px}#controls{padding:0 14px}
}
</style>
</head>
<body>
<div id="app">
<header>
  <div class="brand">
    <svg viewBox="0 0 36 36" aria-hidden="true"><path d="M18 1C20.3 13.8 22.2 15.7 35 18 22.2 20.3 20.3 22.2 18 35 15.7 22.2 13.8 20.3 1 18 13.8 15.7 15.7 13.8 18 1Z" stroke="none" fill="currentColor"/><ellipse cx="18" cy="18" rx="18.4" ry="7.3" transform="rotate(-43 18 18)"/></svg>
    <span class="wordmark">GODCODE</span><small>Universe Studio</small>
  </div>
  <div class="actions">
    <button id="help" title="Quick guide" aria-label="Quick guide"><i data-icon="book"></i><span class="long">Guide</span></button>
    <button id="open" class="outline" title="Open world or script" aria-label="Open world or script"><i data-icon="folder"></i><span class="long">Open</span></button>
    <button id="save" class="solid" title="Save this world to a file"><i data-icon="save"></i><span>Save<span class="long"> world</span></span></button>
    <input type="file" id="pick" accept=".json,.gc,.txt" hidden>
  </div>
</header>
<main>
<section class="stage" aria-label="Universe">
  <div id="viewport">
    <canvas id="sky" aria-label="Particle world. Drag to turn, pinch to zoom, or tap for a nova."></canvas>
    <div class="heading">
      <h1 id="name">Spiral Galaxy</h1>
      <p class="sub"><span class="chip" id="status">Live</span><i></i><span id="stat">C++ engine</span></p>
    </div>
    <div class="tools">
      <button class="square" id="photo" title="Download image" aria-label="Download image"><i data-icon="camera"></i></button>
      <button class="square" id="expand" title="Focus view" aria-label="Focus view"><i data-icon="expand"></i></button>
    </div>
    <div class="hint"><i data-icon="hand"></i><span id="hint"></span></div>
    <div class="scope">
      <button class="square" id="minus" aria-label="Zoom out" title="Zoom out"><i data-icon="minus"></i></button>
      <button id="zoom" aria-label="Reset camera" title="Reset camera">100%</button>
      <button class="square" id="plus" aria-label="Zoom in" title="Zoom in"><i data-icon="plus"></i></button>
    </div>
    <span id="flash" role="status" hidden></span>
    <span id="loading">Starting the C++ engine…</span>
  </div>
  <div class="transport">
    <button class="square" id="origin" title="Go to the beginning" aria-label="Go to the beginning"><i data-icon="start"></i></button>
    <button class="square" id="reverse" title="Reverse time" aria-label="Reverse time"><i data-icon="back"></i></button>
    <button class="solid" id="play" title="Pause" aria-label="Pause"><i data-icon="pause"></i></button>
    <button class="square" id="step" title="Advance one frame" aria-label="Advance one frame"><i data-icon="next"></i></button>
    <span id="clock">00:00.00</span>
    <input type="range" id="seek" min="0" step="0.01" max="60" value="0" aria-label="Timeline in seconds">
    <div class="speed"><select id="speed" aria-label="Playback speed">
      <option value="0.25">0.25×</option><option value="0.5">0.5×</option>
      <option selected value="1">1×</option><option value="2">2×</option><option value="4">4×</option>
    </select><i data-icon="down"></i></div>
  </div>
  <nav class="deck" id="gallery" aria-label="Worlds"></nav>
</section>
<aside>
  <nav class="tabs" aria-label="Workspace">
    <button id="controlTab" class="active" aria-pressed="true"><i data-icon="tune"></i>Controls</button>
    <button id="codeTab" aria-pressed="false"><i data-icon="code"></i>Code</button>
  </nav>
  <div id="controls">
    <section class="group">
      <h2>Pointer tool</h2>
      <div id="brushes">
        <button class="active"><i data-icon="orbit"></i>Orbit</button>
        <button><i data-icon="pull"></i>Attract</button>
        <button><i data-icon="push"></i>Repel</button>
        <button><i data-icon="nova"></i>Nova</button>
      </div>
    </section>
    <section class="group">
      <h2>Physics</h2>
      <div class="control"><div class="line"><label for="gravity">Gravity</label><output for="gravity" id="gv">1.00×</output></div>
        <input type="range" min="0" max="2" step=".01" value="1" id="gravity"></div>
      <div class="control"><div class="line"><label for="spin">Orbital speed</label><output for="spin" id="sv">1.00×</output></div>
        <input type="range" min="-3" max="3" step=".01" value="1" id="spin"></div>
      <div class="control"><div class="line"><label for="chaos">Turbulence</label><output for="chaos" id="cv">0%</output></div>
        <input type="range" min="0" max="1" step=".01" value="0" id="chaos"></div>
    </section>
    <section class="group">
      <div class="line"><span class="title">Color palette</span><span id="palName">Cosmic</span></div>
      <div id="paints"></div>
    </section>
    <div class="pair">
      <button id="remix" class="outline" title="Change seed, palette, angle and physics"><i data-icon="shuffle"></i>Remix</button>
      <button id="reset" class="outline" title="Restore the current program's defaults"><i data-icon="refresh"></i>Reset</button>
    </div>
  </div>
  <div id="editor" hidden>
    <div class="editorActions">
      <button id="newCode" class="outline" title="Put a small sample in the editor">Starter</button>
      <button id="restore" class="outline" title="Restore the built-in code">Original</button>
      <button id="run" class="solid" title="Run code (Ctrl + Enter)"><i data-icon="play"></i>Run</button>
    </div>
    <div class="codeWrap">
      <pre id="lines" aria-hidden="true"></pre>
      <div class="codeField">
        <pre id="syntax" class="editorBox" aria-hidden="true"></pre>
        <textarea id="code" class="editorBox" wrap="off" maxlength="32768" spellcheck="false" autocomplete="off" autocapitalize="off" autocorrect="off" aria-label="Universe program"></textarea>
      </div>
    </div>
    <div class="consoleLabel">Console</div>
    <pre id="console" role="status"></pre>
  </div>
</aside>
</main>
</div>
<dialog id="guideBox">
  <div class="guideHead"><h2 id="guideTitle">Quick guide</h2><button class="outline" id="lang">हिन्दी</button><button class="square" id="close" aria-label="Close"><i data-icon="close"></i></button></div>
  <article>
    <div id="enGuide">
      <h3>Move through space</h3>
      <p>Choose a world below the timeline. Drag to turn it, scroll or pinch to zoom, and tap the percentage to reset the camera. Tap a star in Orbit mode to trigger a nova. Attract and Repel also work as you drag.</p>
      <h3>Change time and gravity</h3>
      <p>Drag the timeline to pause and seek. Use the double arrow to reverse time. The simulation remembers the last 256 touches for replay. Changes to the sliders apply across the whole timeline. Gravity bends distances and changes orbital speed. This is a visual model.</p>
      <h3>Write a universe</h3>
      <p>Open Code and edit a number. In Galaxy, try changing <code>let arms = 4;</code> to <code>let arms = 2;</code> and press Run. Starter offers a short animated example. Original restores this world's built-in script in the editor. Press Run to apply it.</p>
      <h3>Keep your work</h3>
      <p>Switching worlds keeps editor drafts in this session. Save exports the running world and draft to a JSON file. Open accepts that file or a plain-text .gc script. The camera button saves a PNG image. Reset restores the current program's starting settings and clears touches.</p>
      <h3>Keyboard</h3>
      <p>Space plays or pauses. Arrow keys seek one second. F toggles focus view. Use Ctrl or Command + Enter to run your code.</p>
    </div>
    <div id="hiGuide" lang="hi" hidden>
      <h3>अपनी दुनिया घुमाएँ</h3>
      <p>नीचे के छह दृश्यों में से एक चुनें। उँगली खींचकर उसे घुमाएँ और दो उँगलियों से ज़ूम करें। कैमरा पहले जैसा करने के लिए प्रतिशत पर टैप करें। Orbit में कहीं भी टैप करके तारों का विस्फोट करें। Attract से तारे पास आएँगे और Repel से दूर जाएँगे।</p>
      <h3>समय और गुरुत्व बदलें</h3>
      <p>समय की पट्टी खींचने पर दृश्य रुक जाएगा। दोहरे तीर से समय उल्टा चलता है। आख़िरी 256 स्पर्श दोबारा देखे जा सकते हैं। स्लाइडर में बदलाव पूरे समय पर लागू होता है। Gravity दूरी और घूमने की गति बदलता है। यह एक कलात्मक सिमुलेशन है।</p>
      <h3>अपने नियम लिखें</h3>
      <p>Galaxy चुनकर Code खोलें। <code>let arms = 4;</code> में 4 की जगह 2 लिखें और Run दबाएँ। Starter एक छोटा उदाहरण खोलता है। Original से मूल कोड वापस आता है। बदलाव लागू करने के लिए Run दबाएँ।</p>
      <h3>बदलाव सँभालें</h3>
      <p>Save से चलती दुनिया और एडिटर का ड्राफ़्ट एक JSON फ़ाइल में मिलते हैं। उसे Open से दोबारा खोलें। कैमरे का बटन तस्वीर सेव करता है। Reset से चल रहे प्रोग्राम की शुरुआती सेटिंग लौटती है और स्पर्श के असर हटते हैं।</p>
    </div>
    <details><summary>Language reference</summary><pre id="reference"></pre></details>
  </article>
</dialog>
)LAB"
R"LAB(<script>
'use strict';
const $=id=>document.getElementById(id), all=s=>Array.from(document.querySelectorAll(s));
const stroke={
 book:'M12 6c-3-2-6-2-10-1v14c4-1 7-1 10 1 3-2 6-2 10-1V5c-4-1-7-1-10 1v14',
 folder:'M3 19V5a1 1 0 0 1 1-1h6l2 3h8a1 1 0 0 1 1 1v2M3 19l3-9h16l-3 9H3Z',
 save:'M12 3v12m-5-5 5 5 5-5M4 15v4a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-4',
 camera:'M4 7h3l2-3h6l2 3h3a2 2 0 0 1 2 2v9a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2V9a2 2 0 0 1 2-2ZM16 13a4 4 0 1 1-8 0 4 4 0 1 1 8 0Z',
 expand:'M3 9V4a1 1 0 0 1 1-1h5m6 0h5a1 1 0 0 1 1 1v5m0 6v5a1 1 0 0 1-1 1h-5M9 21H4a1 1 0 0 1-1-1v-5',
 shrink:'M9 3v6H3m12-6v6h6m0 6h-6v6m-6 0v-6H3',
 hand:'M7.5 13V5a1.5 1.5 0 0 1 3 0v6-8a1.5 1.5 0 0 1 3 0v8-6a1.5 1.5 0 0 1 3 0v7-4a1.5 1.5 0 0 1 3 0v7c0 4.4-3 7-7 7-3 0-4.6-1.2-6.2-3.5l-3-5c-.9-1.9 1.2-3.4 2.6-2.1l1.6 1.6Z',
 minus:'M5 12h14',plus:'M5 12h14M12 5v14',close:'M5 5l14 14M5 19 19 5',
 start:'M5 5v14M19 5 9 12l10 7V5Z',back:'M11 5 2 12l9 7V5Zm11 0-9 7 9 7V5Z',
 next:'M19 5v14M5 5l10 7-10 7V5Z',play:'M6 4 20 12 6 20Z',pause:'M6 5h4v14H6Zm8 0h4v14h-4Z',
 down:'m6 9 6 6 6-6',code:'m7 6-6 6 6 6m10-12 6 6-6 6M14 3l-4 18',
 tune:'M3 6h3m4 0h11M3 12h11m4 0h3M3 18h4m4 0h10M10 6a2 2 0 1 1-4 0 2 2 0 1 1 4 0Zm8 6a2 2 0 1 1-4 0 2 2 0 1 1 4 0Zm-7 6a2 2 0 1 1-4 0 2 2 0 1 1 4 0Z',
 orbit:'M15 12a3 3 0 1 1-6 0 3 3 0 1 1 6 0ZM3 16C0 10 17 1 21 7S8 23 3 16Zm15-9 3-.1.4-3',
 pull:'m3 3 6 6m0-5v5H4m17-6-6 6m5 0h-5V4M3 21l6-6m-5 0h5v5m12 1-6-6m0 5v-5h5',
 push:'M9 9 3 3m0 5V3h5m7 6 6-6m-5 0h5v5M9 15l-6 6m5 0H3v-5m12-1 6 6m0-5v5h-5',
 nova:'M12 2l1.6 6.3L19 5l-3.3 5.4L22 12l-6.3 1.6L19 19l-5.4-3.3L12 22l-1.6-6.3L5 19l3.3-5.4L2 12l6.3-1.6L5 5l5.4 3.3Z',
 shuffle:'M3 6h3c5 0 7 12 12 12h3m-3-3 3 3-3 3M3 18h3c1.4 0 2.6-1 4-3m4-6c1.4-2 2.6-3 4-3h3m-3-3 3 3-3 3',
 refresh:'M4 11a8 8 0 1 1 2 6M4 4v7h7'
};
const icon=n=>'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+stroke[n]+'"'+(['play','pause'].includes(n)?' fill="currentColor" stroke-width=".6"':'')+'/></svg>';
all('[data-icon]').forEach(el=>el.outerHTML=icon(el.dataset.icon));
const clamp=(v,l,h)=>Math.min(h,Math.max(l,v));
const on=(id,fn)=>$(id).addEventListener('click',fn);
const setIcon=(id,n,label)=>{let b=$(id);b.innerHTML=icon(n);b.title=label;b.setAttribute('aria-label',label)};
const selectOne=(items,k)=>items.forEach((b,i)=>{b.classList.toggle('active',i===k);b.setAttribute('aria-pressed',String(i===k))});
const sky=$('sky'), ctx=sky.getContext('2d',{alpha:false}), code=$('code'), readout=$('console');
const paintList=[
 ['Cosmic','#ffbc71,#a989ff,#4381ff'],['Solar','#ffe387,#fd672c,#bd153f'],
 ['Orchid','#ffa6cd,#ca4ff6,#573de5'],['Tidal','#6bf3e3,#2eabfd,#3a32bc'],
 ['Aurora','#e6ff87,#42edac,#058c8b'],['Ice','#fff,#bdcde8,#7c91bb']
];
let E,bytes,worlds=[],selected=0,script='',title='',seed=7531,camera=[],home=[],brush=0;
let playing=!matchMedia('(prefers-reduced-motion: reduce)').matches,dir=1,t=0,speed=1,limit=60;
let ready=false,dirty=true,last=0,stamp=0,fault=false,flashTimer,imageData,viewBudget=880000,previousCount=-1;
const encode=new TextEncoder(),decode=new TextDecoder();
const str=p=>decode.decode(bytes.subarray(p,bytes.indexOf(0,p)));
function flash(text){
  clearTimeout(flashTimer);$('flash').textContent=text;$('flash').hidden=false;
  flashTimer=setTimeout(()=>$('flash').hidden=true,2700);
}
function fill(b){b.style.setProperty('--fill',100*(+b.value-Number(b.min))/(Number(b.max)-Number(b.min))+'%')}
function errorText(){return 'Line '+E.line()+' · '+str(E.message())}
function report(s,err=false){readout.classList.toggle('error',err);readout.textContent=s}
function logOutput(){
  let result=[];
  for(let i=0;i<E.printed();i++)result.push(String(Number(E.output(i).toPrecision(13))));
  let s=result.length?result.join('\n'):'Running · '+E.stars().toLocaleString('en-US')+' particles';
  if(s!==readout.textContent||readout.classList.contains('error'))report(s);
}
function compile(s,randomSeed){
  let data=encode.encode(s);
  if(data.length>32768||data.includes(0))return 'Use up to 32 KiB of plain text.';
  let p=E.input();bytes.set(data,p);bytes[p+data.length]=0;
  return E.build(randomSeed)?'':errorText();
}
function applyCamera(){
  E.setView(...camera);
  $('zoom').textContent=Math.round(100*camera[2]/home[2])+'%';
  dirty=true;
}
function setPalette(k){
  camera[3]=k;applyCamera();
  selectOne(all('#paints button'),k);$('palName').textContent=paintList[k][0];
}
function updateLaws(){
  let values=['gravity','spin','chaos'].map(k=>{fill($(k));return +$(k).value});
  E.laws(...values);
  $('gv').textContent=values[0].toFixed(2)+'×';$('sv').textContent=values[1].toFixed(2)+'×';
  $('cv').textContent=Math.round(100*values[2])+'%';dirty=true;
}
function setLaws(arr){['gravity','spin','chaos'].forEach((k,i)=>$(k).value=arr[i]);updateLaws()}
function setBrush(k){
  brush=k;selectOne(all('#brushes button'),k);sky.classList.toggle('tool',k!==0);
  $('hint').textContent=['Drag to orbit · Tap for a nova','Drag to pull stars closer','Drag to push stars away','Tap to launch a nova'][k];
}
function transport(){
  setIcon('play',playing?'pause':'play',playing?'Pause':'Play');
  $('reverse').classList.toggle('active',dir<0);$('reverse').setAttribute('aria-pressed',String(dir<0));
  $('status').textContent=!playing?'Paused':dir>0?'Live':'Rewind';
  $('status').classList.toggle('off',!playing);
}
function clock(){
  if(t>limit)limit=Math.min(86400,60*Math.ceil(t/60));
  let n=Math.floor(t*100+1e-6);
  $('clock').textContent=String(Math.floor(n/6000)).padStart(2,'0')+':'+String(Math.floor(n/100)%60).padStart(2,'0')+'.'+String(n%100).padStart(2,'0');
  $('seek').max=limit;$('seek').value=t;fill($('seek'));
}
function timeTo(x){
  playing=false;t=clamp(x,0,86400);dirty=true;transport();clock();
}
function toggle(){
  if(!playing&&((t===0&&dir<0)||(t===86400&&dir>0)))dir=-dir;
  playing=!playing;last=performance.now();transport();
}
function runProgram(s,index,newSeed=7531,name=null,session=null){
  const err=compile(s,newSeed);
  if(err){report(err,true);flash(err);return false}
  selected=index;script=s;seed=newSeed;title=name||worlds[index].name;
  $('name').textContent=title;
  selectOne(all('#gallery button'),selected);
  home=Array.from({length:5},(_,i)=>E.setting(i));camera=home.slice();
  t=0;limit=60;dir=1;speed=1;fault=false;
  if(session){
    camera=session.camera.slice();t=session.time;speed=session.speed;dir=session.direction;
    limit=Math.max(60,60*Math.ceil(t/60));playing=false;
    for(let event of session.events)E.insertEvent(...event);
  }
  $('speed').value=speed;
  setPalette(camera[3]);setLaws(session?session.laws:[1,1,0]);setBrush(session?session.tool:0);
  clock();transport();logOutput();previousCount=-1;dirty=true;last=performance.now();return true;
}
function choose(i){
  const scene=worlds[i];
  if(runProgram(scene.running,i,7531,scene.title)){
    setEditor(scene.draft);$('gallery').children[i].scrollIntoView({block:'nearest',inline:'nearest'});
  }
}
function showCode(enabled){
  $('controls').hidden=enabled;$('editor').hidden=!enabled;
  document.body.classList.toggle('coding',enabled);
  selectOne([$('controlTab'),$('codeTab')],enabled?1:0);
  if(enabled){highlight();syncScroll()}
  resize();
}
function escapeHTML(s){return s.replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;')}
function highlight(){
  const s=code.value;
  const pattern=/\/\/[^\n]*|#[^\n]*|\b(?:let|fn|for|in|while|return|if|else|pi|tau)\b|(?:\b\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?|\b[a-zA-Z_]\w*(?=\s*\()/g;
  let html='',prev=0;
  for(const m of s.matchAll(pattern)){
    const part=m[0];
    let cls=/^(#|\/)/.test(part)?'c':/^[0-9.]/.test(part)?'n':/^(let|fn|for|in|while|return|if|else|pi|tau)$/.test(part)?'k':'f';
    html+=escapeHTML(s.slice(prev,m.index))+'<span class="'+cls+'">'+escapeHTML(part)+'</span>';prev=m.index+part.length;
  }
  $('syntax').innerHTML=html+escapeHTML(s.slice(prev))+'\n';
  $('lines').textContent=s.split('\n').map((_,i)=>i+1).join('\n');
  syncScroll();
}
function syncScroll(){
  $('syntax').scrollTop=code.scrollTop;$('syntax').scrollLeft=code.scrollLeft;
  $('lines').scrollTop=code.scrollTop;
}
function setEditor(text){
  code.value=text;worlds[selected].draft=text;code.scrollTop=code.scrollLeft=0;highlight();
}
function execute(){
  const s=code.value;
  if(!s.trim()){report('Enter a program or choose Starter.',true);return}
  let name=s===worlds[selected].original?worlds[selected].name:'Custom Universe';
  if(runProgram(s,selected,seed,name)){
    worlds[selected].running=s;worlds[selected].title=name;
    if(!matchMedia('(prefers-reduced-motion: reduce)').matches)playing=true;
    transport();draw();
    if(matchMedia('(max-width:860px)').matches&&E.stars()>0){
      code.blur();$('viewport').scrollIntoView({block:'start',behavior:'smooth'});
    }
  }
}
function resize(){
  if(!ready)return;
  let r=sky.getBoundingClientRect(),w=Math.max(r.width,16),h=Math.max(r.height,16);
  let factor=Math.min(devicePixelRatio||1,2,Math.sqrt(viewBudget/(w*h)),3000/w,3000/h);
  let width=Math.max(16,Math.round(w*factor)),height=Math.max(16,Math.round(h*factor));
  if(sky.width!==width||sky.height!==height){sky.width=width;sky.height=height;imageData=null;dirty=true}
}
function draw(){
  let ptr=E.render(sky.width,sky.height,t);
  dirty=false;
  if(!ptr){
    playing=false;transport();fault=true;report(errorText(),true);flash(errorText());return;
  }
  if(!imageData||imageData.data.byteOffset!==ptr){
    let pixels=new Uint8ClampedArray(E.memory.buffer,ptr,sky.width*sky.height*4);
    imageData=new ImageData(pixels,sky.width,sky.height);
  }
  ctx.putImageData(imageData,0,0);
  if(previousCount!==E.stars()){
    previousCount=E.stars();$('stat').textContent=previousCount.toLocaleString('en-US')+' particles';
  }
  if(code.value===script&&!$('editor').hidden&&(!readout.classList.contains('error')||fault))logOutput();
  fault=false;
}
function tick(now){
  const elapsed=clamp((now-last)/1000,0,.125);last=now;
  if(playing&&!document.hidden&&!$('guideBox').open){
    t=clamp(t+dir*elapsed*speed,0,86400);
    if((t<=0&&dir<0)||(t>=86400&&dir>0)){playing=false;transport()}
    clock();dirty=true;
  }
  if(dirty){
    const start=performance.now();draw();
    if(playing&&++stamp%25===0&&performance.now()-start>45&&viewBudget>310000){
      viewBudget=Math.max(310000,Math.floor(viewBudget*.76));resize();
    }
  }
  requestAnimationFrame(tick);
}
function zoomBy(k){camera[2]=clamp(camera[2]*k,.12,6);applyCamera()}
function focus(){
  let status=document.body.classList.toggle('focus');setIcon('expand',status?'shrink':'expand',status?'Exit focus':'Focus view');
  window.scrollTo(0,0);resize();
}
const pointers=new Map();let moved=false,pinch=0,lastPulse=0;
function distance(){
  let [a,b]=Array.from(pointers.values());return Math.hypot(a.x-b.x,a.y-b.y);
}
function cause(e,tool){
  let r=sky.getBoundingClientRect(),k=E.screenScale(sky.width,sky.height);
  let x=((e.clientX-r.left)/r.width-.5)*sky.width/k;
  let y=((e.clientY-r.top)/r.height-.5)*sky.height/k;
  E.pulse(t,tool,x,y);lastPulse=performance.now();dirty=true;
}
sky.onpointerdown=e=>{
  if(!ready||e.button!==0)return;
  sky.setPointerCapture(e.pointerId);pointers.set(e.pointerId,{x:e.clientX,y:e.clientY,x0:e.clientX,y0:e.clientY});
  if(pointers.size===1){moved=false;if(brush)cause(e,brush)}
  if(pointers.size===2){moved=true;pinch=distance()}
};
sky.onpointermove=e=>{
  let p=pointers.get(e.pointerId);if(!p)return;
  let dx=e.clientX-p.x,dy=e.clientY-p.y;p.x=e.clientX;p.y=e.clientY;
  if(pointers.size===2){let d=distance();if(pinch>2&&d>2)zoomBy(d/pinch);pinch=d;return}
  if(Math.hypot(p.x-p.x0,p.y-p.y0)>4)moved=true;
  if(!moved)return;
  if(!brush){
    camera[4]=(camera[4]+dx*.34)%360;camera[0]=(camera[0]+dy*.36)%360;applyCamera();
  }else if(performance.now()-lastPulse>(brush===3?220:110))cause(e,brush);
};
sky.onpointerup=e=>{
  if(!pointers.has(e.pointerId))return;
  if(!moved&&brush===0)cause(e,3);
  pointers.delete(e.pointerId);
};
sky.onpointercancel=sky.onlostpointercapture=e=>pointers.delete(e.pointerId);
sky.addEventListener('wheel',e=>{if(ready){e.preventDefault();zoomBy(Math.exp(-.0014*e.deltaY))}},{passive:false});
function download(blob,name){
  let a=document.createElement('a');a.href=URL.createObjectURL(blob);a.download=name;
  document.body.appendChild(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(a.href),20000);
}
function saveWorld(){
  let events=Array.from({length:E.eventSize()},(_,i)=>[0,1,2,3,4].map(j=>E.eventAt(i,j)));
  let data={format:'Godcode-1',index:selected,title,seed,script,draft:code.value,camera,
    laws:[5,6,7].map(k=>Number(E.setting(k).toFixed(2))),time:t,direction:dir,speed,tool:brush,events};
  download(new Blob([JSON.stringify(data,null,2)],{type:'application/json'}),'Godcode-world.json');
}
function photo(){
  let w=sky.width,h=sky.height,ratio=Math.min(Math.sqrt(3000000/(w*h)),3000/w,3000/h);
  let snap=document.createElement('canvas');snap.width=Math.max(16,Math.floor(w*ratio));snap.height=Math.max(16,Math.floor(h*ratio));
  let p=E.render(snap.width,snap.height,t);dirty=true;
  if(!p){flash(errorText());return}
  const data=new ImageData(new Uint8ClampedArray(E.memory.buffer,p,snap.width*snap.height*4),snap.width,snap.height);
  snap.getContext('2d').putImageData(data,0,0);
  snap.toBlob(b=>b?download(b,'Godcode-'+worlds[selected].label+'.png'):flash('Could not save image.'),'image/png');
}
function validate(d){
  const num=(v,a,b)=>Number.isFinite(v)&&v>=a&&v<=b;
  const integer=(v,a,b)=>Number.isInteger(v)&&num(v,a,b);
  const vec=(v,n)=>Array.isArray(v)&&v.length===n&&v.every(Number.isFinite);
  let c=d.camera;
  if(d.format!=='Godcode-1'||!integer(d.index,0,5)||!integer(d.seed,0,4294967295)||
    typeof d.script!=='string'||typeof d.draft!=='string'||d.draft.length>32768||
    !vec(c,5)||!num(c[0],-3600,3600)||!num(c[1],-3600,3600)||!num(c[2],.119,6)||
    !integer(c[3],0,5)||!num(c[4],-3600,3600)||!vec(d.laws,3)||!num(d.laws[0],0,2)||
    !num(d.laws[1],-3,3)||!num(d.laws[2],0,1)||!num(d.time,0,86400)||!integer(d.tool,0,3)||
    ![-1,1].includes(d.direction)||![.25,.5,1,2,4].includes(d.speed)||!Array.isArray(d.events)||
    d.events.length>256||!d.events.every(e=>vec(e,5)&&num(e[0],0,86400)&&integer(e[1],1,3)&&e.slice(2).every(x=>Math.abs(x)<=100)))
    throw Error('Invalid Godcode world file.');
}
async function openFile(file){
  try{
    if(file.size>500000)throw Error('Select a world file under 500 KB.');
    let text=await file.text(),s=text,d=null,index=selected;
    if(text.trimStart().startsWith('{')||file.name.endsWith('.json')){
      d=JSON.parse(text);validate(d);s=d.script;index=d.index;
    }
    let name=s===worlds[index].original?worlds[index].name:'Custom Universe';
    if(runProgram(s,index,d?d.seed:7531,name,d)){
      worlds[index].running=s;worlds[index].title=name;setEditor(d?d.draft:s);
      flash(d?'World restored · Press play to continue':'Script loaded');draw();
    }else if(!d&&text.length<=32768){setEditor(s);showCode(true)}
  }catch(err){flash(err instanceof SyntaxError?'Could not read this JSON file.':err.message)}
}
function connect(){
  on('save',saveWorld);on('open',()=>$('pick').click());on('photo',photo);
  $('pick').onchange=e=>{const f=e.target.files[0];if(f)openFile(f);e.target.value=''};
  on('help',()=>$('guideBox').showModal());on('close',()=>$('guideBox').close());
  on('lang',()=>{
    const hi=$('hiGuide').hidden;$('hiGuide').hidden=!hi;$('enGuide').hidden=hi;
    $('lang').textContent=hi?'English':'हिन्दी';$('guideTitle').textContent=hi?'इस्तेमाल कैसे करें':'Quick guide';
  });
  on('expand',focus);on('zoom',()=>{let p=camera[3];camera=home.slice();setPalette(p)});
  on('minus',()=>zoomBy(1/1.2));on('plus',()=>zoomBy(1.2));
  on('play',toggle);on('origin',()=>{dir=1;timeTo(0)});
  on('reverse',()=>{if(t===0&&dir>0)t=limit;dir*=-1;playing=true;transport()});
  on('step',()=>timeTo(t+1/30));
  $('seek').oninput=e=>timeTo(Number(e.target.value));
  $('speed').onchange=e=>speed=+e.target.value;
  for(let k of ['gravity','spin','chaos'])$(k).oninput=updateLaws;
  all('#brushes button').forEach((b,i)=>b.onclick=()=>setBrush(i));
  for(let [i,p] of paintList.entries()){
    let b=document.createElement('button');b.style.background='linear-gradient(140deg,'+p[1]+')';
    b.setAttribute('aria-label',p[0]);b.title=p[0];b.onclick=()=>setPalette(i);$('paints').append(b);
  }
  on('controlTab',()=>showCode(false));on('codeTab',()=>showCode(true));
  on('newCode',()=>{setEditor(str(E.starter()));report('Press Run to try the starter program.')});
  on('restore',()=>{setEditor(worlds[selected].original);report('Press Run to reload the original world.')});
  on('run',execute);
  code.addEventListener('input',()=>{worlds[selected].draft=code.value;highlight()});
  code.addEventListener('scroll',syncScroll);
  code.addEventListener('keydown',e=>{
    if(e.key==='Tab'){e.preventDefault();code.setRangeText('  ',code.selectionStart,code.selectionEnd,'end');code.dispatchEvent(new Event('input'))}
  });
  on('reset',()=>{if(runProgram(script,selected,7531,title))flash('World reset')});
  on('remix',()=>{
    let prev=camera[3];
    if(!runProgram(script,selected,Math.floor(Math.random()*4294967295),title))return;
    camera[1]=(camera[1]+Math.random()*76-38)%360;
    setPalette((prev+1+Math.floor(Math.random()*5))%6);
    setLaws([.77+.4*Math.random(),.4+Math.random()*1.7,Math.random()*.43]);
    flash('New variation · Save to keep it');
  });
  window.addEventListener('keydown',e=>{
    if($('guideBox').open)return;
    if((e.ctrlKey||e.metaKey)&&e.key==='Enter'&&!$('editor').hidden){e.preventDefault();execute();return}
    if(e.target.matches('input,textarea,select')||e.ctrlKey||e.metaKey||e.altKey)return;
    if(e.key==='Escape'&&document.body.classList.contains('focus'))focus();
    if(e.key.toLowerCase()==='f')focus();
    if(e.key===' '&&!e.target.matches('button')){e.preventDefault();toggle()}
    if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();timeTo(t+(e.key==='ArrowRight'?1:-1))}
  });
}
async function boot(){
  const base='__EMBED_MODULE__';
  const binary=Uint8Array.from(atob(base),s=>s.charCodeAt(0));
  let wasm=await WebAssembly.instantiate(binary,{math:Math});
  E=wasm.instance.exports;bytes=new Uint8Array(E.memory.buffer);
  $('reference').textContent=str(E.guide());connect();
  for(let i=0;i<6;++i){
    let s=str(E.example(i,2)),name=str(E.example(i,0)),label=str(E.example(i,1));
    worlds.push({name,label,original:s,running:s,draft:s,title:name});
    let button=document.createElement('button');button.className='scene';button.title=name;
    let pic=document.createElement('canvas');pic.width=240;pic.height=158;
    let err=compile(s,7531);if(err)throw Error(err);
    let p=E.render(240,158,1.4);
    if(!p)throw Error(errorText());
    pic.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(E.memory.buffer,p,240*158*4),240,158),0,0);
    let span=document.createElement('span');span.textContent=label;
    button.append(pic,span);button.onclick=()=>choose(i);$('gallery').append(button);
  }
  ready=true;resize();choose(0);draw();$('loading').hidden=true;
  new ResizeObserver(resize).observe($('viewport'));last=performance.now();requestAnimationFrame(tick);
}
boot().catch(err=>{$('loading').hidden=false;$('loading').textContent='Open this file in a browser with JavaScript and WebAssembly enabled. '+err.message});
</script>
</body>
</html>
)LAB";}
#endif
