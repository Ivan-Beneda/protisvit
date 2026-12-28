#include "Optics.h"

namespace V6
{
Vec Machine::weak() const
{
    const Vec nose=(watch-p).flat().unit();
    if (kind==Creature::Orrery)
    {
        const double a=clock*.83;
        return p+Vec(std::cos(a)*94.,std::sin(a)*94.,std::sin(a*1.63)*88.);
    }
    const double forward=kind==Creature::Kite ? 34. : kind==Creature::Crab ? 42. : 3.;
    return p+nose*forward+Vec(0,0,kind==Creature::Crab ? 23. : 0.);
}
double Machine::hullRadius() const
{
    switch(kind)
    {
    case Creature::Orrery: return 194.;
    case Creature::Crab: return 86.;
    case Creature::Sentinel: return 95.;
    default: return 68.;
    }
}
double Machine::weakRadius() const
{
    return kind==Creature::Crab ? 37. : kind==Creature::Orrery ? 53. :
        kind==Creature::Sentinel ? 49. : 31.;
}
double Machine::charge() const
{
    switch(kind)
    {
    case Creature::Orrery: return 1.24;
    case Creature::Crab: return .84;
    case Creature::Sentinel: return 1.05;
    default: return .92;
    }
}
void Projection::advanceMachines(double dt)
{
    const double tempo=guide ? .74 : settings.mode==Difficulty::Inverted ? 1.31 : 1.;
    for (int id=0;id<int(site.machines.size());++id)
    {
        auto& m=site.machines[id];
        if (!m.active) continue;
        m.flash=std::max(0.,m.flash-dt);
        if (!m.alive())
        {
            if (m.death>=0.) m.death+=dt;
            continue;
        }
        m.clock+=dt*.98;
        m.stagger=std::max(0.,m.stagger-dt);
        const double elapsed=dt*(m.stagger>0. ? .12 : 1.);
        const Vec toPlayer=(pos-m.p).flat();
        const double range=toPlayer.length();
        const Vec view=toPlayer.unit();
        const bool right=(id&1)!=0;
        const double seed=m.clock*.71+id*1.89;
        const bool clearNow=clear(m.p,origin());
        const bool preparing=m.boil>0.;
        const bool boss=m.kind==Creature::Orrery;
        if (!preparing || m.boil<m.charge()*.35) m.watch=origin();
        if (m.kind==Creature::Kite || m.kind==Creature::Crab)
        {
            const bool hopper=m.kind==Creature::Crab;
            const double comfortable=hopper ? 311. : 979.+88.*std::sin(seed);
            Vec heading=view*std::clamp((range-comfortable)/260.,-1.,1.);
            heading+=view.right()*((right ? 1. : -1.)*(clearNow ? .68 : 1.)*
                                   (hopper ? .17 : std::sin(seed*.89)));
            if (!clearNow)
            {
                const double turn=right ? 1. : -1.;
                heading=view*.68+view.right()*turn;
                for (int attempt=0;attempt<6;++attempt)
                {
                    const Vec way=view.turned((attempt%2 ? -1. : 1.)*turn*(28.+attempt*19.));
                    const Vec trial=site.slide(m.p,way*180.,61.,hopper);
                    if (Ground(m.p,trial)>149. && clear(trial,origin())) { heading=way; break; }
                }
            }
            for (int k=0;k<int(site.machines.size());++k)
            {
                if (k==id || !site.machines[k].alive()) continue;
                const Vec offset=(m.p-site.machines[k].p).flat();
                heading+=offset.unit()*Sat((273.-offset.length())/144.);
            }
            if (heading.squared()>1.) heading=heading.unit();
            m.dest=heading*((hopper ? 225. : 262.)*tempo*(preparing ? .068 : 1.));
            m.velocity=Interp(m.velocity,m.dest,1.-std::exp(-elapsed*4.));
            m.p=site.slide(m.p,m.velocity*elapsed,hopper ? 64. : 82.,hopper);
            const Vec away=(m.p-pos).flat();
            if (away.length()<147. && away.length()>.01)
                m.p=site.slide(m.p,away.unit()*(147.-away.length()),65.,hopper);
            m.p.z=hopper ? 96.+std::sin(seed*11.)*2.9 :
                std::max(167.,m.anchor.z+45.*std::sin(seed*1.7)+17.*std::sin(seed*.74));
            m.roll=std::clamp(-m.velocity.dot(view.right())*.048,-17.,17.);
        }
        else if (boss)
        {
            m.p.z=m.anchor.z+26.*std::sin(m.clock*.93);
            m.roll=12.*std::sin(seed);
        }
        if (preparing)
        {
            m.boil+=elapsed*(guide ? .80 : 1.);
            if (m.boil>=m.charge())
            {
                attack(m,id);
                m.boil=0.;
                ++m.cycle;
                m.timer=((boss ? 1.51 : m.kind==Creature::Sentinel ? 2.71 : 2.16)
                    +.29*std::sin(m.clock*.49))/tempo;
            }
        }
        else
        {
            m.timer=std::max(0.,m.timer-elapsed);
            const bool ready=range<(m.kind==Creature::Crab ? 565. : boss ? 3590. : 2720.) &&
                (boss || clear(m.p,origin()));
            if (m.timer<=0. && ready && m.stagger<=0.)
            {
                m.boil=.001;
                m.watch=origin();
                push(Response::Warning,m.p,id,boss ? 1.3 : .78);
            }
        }
    }
}

void Projection::attack(Machine& unit,int id)
{
    const bool boss=unit.kind==Creature::Orrery, walker=unit.kind==Creature::Crab;
    if (walker || (boss && unit.cycle%2==1))
    {
        lastPressure=time;
        surges.push_back({unit.p.at(0),16.,boss ? 3460. : 786.,boss ? 875. : 635.,
                          boss ? 27 : 21,false});
        push(Response::Shock,unit.p,id,boss ? 1.33 : .9);
        if (walker || phase==0) return;
    }
    const int wings=boss || unit.kind==Creature::Sentinel ? 1 : 0;
    for (int n=-wings;n<=wings;++n)
    {
        const double speed=(boss ? 1110. : 893.)*(guide ? .83 : settings.mode==Difficulty::Inverted ? 1.15 : 1.);
        const Vec heading=(unit.watch-Vec(0,0,46.)-unit.p).unit().turned(n*9.);
        darts.push_back({unit.p,unit.p,heading*speed,boss ? 21. : 15.,4.7,id,boss ? 20 : 16});
    }
    push(Response::Jet,unit.p,id,boss ? 1.27 : .78);
}
void Projection::injectDamage(Vec source,int strength)
{
    if (goal || state!=Outcome::Active || grace>0. || dash>.028) return;
    damageFrom=source;
    lastHit=time;
    wound=.57;grace=guide ? 1.12 : .74;
    roomDamage=true;
    health=std::max(0.,health-strength*(guide ? .51 : settings.mode==Difficulty::Inverted ? 1.28 : 1.));
    push(Response::Damage,source,-1,strength/18.);
    if (health<=0.)
    {
        ++run.falls;
        state=Outcome::Blank;
    }
}
void Projection::transit(double dt)
{
    for (auto& d : darts)
    {
        d.last=d.p;
        d.p+=d.velocity*dt;
        d.life-=dt;
        const Vec heading=d.velocity.unit();
        const double distance=Range(d.last,d.p);
        if (site.wall(d.last,heading,distance)<distance-.01 || !site.indoors(d.p,0.) || d.p.z<.1)
        {
            d.life=0.;
            push(Response::Plate,d.p,-1,.29);
            continue;
        }
        bool blocked=false;
        for (auto& m : site.mirrors)
        {
            const Vec n=m.normal(), delta=d.p-m.p;
            if (std::abs(delta.dot(n))<d.radius+18. &&
                std::abs(delta.dot(n.right()))<MirrorHalf && std::abs(delta.z)<MirrorTall)
            {
                m.flash=.21; blocked=true;
                push(Response::Bounce,d.p,-1,.52);
                break;
            }
        }
        if (blocked) { d.life=0.; continue; }
        const Vec nearest=d.last+heading*std::clamp((pos-d.last).flat().dot(heading),0.,distance);
        if (Ground(nearest,pos)<Body+d.radius && d.p.z>=pos.z-d.radius && d.p.z<=pos.z+184.+d.radius)
        {
            injectDamage(site.machines[d.source].p,d.strength);
            d.life=0.;
        }
    }
    for (auto& ring : surges)
    {
        ring.radius+=ring.speed*dt;
        const double margin=Ground(ring.center,pos)-ring.radius;
        if (!ring.applied && std::abs(margin)<38.)
        {
            if (pos.z<43.) injectDamage(ring.center,ring.strength);
            ring.applied=true;
        }
    }
    darts.erase(std::remove_if(darts.begin(),darts.end(),[](const auto& d)
        { return d.life<=0.; }),darts.end());
    surges.erase(std::remove_if(surges.begin(),surges.end(),[](const auto& r)
        { return r.radius>r.limit; }),surges.end());
}
}
