#include "Optics.h"

namespace V6
{
void Archive::finish(const Run& result)
{
    if (!result.complete || result.room!=LastRoom) return;
    plates|=result.film;
    ++finishes;
    if (result.film==FullFilm) ++alternate;
    const int column=std::clamp(int(result.mode),0,2);
    if (!records[column] || records[column]>result.time) records[column]=result.time;
    exists=false;
}
void Projection::begin(Run at,const Settings& options)
{
    *this=Projection{};
    at.room=std::clamp(at.room,0,LastRoom);
    at.complete=false;
    at.film&=FullFilm;
    run=entry=at;
    settings=options;
    settings.mode=at.mode;
    site=Salon::Compose(at.room,at.mode);
    pos=site.start;
    yaw=site.heading;
    recordsAtDoor=run.film;
    selected=-1;
    preview=cast(origin(),forward());
    guide=settings.mode==Difficulty::Studio;
    if (!site.index) awaken();
}
Run Projection::checkpoint() const
{
    // Never duplicate a takedown by restarting. Only completed rooms contribute
    // combat statistics. A photograph and time spent are retained immediately.
    Run save=entry;
    save.film=run.film;
    save.falls=run.falls;
    save.time=run.time;
    if (state!=Outcome::Active && state!=Outcome::Blank) save=run;
    return save;
}
void Projection::push(Response kind,Vec where,int id,double value)
{
    events.push_back({kind,where,id,value});
}
int Projection::opponents() const
{
    int n=0;
    for (const auto& m : site.machines) n+=m.alive();
    return n;
}
int Projection::remaining() const
{
    int n=0;
    for (const auto& line : site.rails) n+=!line.open;
    return n;
}
void Projection::release(int stage)
{
    phase=stage; phaseAge=0.;
    for (int i=0;i<int(site.machines.size());++i)
    {
        auto& m=site.machines[i];
        if (m.phase==stage && !m.active)
        {
            m.active=true;
            m.watch=origin();
            m.flash=.21;
            push(Response::Awaken,m.p,i);
        }
    }
}
void Projection::awaken()
{
    if (awake) return;
    awake=true; awakeAt=time;
    release(0);
}
void Projection::advance(const Controls& keys,double dt)
{
    if (state!=Outcome::Active || dt<=0. || !std::isfinite(dt)) return;
    // The host distributes a frame over fixed substeps. Reject stalls rather
    // than allowing a stalled GPU to skip an attack window or tunnel a wall.
    dt=std::min(dt,1./30.);
    run.time+=dt;
    time+=dt; phaseAge+=dt; hintAge+=dt;
    intro=std::min(1.,time/2.5);
    for (double* v : {&cooldown,&fatigue,&jumpAge,&dash,&grace,&trail,&marker,&wound})
        *v=std::max(0.,*v-dt);
    recoil*=std::exp(-13.5*dt);
    for (auto& m : site.mirrors)
    {
        m.flash=std::max(0.,m.flash-dt);
        m.angle=Toward(m.angle,m.offset(),dt*12.3);
    }
    for (auto& r : site.rails)
    {
        r.pulse=std::max(0.,r.pulse-dt);
        if (r.open) r.age+=dt;
    }
    motion(keys,dt);
    if (!awake && (Ground(pos,site.start)>267. || keys.fire || keys.turn!=0 || time>16.)) awaken();
    reserve(keys,dt);
    if (awake)
    {
        advanceMachines(dt);
        transit(dt);
    }
    if (state!=Outcome::Active) return;
    expose(keys,dt);
    progress(keys,dt);
    guidance();
}

void Projection::motion(const Controls& keys,double dt)
{
    yaw=Wrap(yaw+std::clamp(keys.yaw,-140.,140.));
    pitch=std::clamp(pitch+std::clamp(keys.pitch,-90.,90.)*(settings.invert ? -1. : 1.),-79.,79.);
    if (settings.toggleFocus)
    {
        if (keys.focus && !held) closeUp=!closeUp;
    }
    else closeUp=keys.focus;
    held=keys.focus;
    aim=Toward(aim,closeUp ? 1. : 0.,dt*6.8);
    const Vec forwardAxis=Forward(yaw);
    Vec wish=forwardAxis*std::clamp(keys.drive,-1.,1.)+forwardAxis.right()*std::clamp(keys.strafe,-1.,1.);
    if (wish.squared()>1.) wish=wish.unit();
    const bool running=keys.run && !closeUp;
    const double speed=closeUp ? 227. : running ? 681. : 462.;
    if (keys.dash && fatigue<=0.)
    {
        dash=.189;fatigue=1.52;
        dashVector=wish.squared()>.01 ? wish.unit() : forwardAxis;
        push(Response::Dash,pos);
    }
    if (keys.jump && pos.z<=.01 && jumpAge<=0.)
    {
        rise=531.;jumpAge=.22;
        push(Response::Jump,pos);
    }
    if (pos.z>0. || rise>0.)
    {
        rise-=1280.*dt;
        pos.z+=rise*dt;
        if (pos.z<=0.)
        {
            pos.z=rise=0.;
            push(Response::Step,pos,-1,1.3);
        }
    }
    const Vec before=pos;
    velocity=Interp(velocity,wish*speed,1.-std::exp(-(pos.z>0. ? 7. : 21.)*dt));
    const Vec move=dash>0. ? dashVector*(1640.*(.82+dash)) : velocity;
    pos=site.slide(pos,move*dt);
    // At rest on an engraved foot mark, the tripod settles over its centre.
    // Movement immediately cancels this assistance, as does disabling aim assist.
    if (settings.steadyAim && aim>.24 && wish.squared()<.01 && dash<=0. && pos.z<=.01)
    {
        const int line=activeRail();
        if (nearPad(line))
        {
            const auto& rail=site.rails[line];
            const Vec target=site.mirrors[rail.mirrors[0]].p;
            if ((target-origin()).unit().dot(forward())>.906)
            {
                const Vec correction=(rail.pad-pos).flat();
                pos=site.slide(pos,correction.unit()*std::min(correction.length(),dt*181.));
            }
        }
    }
    const double distance=Ground(pos,before);
    pace=Toward(pace,Sat(distance/(dt*540.)),dt*8.);
    if (pos.z<=0. && !dash && distance>.015)
    {
        stepClock+=distance;
        stride+=distance/(running ? 75. : 62.);
        if (stepClock>(running ? 247. : closeUp ? 146. : 190.))
        {
            stepClock=0.;
            push(Response::Step,pos,-1,running ? 1. : closeUp ? .36 : .63);
        }
    }
}
void Projection::reserve(const Controls& keys,double dt)
{
    if (health<100. && time-lastHit>(guide ? 2.8 : 5.) && !goal)
    {
        const double cap=guide ? 100. : settings.mode==Difficulty::Inverted ? 44. : 69.;
        if (health<cap) health=std::min(cap,health+(guide ? 17. : 9.)*dt);
    }
    if (keys.vent && !lockout && (ammo<Cells || heat>.10))
    {
        lockout=.77; charge=0.;
        push(Response::Burn,origin(),-1,.55);
    }
    if (lockout>0.)
    {
        heat=Toward(heat,0.,dt*1.13);
        lockout-=dt;
        if (lockout<=0.)
        {
            heat=lockout=0.;
            ammo=Cells;recover=0.;
            push(Response::Charge,origin(),Cells,1.);
        }
        return;
    }
    if (time-lastShot>.27) heat=Toward(heat,0.,dt*.57);
    if (ammo<Cells && time-lastShot>.33)
    {
        recover+=dt;
        if (recover>=.22)
        {
            ++ammo;
            recover-=.22;
            if (ammo==Cells) recover=0.;
            push(Response::Charge,origin(),ammo,.25);
        }
    }
}

void Projection::expose(const Controls& keys,double dt)
{
    preview=cast(origin(),sight());
    if (!preview.count || preview.legs[0].kind!=Target::Mirror) selected=-1;
    if (keys.cycle && preview.count>=3) selected=selected<0 || selected==1 ? 0 : 1;
    const int glass=focusedMirror();
    if (keys.turn && glass>=0)
    {
        auto& m=site.mirrors[glass];
        if (std::abs(m.angle-m.offset())<.49)
        {
            m.rotate(keys.turn);
            m.flash=.27;
            push(Response::Rotate,m.p,glass);
        }
    }
    const bool letter=preview.count && preview.end().kind==Target::Film;
    if (letter && !photographed() && aim>.58 && !keys.fire && Range(origin(),site.plate)<1590.)
    {
        scan=std::min(1.,scan+dt/.95);
        if (scan>=1.)
        {
            run.film|=1<<site.index;
            filmAt=time;
            push(Response::Film,site.plate,site.index);
            scan=0.;
        }
    }
    else scan=Toward(scan,0.,dt*2.);
    if (keys.fire && cooldown<=0. && !lockout && ammo>0)
    {
        lastShot=time;
        recoil=1.; charge=recover=0.;
        cooldown=.203; heat=std::min(1.,heat+(guide ? .14 : .18));
        --ammo; ++run.shots;
        pulse(preview);
        if (heat>=.999)
        {
            lockout=1.26;
            push(Response::Burn,origin());
        }
    }
}
void Projection::pulse(const Beam& path)
{
    trace=path; trail=.131;
    push(Response::Pulse,origin());
    if (!path.count) return;
    for (int i=0;i<path.count;++i)
    {
        const Strike& s=path.legs[i];
        if (s.kind==Target::Mirror)
        {
            site.mirrors[s.id].flash=.28;
            push(Response::Bounce,s.to,s.id);
        }
    }
    // A flash disperses incoming optical darts along the exposed path. A
    // reflected path has a wider protective envelope and rewards good timing.
    for (auto& dart : darts)
    {
        for (int j=0;j<path.count;++j)
        {
            const auto& leg=path.legs[j];
            const Vec arm=leg.to-leg.from;
            const Vec closest=leg.from+arm*Sat((dart.p-leg.from).dot(arm)/std::max(1.,arm.squared()));
            if (Range(closest,dart.p)>dart.radius+(j?121.:24.)) continue;
            dart.life=0.;
            push(Response::Bounce,dart.p,dart.source,.46);
            break;
        }
    }
    darts.erase(std::remove_if(darts.begin(),darts.end(),[](const auto& dart) {
        return dart.life<=0.;
    }),darts.end());
    const Strike& hit=path.end();
    switch (hit.kind)
    {
    case Target::Core:
    case Target::Plate:
        strike(hit.id,hit.kind==Target::Core,path.banked());
        break;
    case Target::Armour:
        missed=true;
        push(Response::Deflected,hit.to,hit.id);
        break;
    case Target::Relay:
        if (path.banked() && scheduled(hit.id)) unseal(hit.id);
        else { missed=true; push(Response::Deflected,hit.to); }
        break;
    default:
        push(Response::Plate,hit.to);
        break;
    }
}
void Projection::strike(int id,bool core,bool reflected)
{
    auto& m=site.machines[id];
    if (!m.alive()) return;
    if (reflected)
    {
        ++run.banks;
        if (m.kind==Creature::Sentinel) m.guard=false;
    }
    int loss=reflected ? (core ? 8 : 5) : core ? 3 : 1;
    if (m.kind==Creature::Orrery)
    {
        const int barrier=std::max(0,16-phase*8);
        loss=std::min(loss,m.hits-barrier);
    }
    m.hits=std::max(0,m.hits-loss);
    m.flash=.108;
    marker=.19;
    push(Response::Hit,m.weak(),id,core ? 1. : .6);
    if (core || reflected) m.stagger=std::max(m.stagger,reflected ? .69 : .13);
    if (m.hits==0)
    {
        ++run.kills;
        m.death=0.;
        push(Response::Shatter,m.p,id,m.kind==Creature::Orrery ? 1.75 : 1.);
        if (m.kind==Creature::Orrery) { darts.clear(); surges.clear(); }
    }
    else if (m.kind==Creature::Orrery && m.hits==16-phase*8 && phase<2)
    {
        m.guard=true;
        m.boil=0.;
        m.timer=2.8;
        push(Response::Deflected,m.p,id);
        release(phase+1);
    }
}
void Projection::unseal(int line)
{
    auto& rail=site.rails[line];
    if (rail.open) return;
    rail.open=true; rail.pulse=.78;
    ++run.banks;
    lastRail=line; missed=false;
    push(Response::Lock,rail.socket,line);
    if (site.index==LastRoom)
    {
        auto& m=site.machines[0];
        m.guard=false;
        m.stagger=1.7;
        m.timer=2.;
        push(Response::Repair,m.p,0);
    }
    else if (!remaining() || site.index==4) release(phase+1);
    if (health<100.)
    {
        health=std::min(100.,health+25.);
        push(Response::Repair,origin());
    }
}
void Projection::progress(const Controls& keys,double dt)
{
    for (int i=0;i<int(site.rails.size());++i)
    {
        if (!scheduled(i)) continue;
        const int bit=1<<i;
        if (nearPad(i))
        {
            if (!(reached&bit)) push(Response::Align,site.rails[i].pad,i);
            reached|=bit;
        }
        else reached&=~bit;
    }
    if (awake && remaining()==0 && opponents()==0 && !goal)
    {
        goal=true;
        darts.clear();surges.clear();
        push(Response::Gate,site.exit);
    }
    if (!goal) return;
    gateAge+=dt;
    if (!keys.use || gap()>223. || gateAge<.38) return;
    if (!roomDamage) run.flawless|=1<<site.index;
    if (site.index==LastRoom)
    {
        run.complete=true;
        state=run.film==FullFilm ? Outcome::Reunion : Outcome::Negative;
        push(Response::Victory,origin());
    }
    else
    {
        state=Outcome::Exit;
        ++run.room;
    }
}
void Projection::guidance()
{
    const Cue was=cue;
    const int id=activeRail(), glass=focusedMirror();
    const auto kind=preview.end().kind;
    const bool direct=kind==Target::Core || kind==Target::Plate;
    const bool pressure=!surges.empty() && time-lastPressure<2.4 && pos.z<36.;
    if (scan>.02) cue=Cue::Steady;
    else if (kind==Target::Film) cue=Cue::Film;
    else if (goal) cue=gap()<223. ? Cue::Exit : Cue::Walk;
    else if (lockout>.02) cue=Cue::Cool;
    else if (pressure) cue=Cue::Jump;
    else if (glass>=0)
    {
        if (preview.banked() && (direct || kind==Target::Relay)) cue=Cue::Shoot;
        else if (!nearPad(site.mirrors[glass].rail)) cue=Cue::Anchor;
        else if (preview.count>=3) cue=Cue::AdjustSecond;
        else cue=Cue::Adjust;
    }
    else if (kind==Target::Armour) cue=Cue::Shield;
    else if (direct) cue=Cue::Aim;
    else if (!awake) cue=Cue::Wake;
    else if (id>=0 && nearPad(id)) cue=Cue::Mirror;
    else if (site.index==0 && phase==0) cue=Cue::Reflection;
    else if (id>=0) cue=Cue::Anchor;
    else cue=Cue::Expose;
    if (was!=cue) hintAge=0.;
}
}
