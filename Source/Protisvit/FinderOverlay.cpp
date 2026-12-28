#include "Viewfinder.h"

namespace Film
{
bool Ink::Project(Pos p,double& x,double& y,double& d) const
{
    const FVector delta=U(p-world.camera);
    const FVector local=world.look.UnrotateVector(delta);
    d=delta.Size();
    if (local.X<1.)
    {
        x=cx+local.Y*11.;y=cy+.18*H-local.Z;
        if (FMath::Abs(local.Y)<20.) y=H+721.;
        return false;
    }
    // The UE viewport can maintain a vertical field of view on wide screens.
    const FVector screen=c.Project(U(p));
    x=screen.X/unit;
    y=screen.Y/unit;
    return x>0 && x<W && y>0 && y<H;
}
void Ink::Lens()
{
    Picture(frame,0,0,W,H,Coal,.31+.34*play.aim);
    for (const auto& flare : world.corona)
    {
        if (V6::Range(flare.where,world.camera)<91.) continue;
        double x,y,d;
        if (!Project(flare.where,x,y,d) || d>3800.) continue;
        if (!play.clear(world.camera,flare.where)) continue;
        const double radius=FMath::Clamp(cx*flare.radius/d,11.,155.);
        Picture(white,x-radius,y-radius,radius*2,radius*2,flare.rgb,.18);
    }
    if (play.wound>.001 && !pref.controls.reduceMotion)
        Picture(frame,0,0,W,H,0x82170b,play.wound*.9);
    const double backing=pref.contrast?.99:play.site.index<2?.895:.81;
    const double height=491.+(ui-1.)*220.;
    Picture(world.Texture("Gobo_Ink"),0,H-height,FMath::Max(1336.,W*.63),height,Coal,backing);
    FilmGate();
    Markers();
    Guidance();
    Telemetry();
    if (play.marker>.001)
    {
        const double flare=V6::Sat(play.marker/.16);
        const double r=19.+flare*6.;
        for (int j=0;j<4;++j)
        {
            const Pos u=V6::Forward(45.+90.*j);
            Rule(cx+u.x*(r-8),cy+u.y*(r-8),cx+u.x*r,cy+u.y*r,Coal,6.4,flare);
            Rule(cx+u.x*(r-8),cy+u.y*(r-8),cx+u.x*r,cy+u.y*r,Lemon,3.8,flare);
        }
    }
    const auto reticle=play.preview.end().kind;
    const auto tint=reticle==V6::Target::Core ? Lemon : reticle==V6::Target::Armour ? Ice :
        reticle==V6::Target::Relay && play.preview.banked() ? Sea : Snow;
    const double radius=13.-play.aim*4.+play.recoil*4.;
    for (int i=0;i<4;++i)
    {
        const auto n=V6::Forward(90.*i);
        const auto x=cx+n.x*radius,y=cy+n.y*radius;
        Rule(x,y,x+n.x*8,y+n.y*8,Coal,5.7,.94);
        Rule(x,y,x+n.x*8,y+n.y*8,tint,2.4,.95);
    }
    Fill(cx-3.4,cy-3.4,6.8,6.8,Coal,.81);
    Fill(cx-1.74,cy-1.74,3.48,3.48,tint);
    if (play.scan>.01)
    {
        Arc(cx,cy,32,-90.,360.,Coal,5.2,.72,42);
        Arc(cx,cy,32,-90.,360.*play.scan,Sea,3.1,1.,42);
    }
    if (play.wound>.001)
    {
        const double direction=V6::Wrap((play.damageFrom-play.pos).yaw()-play.yaw)-90.;
        Arc(cx,cy,233.,direction-16.,32.,Coal,9.,.75,16);
        Arc(cx,cy,233.,direction-16.,32.,Ember,6.,.94,16);
    }
}
void Ink::FilmGate()
{
    // A restrained gate opens into a calibrated finder while focusing.
    const double focus=V6::Smooth(play.aim),t=app.Clock;
    const double x=FMath::Lerp(51.,W*.192,focus);
    const double y=FMath::Lerp(48.,H*.188,focus);
    const double edge=42.+focus*23.;
    // Let the lower edge dissolve while focusing. The notes and the
    // projector's glass gauge occupy that part of the finder.
    const double clear=V6::Smooth((y-53.)/39.);
    for (int j=0;j<4;++j)
    {
        const double a=(j&1)?W-x:x,b=(j&2)?H-y:y;
        const double alpha=j>=2?1.-clear:1.;
        for (const double sign : {0.,1.})
        {
            const double w=sign==0.?5.:1.9;
            const auto ink=sign==0.?Coal:Cream;
            const double opacity=alpha*(sign==0.?.72:.6+.28*focus);
            Rule(a,b,a+(j&1?-edge:edge),b,ink,w,opacity);
            Rule(a,b,a,b+(j&2?-edge:edge),ink,w,opacity);
        }
    }
    if (focus>.08)
    {
        const double span=W-2*x;
        for (int j=0;j<=32;++j)
        {
            const double a=x+span*j/32.;
            const double size=j%8==0?22.:j%4==0?13.:6.;
            if (j>0 && j<32)
            {
                Rule(a,y,a,y+size,Coal,4.2,.71*focus);
                Rule(a,y,a,y+size,Cream,1.7,.89*focus);
            }
        }
        const int mirror=play.focusedMirror();
        const double baseline=y+99.;
        if (mirror>=0)
        {
            const auto& m=play.site.mirrors[mirror];
            const auto& rail=play.site.rails[m.rail];
            const bool pair=rail.count==2;
            const int index=pair && rail.mirrors[1]==mirror?2:1;
            const bool reaches=play.preview.banked() && (play.preview.end().kind==V6::Target::Core ||
                               play.preview.end().kind==V6::Target::Relay || play.preview.end().kind==V6::Target::Plate);
            const uint32 tint=reaches?Sea:Amber;
            Feather(cx,baseline-9.,389.*ui,pair?154.:124.,.592*focus);
            Line((pair?FString::Printf(TEXT("M%d    "),index):TEXT(""))+
                 Tr("UHOL","ANGLE")+FString::Printf(TEXT("    %02d / 07"),m.stop+1),
                 cx,baseline-27.,25.7*ui,tint,Numeric,.5,.5,focus,true);
            for (int j=0;j<7;++j)
            {
                const double a=cx+(j-3)*34.;
                Rule(a,baseline,a,baseline+(j==m.stop?24.:11.),Coal,j==m.stop?9.:6.,.92*focus);
                Rule(a,baseline,a,baseline+(j==m.stop?24.:11.),j==m.stop?tint:Cream,
                     j==m.stop?5.:2.4,focus);
            }
            Line(Pad("Q","LB"),cx-151.,baseline+20.,27.*ui,Cream,Numeric,.5,.5,focus,true);
            Line(Pad("E","RB"),cx+151.,baseline+20.,27.*ui,Cream,Numeric,.5,.5,focus,true);
            if (pair)
                Line(Pad("C","R3")+Tr("   Zmeniť zrkadlo","   Switch mirror"),
                     cx,baseline+62.,23.*ui,Cream,Read,.5,0.,focus,true);
        }
        else
        {
            const int amount=FMath::Clamp(int(std::round(V6::Range(world.camera,play.preview.end().to)*.01)),0,99);
            Feather(x+59.,y+44.,114.*ui,71.*ui,.48*focus);
            Line(FString::Printf(TEXT("%02d m"),amount),x+27.,y+53.,23.6*ui,Cream,Numeric,0,.4,focus,true);
        }
    }
    if (app.Caption>=0 && pref.captions)
    {
        const int id=app.Caption;
        const double age=t-app.Recent;
        const double alpha=V6::Sat(((id==0?2.45:1.75)-age)*4.);
        if (alpha>.02)
        {
            const char* sk[]={"Uzávierka cvakla. Snímka je uložená.","Prijímač sa rozsvietil.","Dvere sa otvorili.",
                "Prehriata komora","Štít odrazil záblesk","Nabíjanie protivníka","Nárazová vlna",
                "Zásah","Stojíš na značke","Zrkadlo zachytilo strelu"};
            const char* en[]={"Shutter click. Photograph saved.","Receiver lit.","Doors opening.",
                "Chamber overheated","Pulse deflected","Enemy charging","Shock wave",
                "Impact","On the brass mark","Mirror intercepted a shot"};
            auto line=Tr(sk[id],en[id]);
            if (id==5 || id==7)
            {
                if (app.Arrow<0) line=TEXT("←   ")+line;
                if (app.Arrow>0) line+=TEXT("   →");
            }
            const double size=27.*ui;
            const double span=Width(line,size,Read,.09);
            Feather(cx,78.,139.+span*.984,94.*ui,.569*alpha);
            Line(line,cx,88.,size,id==7||id==6?0xffbe87:Snow,Read,.5,.09,alpha,true);
        }
    }
}
void Ink::Markers()
{
    if (!pref.guide && !play.guide) return;
    auto marker=[&](Pos at,uint32 color,const FString& text,bool polygon,bool strongest)
    {
        double x,y,d;
        bool on=Project(at,x,y,d);
        const double pad=116.;
        on=on && x>pad && x<W-pad && y>147. && y<H-185.;
        if (!on)
        {
            if (!strongest) return;
            Pos n=Pos(x-cx,y-cy).unit();
            const double k=FMath::Min((cx-111.)/FMath::Max(.0001,FMath::Abs(n.x)),
                                      (cy-163.)/FMath::Max(.0001,FMath::Abs(n.y)));
            x=cx+n.x*k;y=cy+n.y*k;
            const Pos tip={x,y};
            for (double side : {-1.,1.})
            {
                const Pos tail=tip-n*19.+n.right()*(side*13.);
                Rule(x,y,tail.x,tail.y,Coal,7.1,.84);
                Rule(x,y,tail.x,tail.y,color,3.8,.96);
            }
            if (FMath::Abs(n.x)>.55)
                Line(text,x-n.x*37,y+7,22.,color,Numeric,n.x<0.?0.:1.,0.,1.,true,176.);
            else Line(text,x,y-n.y*45,22.,color,Numeric,.5,0.,1.,true,214.);
            return;
        }
        const double a=FMath::Clamp(15000./d,14.,27.);
        const double dist=std::hypot(x-cx,y-cy);
        if (dist<47.) return;
        const double alpha=V6::Sat((dist-43.)/(strongest?34.:97.))*(strongest?.99:.79);
        Feather(x,y,a*3.91,a*3.91,.158*alpha);
        if (polygon)
        {
            for (int i=0;i<4;++i)
            {
                const auto p=V6::Forward(90.*i)*a,q=V6::Forward(90.*(i+1))*a;
                Rule(x+p.x,y+p.y,x+q.x,y+q.y,Coal,5.7,alpha*.84);
                Rule(x+p.x,y+p.y,x+q.x,y+q.y,color,2.7,alpha);
            }
            Fill(x-3,y-3,6,6,color,alpha);
        }
        else
        {
            Frame(x-a+1.5,y-a+1.5,a*2,a*2,a*.63,Coal,alpha,4.7);
            Frame(x-a,y-a,a*2,a*2,a*.63,color,alpha,2.6);
        }
        if (!text.IsEmpty())
        {
            Feather(x,y+a+21.,68.+Width(text,23.*ui,Numeric)*.79,66.*ui,.321*alpha);
            Line(text,x,y+a+29,23.*ui,color,Numeric,.5,.4,alpha,true);
        }
    };
    const int rail=play.activeRail();
    if (play.goal)
    {
        marker(play.site.exit.at(257.),Sea,Tr("VÝCHOD","EXIT"),false,true);
        if (!play.photographed()) marker(play.site.plate,Amber,Tr("FILM","FILM"),false,false);
    }
    else if (rail>=0 && play.nearPad(rail))
    {
        const auto& line=play.site.rails[rail];
        const int id=line.mirrors[0];
        if (play.focusedMirror()<0) marker(play.site.mirrors[id].p,Amber,Tr("ZRKADLO","MIRROR"),false,true);
        else if (play.preview.banked() && play.aim>.25)
        {
            const auto& hit=play.preview.end();
            const bool lock=hit.kind==V6::Target::Relay || hit.kind==V6::Target::Core;
            if (hit.kind!=V6::Target::Wall || V6::Range(hit.from,hit.to)>144.)
                marker(hit.to,lock?Sea:Cream,lock?Tr("ZÁSAH","ON TARGET"):TEXT(""),false,false);
        }
    }
    else if (rail>=0)
    {
        const auto at=play.site.rails[rail].pad.at(81.);
        const double meters=V6::Ground(play.pos,at)*.01;
        if (meters>.91)
            marker(at,Amber,FString::Printf(TEXT("%.0f m"),meters),true,true);
    }
    if (!play.goal && play.awake && (rail<0 || play.guide || play.hintAge>9.))
    {
        int nearest=-1;
        double best=1.e7;
        for (int j=0;j<int(play.site.machines.size());++j)
        {
            const auto& m=play.site.machines[j];
            if (!m.alive() || m.guard) continue;
            const double d=V6::Range(play.pos,m.p);
            if (d<best) { best=d;nearest=j; }
        }
        if (nearest>=0)
        {
            const auto& seen=play.site.machines[nearest];
            const Pos point=seen.weak();
            marker(point,0xffbb75,seen.kind==V6::Creature::Orrery?
                Tr("JADRO","CORE"):TEXT(""),false,rail<0);
        }
    }
}
void Ink::Guidance()
{
    const double x=77.,y=H-171.;
    const bool note=play.time-play.filmAt<3.1;
    const bool action=play.cue==V6::Cue::Shoot || play.cue==V6::Cue::Exit;
    const bool warning=play.cue==V6::Cue::Jump || play.cue==V6::Cue::Cool;
    const uint32 color=action?Sea:warning?0xff9972:Cream;
    const double w=FMath::Min(W*.56,921.);
    FString hint=Prompt(play.cue);
    if (note && !warning) hint=Caption(play.site.index);
    if (!pref.guide && !play.guide && !action && !warning && !note && play.cue!=V6::Cue::Film) hint.Empty();
    const double size=28.7*ui;
    const double rise=Width(hint,size)>w?39.*ui:0.;
    const int count=V6::Population(play.run.film);
    Line(FString::Printf(TEXT("%02d / 06"),play.site.index+1)+TEXT("    ")+Section(play.site.index),
         x,y-rise-29.,27.*ui,Amber,Display,0,.82,.98,true,w);
    if (!hint.IsEmpty()) Paragraph(hint,x,y+12.-rise,w,size,color,38.*ui,0.,true);
    if (play.goal && !play.photographed() && !note)
        Line(Tr("Voliteľná snímka zostáva v sále.","An optional photograph remains in the room."),
             x,y+51.,22.9*ui,Grey,Read,0.,0.,1.,true,w);
    else if (pref.guide && !play.site.index && !play.phase && !note &&
             play.cue==V6::Cue::Reflection && play.time<45.)
        Line(app.Gamepad?Tr("Ľavá páčka    Pohyb       Pravá páčka    Výhľad",
                            "Left stick    Move       Right stick    Look"):
                          Tr("WASD    Pohyb       Myš    Výhľad       F1    Ovládanie",
                             "WASD    Move       Mouse    Look       F1    Controls"),
             x,y+51.,23.3*ui,Snow,Read,0.,0.,1.,true,w);
    const auto film=FString::Printf(TEXT("%d / 6"),count);
    Line(Pad("TAB","VIEW")+Tr("   Plán","   Plan"),x,H-68.,22.3*ui,Sand,Numeric,0,.1,1.,true);
    Line(Tr("FILM   ","FILM   ")+film,x+231,H-68.,22.3*ui,Sand,Numeric,0,.1,1.,true);
    if (pref.timer) Line(Elapsed(play.run.time),x+479.,H-68.,22.3*ui,Sand,Numeric,0,.1,1.,true);
}
void Ink::Telemetry()
{
    // The thin left rail is a health scale. Charge and temperature stay on V-6.
    const double x=68.,y=cy-142.;
    const bool low=play.health<35.;
    const uint32 color=low?0xff794a:Cream;
    Feather(x+8.,y+113.,142.,352.,.475);
    for (int j=0;j<20;++j)
    {
        const double a=y+222.-j*11.35;
        const double n=j%5==0?26.:16.;
        Rule(x,a,x+n,a,Coal,7.1,.8);
        Rule(x,a,x+n,a,j*5.<play.health?color:Grey,3.5,j*5.<play.health?.94:.25);
    }
    Rule(x+1.,y-36.,x+23.,y-36.,Coal,5.);
    Rule(x+12.,y-47.,x+12.,y-25.,Coal,5.);
    Cross(x+12,y-36.,10.,color);
    Line(FString::FromInt(int(FMath::CeilToDouble(play.health))),x-9,y+268.,24.*ui,color,Numeric,0,0.,1.,true);
    if (play.fatigue>0.)
    {
        Rule(x-2,y+297,x+43,y+297,Coal,5.);
        Rule(x-2,y+297,x+43-45.*V6::Sat(play.fatigue/1.52),y+297,Sea,3.5);
    }
    if (play.lockout>0. || play.ammo==0 || pref.contrast)
    {
        const bool wait=play.lockout>0.;
        const double yLabel=W<1880.?104.:H-82.;
        Feather(W-165.,yLabel-8.,222.*ui,83.*ui,.47);
        Line(wait?Tr("CHLADENIE","COOLING"):
            FString::Printf(TEXT("V–6   %d / 6"),play.ammo),
            W-84,yLabel,23.*ui,wait?Lemon:Cream,Numeric,1.,.51,1.,true);
    }
    if (play.site.index==V6::LastRoom && play.awake && play.site.machines[0].alive())
    {
        const auto& boss=play.site.machines[0];
        const double span=FMath::Min(637.,W*.4);
        const double left=cx-span*.5;
        const double base=147.;
        const auto tint=boss.guard?Ice:Amber;
        Feather(cx,base-12.,span*.91,88.,.645);
        Line(Tr("SLNOVRAT","SOLSTICE"),cx,base-19.,21.8*ui,tint,Numeric,.5,1.2,1.,true);
        for (int j=0;j<24;++j)
        {
            const double d=span/24.,a=left+d*j;
            Fill(a,base,d-2.6,6.,Coal);
            Fill(a,base,d-(j%8==7?7.:3.),6.,tint,j<boss.hits?.96:.2);
        }
    }
}
}
