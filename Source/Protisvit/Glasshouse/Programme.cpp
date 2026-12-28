// Six measured volumes of a single riverfront museum. The same description
// drives set dressing, cover, optical paths and the visitor's printed plan.
#include "Optics.h"

namespace V6
{
void Salon::piece(Fixture kind,Vec origin,Vec size,bool wall)
{
    plan.push_back({kind, origin+Vec(0,0,size.z*.5), size*.5, wall});
}
int Salon::spawn(Creature kind,Vec anchor,int stage,int rail)
{
    Machine unit{kind,anchor,anchor,anchor,{},{}};
    unit.phase=stage;
    unit.rail=rail;
    unit.hits=unit.maxHits=kind==Creature::Kite ? 6 : kind==Creature::Crab ? 8 :
        kind==Creature::Sentinel ? 10 : 24;
    unit.guard=kind==Creature::Sentinel;
    unit.timer=.94+double((machines.size()*19+3)%14)*.09;
    machines.push_back(unit);
    const int id=int(machines.size())-1;
    if (rail>=0) rails[rail].sentinel=id;
    return id;
}
int Salon::line(Vec pad,Vec left,Vec socket,int offset,int stop,Vec other,int spin)
{
    Rail rail;
    rail.pad=pad; rail.socket=socket.at(Eye);
    const int id=int(rails.size());
    const bool twice=other.x!=0.;
    rail.count=twice ? 2 : 1;
    auto mirror=[&](Vec before,Vec at,Vec after,int delta,int home)
    {
        const Vec aligned=((before-at).flat().unit()+(after-at).flat().unit()).unit();
        const int initial=std::clamp(home+delta,0,6);
        const int k=int(mirrors.size());
        mirrors.push_back({at.at(Eye),aligned,id,initial,home,double(initial-home)});
        return k;
    };
    rail.mirrors[0]=mirror(pad,left,twice?other:socket,offset,stop);
    if (twice) rail.mirrors[1]=mirror(left,other,socket,spin,3);
    rails.push_back(rail);
    return id;
}

Salon Salon::Compose(int room,Difficulty mode)
{
    Salon s;
    s.index=std::clamp(room,0,LastRoom);
    auto gallery=[&](double length,double span,double height,Vec from,Vec to,double view)
    {
        s.width=length; s.breadth=span; s.ceiling=height;
        s.start=from; s.exit=to; s.heading=view;
    };
    auto column=[&](double x,double y,double size=104.)
    {
        s.piece(Fixture::Column,{x,y},{size,size,s.ceiling});
    };
    auto garden=[&](double x,double y,double dx,double dy)
    {
        s.piece(Fixture::Garden,{x,y},{dx,dy,58});
    };
    auto wall=[&](double x,double y,double dx,double dy,double h)
    {
        s.piece(Fixture::Wall,{x,y},{dx,dy,h});
    };
    auto bench=[&](double x,double y,bool side=false)
    {
        s.piece(Fixture::Bench,{x,y},side ? Vec(64,254,46) : Vec(254,64,46));
    };
    auto vitrine=[&](double x,double y)
    {
        s.piece(Fixture::Case,{x,y},{143,143,128});
    };
    auto siteFilm=[&](Vec p,Vec normal)
    {
        s.plate=p; s.plateNormal=normal;
    };
    auto kite=[&](double x,double y,double z,int phase=0)
    {
        s.spawn(Creature::Kite,{x,y,z},phase);
    };
    auto crab=[&](double x,double y,int phase=0)
    {
        s.spawn(Creature::Crab,{x,y,96},phase);
    };
    auto sentry=[&](int rail,int phase=0)
    {
        s.spawn(Creature::Sentinel,s.rails[rail].socket,phase,rail);
    };
    switch(s.index)
    {
    case 0:
        // The post-tensioned concrete bridge frames the first amber receiver.
        gallery(3600,2700,1090,{330,-350},{3600,-120},11);
        s.line({1170,-138},{1790,732},{2990,-630},-1,2);
        garden(580,908,814,486);
        garden(2890,880,755,470);
        column(1160,1036); column(2400,1036);
        column(1160,-1103);column(2400,-1103);
        s.piece(Fixture::Fold,{1770,-845},{459,422,567});
        bench(915,-751,true);bench(2585,616);
        wall(1360,-1042,270,54,326);
        vitrine(3190,442);
        siteFilm({1360,-1009,175},{0,1});
        kite(2680,272,216,1);
        kite(2160,-542,284,1);
        break;
    case 1:
        // A single glazed flank overlooks the descending ferry landing.
        gallery(4570,2210,654,{290,459},{4570,640},-11);
        s.line({1730,397},{2480,-776},{3850,33},2,3);
        wall(900,-526,185,904,458);
        s.piece(Fixture::Harp,{572,-390},{241,309,361});
        wall(2940,640,94,890,490);
        wall(3620,-696,824,74,407);
        column(1800,-922,88); column(4140,-922,88);
        column(1800,922,88); column(4140,922,88);
        bench(2290,704);bench(3370,-447);
        vitrine(1490,-618);vitrine(3480,829);
        siteFilm({2994,553,171},{1,0});
        kite(2020,-342,217);crab(2240,356);
        sentry(0);
        kite(3910,-442,289,1);crab(3830,413,1);
        break;
    case 2:
        // Winter garden. Two parallel exposures, one on either side of the water.
        gallery(4850,3840,1370,{450,-596},{4850,0},13);
        s.line({1450,-607},{2310,-1500},{3890,-700},-2,4);
        s.line({1540,793},{2810,1610},{4110,561},1,2);
        garden(660,-1440,845,618);garden(660,1510,845,618);
        garden(4110,1490,913,588);garden(4040,-1490,826,574);
        for (double y : {-1.,1.})
        {
            column(1240,y*1651);column(3370,y*1651);
            bench(2090,y*467);
            vitrine(3160,y*474);
        }
        s.piece(Fixture::Pool,{2510,0},{1490,672,35});
        s.piece(Fixture::Spiral,{2510,0,34},{382,382,756},false);
        wall(1020,-55,67,392,278);
        siteFilm({1061,-55,164},{1,0});
        kite(1480,-1003,324);kite(1930,586,238);crab(1460,-478);
        sentry(1);
        kite(3620,1100,309,1);crab(3420,-701,1);
        break;
    case 3:
        // Rain on black granite. A protected transfer through the sculpture court.
        gallery(5010,3140,910,{370,-699},{5010,-830},22);
        s.line({1180,-469},{1760,874},{4370,-617},2,2,{3480,817},-2);
        garden(737,1206,1072,497);garden(4400,1220,915,446);
        wall(2640,-513,503,1410,465);
        s.piece(Fixture::Harp,{2630,55,465},{287,223,362},false);
        s.piece(Fixture::Pool,{2610,-1360},{1580,380,26});
        column(1370,-1228); column(3910,-1228);
        column(1370,1290);column(3910,1290);
        wall(450,208,814,86,355);
        bench(2010,-844,true);bench(3350,-859,true);
        vitrine(624,-1282);vitrine(4480,391);
        siteFilm({2898,-479,173},{1,0});
        kite(1450,343,236);crab(1740,-697);
        kite(2770,1020,312);sentry(0);
        kite(4110,754,219,1);kite(3690,-760,279,1);crab(3370,328,1);
        break;
    case 4:
        // Black-box gallery. A pair of successive chambers share a narrow light well.
        gallery(6280,3040,806,{406,378},{6280,340},-12);
        s.line({1130,218},{1870,-1055},{2600,772},-2,3);
        s.line({3740,-548},{4170,927},{5810,-703},-1,1,{5400,973},2);
        wall(3180,-869,132,1297,637);wall(3180,873,132,1291,637);
        wall(800,-785,133,877,398);
        s.piece(Fixture::Fold,{1560,968},{365,403,484});
        s.piece(Fixture::Harp,{4900,-817},{314,264,362});
        s.piece(Fixture::Harp,{4900,-498},{256,223,342});
        column(2530,-1240);column(3880,-1232);column(5760,1270);
        bench(2320,-495,true);bench(3660,882,true);bench(5670,408);
        vitrine(1140,-816);vitrine(2550,-998);vitrine(5430,-1024);
        siteFilm({3253,732,171},{1,0});
        kite(1710,363,252);crab(1260,-370);sentry(0);
        kite(3920,236,231,1);kite(5270,937,288,1);
        crab(5420,-521,1);sentry(1,1);
        kite(5630,292,183,2);crab(3610,130,2);
        break;
    default:
        // The dome is an annular fight. Sight lines cut past the central orrery.
        gallery(5510,4590,1670,{420,0},{5510,0},0);
        s.line({1690,-1010},{2780,-1950},{3960,-860},-2,2);
        s.line({1730,1040},{2360,1920},{4390,720},2,3,{3810,1830},-1);
        for (double f : {-1.,1.})
        {
            column(1230,1820*f,134); column(4670,1810*f,134);
            wall(1470,538*f,253,103,236);
            wall(4250,360*f,261,116,237);
            garden(572,1620*f,754,729);garden(4900,1610*f,731,659);
            vitrine(1940,1583*f);
        }
        s.piece(Fixture::Astrolabe,{2920,0},{529,529,72});
        wall(4900,-804,86,449,312);
        siteFilm({4850,-812,167},{-1,0});
        s.spawn(Creature::Orrery,{2920,0,312});
        kite(2250,1064,246);kite(2280,-1040,218);
        crab(2270,-812,1);kite(3380,-1005,209,1);
        crab(2260,919,2);kite(3020,1115,286,2);kite(3750,710,259,2);
        break;
    }
    if (mode==Difficulty::Inverted)
    {
        for (auto& m : s.mirrors)
        {
            m.home=6-m.home;
            m.stop=(m.home+4)%7;
            m.angle=m.offset();
        }
    }
    return s;
}
}
