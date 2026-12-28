#include "Rehearsal.h"
#include <iostream>
#include <iomanip>
#include <string>
using namespace V6;
int main(int argc,char** argv)
{
    const int first=argc>1 ? std::stoi(argv[1]) : 0;
    const int last=argc>2 ? std::stoi(argv[2]) : LastRoom;
    const int rate=argc>3 ? std::stoi(argv[3]) : 60;
    const int sub=std::max(1,(120+rate-1)/rate);
    const auto mode=argc>4 ? Difficulty(std::stoi(argv[4])) : Difficulty::Public;
    const bool collect=argc>5 ? bool(std::stoi(argv[5])) : true;
    const bool verbose=argc>6 ? bool(std::stoi(argv[6])) : false;
    const bool measured=argc>7 ? bool(std::stoi(argv[7])) : false;
    int errors=0;
    Run run;
    run.mode=mode;run.room=first;
    for (int room=first;room<=last;++room)
    {
        Visitor qa;qa.collect=collect;qa.measured=measured;
        Projection p;
        run.room=room;
        p.begin(run,{});
        for (int frame=0;frame<100*rate && p.state==Outcome::Active;++frame)
        {
            const double dt=1./rate;
            auto keys=qa.decide(p,dt);
            const double yaw=keys.yaw/sub,pitch=keys.pitch/sub;
            for (int tick=0;tick<sub;++tick)
            {
                keys.yaw=yaw;keys.pitch=pitch;
                p.advance(keys,dt/sub);
                keys.releaseEdges();
            }
            if (verbose && frame%(rate/2)==0)
                std::cout << std::fixed << std::setprecision(1)
                          << p.time << " #" << qa.stage << " at " << p.pos.x << "," << p.pos.y
                          << " aim " << p.yaw << "," << p.pitch << " target " << qa.target
                          << " beam " << int(p.preview.end().kind) << ":" << p.preview.end().id
                          << " pads " << p.reached << " focus " << p.focusedMirror()
                          << " left " << p.opponents() << "/" << p.remaining()
                          << " phase " << p.phase << " hp " << p.health << "\n";
            p.events.clear();
        }
        run=p.checkpoint();
        std::cout << "Salon " << room+1 << " " << std::fixed << std::setprecision(1)
                  << p.time << "s film " << p.run.film << " shots " << p.run.shots
                  << " hp " << p.health << " kills " << p.run.kills << " ending " << int(p.state)
                  << " stage " << qa.stage << " goal " << p.goal << "\n";
        const auto ending=collect ? Outcome::Reunion : Outcome::Negative;
        const bool full=first==0 && room==LastRoom;
        if (p.state==Outcome::Active || p.state==Outcome::Blank || p.opponents() || p.remaining() ||
            collect!=p.photographed() || (full && (!run.complete || run.kills!=37 || p.state!=ending)))
        {
            ++errors;
            std::cerr << "Salon " << room+1 << " at " << p.pos.x << " " << p.pos.y
                      << " stage " << qa.stage << " target " << qa.target
                      << " mirrors " << p.focusedMirror() << " beam " << int(p.preview.end().kind)
                      << " remaining " << p.remaining() << " enemies " << p.opponents() << "\n";
        }
    }
    return errors ? 1 : 0;
}
