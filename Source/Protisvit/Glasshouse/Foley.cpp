#include "Foley.h"

namespace V6
{
namespace
{
enum Material { Impact,Motor,Vapour,Gravel,Hiss,Porcelain,Whip,Windup,Rattle };
double Soft(double value)
{
    return value/(1.+std::abs(value)*.81);
}
}
double Foley::random()
{
    seed^=seed<<13u;seed^=seed>>17u;seed^=seed<<5u;
    return double(seed)*4.656612873077393e-10-1.;
}
void Foley::level(int salon,double overall,double background,bool reading)
{
    scene=salon;
    wet=salon==2 ? .54 : salon==3 ? 1. : 0.;
    effects=Sat(overall);
    ambience=Sat(background);
    duck=reading ? .49 : 1.;
}
void Foley::source(int recipe,double delay,double pitch,double time,double power,double pan)
{
    Voice* slot=nullptr;
    double lowest=1.e7;
    for (auto& v : bank)
    {
        if (v.end<=0.) { slot=&v; break; }
        double score=v.gain*(1.-Sat(v.age/v.end));
        if (score<lowest) { lowest=score;slot=&v; }
    }
    if (!slot) return;
    *slot=Voice{};
    slot->age=-delay;slot->recipe=recipe;slot->end=time;
    slot->pitch=pitch*(1.+random()*.048);slot->gain=power;
    slot->position=std::clamp(pan,-.88,.88);
}
void Foley::event(const Event& e,Vec eye,Vec facing)
{
    const double distance=Range(e.p,eye);
    const double power=e.amount/std::sqrt(1.+distance*distance/1300000.);
    const double side=(e.p-eye).unit().dot(facing.flat().unit().right());
    auto add=[&](Material recipe,double delay,double pitch,double time,double gain)
    {
        source(recipe,delay,pitch,time,gain*power,side);
    };
    using R=Response;
    switch(e.sound)
    {
    case R::Pulse:
        add(Impact,0.,89.,.18,.74);add(Hiss,.001,6400.,.132,.69);
        add(Whip,.003,1920.,.146,.23);add(Motor,.038,136.,.188,.31);
        add(Rattle,.095,911.,.074,.34);
        break;
    case R::Bounce:
        add(Porcelain,.008,1591.,.352,.43);add(Whip,.013,3144.,.147,.29);
        break;
    case R::Lock:
    case R::Gate:
        add(Motor,0.,103.,.96,.68);add(Impact,.18,69.,.52,.83);
        add(Porcelain,.29,1194.,.64,.52);add(Rattle,.57,599.,.43,.44);
        break;
    case R::Charge:
        add(Rattle,0.,1283.,.05,.44);add(Windup,.005,318.,.084,.13);
        break;
    case R::Plate:
        add(Gravel,.01,1148.,.14,.29);add(Impact,.008,329.,.071,.2);
        break;
    case R::Deflected:
        add(Rattle,0.,2417.,.181,.43);add(Motor,.04,170.,.293,.41);
        break;
    case R::Burn:
        add(Vapour,0.,736.,.79,.65);add(Impact,.045,126.,.14,.47);
        add(Rattle,.49,731.,.18,.51);add(Rattle,.64,1030.,.09,.61);
        break;
    case R::Rotate:
        add(Motor,0.,194.,.191,.5);add(Rattle,.061,916.,.094,.53);
        break;
    case R::Align:
        add(Rattle,0.,903.,.11,.41);add(Motor,.019,163.,.16,.33);
        break;
    case R::Film:
        add(Rattle,0.,1878.,.063,.61);add(Impact,.012,163.,.13,.53);
        add(Rattle,.084,1782.,.06,.65);add(Motor,.13,217.,.44,.45);
        break;
    case R::Shock:
        add(Impact,0.,57.,.73,.98);add(Gravel,.018,184.,.54,.78);
        add(Vapour,.032,434.,.59,.66);
        break;
    case R::Warning:
        add(Windup,0.,361.,.79,.37);add(Vapour,.029,710.,.68,.37);
        break;
    case R::Jet:
        add(Whip,.001,983.,.32,.42);add(Impact,0.,159.,.19,.67);
        break;
    case R::Hit:
        add(Rattle,0.,1494.,.078,.87);add(Porcelain,.007,833.,.256,.43);
        break;
    case R::Shatter:
        add(Impact,0.,83.,.51,.94);add(Gravel,.012,4332.,.52,.77);
        for (int j=0;j<4;++j)
            add(Porcelain,.061+.09*j,1346.+704.*random(),.28,.31);
        break;
    case R::Damage:
        add(Impact,0.,64.,.43,.94);add(Gravel,.024,407.,.22,.81);
        break;
    case R::Repair:
        add(Vapour,0.,722.,.43,.29);add(Rattle,.245,551.,.1,.38);
        break;
    case R::Step:
        add(Impact,0.,98.,.114,.35);add(Gravel,.012,scene==1?1581.:712.,.138,.33);
        if (wet>.9) add(Hiss,.013,2183.,.132,.13);
        break;
    case R::Jump:
    case R::Dash:
        add(Vapour,0.,616.,.268,.53);add(Gravel,.013,581.,.17,.41);
        break;
    case R::Awaken:
        add(Motor,.017,136.,.719,.32);add(Rattle,.527,683.,.19,.25);
        break;
    case R::Victory:
        add(Impact,0.,61.,.69,.67);add(Vapour,.02,551.,1.61,.39);
        add(Rattle,.95,1277.,.19,.48);
        break;
    }
}
void Foley::switchButton(bool enter)
{
    source(Rattle,0.,enter?1281.:973.,.061,enter?.27:.16,0.);
    if (enter) source(Impact,.012,178.,.079,.17,0.);
}
double Foley::sample(Voice& v)
{
    if (v.end<=0.) return 0.;
    const double t=v.age;
    v.age+=1./Rate;
    if (t<0.) return 0.;
    if (t>v.end) { v.end=0.;return 0.; }
    const double u=t/v.end;
    const double randomValue=random();
    const double cutoff=std::clamp(v.pitch*.000095,.012,.98);
    v.memory+=(randomValue-v.memory)*cutoff;
    v.tap+=(v.memory-v.tap)*.071;
    v.resonance+=Tau*v.pitch/Rate;
    const double a=v.resonance;
    const double start=Sat(t*1360.);
    const double tail=(1.-u)*(1.-u);
    double value=0.;
    switch(v.recipe)
    {
    case Impact: value=std::sin(a*(1.71-.81*u))*.75+v.memory*3.1;break;
    case Motor:
        value=(.33*std::sin(a*(1.13-.27*u))+.18*std::sin(a*2.99)+v.memory*2.13)
             *Sat(u*23.)*(.42+.58*std::abs(std::sin(a*.12)));break;
    case Vapour: value=(v.memory-.77*v.tap)*4.8*Sat(u*9.);break;
    case Gravel: value=v.memory*1.72+(randomValue-v.memory)*.61*std::abs(std::sin(a*.062));break;
    case Hiss: value=(randomValue-v.memory)*1.12+v.memory*.39;break;
    case Porcelain: value=.59*std::sin(a)+.21*std::sin(a*2.358)+.19*std::sin(a*5.594);break;
    case Whip: value=(.72*std::sin(a*(1.31-.765*u))+.63*v.memory)*Sat((1.-u)*2.5);break;
    case Windup: value=(std::sin(a*(.71+.84*u))*.29+v.memory*1.52)*Sat(9.*u)*(.42+u*5.4);break;
    case Rattle: value=randomValue*.88+std::sin(a*1.91)*.19+v.memory;break;
    }
    return value*start*tail*v.gain;
}
void Foley::render(std::int16_t* stereo,int frames)
{
    for (int i=0;i<frames;++i)
    {
        const double a=random(),b=random();
        wind+=(a-wind)*.0054;
        swell+=(b-swell)*.000036;
        rainL+=(a-rainL)*.24;rainR+=(b-rainR)*.24;
        hydrant+=(wind-hydrant)*.065;
        const double air=hydrant*(.33+wet*.31)+wind*(.19+std::abs(swell)*7.);
        const double wall=.074+.04*std::abs(swell)*43.;
        double l=ambience*(air+wet*(rainL*wall+a*.016));
        double r=ambience*(air*.83+wet*(rainR*wall+b*.016));
        for (auto& voice : bank) if (voice.end>0.)
        {
            const double level=sample(voice)*.63;
            l+=level*(1.-voice.position*.79);
            r+=level*(1.+voice.position*.79);
        }
        const int small=(head+Taps-2543)%Taps;
        const int large=(head+Taps-6323)%Taps;
        const int deep=(head+Taps-10177)%Taps;
        const double oldL=echoR[small]*.17+echoL[large]*.21+echoR[deep]*.16;
        const double oldR=echoL[small]*.14+echoR[large]*.24+echoL[deep]*.17;
        const double room=scene==3?.37:scene==1?.76:.97;
        echoL[head]=float(l+oldL*room);echoR[head]=float(r+oldR*room);
        head=(head+1)%Taps;
        const double dry=effects*duck*.87;
        left+=((l+oldL*room)*dry-left)*.82;
        right+=((r+oldR*room)*dry-right)*.82;
        stereo[i*2]=std::int16_t(std::clamp(Soft(left),-.98,.98)*32767.);
        stereo[i*2+1]=std::int16_t(std::clamp(Soft(right),-.98,.98)*32767.);
    }
}
}
