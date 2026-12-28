#include "Optics.h"
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace V6;

namespace
{
void Require(bool test,const char* why)
{
    if (!test) throw std::runtime_error(why);
}
void Step(Projection& p,int ticks,const Controls& input={})
{
    for (int k=0;k<ticks;++k) p.advance(input,1./120.);
}
}

int main()
{
    Projection p;
    Controls key;
    p.begin({},{});
    p.advance({},std::numeric_limits<double>::quiet_NaN());
    p.advance({},-.4);
    Require(p.time==0.,"invalid elapsed time");
    p.advance({},30.);
    Require(p.time<=1./30.,"stall skipped attacks");
    key.fire=true;
    Step(p,142,key);
    Require(p.run.shots==6 && p.ammo==0 && p.lockout>.9,"thermal safety");
    Step(p,100,key);
    Require(p.run.shots==6,"fired during lockout");
    Step(p,75);
    Require(!p.lockout && p.ammo==Cells && p.heat==0.,"automatic vent");
    Step(p,1,key);
    key={};key.vent=true;Step(p,1,key);
    Require(p.lockout>.7 && p.ammo<Cells,"manual vent");
    Step(p,98);
    Require(!p.lockout && p.ammo==Cells && p.heat==0.,"manual recharge");
    key={};key.dash=true;Step(p,1,key);
    p.injectDamage(p.site.start,37);
    Require(p.health==100. && p.dash>0.,"dash protection");
    Step(p,30);
    Step(p,1,key);
    Require(!p.dash && p.fatigue>0.,"dash cooldown");
    p.injectDamage(p.site.start,37);
    p.injectDamage(p.site.start,37);
    Require(p.health==63.,"hit grace window");
    key={};key.jump=true;Step(p,1,key);
    Step(p,40);Require(p.pos.z>92.,"shock wave clearance");
    Step(p,90);Require(p.pos.z==0.,"jump settlement");
    p.injectDamage(p.site.start,250);
    Require(p.state==Outcome::Blank && p.run.falls==1,"overexposure");
    const auto fresh=p.checkpoint();
    Require(fresh.shots==0 && fresh.time>0. && fresh.falls==1,"retry rollback");

    Settings controls;
    controls.toggleFocus=true;controls.invert=true;
    p.begin(fresh,controls);
    key={};key.focus=true;key.pitch=4.;
    Step(p,1,key);Step(p,25);
    Require(p.aim>.99 && p.pitch==-4.,"toggle focus and pitch");
    Step(p,1,key);Step(p,25);
    Require(p.aim<.01,"toggle release");
    const int rail=p.activeRail();
    Require(rail==0,"first mirror");
    const Rail& set=p.site.rails[rail];
    const Vec mark=set.pad;
    const Vec mirror=p.site.mirrors[set.mirrors[0]].p;
    p.begin({},{});
    p.pos=mark+Vec(36.,0.,0.);
    p.yaw=(mirror-p.origin()).yaw();
    key={};key.focus=true;
    Step(p,60,key);
    Require(Ground(mark,p.pos)<1.,"tripod alignment");
    key.strafe=1.;Step(p,47,key);
    Require(Ground(mark,p.pos)>65.,"tripod release");
    controls={};controls.steadyAim=false;
    p.begin({},controls);
    p.pos=mark+Vec(36.,0.,0.);
    p.yaw=(mirror-p.origin()).yaw();
    key={};key.focus=true;
    Step(p,60,key);
    Require(Ground(mark,p.pos)>35.,"disabled assist");

    // A restart keeps a collected photograph but never duplicates eliminations.
    const Vec subject=p.site.plate;
    p.pos=(subject+p.site.plateNormal*267.).flat();
    p.yaw=(subject-p.origin()).yaw();p.pitch=(subject-p.origin()).pitch();
    key.fire=true;Step(p,161,key);
    Require(!p.photographed(),"shot counted as a photograph");
    key.fire=false;Step(p,69,key);
    Require(!p.photographed(),"partial scan");
    Step(p,88,key);
    Require(p.photographed() && p.checkpoint().film==1,"completed scan");

    Archive album;
    Run run;
    album.finish(run);
    Require(!album.finishes,"partial run should not count");
    run.room=LastRoom;run.complete=true;run.film=FullFilm;run.time=347.;
    album.finish(run);
    run.time=486.;run.film=0;album.finish(run);
    run.mode=Difficulty::Inverted;run.time=725.;album.finish(run);
    Require(album.records[1]==347. && album.records[2]==725. && album.alternate==1 &&
            album.finishes==3 && album.plates==FullFilm,"records and unlocks");
    std::cout << "Thermals, dash, jump, focus, camera, assist, photographs and records OK\n";
}
