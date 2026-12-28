// A ray sees finite mirror plates and physical cover. Sending a calibration cue
// does not open a shutter. The emitted pulse must hit the round port itself.
#include "Optics.h"
#include <limits>

namespace V6
{
namespace
{
constexpr double Far=80000.;
bool Interval(double from,double ray,double a,double b,double& nearT,double& farT)
{
    if (std::abs(ray)<1.e-7) return from>=a && from<=b;
    double lo=(a-from)/ray, hi=(b-from)/ray;
    if (hi<lo) std::swap(lo,hi);
    nearT=std::max(nearT,lo);
    farT=std::min(farT,hi);
    return nearT<=farT;
}
double BoxRay(Vec p,Vec d,Vec a,Vec b,double distance)
{
    double first=.04, last=distance;
    return Interval(p.x,d.x,a.x,b.x,first,last) && Interval(p.y,d.y,a.y,b.y,first,last) &&
        Interval(p.z,d.z,a.z,b.z,first,last) ? first : distance;
}
double SphereRay(Vec p,Vec d,Vec center,double radius)
{
    const Vec r=center-p;
    const double t=r.dot(d), b=radius*radius-r.squared()+t*t;
    if (b<0. || t<=.01) return Far;
    return std::max(.03,t-std::sqrt(b));
}
double PlaneRay(Vec p,Vec d,Vec center,Vec n,double w,double h,bool doubleSided)
{
    const double z=n.dot(d);
    if (std::abs(z)<.001 || (!doubleSided && z>-.05)) return Far;
    const double t=(center-p).dot(n)/z;
    if (t<.08) return Far;
    const Vec local=p+d*t-center;
    return std::abs(local.dot(n.right()))<=w && std::abs(local.z)<=h ? t : Far;
}
void Resolve(Vec& p,Vec a,Vec b,double radius)
{
    const double x=std::clamp(p.x,a.x,b.x), y=std::clamp(p.y,a.y,b.y);
    const Vec delta{p.x-x,p.y-y};
    const double length=delta.length();
    if (length>=radius) return;
    if (length>.001) { p+=delta*(radius/length-1.); return; }
    const double nearest=std::min({p.x-a.x,b.x-p.x,p.y-a.y,b.y-p.y});
    if (nearest==p.x-a.x) p.x=a.x-radius;
    else if (nearest==b.x-p.x) p.x=b.x+radius;
    else if (nearest==p.y-a.y) p.y=a.y-radius;
    else p.y=b.y+radius;
}
}

bool Salon::indoors(Vec p,double gap) const
{
    return p.x>=gap && p.x<=width-gap && std::abs(p.y)<=breadth*.5-gap && p.z<ceiling;
}
double Salon::wall(Vec o,Vec d,double limit) const
{
    double a=0., b=limit;
    if (!Interval(o.x,d.x,0,width,a,b) ||
        !Interval(o.y,d.y,-breadth*.5,breadth*.5,a,b) ||
        !Interval(o.z,d.z,-.5,ceiling,a,b)) return 0.;
    for (const Solid& solid : plan) if (solid.obstruction)
        b=BoxRay(o,d,solid.lower(),solid.upper(),b);
    return b;
}
Vec Salon::slide(Vec p,Vec delta,double radius,bool furniture) const
{
    const int steps=std::clamp(int(delta.length()/std::max(4.,radius*.65))+1,1,18);
    for (int i=0;i<steps;++i)
    {
        p+=delta/double(steps);
        for (int pass=0;pass<2;++pass)
        {
            for (const Solid& solid : plan)
            {
                if (!solid.obstruction || (!furniture && solid.upper().z<80.)) continue;
                Resolve(p,solid.lower(),solid.upper(),radius);
            }
            for (const Reflector& m : mirrors)
            {
                const Vec offset=p-m.p;
                const Vec axis=m.normal().right();
                const Vec anchor=m.p+axis*std::clamp(offset.dot(axis),-MirrorHalf,MirrorHalf);
                const Vec side=(p-anchor).flat();
                if (side.length()<radius+19.)
                    p=anchor.at(p.z)+(side.length()>.01 ? side.unit() : m.normal())*(radius+19.);
            }
            for (const Rail& rail : rails)
            {
                const Vec side=(p-rail.socket).flat();
                if (side.length()<radius+63.)
                    p=rail.socket.at(p.z)+(side.length()>.01 ? side.unit() : Vec(-1,0))*(radius+63.);
            }
            p.x=std::clamp(p.x,radius,width-radius);
            p.y=std::clamp(p.y,radius-breadth*.5,breadth*.5-radius);
        }
    }
    return p;
}

int Beam::mirror(int order) const
{
    int n=0,last=-1;
    for (int i=0;i<count;++i) if (legs[i].kind==Target::Mirror)
    {
        last=legs[i].id;
        if (n++==order) return last;
    }
    return last;
}
int Projection::focusedMirror() const
{
    if (!preview.count || preview.legs[0].kind!=Target::Mirror) return -1;
    return preview.mirror(selected<0 ? 9 : selected);
}
bool Projection::nearPad(int line) const
{
    return line>=0 && line<int(site.rails.size()) && Ground(pos,site.rails[line].pad)<85.;
}
bool Projection::guarded(int line) const
{
    if (line<0 || line>=int(site.rails.size())) return false;
    const int id=site.rails[line].sentinel;
    return id>=0 && site.machines[id].hits>0;
}
bool Projection::scheduled(int line) const
{
    if (line<0 || line>=int(site.rails.size()) || site.rails[line].open) return false;
    if (site.index==LastRoom) return line+1==phase;
    return site.index!=4 || line==0 || site.rails[0].open;
}
int Projection::activeRail() const
{
    int chosen=-1;
    double rank=Far;
    for (int i=0;i<int(site.rails.size());++i) if (scheduled(i))
    {
        const double n=Ground(pos,site.rails[i].pad);
        if (n<rank) { rank=n; chosen=i; }
    }
    return chosen;
}
bool Projection::clear(Vec a,Vec b) const
{
    const double distance=Range(a,b);
    return site.wall(a,(b-a).unit(),distance)>=distance-.1;
}

Vec Projection::sight() const
{
    const Vec manual=forward();
    if (aim<.15 || !settings.steadyAim) return manual;
    double best=1.e6;
    Vec choice=manual;
    auto consider=[&](Vec p,double tolerance,double weight)
    {
        const Vec to=(p-origin()).unit();
        const double dot=manual.dot(to);
        if (dot<std::cos(Radian*tolerance) || !clear(origin(),p)) return;
        const double edge=(1.-dot)*weight;
        if (edge<best) { best=edge; choice=to; }
    };
    for (int i=0;i<int(site.rails.size());++i)
    {
        const auto& rail=site.rails[i];
        if (!scheduled(i)) continue;
        consider(site.mirrors[rail.mirrors[0]].p,nearPad(i) ? 8. : 3.8,.46);
    }
    if (!photographed()) consider(site.plate,3.8,.8);
    const double aimAngle=settings.mode==Difficulty::Studio ? 5. : 2.45;
    for (const auto& unit : site.machines) if (unit.alive() && !unit.guard)
        consider(unit.weak(),aimAngle,1.);
    return Interp(manual,choice,Smooth((aim-.15)*2.1)).unit();
}

Beam Projection::cast(Vec start,Vec direction) const
{
    Beam result;
    direction=direction.unit();
    if (direction.squared()<.9) return result;
    int previous=-1;
    for (int depth=0;depth<4;++depth)
    {
        Strike s{start,{},{},Target::Wall,-1};
        double length=site.wall(start,direction,Far);
        auto choose=[&](double t,Target kind,int id,Vec normal=Vec())
        {
            if (t>=length) return;
            length=t; s.kind=kind; s.id=id; s.normal=normal;
        };
        for (int i=0;i<int(site.mirrors.size());++i)
        {
            if (i==previous) continue;
            const auto& mirror=site.mirrors[i];
            const Vec n=mirror.normal();
            choose(PlaneRay(start,direction,mirror.p,n,MirrorHalf,MirrorTall,true),
                   Target::Mirror,i,n);
        }
        if (!photographed())
            choose(PlaneRay(start,direction,site.plate,site.plateNormal,76.,71.,false),
                   Target::Film,site.index,site.plateNormal);
        for (int i=0;i<int(site.rails.size());++i)
        {
            const auto& rail=site.rails[i];
            if (guarded(i) || rail.open) continue;
            choose(SphereRay(start,direction,rail.socket,72.),Target::Relay,i);
        }
        for (int i=0;i<int(site.machines.size());++i)
        {
            const auto& enemy=site.machines[i];
            if (!enemy.alive()) continue;
            const double hull=SphereRay(start,direction,enemy.p,enemy.hullRadius());
            const double eye=SphereRay(start,direction,enemy.weak(),enemy.weakRadius());
            const bool strong=eye<length;
            if (enemy.guard && (!depth || enemy.kind==Creature::Orrery))
                choose(std::min(eye,hull),Target::Armour,i);
            else if (strong)
                choose(std::min(eye,hull),Target::Core,i);
            else
                choose(hull,Target::Plate,i);
        }
        s.to=start+direction*length;
        result.legs[result.count++]=s;
        if (s.kind!=Target::Mirror) break;
        previous=s.id;
        direction=(direction-s.normal*(2.*direction.dot(s.normal))).unit();
        start=s.to+direction*.10;
    }
    return result;
}
}
