#include "Viewfinder.h"

namespace Film
{
void Ink::ChapterCard()
{
    const int room=play.site.index;
    const auto& s=play.site;
    const auto key=FString::Printf(TEXT("Banner%d"),room);
    const double x=L+49,w=R-L-580;
    const double shift=pref.controls.reduceMotion?0.:(1.-V6::Smooth(app.Elapsed/.62))*93.;
    Fill(0,0,W,H,PrintBlack);
    Picture(frame,0,0,W,H,Coal,.72);
    Picture(world.Texture(key),R-443.+shift,cy-417.,417.,834.);
    Rule(x,T+106,x+w,T+106,Pulp,1.3,.55);
    Line(Chapter(room),x,T+75,23.,Amber,Numeric,0,.92);
    Line(FString::Printf(TEXT("%02d / 06"),room+1),x+w,T+75,23.,Cream,Numeric,1.,1.);
    Line(Section(room),x,T+249,100.,Snow,Display,0,.6,1.,false,w);
    const auto stop=Paragraph(Story(room),x,T+335,w,32.*ui,Cream,45.*ui);
    const double y=FMath::Max(T+588,stop+18.);
    const char* sk[]={
        "Vstúp do mosadzného kruhu. Zaostri na kríž v zrkadle, natoč odraz na prijímač a vyšli záblesk. Potom zasiahni svetlé jadrá dvoch letcov.",
        "Prvý odraz rozbije štít strážcu. Po vyradení strážcu zasiahni odrazom aj odkrytý prijímač.",
        "Na každej strane vody je samostatný kruh. Aktivuj oba prijímače. Pred nárazovou vlnou vyskoč alebo použi úhyb.",
        "Prvé zrkadlo nasmeruj na druhé. Ďalšie otočenie bude ovládať druhú plochu. Voľbu v reťazi môžeš prepnúť.",
        "Po otvorení prvej clony prejdi úzkym otvorom v strede sály. Za ním čaká druhá sústava zrkadiel.",
        "Zameraj pohyblivé jadro slnka. Keď ho zakryje ochranná sféra, odrazom aktivuj vyznačený prijímač. Vlnu preskoč."
    };
    const char* en[]={
        "Stand in the brass circle. Focus on the mirror cross, turn the reflection onto the receiver and fire. Then hit the bright cores of both fliers.",
        "A banked pulse breaks the guardian’s shield. Once it falls, reflect another pulse into the exposed receiver.",
        "There is a circle on either side of the water. Light both receivers. Jump or dodge through incoming shock waves.",
        "Aim the first mirror at the second. The next turn controls the second plate. You can switch which mirror you turn.",
        "After the first shutter opens, pass through the narrow gap in the middle. The second array is on the other side.",
        "Target the moving sun core. When a protective sphere covers it, bank a pulse into the marked receiver. Jump over the wave."
    };
    Line(Tr("POZNÁMKA TECHNIKA","TECHNICIAN’S NOTE"),x,y,22.4,Amber,Numeric,0,1.2);
    Paragraph(Tr(sk[room],en[room]),x,y+56,w,28.*ui,Snow,39.*ui);
    Rule(x,B-114,x+w,B-114,Cream,1.4,.51);
    const auto ready=app.Elapsed>.35;
    const auto enter=app.PendingPipelines ? Tr("   Vstúpiť hneď","   Enter now") : Tr("   Vstúpiť","   Enter");
    Line(ready ? Pad("ENTER","A")+enter : Tr("Príprava platne","Preparing plate"),
         x,B-53,32.,ready?Amber:Grey,Display);
    const auto status=app.PendingPipelines ?
        Tr("Príprava grafiky   ","Preparing shaders   ")+FString::FromInt(app.PendingPipelines) :
        FString::Printf(TEXT("%02d"),int(s.rails.size()))+(s.rails.size()==1?Tr("  PRIJÍMAČ","  RECEIVER"):Tr("  PRIJÍMAČE","  RECEIVERS"));
    Line(status,x+w,B-53,20.,Grey,Numeric,1.,.51,1.,false,w*.53);
}
void Ink::Records()
{
    Chrome(Tr("Archív snímok","Contact sheet"),Tr("SÚPIS   /   ŠESŤ MINÚT","CATALOGUE   /   SIX MINUTES"));
    const int index=app.Negative;
    const bool saved=(app.Album.plates&(1<<index))!=0;
    const double x=L+51.,y=T+236.,w=464.;
    Fill(x-11,y-11,w+22,w+22,Pulp);
    if (saved) Picture(world.Texture(FString::Printf(TEXT("Film%d"),index)),x,y,w,w);
    else
    {
        Fill(x,y,w,w,Soot);
        Frame(x+53,y+54,w-106,w-106,32,Grey,.41);
        Line(FString::Printf(TEXT("%02d"),index+1),x+w*.5,y+271,143.,Grey,Display,.5);
    }
    const double side=x+w+92,room=R-side-43.;
    Line(Section(index),side,T+306,66.,Snow,Display,0,.36,1.,false,room);
    const auto description=saved?Caption(index):
        Tr("Snímka ešte chýba. V sále nájdi mosadzný rám, priblíž sa a podrž zaostrenie. Nestrieľaj.",
           "This photograph is missing. Find the brass holder in the room, move closer and maintain focus without firing.");
    Paragraph(description,side,T+378,room,30.*ui,Cream,44.*ui);
    Line(Tr("ZÍSKANÉ SNÍMKY","RECOVERED FRAMES"),side,T+603,22.,Amber,Numeric,0,1.1);
    Line(FString::Printf(TEXT("%02d / 06"),V6::Population(app.Album.plates)),side,T+675,53.,Snow,Display);
    const double n=(R-L-79)/6.;
    for (int j=0;j<6;++j)
    {
        const double a=L+38+n*j;
        const bool got=(app.Album.plates&(1<<j))!=0;
        const auto color=j==index?Amber:got?Snow:Grey;
        Rule(a,T+758,a+n-24,T+758,color,j==index?4.:1.3);
        Line(FString::Printf(TEXT("%02d"),j+1),a,T+820,38.,color,Display);
        Line(got?Tr("FILM","FILM"):Tr("CHÝBA","MISSING"),a+61,T+819,21.,color,Numeric);
        Hot(a,T+751,n-11,95,-5,j);
    }
    Bottom(Pad("A / D","LB / RB")+Tr("   Listovať","   Browse"));
}
void Ink::Conclusion()
{
    const bool recovered=play.state==V6::Outcome::Reunion;
    const uint32 ink=recovered ? PrintBlack : Snow;
    const uint32 warm=recovered ? Brick : Amber;
    Fill(0,0,W,H,recovered?Pulp:Soot);
    const double x=L+66.;
    Emblem(x+25,T+64,24,warm);
    Line(recovered?Tr("ÚPLNÝ PÁS   /   18.30","FULL REEL   /   18.30"):
         Tr("NEÚPLNÝ PÁS   /   18.30","INCOMPLETE REEL   /   18.30"),
         x+78,T+75,23.,warm,Numeric,0,.91);
    Line(recovered?Tr("Všetci šiesti","All six"):Tr("Prázdna smena","An empty shift"),
         x,T+253,127.,ink,Display);
    const auto prose=recovered ?
        Tr("Stroj sa zastavil. Na skle sa objavilo šesť tieňov a za nimi šesť ľudí. Zora podáva vrátnikovi kľúč od kupoly. V knihe návštev zostal jediný prázdny riadok. Tvoj.",
           "The machine stopped. Six shadows appeared in the glass, followed by six people. Zora hands the porter the key to the dome. A single line in the visitors’ book remains empty. Yours."):
        Tr("Slnko zhaslo a ranný vrátnik prevzal kľúče. Zora v knihe chýba. Na prevíjacom stole čaká pás so svetlými miestami. Ak získaš všetkých šesť snímok v jednom prechode, obraz sa dá ešte zachrániť.",
           "The sun went dark and the morning porter took the keys. Zora is missing from the register. A reel with blank frames waits on the winder. Recover all six photographs in a single run to restore the missing image.");
    Paragraph(prose,x,T+341,R-L-171,33.*ui,ink,47.*ui);
    const double cell=(R-L-146.)/4;
    const FString words[]={Tr("ČAS","TIME"),Tr("SNÍMKY","FRAMES"),Tr("ODRAZY","BANKS"),Tr("BEZ ZÁSAHU","UNHURT")};
    const FString values[]={Elapsed(play.run.time),FString::Printf(TEXT("%d / 6"),V6::Population(play.run.film)),
        FString::FromInt(play.run.banks),FString::Printf(TEXT("%d / 6"),V6::Population(play.run.flawless))};
    for (int j=0;j<4;++j)
    {
        const double a=x+j*cell;
        Rule(a,T+549,a+cell-34,T+549,ink,1.3,.61);
        Line(words[j],a,T+598,22.,warm,Numeric,0,.81);
        Line(values[j],a,T+679,57.,ink,Display);
    }
    Line(Tr("Inverzia je odomknutá.","Inversion is unlocked."),x,T+758,29.,ink,Read);
    const auto rows=app.Choices();
    for (int j=0;j<rows.Num();++j)
    {
        const double a=x+j*472;
        Line(Label(rows[j]),a,B-62,46.,app.Selected==j?warm:ink,Display);
        if (app.Selected==j) Rule(a,B-42,a+171,B-42,warm,5.);
        Hot(a-12,B-117,445,109,j);
    }
}
void Ink::Credits()
{
    Chrome(Tr("Titulky","Credits"),Tr("GALÉRIA SLNOVRAT   /   KATALÓG","SOLSTICE GALLERY   /   CATALOGUE"));
    const double x=L+26.,w=R-L-72.;
    Line(Tr("PROTISVIT   /   PÔVODNÁ HRA","PROTISVIT   /   ORIGINAL GAME"),x,T+279,36.,Snow,Display,0,.68);
    Paragraph(Tr("Fiktívna galéria a diela. Návrh, kód, modely, grafika, zvukové efekty a testy vznikli s pomocou OpenAI Codex.",
                 "A fictional gallery and collection. Design, code, models, graphics, sound effects and testing used assistance from OpenAI Codex."),
              x,T+338,w,27.7*ui,Cream,39.*ui);
    Line("Blender    /    Unreal Engine    /    C++",x,T+472,27.,Grey,Numeric);
    Line("CC0 materials and pure skies by Poly Haven    /    polyhaven.com",x,T+541,
         29.*ui,Amber,Read,0.,0.,1.,false,w);
    Line("Atkinson Hyperlegible   /   Barlow Condensed   /   IBM Plex Mono",x,T+589,
         27.*ui,Snow,Read,0.,0.,1.,false,w);
    Line(Tr("Zdroje a licencie sú v priečinku Notices.","See the Notices folder for sources and licenses."),
         x,T+636,24.*ui,Grey);
    Paragraph(TEXT("Protisvit uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere."),
              x,T+739,w,24.*ui,Cream,36.*ui);
    Line(TEXT("Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved."),
         x,T+842,24.*ui,Cream,Read,0.,0.,1.,false,w);
    Bottom(Pad("ENTER","A")+Tr("   Hlavné menu","   Main menu"));
}
}
