#include "Viewfinder.h"

namespace Film
{
void Ink::Plan()
{
    const auto& s=play.site;
    const auto step=FString::Printf(TEXT("    /    %02d"),s.index+1);
    Chrome(Section(s.index),Tr("PLÁN SÁLY","FLOOR PLAN")+step);
    const double x=L+21.,right=R-414.,w=right-x;
    const double top=T+233.,h=599.;
    const double zoom=FMath::Min((w-93.)/s.width,(h-71.)/s.breadth);
    const double left=x+(w-s.width*zoom)*.5,middle=top+h*.5;
    auto u=[&](Pos p) { return left+zoom*p.x; };
    auto v=[&](Pos p) { return middle+zoom*p.y; };
    const double roof=middle-s.breadth*zoom*.5;
    Fill(x,top,w,h,Pulp);
    for (int j=0;j<int(s.width/250.);++j)
        Rule(u({j*250.,0}),roof,u({j*250.,0}),roof+s.breadth*zoom,Teal,1.1,.14);
    for (int j=-int(s.breadth/500.);j<=int(s.breadth/500.);++j)
        Rule(left,middle+j*250.*zoom,left+zoom*s.width,middle+j*250.*zoom,Teal,1.1,.14);
    Frame(left,roof,s.width*zoom,s.breadth*zoom,FMath::Min(s.width,s.breadth)*zoom*.42,PrintBlack,1.,2.8);
    for (const auto& a : s.plan)
    {
        const auto color=a.shape==V6::Fixture::Garden?0x517155:a.shape==V6::Fixture::Pool?0x53817e:0x5c625b;
        Fill(u(a.lower()),v(a.lower()),a.half.x*2*zoom,a.half.y*2*zoom,color,.92);
    }
    for (const auto& rail : s.rails)
    {
        const auto color=rail.open?Teal:Brick;
        Pos previous=rail.pad;
        Arc(u(previous),v(previous),11,0.,360.,color,3.,1.,18);
        for (int k=0;k<rail.count;++k)
        {
            const auto& m=s.mirrors[rail.mirrors[k]];
            const auto axis=m.normal().right()*115.;
            Rule(u(m.p-axis),v(m.p-axis),u(m.p+axis),v(m.p+axis),color,6.);
            Rule(u(previous),v(previous),u(m.p),v(m.p),color,1.8,.61);
            previous=m.p;
        }
        Rule(u(previous),v(previous),u(rail.socket),v(rail.socket),color,1.8,.61);
        const auto a=u(rail.socket),b=v(rail.socket);
        Fill(a-7,b-7,14,14,color);
    }
    Fill(u(s.exit)-8,v(s.exit)-23,16,46,Teal);
    if (!play.photographed()) Frame(u(s.plate)-12,v(s.plate)-11,24,22,10,Teal,1.,4.);
    for (const auto& m : s.machines) if (m.alive())
    {
        Arc(u(m.p),v(m.p),7.,0.,360.,Brick,3.8,1.,14);
        Cross(u(m.p),v(m.p),4.,Brick);
    }
    const Pos back=play.pos-play.forward().flat().unit()*68.;
    const Pos side=play.forward().flat().unit().right()*67.;
    const Pos tip=play.pos+play.forward().flat().unit()*113.;
    for (const auto& end : {back+side,back-side})
    {
        Rule(u(tip),v(tip),u(end),v(end),Snow,8.);
        Rule(u(tip),v(tip),u(end),v(end),Coal,5.);
    }
    const double legend=right+53.;
    Line(Tr("PÔDORYS","LEGEND"),legend,top+32,22.8,Amber,Numeric,0,1.12);
    const char* sk[]={"Poloha","Kruh","Zrkadlo","Prijímač","Snímka","Protivník","Východ"};
    const char* en[]={"You","Floor mark","Mirror","Receiver","Negative","Machine","Exit"};
    for (int j=0;j<7;++j)
    {
        double base=top+102+j*62.;
        const FString icons[]={TEXT(">"),TEXT("O"),TEXT("/"),TEXT("+"),TEXT("[ ]"),TEXT("×"),TEXT("II")};
        Line(icons[j],legend+15,base,29.,j>3?Sea:Amber,Numeric,.5);
        Line(Tr(sk[j],en[j]),legend+63,base,27.*ui,Snow,Read,0.,0.,1.,false,269.);
    }
    const auto count=FString::Printf(TEXT("%02d"),play.opponents());
    Line(count+Tr("    aktívnych","    active"),legend,top+575.,24.,Sand,Numeric);
    Bottom(Pad("TAB","VIEW")+Tr("   Späť do hry","   Resume"));
}
}
