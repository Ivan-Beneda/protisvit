#include "Theatre.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraComponent.h"

namespace Film
{
void Stage::Modules(const V6::Salon& site)
{
    indication=Unique("Glow",0xf29643,1.88f);
    for (auto& door : doors)
    {
        door=Moving("Shutter");
        Slot(door,"Lamp",indication);
    }
    negative.body=Moving("Archive",{},false);
    negative.lamp=Unique("Glow",0xffd07b,1.84f);
    Slot(negative.body,"Lamp",negative.lamp);
    Set(negative.body,Pose(site.plate,Yaw(site.plateNormal.yaw()+180.)));
    for (const auto& mirror : site.mirrors)
    {
        auto& f=mirrors.AddDefaulted_GetRef();
        f.body=Moving("Heliostat");
        f.plate=Moving("Silver",{},false);
        f.gauge=Moving("Fiducial",{},false);
        f.lamp=Unique("Glow",0xffca69,2.4f);
        Slot(f.body,"Lamp",f.lamp);
        Slot(f.gauge,"Lamp",f.lamp);
        Add("Pedestal",Pose(mirror.p.at(0),Yaw(mirror.aligned.yaw()+180.)));
        f.bulb=Lamp(mirror.p+Pos(0.,0.,99.),0xffc06c,7.,327.);
    }
    for (const auto& line : site.rails)
    {
        auto& f=relays.AddDefaulted_GetRef();
        const auto n=site.mirrors[line.mirrors[line.count-1]].p-line.socket;
        f.body=Moving("Receiver");
        f.gauge=Moving("Scale",{},false);
        f.lamp=Unique("Glow",0xf49b33,1.92f);
        f.lens=Unique("Bare",0x246976,.22f);
        f.lens->SetScalarParameterValue(TEXT("Metal"),.5f);
        f.lens->SetScalarParameterValue(TEXT("Rough"),.15f);
        Slot(f.body,"Lamp",f.lamp);
        Slot(f.body,"Sensor",f.lens);
        Slot(f.gauge,"Lamp",f.lamp);
        Set(f.body,Pose(line.socket,Yaw(n.yaw()+180.)));
        f.bulb=Lamp(line.socket+n.unit()*83.,0xff9131,7.,277.);
        auto& a=pads.AddDefaulted_GetRef();
        a.body=Moving("FocalMark",{},false);
        a.lamp=Unique("Glow",0xffc25a,1.5f);
        Slot(a.body,"Pilot",a.lamp);
        Set(a.body,Pose(line.pad,Yaw((site.mirrors[line.mirrors[0]].p-line.pad).yaw())));
    }
    for (const auto& m : site.machines)
    {
        auto& unit=actors.AddDefaulted_GetRef();
        unit.lamp=Unique("Glow",0xffd362,2.31f);
        unit.arc=Unique("Glow",0xf44b22,2.45f);
        unit.stripe=Unique("Glow",0xd63419,1.37f);
        unit.core=Moving("Pupil",{},false);
        Slot(unit.core,"Arc",unit.arc);
        Slot(unit.core,"Lamp",unit.lamp);
        if (m.kind==V6::Creature::Kite)
        {
            unit.body=Moving("Kite");
            unit.arm[0]=Moving("KiteLeft");
            unit.arm[1]=Moving("KiteRight");
            for (int j=0;j<2;++j) Slot(unit.arm[j],"Stripe",unit.stripe);
        }
        else if (m.kind==V6::Creature::Crab)
        {
            unit.body=Moving("Crab");
            for (auto& limb : unit.arm) limb=Moving("Pantograph");
        }
        else if (m.kind==V6::Creature::Sentinel)
        {
            unit.body=Moving("Sentinel");
            unit.shield=Moving("Shields");
            Slot(unit.shield,"Stripe",unit.stripe);
        }
        else
        {
            unit.body=Moving("Crown");
            unit.arm[0]=Moving("Gimbal");
            unit.arm[1]=Moving("Gimbal");
            unit.shield=Moving("Umbra",{},false);
            Slot(unit.shield,"Stripe",unit.stripe);
            for (int j=0;j<2;++j) Slot(unit.arm[j],"Lamp",unit.lamp);
        }
        Slot(unit.body,"Stripe",unit.stripe);
    }
    projector.body=Moving("Projector",{},false,true);
    projector.barrel=Moving("Carriage",{},false,true);
    projector.grip=Moving("Grip",{},false,true);
    projector.hand=Moving("Support",{},false,true);
    projector.needle=Moving("Needle",{},false,true);
    projector.pilot=Unique("Glow",0xffc258,2.34f);
    Slot(projector.barrel,"Pilot",projector.pilot);
    for (int j=0;j<V6::Cells;++j)
    {
        auto*& cell=projector.cells[j];
        cell=Unique("Glow",0xffbc47,1.41f);
        Slot(projector.body,FString::Printf(TEXT("Cell%d"),j),cell);
    }
    projector.flash=Lamp({},0xffc47a,0.,247.,8.);
    projector.bounce=Lamp({},0xffd8ac,.31,87.,11.);
}

void Stage::Operate(const V6::Projection& play)
{
    corona.Reset();
    const double opening=V6::Smooth(play.gateAge*1.35);
    for (int i=0;i<2;++i)
    {
        const double side=i?1.:-1.;
        Set(doors[i],Pose(play.site.exit+Pos(2.,side*(68.5+134.*opening),155.5)));
    }
    Tint(indication,play.goal ? 0x54f7d8 : 0xf5994d);
    Power(indication,play.goal ? 3.2f : 1.24f);
    if (exitLight)
    {
        exitLight->SetLightColor(Pigment(play.goal ? 0x75eddb : 0xffae5c));
        exitLight->SetIntensity(float(14.+opening*22.));
    }
    Tint(negative.lamp,play.photographed() ? 0x51fde1 : 0xffdc8e);
    Power(negative.lamp,float(play.photographed() ? .72 : 2.4+play.scan*4.));
    if (!play.photographed()) corona.Add({play.site.plate,49.,0xe9bb6a});
    for (int i=0;i<mirrors.Num();++i)
    {
        const auto& mirror=play.site.mirrors[i];
        auto& f=mirrors[i];
        const bool open=play.site.rails[mirror.rail].open;
        const bool live=play.scheduled(mirror.rail);
        const auto pivot=Pose(mirror.p,Yaw(mirror.normal().yaw()+180.));
        Set(f.body,pivot);Set(f.plate,pivot);Set(f.gauge,pivot);
        Tint(f.lamp,open?0x4fe9c7:live?0xffba57:0x9ca8a5);
        Power(f.lamp,float((live ? 1.8 : .59)+mirror.flash*12.));
        f.bulb->SetIntensity(float((live?6.:1.)+mirror.flash*31.));
        if (live) corona.Add({mirror.p+Pos(0,0,131.),31.+mirror.flash*83.,0xffbf55});
    }
    for (int i=0;i<relays.Num();++i)
    {
        const auto& line=play.site.rails[i];
        auto& f=relays[i];
        const auto n=play.site.mirrors[line.mirrors[line.count-1]].p-line.socket;
        const bool live=play.scheduled(i);
        const bool guarded=play.guarded(i);
        const uint32 tint=line.open ? 0x53ffdb : live ? 0xffb33e : 0x617b83;
        const double glow=(live?2.16:.65)+line.pulse*5.2;
        Tint(f.lamp,tint);Power(f.lamp,float(glow));
        Tint(f.lens,line.open?0x48ffd3:live?0xff8127:0x33474f);
        Power(f.lens,float(glow*.81));
        f.bulb->SetIntensity(float((live ? 10. : 3.2)+line.pulse*42.));
        f.bulb->SetLightColor(Pigment(tint));
        Tint(pads[i].lamp,tint);
        Power(pads[i].lamp,float(live?(1.62+.58*FMath::Sin(time*3.1)):.51));
        Show(f.gauge,!guarded);
        Set(f.gauge,Pose(line.socket,FRotator(0,n.yaw()+180.,time*(live?39.:6.))));
        if (live && !guarded) corona.Add({line.socket,85.,0xff9a22});
    }
}

void Stage::Animate(const V6::Projection& play,bool cover)
{
    for (int i=0;i<actors.Num();++i)
    {
        const auto& m=play.site.machines[i];
        auto& a=actors[i];
        const bool resting=!m.active && m.phase==0;
        const bool show=resting || (m.active && (m.alive() || (m.death>=0. && m.death<.66)));
        Show(a.body,show);Show(a.core,show);
        Show(a.shield,show && m.guard);
        for (auto* arm : a.arm) Show(arm,show);
        if (!show) continue;
        const bool boss=m.kind==V6::Creature::Orrery;
        const bool sentinel=m.kind==V6::Creature::Sentinel;
        const double wind=m.boil/m.charge(),dying=V6::Sat(m.death/.66);
        const double h=1.-dying*.96;
        const double yaw=(resting ? play.site.start-m.p : m.watch-m.p).yaw();
        const double roll=m.roll+dying*214.;
        const double unfolded=resting ? 0. : V6::Smooth(m.clock/.37);
        const double settle=m.kind==V6::Creature::Kite ? m.p.z-83. : boss ? 46. : 0.;
        const Pos p=m.p+Pos(0,0,-dying*dying*(m.p.z-24.)-settle*(1.-unfolded));
        FTransform root=Pose(p,FRotator(0,yaw,roll),{h,h,h});
        const double pulse=V6::Sat(m.flash*8.);
        Tint(a.lamp,m.guard?0x72e2ff:wind>.46?0xffffff:0xffe26e);
        Power(a.lamp,resting?.42f:float(2.4+wind*5.+pulse*7.));
        Tint(a.arc,m.guard?0x4777ae:wind>.41?0xff8524:0xf5381b);
        Power(a.arc,resting?.29f:float(1.7+wind*2.2+pulse*5.));
        Tint(a.stripe,m.guard?0x62d5fa:0xff3819);
        Power(a.stripe,resting?.21f:float(1.25+pulse*4.1+wind*(1.9+FMath::Cos(m.clock*38.))));
        if (m.kind==V6::Creature::Kite)
        {
            for (int j=0;j<2;++j)
            {
                const double side=j?1.:-1.;
                const double wing=side*((1.-unfolded)*61.+15.*FMath::Sin(m.clock*5.3+i*1.3)+wind*33.);
                Set(a.arm[j],Pose({-13,side*46,4},FRotator(2.,0.,wing))*root);
            }
        }
        else if (m.kind==V6::Creature::Crab)
        {
            for (int j=0;j<4;++j)
            {
                const double side=j&1?1.:-1.,fore=j>=2?1.:-1.;
                double phase=m.clock*13.8+side*fore*V6::Pi*.5;
                const double gait=V6::Sat(m.velocity.length()/137.);
                const double lift=FMath::Max(0.,FMath::Sin(phase))*gait;
                Set(a.arm[j],Pose({fore*39.-8.,side*47.,-5+lift*9.},
                    FRotator(lift*11.,side*(90.-fore*41.+FMath::Cos(phase)*gait*12.),0.))*root);
            }
        }
        else if (sentinel)
        {
            root=Pose(p,FRotator(0.,yaw,m.clock*23.+roll),{h,h,h});
            Set(a.shield,Pose({},FRotator(0,0,-m.clock*52.))*root);
        }
        else
        {
            root=Pose(p,FRotator(21.+14.*FMath::Sin(m.clock*.51),m.clock*23.,roll),{h,h,h});
            Set(a.arm[0],Pose({},FRotator(m.clock*51.,m.clock*15.,0.))*root);
            Set(a.arm[1],Pose({},FRotator(87.,-m.clock*41.,m.clock*21.))*root);
            Set(a.shield,Pose({},FRotator(-m.clock*12.,m.clock*9.,0.))*root);
        }
        Set(a.body,root);
        const Pos eye=sentinel ? p+(m.watch-m.p).flat().unit()*68. : p+(m.weak()-m.p)*h;
        const double scale=h*(boss?1.79:sentinel?1.54:1.);
        Set(a.core,Look(eye,play.origin()-eye,{scale,scale,scale}));
        if (m.alive()) corona.Add({eye,(68.+wind*42.)*scale,m.guard?0x46d5eeu:0xff612fu});
    }
    for (auto* piece : {projector.body,projector.hand,projector.grip,projector.needle,projector.barrel})
        Show(piece,!cover);
    Show(projector.bounce,!cover);Show(projector.flash,!cover);
    if (cover) return;
    const bool calm=play.settings.reduceMotion;
    const double kick=calm ? .25*play.recoil : play.recoil;
    const double bob=calm ? 0. : play.pace*FMath::Sin(play.stride);
    const double reload=FMath::Sin(V6::Sat(play.lockout/.8)*V6::Pi);
    const double close=V6::Smooth(play.aim);
    const double run=play.dash*5.;
    const FTransform cam(look,U(camera));
    const Pos chassis{36.-2.8*kick-3.*close,14.4-5.8*close+bob*.63,
                      -11.2+close*.66-3.*reload+FMath::Abs(bob)*.46-run*2.2};
    const FRotator turn(1.25+3.46*kick-7.*reload,-4.7+2.9*close+run*8.,-3.1+reload*17.+bob*.89);
    const FTransform body=Pose(chassis,turn)*cam;
    Set(projector.body,body);Set(projector.grip,body);
    Set(projector.hand,Pose({-reload*1.3,0,-reload*1.1})*body);
    Set(projector.barrel,Pose({-kick*4.8+reload*1.3,0,0},FRotator(0.,0.,-23.*reload))*body);
    Set(projector.needle,Pose({-8.53,-1.74,.92},FRotator(-12.,0.,-55.+play.heat*110.))*body);
    for (int j=0;j<V6::Cells;++j)
    {
        const bool ready=play.ammo>j && play.lockout<=0.;
        Tint(projector.cells[j],play.lockout>0.?0xf54b25:ready?0xffb743:0x372f27);
        Power(projector.cells[j],float(ready ? 1.81 : play.lockout>0. ? .62 : .23));
    }
    Power(projector.pilot,float(1.61+kick*7.));
    projector.flash->SetWorldLocation(body.TransformPosition(FVector(32,0,0)));
    projector.flash->SetIntensity(float(kick*kick*1.93));
    projector.bounce->SetWorldLocation(cam.TransformPosition(FVector(19,-4,8)));
    projector.bounce->SetIntensity(night?.18f:.12f);
}
}
