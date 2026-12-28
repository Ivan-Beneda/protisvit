#include "Optics.h"
#include <iostream>
#include <stdexcept>
#include <iomanip>

using namespace V6;
int errors=0;
void Expect(bool condition,int level,const char* note)
{
    if (!condition)
    {
        ++errors;
        std::cerr << "Salon " << level+1 << " " << note << "\n";
    }
}
int main()
{
    for (int room=0;room<Rooms;++room)
    for (const Difficulty mode : { Difficulty::Studio, Difficulty::Public, Difficulty::Inverted })
    {
        Run at;
        at.room=room;
        at.mode=mode;
        Projection p;
        p.begin(at,{});
        auto& s=p.site;
        Expect(Ground(p.pos,s.slide(p.pos,{}))<.001,room,"embedded at start");
        Expect(Ground(s.exit,s.slide(s.exit,{}))<80.,room,"exit obstructed");
        Expect((s.plateNormal.squared()>.99),room,"plate normal");
        const auto film=p.cast(s.plate+s.plateNormal*267.,-s.plateNormal);
        Expect(film.end().kind==Target::Film,room,"unreadable plate");
        for (auto& m : s.machines) m.active=m.kind==Creature::Sentinel;
        for (auto& m : s.mirrors)
        {
            Expect(m.normal().squared()>.99,room,"bad mirror normal");
            Expect(!m.alignedNow(),room,"mirror already aligned");
            m.stop=m.home; m.angle=0.;
        }
        for (int k=0;k<int(s.rails.size());++k)
        {
            auto& line=s.rails[k];
            const auto glass=s.mirrors[line.mirrors[0]].p;
            Expect(Ground(line.pad,s.slide(line.pad,{}))<.001,room,"pad obstructed");
            auto path=p.cast(line.pad.at(Eye),(glass-line.pad.at(Eye)).unit());
            const bool ok=path.count==line.count+1 &&
                ((line.sentinel>=0 && path.end().id==line.sentinel && path.end().kind==Target::Core) ||
                 (line.sentinel<0 && path.end().id==k && path.end().kind==Target::Relay));
            Expect(ok,room,"nominal path misses");
            if (!ok)
            {
                std::cerr << " line " << k << " rays " << path.count << "\n";
                for (int j=0;j<path.count;++j)
                {
                    const auto& leg=path.legs[j];
                    std::cerr << "  " << int(leg.kind) << " #" << leg.id << " "
                              << leg.to.x << " " << leg.to.y << " " << leg.to.z << "\n";
                }
            }
        }
    }
    std::cout << "Optics test errors " << errors << "\n";
    return errors ? 1 : 0;
}
