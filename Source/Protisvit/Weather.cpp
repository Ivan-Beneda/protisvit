#include "Theatre.h"
#include "Components/InstancedStaticMeshComponent.h"

namespace Film
{
void Stage::Weather(const V6::Salon& site)
{
    // One instanced draw per rain field. The winter garden is dry inside.
    // The court receives droplets only between its two overhead canopies.
    const int count=(grade>=2 ? 1792 : 860)+(outdoor ? 1200 : 0);
    FRandomStream r(580344);
    TArray<FTransform> streaks;
    streaks.Reserve(count);
    const double w=site.breadth*.5;
    const double clock=FMath::Fmod(time,840.);
    for (int i=0;i<count;++i)
    {
        const double phase=FMath::Fmod(clock*r.FRandRange(.82f,1.34f)+r.FRand(),1.);
        const bool inside=outdoor && i%5!=0;
        const double x=inside ? 1270.+(site.width-2600.)*r.FRand() :
            -1307.+(site.width+2614.)*r.FRand();
        const double y=inside ? (w-130)*(2.*r.FRand()-1.) : (w+r.FRandRange(281.f,1544.f))*(i&1?1.:-1.);
        const Pos p={x+phase*66,y+phase*124,(1.-phase)*954.+4.};
        const double length=r.FRandRange(14.f,51.f);
        const double radius=inside ? r.FRandRange(.35f,.86f) : r.FRandRange(.57f,1.3f);
        if (inside && phase>.939)
        {
            const double n=(phase-.939)*16.39;
            const double side=i&1 ? 1. : -1.;
            const Pos a=p.at(1.3);
            streaks.Add(Between(a,a+Pos(side*n*8.,n*5.,9.*n*(1.-n)),radius));
        }
        else streaks.Add(Between(p,p+Pos(-.06*length,-.13*length,length),radius));
    }
    if (!weather)
    {
        weather=NewObject<UInstancedStaticMeshComponent>(owner);
        weather->SetMobility(EComponentMobility::Movable);
        weather->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        weather->SetGenerateOverlapEvents(false);
        weather->SetCanEverAffectNavigation(false);
        weather->SetCastShadow(false);
        weather->SetStaticMesh(Mesh("Wire"));
        Bind(weather,"Mist");
        weather->AddInstances(streaks,false,false,false);
        Finish(weather);
    }
    else weather->BatchUpdateInstancesTransforms(0,streaks,false,true,true);
}

void Stage::Details(const V6::Salon& s)
{
    const double l=s.width,w=s.breadth*.5,h=s.ceiling;
    // Inlaid registration lines make the playable plinth visible in sun or rain.
    for (const auto& rail : s.rails)
    {
        const auto v=(s.mirrors[rail.mirrors[0]].p-rail.pad).flat().unit();
        for (int i=0;i<60;++i)
        {
            const Pos a=V6::Forward(i*6.)*86.,b=V6::Forward(i*6.+6.2)*86.;
            Cable(rail.pad+a,rail.pad+b,1.29,"Ink");
            if (i%15<12) Cable(rail.pad+a*.923+Pos(0.,0.,.42),rail.pad+b*.923+Pos(0.,0.,.42),1.27,"Pilot");
        }
        for (int i=-2;i<=2;++i)
        {
            const Pos p=rail.pad+v.right()*(i*7.);
            Cable(p-v*8.,p+v*(22.-FMath::Abs(i)*7.),.93,i==0?"Brass":"Ink");
        }
        Cable(rail.pad+v*34.,rail.pad+v*66.,1.41,"Brass");
    }
    auto print=[&](Pos p,int id,double size,double heading=0.)
    {
        const auto n=V6::Forward(heading);
        Wall(p,{9.,size+12.,size*1.5+12.},"Ink",heading);
        Wall(p-n*5.7,{2.1,size+5.,size*1.5+5.},"Brass",heading);
        Sign(p-n*7.,size,size*1.5,FString::Printf(TEXT("Print%d"),id%4),heading);
        Sign(p-n*4.+n.right()*(size*.5+49.)-Pos(0.,0.,size*.47),59.,24.,"Label",heading);
        Spot(p-n*187.+Pos(0,0,size*1.04),n*187.-Pos(0,0,size*1.1),0xffd5a5,61.,633.,27.);
    };
    if (location==0)
    {
        // A lit tympanum and fluted timber panels frame the far lift.
        Wall({l-19.,0,694},{41,1732,281},"Ink");
        Wall({l-42.,0,694},{7,1688,241},"Bronze");
        Sign({l-47.,0,694},1638,205,"Masthead");
        for (double side : {-1.,1.})
        {
            for (int j=0;j<21;++j)
            {
                const double y=(843.+j*23.)*side;
                Wall({l-24,y,456},{48.,8.,882.},j%5==1?"Brass":"Veneer");
            }
            print({l-12.,side*531.,271},side>0?1:0,169.);
            Spot({l-389.,side*723.,683.},{.86,.22*side,-.89},0xffbd73,269.,837.,41.);
        }
    }
    if (location==1)
    {
        // Long hanging rails and milky blade lights echo a commuter concourse.
        for (int i=0;i<11;++i)
        {
            const double x=355.+i*381.;
            Wall({x,0,h-158.},{38,2*w-86,35},"Graphite");
            Wall({x,0,h-177.},{17,2*w-191,6},"Milk",0,false);
            for (double side : {-1.,1.})
            {
                Cable({x,side*754.,h-14},{x,side*754.,h-154.},2.1,"Steel");
                Cable({x,side*737.,h-42},{x,side*597.,h-156.},1.6,"Brass");
            }
        }
        print({2884.,531.,228},2,192.);
        print({801.,-548.,184},3,164.);
        Lamp({2927.,-208.,377.},0xffcc88,98.,700.,44.);
    }
    if (location==2)
    {
        // Clerestory light and rainwater channels cut across the planted court.
        for (int j=0;j<9;++j)
        {
            const double x=421.+j*501.;
            for (double side : {-1.,1.})
            {
                Cable({x,side*(w-11),h-517},{x,side*757.,h-69},14.,"Graphite",true);
                Cable({x,side*(w-23),h-527},{x,side*123.,h-354},5.6,"Steel",true);
                Cable({x,side*123.,h-353},{x,0,h-44},4.4,"Graphite",true);
                Cable({x,side*132.,h-360},{x,side*167.,h-477},1.46,"Brass");
                Add("Pendant",Pose({x,side*167.,h-528}),{},false);
            }
        }
        for (double side : {-1.,1.})
        {
            for (int k=0;k<4;++k)
            {
                const double x=1938.+k*376.;
                Wall({x,341.*side,31.},{309.,13.,17.},"Bronze");
                Wall({x,349.*side,32.},{284.,3.,5.},"Azure",0,false);
                Add("Fallen",Pose({x,445.*side,.29},Yaw(k*27.)),{},false);
            }
            Spot({2470.,side*357.,75.},{0.,-side*.74,1.},0x77eddb,142.,786.,37.);
            Lamp({2130.,side*951.,659.},0xd2edfe,157.,1175.,72.);
        }
        Lamp({2420.,-296.,724.},0xffb76b,170.,844.,42.);
        Sign({l-10.,0.,605.},1760.,220.,"Masthead");
        print({l-19.,-952.,295.},2,233.);
    }
    if (location==3)
    {
        // A sundial with a cantilevered gnomon is cast into the central pier.
        const Pos centre{2381.,-513.,242.};
        Add("Disc",Pose(centre,Yaw(0),{.14,3.54,3.54}),"Bronze");
        Add("Disc",Pose(centre-Pos(8.,0,0),Yaw(0),{.07,3.44,3.44}),"NightStone");
        for (int j=0;j<36;++j)
        {
            const Pos v={0,FMath::Cos(j*V6::Tau/36.),FMath::Sin(j*V6::Tau/36.)};
            const double edge=j%3==0 ? 116. : 147.;
            Cable(centre-Pos(13.,0,0)+v*edge,centre-Pos(13.,0,0)+v*161.,
                  j%3==0?2.75:1.13,j%3==0?"Pilot":"Brass");
        }
        Cable(centre-Pos(13.,0,0),centre+Pos(-92.,57.,74.),6.3,"Brass",true);
        Add("Disc",Pose(centre-Pos(18.,0,0),Yaw(0),{.31,.45,.45}),"Steel");
        for (double side : {-1.,1.})
        {
            for (int k=0;k<16;++k)
            {
                const double y=-513.+side*(267.+k*26.);
                Wall({2383,y,234},{18,6,446},k%3?"Stone":"Bronze");
            }
            Spot({2150.,-513.+side*231.,57.},{1.,-side*.31,.91},0xffa05f,103.,669.,41.);
        }
        for (int i=0;i<2;++i)
        {
            const double x=i?l-1250.:1250.;
            for (int j=0;j<12;++j)
            {
                const double y=(j-5.5)*221.;
                Wall({x,y,546},{34,141,11},"Milk",0,false);
                if (j%3==0) Lamp({x,y,499},0xffdcab,75.,722.,48.);
            }
        }
    }
    if (night)
    {
        for (double side : {-1.,1.})
        {
            const double y=(w-149)*side;
            Wall({l*.5,y,14},{l-127,27,17},"Ink",0,false);
            Wall({l*.5,y,24},{l-151,7,5},"Faint",0,false);
            for (int j=0;j<8;++j)
            {
                const double x=326.+j*(l-652)/7.;
                Spot({x,y,66.},{0.,.42*side,1.},0xa3d5ff,52.,677.,39.);
                if (j%2) Lamp({x,y-side*248.,238.},0x8db0d8,25.,586.,28.);
            }
        }
        for (const auto& item : s.plan)
        {
            if (item.shape!=V6::Fixture::Wall) continue;
            const Pos size=item.half*2.;
            const Pos spot=item.center+Pos(-item.half.x-91.,0.,item.half.z-35.);
            Spot(spot,{.37,0.,-1.},0xf3be80,57.,688.,41.);
            for (double f : {-1.,1.})
            {
                Wall(item.center+Pos(0.,f*(item.half.y+1.),0.),{size.x-3.,2.8,11.},"Faint",0,false);
                Wall(item.center+Pos(f*(item.half.x+2.),0.,-item.half.z+44.),
                     {3.,size.y-7.,5.},"Bronze",0,false);
            }
        }
    }
    if (location==4)
    {
        for (double side : {-1.,1.})
        {
            for (int j=0;j<3;++j) print({3106.,side*(418.+j*363.),248.},j+int(side+1),211.);
            Lamp({2960.,side*847.,551.},0xffd8a2,116.,821.,65.);
            Lamp({3387.,side*922.,461.},0x94cfff,83.,745.,34.);
        }
        Sign({l-12.,10.,525.},1078.,135.,"Masthead");
        for (int j=0;j<9;++j)
        {
            Wall({l-18.,-1316.+j*112.,259.},{36.,22.,487.},"Bronze");
            Wall({l-37.,-1316.+j*112.,261.},{3.,6.,367.},j%2?"Faint":"Azure",0,false);
        }
    }
    if (location==5)
    {
        const Pos origin{2920.,0.,0.};
        for (int j=0;j<36;++j)
        {
            const auto v=V6::Forward(j*10.);
            const Pos hook=origin+v*1338.;
            Cable(hook.at(h-36.),hook.at(1040.),3.8,"Brass");
            if (j%2==0)
            {
                Cable(hook.at(1040.),hook.at(773.),3.8,"Azure");
                Add("Drop",Pose(hook.at(758.),Yaw(0),{.31,.31,.31}),"Brass",false);
            }
        }
        for (int j=0;j<27;++j)
        {
            const double y=(j-13)*153.;
            const double top=1214.+127.*FMath::Cos(j*.76);
            const double bottom=j>10 && j<16?465.:29.;
            Wall({l-37.,y,(bottom+top)*.5},{65.,55.,top-bottom},"Bronze");
            Wall({l-72.,y,(bottom+top)*.5},{5.,6.,top-bottom-18.},j%3?"Faint":"Azure",0,false);
        }
        Sign({l-82.,0.,752.},1840.,230.,"Masthead");
        for (double side : {-1.,1.})
        {
            Lamp({l-423.,side*877.,416.},0xffb344,181.,998.,66.);
            Lamp({2840.,side*674.,642.},0x84b9ef,227.,1190.,81.);
            Spot({2480.,side*511.,765.},{.48,-side*.8,-.81},0xffba70,243.,1132.,47.);
        }
        Spot({2774.,0.,849.},{.22,0.,-1.},0xffe6be,171.,1169.,31.);
    }
}
}
