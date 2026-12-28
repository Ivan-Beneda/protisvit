#include "Theatre.h"

namespace Film
{
void Stage::Build(const V6::Salon& site)
{
    Surroundings(site);
    Interior(site);
    Collection(site);
    Catalogue(site);
    Details(site);
}
void Stage::Surroundings(const V6::Salon& s)
{
    const double L=s.width, W=s.breadth*.5;
    // Open horizon, river and terraced cycling path below the building.
    Add("Horizon",Pose({L/2,0,-184},Yaw(location==0?83.:121.),{811,811,811}),"Sky",false);
    Wall({L/2,0,-572},{94000,94000,96},"River",0,false,false);
    for (double side : {-1.,1.})
    {
        const double edge=(W+1180)*side;
        Wall({L/2,(W+595)*side,-251},{L+6680,1170,69},"Asphalt");
        Wall({L/2,edge,-355},{L+6700,83,322},"Casting");
        for (int j=-3;j<=11;++j)
        {
            const double x=j*639.;
            Cable({x,edge,-196},{x,edge,-78},4.4,"Graphite");
            Cable({x,edge,-81},{x+642,edge,-81},3.8,"Steel");
            for (int k=0;k<4;++k)
                Cable({x,edge,-101.-k*22},{x+643.,edge,-101.-k*22},1.26,"Steel");
            if ((j&1)==0)
            {
                Add((j%4)==0?"Hornbeam":"Judas",Pose({x,edge-337*side,-207},Yaw(random.FRandRange(-165.f,165.f)),
                    {1.25,1.33,1.47}),{},true);
            }
            else
            {
                Cable({x,edge-130*side,-210},{x,edge-130*side,180},4.2,"Charcoal");
                Add("Drop",Pose({x,edge-130*side,201},Yaw(0),{.43,.43,.43}),
                    night ? "Bulb" : "Milk",false);
            }
        }
        // Opposite embankment, apartments at varied setbacks and roof levels.
        Wall({L/2,(W+10000)*side,-507},{47000,6100,156},"Stone",0,false,false);
        for (int i=0;i<19;++i)
        {
            double x=(i-8)*2194.+random.FRandRange(-373.f,373.f);
            double y=(W+8610.+random.FRandRange(0.f,2760.f))*side;
            double h=random.FRandRange(.59f,1.77f);
            Add("Tower",Pose({x,y,-456},Yaw(random.FRandRange(-7.f,7.f)),
                {random.FRandRange(.76f,1.41f),random.FRandRange(.72f,1.6f),h}),{},false);
            for (int t=0;t<3;++t)
                Add((i+t)%2?"Hornbeam":"Judas",Pose({x+t*721.,(W+7180+92*t)*side,-480},Yaw(double(i*71+t*17)),
                    {1.65,1.72,1.49}),{},false);
        }
        // Slender outer facade of the adjacent gallery, cantilevered over ramps.
        const double wing=side>0 ? L+614 : -684;
        Wall({wing,(W+1430.)*side,472},{1380,2884,61},"Casting");
        Wall({wing,(W+1460.)*side,103},{1180,2750,52},"Stone");
        Wall({wing,(W+1380.)*side,287},{1140,2680,319},"ColdGlass",0,false,false);
        for (int i=0;i<13;++i)
        {
            double y=(W+87.+i*212)*side;
            Wall({wing-586*side,y,274},{24,13,340},"Graphite");
            if (i%4==0) Wall({wing-362*side,y,-60},{71,94,335},"Casting");
        }
        Add("Flight",Pose({wing-569*side,(W+869)*side,-225},Yaw(side>0?90.:-90.)));
    }
    // A concrete approach viaduct crossing the water in the middle distance.
    const double deck=L+3100.;
    Wall({deck,0,45},{1541,23360,97},"Casting");
    for (int j=-7;j<=7;++j)
    {
        Wall({deck,j*1530.,-232},{507,128,576},"Stone");
        Wall({deck-675,j*1530.,131},{13,1532,58},"Steel");
        Cable({deck-623,j*1530.,93},{deck-623,j*1530.,693},5.7,"Graphite");
        Cable({deck-623,j*1530.,691},{deck-442,j*1530.,698},4.8,"Graphite");
        Wall({deck-434,j*1530.,698},{93,35,13},night?"Bulb":"Steel",0,false);
    }
}
void Stage::Interior(const V6::Salon& s)
{
    const double L=s.width,W=s.breadth*.5,H=s.ceiling;
    const TCHAR* tile[]={TEXT("Paving"),TEXT("Parquet"),TEXT("Terrazzo"),
                         TEXT("Wet"),TEXT("Parquet"),TEXT("NightStone")};
    Wall({L*.5,0,-28},{L+180,2*W+180,48},"Ink",0,true,false);
    const int columns=FMath::CeilToInt(L/253.),rows=FMath::CeilToInt(2*W/226.);
    const double dx=L/columns,dy=2*W/rows;
    for (int x=0;x<columns;++x)
    for (int y=0;y<rows;++y)
    {
        Wall({(x+.5)*dx,(y+.5)*dy-W,-9.6},{dx-.71,dy-.71,19.2},tile[location],
             ((x*13+y*5)%4==2) ? 180. : 0.,true,false);
    }
    // Rail strips run between slab joints. They also lead to the lift reveal.
    for (double side : {-1.,1.})
    {
        Wall({L*.5,(W-86)*side,.11},{L-57,4.7,.28},"Brass",0,false,false);
        Wall({L*.5,(W-101)*side,.097},{L-57,1.44,.24},"Ink",0,false,false);
        for (int j=0;j<columns;++j)
            Wall({(j+.5)*dx,(W-83.)*side,.39},{dx*.61,2.1,.38},night?"Faint":"Bronze",0,false);
    }
    for (double side : {-1.,1.})
    {
        const bool solid=side>0 && (location==1 || location==4);
        const double y=(W+17)*side;
        const int panels=FMath::CeilToInt(L/261.);
        const double bay=L/panels;
        Wall({L/2,y,16},{L+30,52,32},night?"Graphite":"Casting");
        Wall({L/2,y,40},{L+15,23,16},"Ink");
        const double height=outdoor ? 421. : H-44.;
        if (solid)
        {
            for (int i=0;i<panels;++i)
            {
                const double x=(i+.5)*bay;
                Wall({x,y,H*.5},{bay-.82,52,H},location==4 ? "Noir" : "Teak");
                if (i%3==1)
                {
                    Wall({x,y-34,223},{161,13,240},"Black");
                    Wall({x,y-42,223},{153,4,232},"Brass");
                    Sign({x,y-45,223},146,221,FString::Printf(TEXT("Print%d"),(i+location)%4),90.);
                    Sign({x+103,y-28,154},39,17,"Label",90.);
                }
            }
        }
        else
        {
            for (int j=0;j<=panels;++j)
            {
                const double x=j*bay;
                Wall({x,y,height*.5+25},{12,31,height+47},"Ink");
                Wall({x,y-16.5*side,height*.5+25},{4.2,3.8,height+43},"Steel",0,false);
                if (j==panels) break;
                const double glassHeight=height-12;
                if (!outdoor || j%4!=3)
                    Wall({x+bay*.5,y+4.8*side,48+glassHeight*.5},{bay-8,1.18,glassHeight},
                         rain?"ColdGlass":"Glass",0,false,false);
                Wall({x+bay*.5,y,223},{bay,22,6},"Graphite");
                Wall({x+bay*.5,y,236},{bay,17,1.6},"Steel",0,false);
                if (height>570.) Wall({x+bay*.5,y,549},{bay,24,14},"Ink");
                if (j%3==1)
                {
                    Wall({x+bay*.5,y-7*side,149},{bay-43,3.1,3.7},"Diffuser",0,false);
                    Wall({x+bay*.5,y-7*side,157},{bay-43,3.1,1.5},"Diffuser",0,false);
                }
            }
        }
        Wall({L*.5,y,height+33},{L+200,97,48},"Graphite");
        Wall({L*.5,y-24*side,height+21},{L+93,51,13},"Bronze");
        if (height>650. && !solid)
        {
            Wall({L*.5,y+140*side,648},{L+250,402,41},"Casting");
            Wall({L*.5,y-67*side,645},{L+180,21,62},"Steel");
            Cable({0,y-76*side,620},{L,y-76*side,620},2.1,"Faint");
        }
    }
    // The railway-facing entrance and service wall use a different section
    // from the glass side elevations. The far wall contains the movable exit.
    const int n=FMath::CeilToInt((2*W)/280.);
    const double panel=2*W/n;
    for (int i=0;i<n;++i)
    {
        const double y=(i+.5)*panel-W;
        for (int j=0;j<FMath::CeilToInt(H/340.);++j)
        {
            Add("Cassette",Pose({-13,y,170+j*340.},Yaw(180),{1,panel/280.,1}));
        }
    }
    const double center=s.exit.y;
    const auto backdrop=night?"Noir":rain?"PaleWall":"Teak";
    for (double f : {-1.,1.})
    {
        const double span=W-center*f-152.;
        const int count=FMath::Max(1,FMath::CeilToInt(span/177.));
        for (int i=0;i<count;++i)
        {
            const double y=center+f*(152+(i+.5)*span/count);
            const double h=outdoor ? 548. : H;
            Wall({L+15,y,h*.5},{32,span/count-.84,h},backdrop);
            Wall({L-.5,y,24},{5,span/count,46},"Ink",0,false);
            if (i%4==2)
            {
                Wall({L-3.1,y,245},{8.9,14,390},night?"Brass":"Bronze");
                Wall({L-8.,y,245},{2.1,5,346},"Faint",0,false);
            }
        }
        Wall({L+6,center+f*148.,172},{64,26,342},"Graphite");
        Wall({L-27,center+f*147.,170},{3.6,6.8,310},"Brass",0,false);
        Wall({L+183,center+f*155.,176},{346,26,352},"Ink");
    }
    const double high=outdoor ? 548. : H;
    Wall({L+15,center,(high+322)*.5},{34,346,high-322},backdrop);
    Wall({L+8,center,326},{67,329,46},"Graphite");
    Wall({L-19,center,383},{19,250,69},"Ink");
    Sign({L-29.1,center,383},237,59,"Entrance");
    Wall({L+169,center,-9},{339,316,18},"Ramp");
    Wall({L+338,center,157},{17,316,314},"Diffuser");
    Wall({L+167,center,309},{326,282,13},"Bulb");
    Wall({L-12,center,2},{51,281,4},"Steel");
    if (location==0)
    {
        // The entrance bridge is deliberately offset so the western sun cuts
        // through two trusses onto the first marble alignment plate.
        Wall({730,0,721},{678,W*2+166,74},"Casting");
        Wall({394,0,827},{31,W*2,234},"Charcoal");
        Wall({1067,0,827},{28,W*2,227},"Charcoal");
        for (int j=-7;j<=7;++j)
        {
            Wall({390,j*192.,840},{35,11,245},"Steel");
            Wall({1063,j*192.,840},{35,11,245},"Steel");
        }
        Wall({1067,0,686},{22,2*W,12},"Brass");
        Sign({368,-187,819},1512,189,"Masthead");
        for (int j=0;j<5;++j)
            Wall({409+j*132.,0,680},{6,2*W,9},"Faint",0,false);
    }
    if (!outdoor)
    {
        const bool glazed=location==0 || location==2 || location==5;
        const int nx=FMath::CeilToInt(L/276.),ny=FMath::CeilToInt(2*W/273.);
        const double sx=L/nx,sy=2*W/ny;
        for (int x=0;x<nx;++x) for (int y=0;y<ny;++y)
        {
            const Pos c{(x+.5)*sx,(y+.5)*sy-W,H};
            if (glazed && x>1 && x<nx-1 && y>1 && y<ny-2)
            {
                Wall(c+Pos(0,0,12),{sx,sy,7},"ColdGlass",0,false,false);
                Wall(c+Pos(0,-sy*.5,10),{sx,8,22},"Ink");
                Wall(c+Pos(-sx*.5,0,10),{8,sy,22},"Ink");
            }
            else Add("Coffer",Pose(c,Yaw(0),{sx/280.,sy/280.,1}));
        }
        for (int x=0;x<=nx;x+=3)
        {
            Wall({x*sx,0,H-39.},{41,2*W+196,83},glazed?"Charcoal":"Casting");
            if (glazed) Wall({x*sx,0,H-82.},{17,2*W+44,9},"Bronze");
        }
    }
    else
    {
        // A canopy to either side leaves the middle of the court exposed.
        for (int i=0;i<2;++i)
        {
            const double x=i ? L-618. : 618.;
            Wall({x,0,581},{1236,2*W+87,61},"Casting");
            for (int j=-4;j<=4;++j)
                Wall({x,348.*j,544},{1190,23,13},"Diffuser",0,false);
        }
    }
}
void Stage::Collection(const V6::Salon& site)
{
    int order=0;
    for (const auto& item : site.plan)
    {
        ++order;
        const Pos p=item.center,q=item.half*2.;
        const Pos ground=p-Pos(0,0,item.half.z);
        switch (item.shape)
        {
        case V6::Fixture::Column:
            Wall(p,q,night?"Graphite":"Casting");
            for (double side : {-1.,1.})
            {
                Wall(p+Pos(side*(item.half.x+2),0,0),{4.2,18,q.z},"Bronze");
                Wall(p+Pos(0,side*(item.half.y+1),0),{q.x-18,2.6,q.z},
                     location==2?"Steel":"Stone",0,false);
            }
            Wall(ground+Pos(0,0,24),{q.x+11,q.y+11,48},"Ink");
            Wall(ground+Pos(0,0,50),{q.x+7,q.y+7,4},"Brass");
            break;
        case V6::Fixture::Garden:
        case V6::Fixture::Pool:
        {
            const bool pool=item.shape==V6::Fixture::Pool;
            const auto body=pool ? "PoolTile" : night ? "Noir" : "Vienna";
            Wall(p-Pos(0,0,3),{q.x,q.y,q.z-6},body);
            const auto bed=pool ? "PoolWater" : "Loam";
            Wall(ground+Pos(0,0,q.z-4),{q.x-26,q.y-26,3},bed,0,false,false);
            for (double f : {-1.,1.})
            {
                Wall(ground+Pos((q.x-15)*.5*f,0,q.z-5),{15,q.y,10},body);
                Wall(ground+Pos(0,(q.y-15)*.5*f,q.z-5),{q.x-30,15,10},body);
                Cable(ground+Pos(-q.x*.5,q.y*.5*f,9),ground+Pos(q.x*.5,q.y*.5*f,9),1.4,"Brass");
            }
            if (!pool)
            {
                const Pos top=ground+Pos(0,0,q.z-5);
                const double treeScale=location==3 ? .89 : location==2 ? 1.53 : 1.13;
                Add(order%3==0 ? "Judas" : "Hornbeam",Pose(top,Yaw(61.*order),{treeScale,treeScale,treeScale}));
                for (int j=0;j<16;++j)
                {
                    const double f=double(j%8)/7.-.5;
                    const Pos a=top+Pos((q.x-149)*f,(q.y*.5-87)*(j>=8?1.:-1.),1.);
                    const double v=random.FRandRange(.58f,1.35f);
                    Add(j%3==0 ? "Clump" : "Fern",Pose(a,Yaw(random.FRandRange(-170.f,170.f)),{v,v,v}));
                    if (j%4==1) Add("Fallen",Pose(a,Yaw(71.*j)),{},false);
                }
            }
            break;
        }
        case V6::Fixture::Harp:
            Add("Harp",Pose(ground,Yaw(order*24.),{q.x/243.,q.y/295.,q.z/358.}));
            break;
        case V6::Fixture::Fold:
            Add("Fold",Pose(ground,Yaw(-28.),{q.x/458.,q.y/432.,q.z/533.}));
            break;
        case V6::Fixture::Spiral:
            Add("Spiral",Pose(ground,Yaw(22.)));
            break;
        case V6::Fixture::Bench:
            Add("Bench",Pose(ground,Yaw(q.x<q.y?90.:0.)));
            break;
        case V6::Fixture::Case:
            Add("Casework",Pose(ground,Yaw(ground.y>0?90.:-90.)));
            break;
        case V6::Fixture::Astrolabe:
            Add("Post",Pose(p,Yaw(0),q*.01),"Black");
            Add("Post",Pose(p+Pos(0,0,27),Yaw(0),{4.99,4.99,.35}),"Bronze");
            Add("Well",Pose(ground+Pos(0,0,q.z+9)),{},false);
            break;
        default:
            Wall(p,q,night?"Noir":location==3?"Casting":"PaleWall");
            Wall(ground+Pos(0,0,12),{q.x+4,q.y+4,24},"Graphite");
            Wall(ground+Pos(0,0,q.z-2),{q.x+3,q.y+3,4},"Brass");
            break;
        }
    }
}
void Stage::Catalogue(const V6::Salon& s)
{
    const double L=s.width,W=s.breadth*.5,H=s.ceiling;
    for (int k=0;k<2;++k)
    {
        const double x=k ? L-524. : FMath::Min(1406.,L*.41);
        const double y=k ? W-148 : -W+129;
        const double z=outdoor ? 316. : FMath::Min(484.,H-214.);
        const double h=outdoor ? 287. : 383.;
        Wall({x,y,z},{4.2,h*.505,h+3},"Ink");
        Sign({x-2.6,y,z},h*.5,h,"Banner");
        Sign({x+2.6,y,z},h*.5,h,"Banner",180.);
        for (double side : {-1.,1.})
            Cable({x,y+side*h*.2,z+h*.5},{x,y+side*h*.2,outdoor?548.:H},.67,"Steel");
        Cable({x,y-h*.28,z-h*.5},{x,y+h*.28,z-h*.5},2.13,"Bronze");
    }
    for (int i=0;i<4;++i)
    {
        const double y=(i-1.5)*336.;
        Wall({13,y,223},{14,194,281},"Ink");
        Sign({20.6,y,223},181,268,FString::Printf(TEXT("Print%d"),(i+location)%4),180.);
        Sign({2,y+120,137},46,21,"Label",180.);
    }
    for (double f : {-1.,1.})
    {
        const double z=outdoor ? 497 : FMath::Min(H-105,706.);
        const double y=(W-356)*f;
        if (!outdoor)
        {
            Wall({L/2,y,z},{L-216,13,16},"Graphite");
            for (int j=0;j<int(L/192);++j)
            {
                const double x=180+j*183.;
                Add("Spot",Pose({x,y,z-8},Yaw(f>0?180.:0.)),{},false);
                if (j%3==1) Cable({x,y,z},{x,y,H+3},1.2,"Steel");
            }
        }
        const int count=outdoor ? 2 : 5;
        for (int j=0;j<count;++j)
        {
            const double x=outdoor ? (j ? L-749 : 801) : 481.+j*(L-962.)/4;
            const double h=z-(outdoor?143.:133.+(j%3)*49);
            const double offset=y*.81;
            Add("Pendant",Pose({x,offset,h}),{},false);
            Cable({x,offset,h+49},{x,offset,outdoor?547.:H},1.13,"Graphite");
            if ((j+1)%2 || night)
                Spot({x,offset,h-7},{.07,-.12*f,-1},0xffd49f,night?162.:95.,h*1.52,49.);
        }
    }
    if (location==5)
    {
        // Radial brass hub, inclined light well and a segmented planetarium.
        const Pos p{2920,0,H-205};
        for (int r=0;r<6;++r)
        {
            const double radius=294+r*208.;
            for (int j=0;j<72;++j)
            {
                const auto a=V6::Forward(5.*j),b=V6::Forward(5.*(j+1));
                const Pos arch=p-Pos(0,0,r*72.);
                Cable(arch+a*radius,arch+b*radius,11.8,"Bronze");
                Cable(arch+a*radius-Pos(0,0,14),arch+b*radius-Pos(0,0,14),2.3,"Faint");
                if (r>0 && j%3==0)
                    Cable(arch+a*radius,arch+a*(radius-208.)+Pos(0,0,72),6.2,"Steel");
            }
        }
    }
}
}
