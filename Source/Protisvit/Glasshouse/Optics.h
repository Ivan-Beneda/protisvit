// The glasshouse simulation is renderer independent. One unit is one centimetre.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace V6
{
inline constexpr double Pi = 3.141592653589793, Tau = Pi*2., Radian = Pi/180.;
inline constexpr int Rooms = 6, Cells = 6, LastRoom = Rooms-1, FullFilm = (1<<Rooms)-1;
inline constexpr double Eye = 156., Body = 34., MirrorHalf = 107., MirrorTall = 113.;
inline double Sat(double x) { return std::clamp(x,0.,1.); }
inline double Smooth(double x) { x = Sat(x); return x*x*(3.-2.*x); }
inline double Toward(double v, double w, double delta)
{
    return v+std::clamp(w-v, -delta, delta);
}
inline double Wrap(double angle)
{
    return angle - 360.*std::floor((angle+180.)/360.);
}
inline int Population(int mask)
{
    int total=0;
    for (int i=0;i<Rooms;++i) total+=(mask>>i)&1;
    return total;
}

struct Vec
{
    double x{},y{},z{};
    constexpr Vec() = default;
    constexpr Vec(double a,double b,double c=0.) : x(a),y(b),z(c) {}
    Vec operator-() const { return {-x,-y,-z}; }
    Vec operator+(Vec v) const { return {x+v.x,y+v.y,z+v.z}; }
    Vec operator-(Vec v) const { return {x-v.x,y-v.y,z-v.z}; }
    Vec operator*(double k) const { return {x*k,y*k,z*k}; }
    Vec operator/(double k) const { return *this*(1./k); }
    Vec& operator+=(Vec v) { return *this=*this+v; }
    Vec& operator-=(Vec v) { return *this=*this-v; }
    double dot(Vec v) const { return x*v.x+y*v.y+z*v.z; }
    Vec cross(Vec v) const { return {y*v.z-z*v.y, z*v.x-x*v.z, x*v.y-y*v.x}; }
    double squared() const { return dot(*this); }
    double length() const { return std::sqrt(squared()); }
    Vec flat() const { return {x,y}; }
    Vec at(double h) const { return {x,y,h}; }
    Vec unit() const { const double n=length(); return n<.000001 ? Vec() : *this/n; }
    double yaw() const { return std::atan2(y,x)/Radian; }
    double pitch() const { return std::atan2(z,std::hypot(x,y))/Radian; }
    Vec left() const { return {y,-x,0}; }
    Vec right() const { return {-y,x,0}; }
    Vec turned(double a) const
    {
        const double s=std::sin(a*Radian), c=std::cos(a*Radian);
        return {x*c-y*s, x*s+y*c,z};
    }
};
inline Vec Forward(double yaw,double pitch=0.)
{
    yaw*=Radian; pitch*=Radian;
    const double c=std::cos(pitch);
    return {c*std::cos(yaw), c*std::sin(yaw), std::sin(pitch)};
}
inline Vec Interp(Vec a,Vec b,double t) { return a+(b-a)*t; }
inline double Range(Vec a,Vec b) { return (a-b).length(); }
inline double Ground(Vec a,Vec b) { return (a-b).flat().length(); }

enum class Fixture : uint8_t { Column, Wing, Wall, Case, Bench, Garden, Pool, Fold, Spiral, Harp, Astrolabe };
enum class Creature : uint8_t { Kite, Crab, Sentinel, Orrery };
enum class Target : uint8_t { Air, Wall, Mirror, Relay, Core, Plate, Armour, Film };
enum class Difficulty : uint8_t { Studio, Public, Inverted };
enum class Outcome : uint8_t { Active, Blank, Exit, Reunion, Negative };
enum class Response : uint8_t
{
    Pulse, Bounce, Lock, Plate, Deflected, Burn, Charge, Rotate, Align, Film, Shock,
    Warning, Jet, Hit, Shatter, Damage, Repair, Gate, Step, Jump, Dash, Awaken, Victory
};
enum class Cue : uint8_t
{
    Ready, Wake, Reflection, Anchor, Mirror, Adjust, AdjustSecond, Shoot, Shield,
    Aim, Wind, Film, Steady, Escape, Walk, Jump, Move, Cool, Exit, Expose
};

struct Controls
{
    double drive{},strafe{},yaw{},pitch{};
    bool fire{},focus{},run{},jump{},dash{},vent{},use{},cycle{};
    int turn{};
    void releaseEdges() { jump=dash=vent=use=cycle=false; turn=0; yaw=pitch=0.; }
};
struct Settings
{
    Difficulty mode=Difficulty::Public;
    bool steadyAim=true, toggleFocus=false, reduceMotion=false, invert=false;
};

struct Solid
{
    Fixture shape;
    Vec center,half;
    bool obstruction=true;
    Vec lower() const { return center-half; }
    Vec upper() const { return center+half; }
};

struct Reflector
{
    Vec p, aligned;
    int rail=0, stop=0, home=0;
    double angle=0., flash=0.;
    Vec normal() const { return aligned.turned(angle*12.); }
    double offset() const { return double(stop-home); }
    bool alignedNow() const { return stop==home && std::abs(angle)<.065; }
    void rotate(int n) { stop=(stop+7+std::clamp(n,-1,1))%7; }
};

struct Rail
{
    Vec pad, socket;
    std::array<int,2> mirrors{};
    int count=1, sentinel=-1;
    bool open=false;
    double pulse=0., age=0.;
};

struct Machine
{
    Creature kind;
    Vec anchor,p,dest,velocity,watch;
    int phase=0,rail=-1,hits=0,maxHits=0,cycle=0;
    double size=1., clock=0., timer=0.,boil=0.,flash=0.,death=-1.,roll=0.,stagger=0.;
    bool active=false, guard=false;
    bool alive() const { return active && hits>0; }
    Vec weak() const;
    double hullRadius() const;
    double weakRadius() const;
    double charge() const;
};
struct Dart
{
    Vec p,last,velocity;
    double radius=0.,life=0.;
    int source=-1, strength=0;
};
struct Surge
{
    Vec center;
    double radius=0.,limit=0.,speed=0.;
    int strength=0;
    bool applied=false;
};
struct Strike
{
    Vec from,to,normal;
    Target kind=Target::Air;
    int id=-1;
};
struct Beam
{
    std::array<Strike,5> legs{};
    int count=0;
    const Strike& end() const { return legs[count>0 ? count-1 : 0]; }
    bool banked() const { return count>1; }
    int mirror(int order=0) const;
};
struct Event
{
    Response sound;
    Vec p;
    int id;
    double amount;
};

struct Salon
{
    int index=0;
    double width=4000.,breadth=2650.,ceiling=935.;
    Vec start, exit, plate, plateNormal;
    double heading=0.;
    std::vector<Solid> plan;
    std::vector<Reflector> mirrors;
    std::vector<Rail> rails;
    std::vector<Machine> machines;
    static Salon Compose(int room,Difficulty mode);
    void piece(Fixture kind,Vec origin,Vec size,bool wall=true);
    int line(Vec pad,Vec left,Vec socket,int offset,int stop=0,Vec other={},int spin=0);
    int spawn(Creature kind,Vec anchor,int stage=0,int rail=-1);
    bool indoors(Vec p,double gap=Body) const;
    double wall(Vec origin,Vec ray,double limit) const;
    Vec slide(Vec p,Vec delta,double radius=Body,bool furniture=true) const;
};

struct Run
{
    int room=0, film=0, flawless=0, falls=0, kills=0, banks=0, shots=0;
    double time=0.;
    Difficulty mode=Difficulty::Public;
    bool complete=false;
};
struct Archive
{
    int plates=0, finishes=0, alternate=0;
    std::array<double,3> records{};
    Run resume;
    bool exists=false;
    void finish(const Run& run);
};

struct Projection
{
    Salon site;
    Settings settings;
    Run run, entry;
    Outcome state=Outcome::Active;
    Vec pos, velocity, damageFrom, dashVector;
    double time=0., yaw=0.,pitch=0.,rise=0.,cooldown=0.,stride=0.,pace=0.,aim=0.;
    double health=100.,lastHit=-20.,grace=0.,dash=0.,fatigue=0.,jumpAge=0.;
    double heat=0.,recover=0.,lockout=0.,charge=0.,recoil=0.,scan=0.,filmAt=-12.;
    double intro=0.,awakeAt=0.,phaseAge=0.,gateAge=0.,marker=0.,wound=0.,hintAge=0.;
    int ammo=Cells, phase=0, selected=0, reached=0, recordsAtDoor=0, lastRail=-1;
    bool awake=false,goal=false,closeUp=false,held=false,missed=false,roomDamage=false;
    bool guide=false;
    Cue cue=Cue::Ready;
    Beam preview, trace;
    double trail=0.,stepClock=0.,lastPressure=-20.,lastShot=-20.;
    std::vector<Dart> darts;
    std::vector<Surge> surges;
    std::vector<Event> events;
    void begin(Run at,const Settings& options);
    void advance(const Controls& keys,double dt);
    Run checkpoint() const;
    Vec origin() const { return pos + Vec(0,0,Eye); }
    Vec forward() const { return Forward(yaw,pitch); }
    double gap() const { return Ground(pos,site.exit); }
    bool photographed() const { return (run.film & (1<<site.index))!=0; }
    int opponents() const;
    int remaining() const;
    int activeRail() const;
    int focusedMirror() const;
    bool scheduled(int line) const;
    bool nearPad(int line) const;
    bool guarded(int line) const;
    bool clear(Vec a,Vec b) const;
    Vec sight() const;
    Beam cast(Vec start,Vec direction) const;
    void push(Response type,Vec p,int id=-1,double amount=1.);
    void injectDamage(Vec source,int strength);
private:
    void motion(const Controls& keys,double dt);
    void reserve(const Controls& keys,double dt);
    void expose(const Controls& keys,double dt);
    void awaken();
    void release(int stage);
    void pulse(const Beam& path);
    void strike(int id,bool core,bool reflected);
    void unseal(int line);
    void advanceMachines(double dt);
    void attack(Machine& unit,int id);
    void transit(double dt);
    void progress(const Controls& keys,double dt);
    void guidance();
};
}
