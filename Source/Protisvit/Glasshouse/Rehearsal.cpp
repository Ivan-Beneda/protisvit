#include "Rehearsal.h"
#include <queue>
#include <utility>
#include <limits>

namespace V6
{
namespace
{
bool corridor(const Salon& s,Vec from,Vec to)
{
    const Vec delta=(to-from).flat();
    const int n=std::max(1,int(delta.length()/25.)+1);
    for (int i=1;i<=n;++i)
    {
        const Vec a=from+delta*(double(i)/n);
        if (!s.indoors(a,Body) || Ground(a,s.slide(a,{},Body+5.))>1.5) return false;
    }
    return true;
}
}
void Visitor::route(const Salon& s,Vec from,Vec to)
{
    path.clear();
    there=to;
    if (corridor(s,from,to)) { path.push_back(to); return; }
    constexpr double stride=72.;
    const int nx=int(s.width/stride),ny=int(s.breadth/stride);
    auto point=[&](int i) { return Vec((i%nx+.5)*stride,(i/nx+.5)*stride-s.breadth*.5); };
    auto cell=[&](Vec p)
    {
        return std::clamp(int(p.x/stride),0,nx-1)+
            nx*std::clamp(int((p.y+s.breadth*.5)/stride),0,ny-1);
    };
    const int begin=cell(from);
    using Node=std::pair<double,int>;
    std::priority_queue<Node,std::vector<Node>,std::greater<Node>> open;
    std::vector<int> parent(nx*ny,-1);
    std::vector<double> cost(nx*ny,std::numeric_limits<double>::max());
    std::vector<bool> done(nx*ny,false);
    cost[begin]=0.;
    open.push({0.,begin});
    int best=begin;
    while (!open.empty())
    {
        const int node=open.top().second;
        open.pop();
        if (done[node]) continue;
        done[node]=true;
        const Vec a=node==begin ? from.flat() : point(node);
        if (Ground(a,to)<Ground(point(best),to)) best=node;
        if (Ground(a,to)<186. && corridor(s,a,to)) { best=node; break; }
        for (int y=-1;y<=1;++y)
        for (int x=-1;x<=1;++x)
        {
            const int n=node+x+y*nx;
            if (n<0 || n>=nx*ny || done[n] || std::abs(n%nx-node%nx)>1) continue;
            const Vec b=point(n);
            const double trial=cost[node]+Ground(a,b);
            if (trial>=cost[n] || !corridor(s,a,b)) continue;
            cost[n]=trial;parent[n]=node;
            open.push({trial+Ground(b,to),n});
        }
    }
    if (corridor(s,point(best),to)) path.push_back(to);
    for (int n=best;n!=begin && n>=0;n=parent[n]) path.push_back(point(n));
    if (path.empty()) path.push_back(to);
}

bool Visitor::look(const Projection& p,Controls& keys,Vec point,double dt,double tolerance)
{
    const Vec direction=point-p.origin();
    const double y=Wrap(direction.yaw()-p.yaw), z=direction.pitch()-p.pitch;
    const double speed=measured ? (p.closeUp ? 88. : 131.)*dt : (p.closeUp ? 152. : 221.)*dt;
    auto turn=[&](double delta)
    {
        double cap=speed;
        if (measured) cap=std::min(speed,std::max(dt*29.,std::abs(delta)*dt*9.5));
        return std::clamp(delta,-cap,cap);
    };
    keys.yaw=turn(y);
    keys.pitch=turn(z)*(p.settings.invert ? -1. : 1.);
    return std::abs(y)+std::abs(z)<tolerance;
}
bool Visitor::walk(const Projection& p,Controls& keys,Vec point,double threshold,double dt)
{
    const double d=Ground(p.pos,point);
    if (d<threshold && p.velocity.length()<110.) return true;
    if (path.empty() || Ground(there,point)>95. || reset<=0.)
    {
        route(p.site,p.pos,point);
        reset=.76;
    }
    while (path.size()>1 && (Ground(p.pos,path.back())<68. ||
           (Ground(p.pos,path[path.size()-2])<810. && corridor(p.site,p.pos,path[path.size()-2]))))
        path.pop_back();
    Vec next=path.empty() ? point : path.back();
    const bool ready=look(p,keys,next.at(Eye),dt,47.);
    const double dist=Ground(p.pos,next);
    if (ready && dist>12. && !(d<threshold*.84))
    {
        keys.run=dist>378.;
        keys.drive=1.;
    }
    return false;
}
int Visitor::seen(const Projection& p) const
{
    int chosen=-1;
    double priority=1.e7;
    for (int i=0;i<int(p.site.machines.size());++i)
    {
        const auto& m=p.site.machines[i];
        if (!m.alive() || m.guard) continue;
        const Vec to=m.weak()-p.origin();
        const auto beam=p.cast(p.origin(),to.unit());
        if (!beam.count || beam.end().id!=i ||
           (beam.end().kind!=Target::Core && beam.end().kind!=Target::Plate)) continue;
        const double rank=to.length()+(m.kind==Creature::Orrery ? 3800. : 0.)+
            std::abs(Wrap(to.yaw()-p.yaw))*3.9-(m.boil>0. ? 320. : 0.);
        if (rank<priority) { priority=rank;chosen=i; }
    }
    return chosen;
}
Controls Visitor::decide(const Projection& p,double dt)
{
    Controls k;
    time+=dt;reset-=dt;nextTurn-=dt;
    if (plan!=p.site.index)
    {
        plan=p.site.index;
        path.clear();reset=0.;
    }
    target=-1;
    for (const auto& wave : p.surges)
    {
        const double until=(Ground(wave.center,p.pos)-wave.radius)/wave.speed;
        if (until<.36 && until>.09 && p.pos.z<1.) k.jump=true;
    }
    const int visible=seen(p);
    if (visible>=0)
    {
        stage=1;target=visible;
        const Vec where=p.site.machines[visible].weak();
        const bool aimed=look(p,k,where,dt);
        k.focus=std::abs(k.yaw)<2.5;
        k.fire=aimed && p.pos.z<50.;
        k.vent=p.ammo<=1 && p.time-p.lastShot>.12;
        return k;
    }
    if (!p.awake)
    {
        stage=2;
        walk(p,k,p.site.rails[0].pad,56.,dt);
        return k;
    }
    const int rail=p.activeRail();
    if (rail>=0 && !p.goal)
    {
        target=rail;
        const auto& line=p.site.rails[rail];
        const Vec mirror=p.site.mirrors[line.mirrors[0]].p;
        if (!walk(p,k,line.pad,24.,dt))
        {
            stage=3;
            k.vent=p.ammo<3 && p.lockout<=0. && p.time-p.lastShot>.11;
            return k;
        }
        stage=4;
        const bool pointed=look(p,k,mirror,dt,.4);
        k.focus=std::abs(k.yaw)<2.5;
        if (pointed && p.aim>.78 && nextTurn<=0.)
        {
            const int glass=p.focusedMirror();
            if (glass>=0)
            {
                const auto& element=p.site.mirrors[glass];
                if (element.stop!=element.home)
                {
                    k.turn=element.stop<element.home ? 1 : -1;
                    nextTurn=measured?.435:.196;
                }
                else if (element.alignedNow())
                {
                    if (p.preview.end().kind==Target::Relay || p.preview.end().kind==Target::Core ||
                        p.preview.end().kind==Target::Plate) k.fire=true;
                    else
                    {
                        // A broad glancing return may need a small manual trim
                        // if the visitor stepped short of the engraved circle.
                        k.focus=false;
                        if (p.aim<.15) { k.drive=1.; reset=0.; }
                    }
                }
            }
        }
        return k;
    }
    if (!p.goal)
    {
        stage=5;
        for (const auto& m : p.site.machines) if (m.alive())
        {
            walk(p,k,m.p.flat(),204.,dt);
            return k;
        }
        return k;
    }
    if (collect && !p.photographed())
    {
        stage=6;
        const Vec at=p.site.plate;
        const auto shot=p.cast(p.origin(),(at-p.origin()).unit());
        if (shot.end().kind==Target::Film && Range(at,p.origin())<1460.)
        {
            const bool aimed=look(p,k,at,dt);
            k.focus=aimed || std::abs(k.yaw)<2.;
        }
        else walk(p,k,at+p.site.plateNormal*335.,71.,dt);
        return k;
    }
    stage=7;
    if (p.time-p.filmAt<(measured?1.31:.5)) return k;
    walk(p,k,p.site.exit-Vec(101,0),75.,dt);
    if (p.gap()<179.) k.use=true;
    return k;
}
}
