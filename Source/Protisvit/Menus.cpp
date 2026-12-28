#include "Viewfinder.h"

namespace Film
{
void Ink::List(double x,double y,double w,double gap,double size)
{
    const auto choices=app.Choices();
    for (int i=0;i<choices.Num();++i)
    {
        const double base=y+gap*i;
        const bool active=app.Selected==i;
        const auto text=Label(choices[i]);
        Hot(x-22,base-gap*.72,w+32,gap,i);
        if (active)
        {
            const double n=pref.controls.reduceMotion?0.:2.4*FMath::Sin(app.Clock*3.4);
            Rule(x-8,base-19,x+21+n,base-19,Amber,3.8);
            Rule(x+9+n,base-30,x+21+n,base-19,Amber,3.8);
            Rule(x+9+n,base-8,x+21+n,base-19,Amber,3.8);
        }
        else Line(FString::Printf(TEXT("%02d"),i+1),x,base-7,20.5,Cream,Numeric,0,0,.67);
        Line(text,x+51,base,size*(active?1.06:1.),active?Amber:Snow,Display,0,.56,active?1.:.9,false,w-66);
        if (choices[i]==EFilmAction::Continue)
        {
            const auto corner=FString::Printf(TEXT("%02d / 06"),app.Album.resume.room+1);
            Line(corner,x+w-12,base-7,21.,Sand,Numeric,1.,1.);
        }
    }
}
void Ink::Title()
{
    const double x=L+59;
    const double title=FMath::Min(213.,(R-L)*.134);
    const double settle=pref.controls.reduceMotion?1.:V6::Smooth(app.Elapsed/.71);
    Picture(frame,0,0,W,H,Coal,.61);
    Picture(shade,0,0,FMath::Max(W*.75,x+951.),H,Coal,.968);
    Fill(0,0,W,H,Coal,.48*(1.-settle));
    Emblem(x+27,T+53,27,Cream);
    Line(TEXT("GALÉRIA SLNOVRAT"),x+85,T+53,25.8,Cream,Numeric,0,2.4);
    Line("1986     /     06",x+86,T+84,19.5,Grey,Numeric,0,1.3);
    const double baseline=T+304+27.*(1.-settle);
    Line("PROTISVIT",x-8,baseline,title,Snow,Display,0,1.1,1.,false,(R-L)*.58);
    Rule(x+2,baseline+37,x+79,baseline+37,Amber,5.);
    Line(Tr("NOČNÁ SLUŽBA V GALÉRII","NIGHT SHIFT AT THE GALLERY"),
        x+105,baseline+44,24.,Amber,Numeric,0,1.18,1.,false,682.);
    const int n=app.Choices().Num();
    List(x+9,T+475.,487.,n>6 ? 61. : 69.,43.);
    const FString lang=pref.english?TEXT("L    Slovenčina"):TEXT("L    English");
    Picture(shade,R-292.,T-19.,390.,109.,Coal,.63,180.);
    Line(lang,R-11,T+50,23.1,Cream,Numeric,1.,.22,1.,true);
    Hot(R-252,T+8,250,59,-4);
    Line(Pad("ENTER","A")+Tr("   Vybrať","   Select"),x,B-6,23.,Grey,Numeric,0,.19);
    if (app.PendingPipelines)
    {
        const double finish=1.-double(app.PendingPipelines)/FMath::Max(1u,app.PeakPipelines);
        const auto note=Tr("Príprava grafiky   ","Preparing shaders   ")+FString::FromInt(app.PendingPipelines);
        const double width=Width(note,23.,Numeric,.2);
        Feather(R-11.-width*.5,B-27.,width+161.,166.,.62);
        Line(note,R-11.,B-11.,23.,Snow,Numeric,1.,.2,1.,true);
        Rule(R-11.-width,B+6.,R-11.,B+6.,Coal,6.);
        Rule(R-11.-width,B+6.,R-11.-width*(1.-finish),B+6.,Amber,3.8);
    }
    else Line(TEXT("V–6   /   1.0"),R-11,B-6,21.,Cream,Numeric,1.,.64,.89,true);
    const double ex=R-31.,ey=cy+23.;
    Rule(ex,ey-178,ex,ey+178,Cream,1.5,.71);
    for (int j=-12;j<=12;++j) Rule(ex-(j%4==0?31.:j%2?7.:15.),ey+j*14,ex,ey+j*14,Cream,1.5,.71);
    Arc(ex,ey,5.4,0.,360.,Amber,3.,1.,16);
}
void Ink::Chrome(const FString& title,const FString& overline)
{
    Fill(0,0,W,H,Coal,.941);
    Picture(frame,0,0,W,H,Coal,.67);
    Emblem(L+34,T+32,21,Amber);
    Line(overline,L+91,T+42,23.1,Amber,Numeric,0,1.14);
    Line(title,L+14,T+154,94.,Snow,Display,0,1.);
    Rule(L+15,T+190,R-15,T+190,Snow,1.5,.64);
    Line("PROTISVIT   /   1986",R-15,T+42,21.,Grey,Numeric,1.,.84);
    Cross(R-21,T+137,11,Cream,.81);
}
void Ink::Bottom(const FString& value)
{
    Rule(L+17,B-69,R-17,B-69,Cream,1.6,.53);
    const auto left=Pad("ESC","B")+Tr("   Späť","   Back");
    Line(left,L+18,B-14,24.5,Cream,Numeric,0,.15);
    Hot(L-5,B-63,253,66,-1);
    Line(value,R-18,B-14,24.,Grey,Numeric,1.,.1,1.,false,R-L-299.);
}
void Ink::Programme()
{
    const bool confirm=app.Page==EFilmPage::Confirm;
    Chrome(confirm?Tr("Nová pozícia","Replace checkpoint"):Tr("Výber náročnosti","Difficulty"),
           Tr("VSTUPNÝ LÍSTOK     /     01","ADMISSION     /     01"));
    const double x=L+39.,body=cx+91.;
    const auto rows=app.Choices();
    if (confirm)
    {
        Line(Section(app.Album.resume.room),x,T+303,49,Cream,Display);
        Paragraph(Tr("Začatím novej hry prepíšeš pozíciu v tejto sále. Získané fotografie a rekordy zostanú v archíve.",
                     "Starting a new run replaces your room checkpoint. Photographs and personal records stay in the archive."),
                  x,T+382,R-L-182,34.*ui,Snow,48.*ui);
        List(x+4,T+636,662,91,55);
    }
    else
    {
        List(x,T+328,585.,97.,57.);
        const auto row=rows[FMath::Clamp(app.Selected,0,rows.Num()-1)];
        const auto title=row==EFilmAction::Guided?Tr("Najprv optika","Optics first"):
            row==EFilmAction::Reverse?Tr("Návrat po tme","Back after dark"):Tr("Pôvodná expozícia","Original exposure");
        const auto text=row==EFilmAction::Guided?
            Tr("Pomalšie mechanizmy, presná nápoveda k zrkadlám a úplná obnova zdravia v úkryte. Všetkých šesť snímok aj oba konce sú dostupné.",
               "Slower machines, precise mirror hints and full recovery in cover. You can still find all six photographs and either ending."):
            row==EFilmAction::Reverse?
            Tr("Iné počiatočné uhly, rýchlejšie útoky a menšia obnova zdravia. Každý prenos svetla treba znovu zamerať.",
               "Different starting angles, faster attacks and less recovery. Each optical path needs recalibration."):
            Tr("Vyvážená prvá návšteva. Sleduj varovné svetlá, využívaj stĺpy ako kryt a riadene odrážaj svetlo medzi zrkadlami.",
               "A balanced first visit. Read the warning lights, take cover behind columns and steer a beam between mirrors.");
        Line(title,body,T+322,47,Sand,Display);
        Paragraph(text,body,T+397,R-body-68,31.*ui,Snow,45.*ui);
        if (!app.Album.finishes)
            Paragraph(Tr("Po prvom prejdení odomkneš Inverziu.","Finish a run to unlock Inversion."),
                      x,T+745,R-L-96,27.*ui,Amber,41.);
        else
        {
            // Records belong to the difficulty that was played.
            for (int j=0;j<3;++j)
            {
                const double best=app.Album.records[j];
                if (best<=0.) continue;
                Line(Elapsed(best),x+551.,T+322.+j*97.,24.,app.Selected==j?Amber:Grey,Numeric,1.,.51);
            }
            Line(Tr("Najlepší čas každej náročnosti","Best time for each difficulty"),
                 x,T+768,24.8*ui,Sand,Read,0.,0.,1.,false,R-L-96.);
        }
    }
    Bottom(Pad("ENTER","A")+Tr("   Potvrdiť","   Confirm"));
}
void Ink::Menu()
{
    const bool down=app.Page==EFilmPage::Down;
    Fill(0,0,W,H,down?0x2a0f09:Coal,down?.72:.42);
    Picture(shade,0,0,FMath::Max(W*.74,L+1028),H,Coal,.971);
    const double x=L+56.;
    Emblem(x+19,T+52,21,down?Ember:Amber);
    Line(Chapter(play.site.index),x+76,T+62,24.,Cream,Numeric,0,.61);
    Line(down?Tr("Obraz zhasol","Exposure lost"):Tr("Prestávka","Paused"),
         x,T+244,123.,down?Ember:Snow,Display);
    Line(Section(play.site.index),x+3,T+311,41.,Sand,Display);
    if (down)
    {
        Paragraph(Tr("Pokračuj od vstupu do sály. Fotografiu máš bezpečne uloženú.",
                     "Restart at the room entrance. Any photograph you took has been kept."),
                  x+3,T+416,764,30.*ui,Snow,43.*ui);
        List(x+7,T+625,612.,79.,44.);
    }
    else List(x+7,T+438,627.,73.,44.);
    Line(Tr("SNÍMKY","NEGATIVES")+FString::Printf(TEXT("    %02d / 06     %s"),
         V6::Population(play.run.film),*Elapsed(play.run.time)),x+4,B-18,24.4,Cream,Numeric);
}
void Ink::Settings()
{
    Chrome(Tr("Nastavenia","Settings"),Tr("KALIBRÁCIA   /   V–6","CALIBRATION   /   V–6"));
    const FString categories[]={Tr("Obraz","Picture"),Tr("Zvuk a ovládanie","Sound and input"),Tr("Čitateľnosť","Readability")};
    const double left=L+53,right=R-65,tabWidth=(right-left)/3.;
    for (int j=0;j<3;++j)
    {
        const double x=left+j*tabWidth;
        const bool chosen=app.Tab==j;
        Line(categories[j],x,T+258,35.,chosen?Amber:Grey,Display,0,.4);
        if (chosen) Rule(x,T+275,x+tabWidth-43,T+275,Amber,4.);
        Hot(x-18,T+207,tabWidth-22,75,-6,j);
    }
    const int count=app.Tab==2?4:8;
    for (int j=0;j<count;++j)
    {
        const int id=j+8*app.Tab;
        const bool active=app.Selected==j;
        const double y=T+349.+j*62.;
        if (active)
        {
            Fill(left-21,y-40,right-left+48,55,0x263031,.97);
            Fill(left-22,y-40,5,55,Amber);
        }
        Line(Choice(id),left+11,y,29.3*ui,active?Snow:Grey,Read,0,.12,1.,false,(right-left)*.50);
        Line(Value(id),right-86,y,29.3*ui,active?Amber:Cream,Read,1.,.14,1.,false,(right-left)*.38);
        const double a=right-(right-left)*.39,b=right-17;
        Rule(a+9,y-22,a,y-12,active?Amber:Grey,2.8);
        Rule(a,y-12,a+9,y-2,active?Amber:Grey,2.8);
        Rule(b-9,y-22,b,y-12,active?Amber:Grey,2.8);
        Rule(b,y-12,b-9,y-2,active?Amber:Grey,2.8);
        Hot(left-12,y-39,(right-left)*.72,57,j,-1);
        Hot(left-12+(right-left)*.72,y-39,(right-left)*.28+43,57,j,1);
    }
    if (app.Tab==2)
    {
        Paragraph(Tr("Zaostri na kovový kríž v strede zrkadla. Na okraji skla sleduj druhý lúč.",
                     "Focus on the cross at the centre of the mirror. Watch the second ray at the edge of the glass."),
                  left+11,T+668,right-left-114,33.*ui,Snow,49.*ui,0.,true);
    }
    Line(Tr("Zmeny obrazu sa použijú po návrate.","Picture settings apply when you return."),
        left,T+858,23.7,Grey,Read);
    Bottom(Pad("TAB","LB / RB")+Tr("   Karta       ","   Tab       ")+Pad("A / D","D-PAD")+Tr("   Zmeniť","   Adjust"));
}
void Ink::Help()
{
    Chrome(Tr("Ovládanie","Controls"),app.Tab?Tr("HERNÝ OVLÁDAČ","GAMEPAD"):Tr("KLÁVESNICA A MYŠ","KEYBOARD AND MOUSE"));
    const char* sk[]={"Pohyb","Rozhliadanie","Šprint","Výskok nad vlnu","Úhyb v smere pohybu","Prestávka",
        "Záblesk","Zameranie a fotografia","Otočiť zrkadlo","Vybrať zrkadlo v reťazi","Ochladenie komory","Prejsť dverami","Plán sály"};
    const char* en[]={"Move","Look","Sprint","Jump over a wave","Dodge while moving","Pause",
        "Pulse","Focus or photograph","Turn a mirror","Select a linked mirror","Vent the chamber","Use the doors","Floor plan"};
    const char* key[]={"W A S D","","SHIFT","SPACE","CTRL","ESC","LMB / X","RMB / V","Q / E","C","R","F","TAB"};
    const char* pad[]={"LS","RS","L3","A","B","MENU","RT","LT","LB / RB","R3","X","Y","VIEW"};
    const double w=(R-L-92.)/2;
    for (int side=0;side<2;++side)
    {
        const double x=L+37+side*(w+38);
        Line(side?Tr("PROJEKTOR","PROJECTOR"):Tr("POHYB","MOVEMENT"),x,T+266,24.,Amber,Numeric,0,1.);
        for (int j=0;j<(side ? 7 : 6);++j)
        {
            const int id=side ? 6+j : j;
            const double y=T+337+j*64.;
            if (!app.Tab && id==1)
                Line(Tr("MYŠ  /  ←↑↓→","MOUSE / ←↑↓→"),x,y,23.5,Sand,Numeric,0.,0.,1.,false,161.);
            else Line(app.Tab?pad[id]:key[id],x,y,25.,Sand,Numeric);
            Line(Tr(sk[id],en[id]),x+177,y,27.5*ui,Snow,Read,0,0.,1.,false,w-182.);
            Rule(x,y+21,x+w-20,y+21,Grey,1.25,.25);
        }
    }
    Paragraph(Tr("Pri držaní zaostrenia vidíš dráhu lúča. Snímku získaš, keď sekundu podržíš záber na mosadznom ráme.",
                 "Focus to preview the beam. Hold the brass negative frame in focus for one second to collect its photograph."),
              L+37,T+805,R-L-63,26.8*ui,Cream,39.*ui);
    Bottom(Pad("TAB","LB / RB")+Tr("   Prepnúť ovládač","   Switch input guide"));
}
}
