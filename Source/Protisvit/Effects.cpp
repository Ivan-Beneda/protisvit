#include "Theatre.h"

namespace Film
{
void Stage::Effects(const V6::Projection& play,double dt)
{
    if (rain) Weather(play.site);
    int beams=0, darts=0, rings=0, sparksUsed=0;
    auto acquire=[this](TArray<Piece*>& pool,int& count,const FString& geometryKey,const FString& paint)
    {
        Piece* p=count<pool.Num() ? pool[count] : nullptr;
        if (!p) { p=Moving(geometryKey,paint,false);pool.Add(p); }
        else { Show(p,true);p->SetMaterial(0,Paint(paint)); }
        ++count;
        return p;
    };
    auto ray=[&](Pos a,Pos b,const FString& hue,double radius)
    {
        if (V6::Range(a,b)<.7) return;
        auto* p=acquire(beamPool,beams,"Wire",hue);
        Set(p,Between(a,b,radius));
    };
    auto ring=[&](Pos c,double r,double margin,const FString& ink,double fraction)
    {
        int n=FMath::Clamp(int(r/23.)+18,24,76);
        for (int i=0;i<n;++i)
        {
            const Pos a=c+V6::Forward(360.*i/n)*r;
            const Pos b=c+V6::Forward(360.*(i+fraction)/n)*r;
            Set(acquire(ripplePool,rings,"Wire",ink),Between(a,b,margin));
        }
    };
    if (play.aim>.28 && play.preview.count)
    {
        const auto& beam=play.preview;
        for (int j=0;j<beam.count;++j)
        {
            const auto& leg=beam.legs[j];
            const Pos from=j ? leg.from : camera+V6::Forward(look.Yaw-4.,look.Pitch)*51.+
                            V6::Forward(look.Yaw).right()*8.+Pos(0.,0.,-8.);
            ray(from,leg.to,j?"RimRay":"ThinRay",j?1.32:.29);
        }
    }
    if (play.trail>0.)
    {
        const double strength=play.trail/.131;
        for (int i=0;i<play.trace.count;++i)
        {
            const auto& leg=play.trace.legs[i];
            const Pos from=i ? leg.from : camera+V6::Forward(look.Yaw-4.,look.Pitch)*56.+
                            V6::Forward(look.Yaw).right()*(14.-play.aim*7.)+Pos(0.,0.,-10.);
            ray(from,leg.to,i?"Bank":"ArcWhite",.48+strength*2.7);
            corona.Add({leg.to,147.*strength,i?0x4effedu:0xffdd94u});
        }
    }
    for (const auto& dart : play.darts)
    {
        const double d=dart.radius*.02;
        Set(acquire(dartPool,darts,"Drop","Hot"),Pose(dart.p,Yaw(0),{d,d,d}));
        ray(dart.p-dart.velocity*.119,dart.p,"Hot",2.9);
        corona.Add({dart.p,91.,0xf93d17});
    }
    for (const auto& m : play.site.machines)
    {
        if (!m.alive() || m.boil<=0.) continue;
        const double wind=m.boil/m.charge();
        if (m.kind==V6::Creature::Crab || (m.kind==V6::Creature::Orrery && m.cycle%2))
            ring(m.p.at(6.),85.+284.*(1.-wind),3.2,"Hot",.74);
        else if (wind>.31)
            ray(m.p,m.watch-Pos(0,0,46.),"TraceRay",1.33+wind);
    }
    for (const auto& wave : play.surges)
    {
        ring(wave.center.at(13.),wave.radius,6.43,"Hot",1.);
        if (wave.radius>51.) ring(wave.center.at(18.),wave.radius-38.,2.8,"ArcWhite",.56);
    }
    for (const auto& e : play.events)
    {
        using R=V6::Response;
        int n=e.sound==R::Shatter ? 34 : e.sound==R::Bounce ? 11 : e.sound==R::Hit ? 9 :
            e.sound==R::Plate ? 4 : e.sound==R::Lock ? 25 : 0;
        for (int j=0;j<n && sparks.Num()<128;++j)
        {
            const double a=random.FRandRange(-178.f,178.f),b=random.FRandRange(-24.f,83.f);
            const double life=random.FRandRange(.085f,.49f);
            const int paletteId=e.sound==R::Lock || e.sound==R::Bounce ? 2 : j%2;
            sparks.Add({e.p,V6::Forward(a,b)*random.FRandRange(193.f,561.f),life,life,
                random.FRandRange(.58f,1.96f),paletteId});
        }
    }
    for (int j=sparks.Num()-1;j>=0;--j)
    {
        auto& bit=sparks[j];
        bit.life-=dt;
        if (bit.life<=0.) { sparks.RemoveAtSwap(j);continue; }
        bit.v.z-=893.*dt;
        bit.p+=bit.v*dt;
        if (bit.p.z<1.) { bit.p.z=1.;bit.v.z=FMath::Abs(bit.v.z)*.36; }
        auto* spark=acquire(sparkPool,sparksUsed,"Wire",bit.style==2?"Bank":bit.style?"Hot":"ArcWhite");
        Set(spark,Between(bit.p,bit.p-bit.v*.037,bit.width*V6::Sat(bit.life/bit.span)));
    }
    auto retire=[](TArray<Piece*>& pool,int count) { for (int j=count;j<pool.Num();++j) Show(pool[j],false); };
    retire(beamPool,beams);retire(dartPool,darts);retire(ripplePool,rings);retire(sparkPool,sparksUsed);
}

}
