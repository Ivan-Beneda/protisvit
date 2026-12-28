// Optional, explicitly requested offscreen QA. This visitor can return only
// physical player actions. No room edits, direct damage, teleports or progress.
#pragma once
#include "Optics.h"
namespace V6
{
struct Visitor
{
    bool collect=true,measured=false;
    int plan=-1,target=-1,stage=0;
    Vec there;
    double reset=0.,nextTurn=0.,stuck=0.,time=0.;
    std::vector<Vec> path;
    int misses=0;
    Controls decide(const Projection& p,double dt);
private:
    bool walk(const Projection& p,Controls& keys,Vec point,double threshold,double dt);
    bool look(const Projection& p,Controls& keys,Vec point,double dt,double tolerance=1.5);
    int seen(const Projection& p) const;
    void route(const Salon& s,Vec from,Vec to);
};
}
