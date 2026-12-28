#include "Viewfinder.h"
#include "Glyphs.h"
#include "Engine/Engine.h"

void FProtisvit::Draw(UCanvas* page)
{
    if (!page || page->SizeX<=0 || page->SizeY<=0) return;
    if (!Set.trouble.IsEmpty())
    {
        page->SetDrawColor(FColor::Red);
        page->DrawText(GEngine->GetLargeFont(),Set.trouble,25,30,1.f,1.f);
        return;
    }
    Hot.Reset();
    Film::Ink ink(*this,*page);
    ink.Draw();
}
namespace Film
{
namespace
{
int Glyph(TCHAR c)
{
    if (c>=32 && c<127) return c-32;
    for (int i=95;i<V6::Type::Count;++i) if (V6::Type::Codes[i]==c) return i;
    return 31;
}
}
Ink::Ink(FProtisvit& game,UCanvas& target)
    : app(game),c(target),play(game.Play),world(game.Set),pref(game.Prefs)
{
    unit=FMath::Min(c.SizeX/1500.,c.SizeY/1080.);
    W=c.SizeX/unit;H=c.SizeY/unit;
    cx=W*.5;cy=H*.5;
    L=FMath::Max(72.,cx-998.);
    R=W-L;T=cy-480.;B=cy+480.;
    ui=pref.size==0?.93:pref.size==2?1.19:1.;
    glyphs[Read]=world.Texture("Atkinson_Type");
    glyphs[Display]=world.Texture("Barlow_Type");
    glyphs[Numeric]=world.Texture("Plex_Type");
    white=world.Texture("Glass_Ink");veil=world.Texture("Veil_Ink");
    shade=world.Texture("Shade_Ink");frame=world.Texture("Frame_Ink");
}
FString Ink::Tr(const char* sk,const char* en) const
{
    const char* text=pref.english?en:sk;
    return FString(UTF8_TO_TCHAR(text));
}
FString Ink::Pad(const char* key,const char* pad) const
{
    const char* text=app.Gamepad ? pad : key;
    return FString(UTF8_TO_TCHAR(text));
}
FString Ink::Elapsed(double t) const
{
    const int whole=FMath::Max(0,int(t));
    return FString::Printf(TEXT("%02d:%02d"),whole/60,whole%60);
}
void Ink::Picture(UTexture2D* texture,double x,double y,double w,double h,uint32 rgb,
                  double opacity,double rotation,double u,double v,double du,double dv)
{
    if (!texture || opacity<=.002 || w<=0. || h<=0.) return;
    c.K2_DrawTexture(texture,{x*unit,y*unit},{w*unit,h*unit},{u,v},{du,dv},
                     Pigment(rgb,float(V6::Sat(opacity))),BLEND_Translucent,float(rotation));
}
void Ink::Feather(double x,double y,double rx,double ry,double density)
{
    const double bias=(play.site.index<2?.08:0.)+pref.exposure*.023+(pref.contrast?.18:0.);
    Picture(veil,x-rx,y-ry,rx*2,ry*2,Coal,FMath::Clamp(density*(1.+bias),0.,.965));
}
void Ink::Fill(double x,double y,double w,double h,uint32 color,double opacity)
{
    Picture(white,x,y,w,h,color,opacity,0.,.498,.498,.004,.004);
}
void Ink::Rule(double x,double y,double xx,double yy,uint32 color,double weight,double opacity)
{
    if (opacity<.005) return;
    const double w=FMath::Max(weight,1./unit);
    if (FMath::Abs(x-xx)<.01)
        Fill(x-w*.5,FMath::Min(y,yy),w,FMath::Abs(yy-y)+.3,color,opacity);
    else if (FMath::Abs(y-yy)<.01)
        Fill(FMath::Min(x,xx),y-w*.5,FMath::Abs(xx-x)+.3,w,color,opacity);
    else
    {
        const double a=FMath::Atan2(yy-y,xx-x)/V6::Radian;
        const double d=std::hypot(xx-x,yy-y)+.62;
        Picture(white,(x+xx-d)*.5,(y+yy-w)*.5,d,w,color,opacity,a,.498,.498,.004,.004);
    }
}
void Ink::Arc(double x,double y,double r,double start,double extent,uint32 color,double pen,
              double opacity,int segments)
{
    Pos before=V6::Forward(start)*r;
    for (int i=1;i<=segments;++i)
    {
        const Pos after=V6::Forward(start+extent*i/segments)*r;
        Rule(x+before.x,y+before.y,x+after.x,y+after.y,color,pen,opacity);
        before=after;
    }
}
void Ink::Cross(double x,double y,double r,uint32 color,double opacity)
{
    Rule(x-r,y,x+r,y,color,1.8,opacity);Rule(x,y-r,x,y+r,color,1.8,opacity);
}
void Ink::Frame(double x,double y,double w,double h,double side,uint32 color,double opacity,double pen)
{
    for (int i=0;i<4;++i)
    {
        double a=i&1?x+w:x,b=i&2?y+h:y;
        Rule(a,b,a+(i&1?-side:side),b,color,pen,opacity);
        Rule(a,b,a,b+(i&2?-side:side),color,pen,opacity);
    }
}
double Ink::Width(const FString& text,double size,Face face,double tracking) const
{
    double width=0.;
    for (TCHAR ch : text) width+=V6::Type::Advance[face][Glyph(ch)]*size/7400.+tracking;
    return FMath::Max(0.,width-tracking);
}
void Ink::Line(const FString& text,double x,double baseline,double size,uint32 color,Face face,
               double anchor,double track,double alpha,bool keyline,double cap)
{
    if (!glyphs[face] || text.IsEmpty() || alpha<=.002) return;
    double width=Width(text,size,face,track);
    if (cap>0. && width>cap)
    {
        size*=cap/width;track*=cap/width;width=cap;
    }
    const bool small=size*unit<42.;
    const double cell=small?56.:112.;
    const double shown=cell*size/(small?32.:74.);
    const int cols=small?36:18;
    const double row=small?1344.:0.;
    const double offset=FMath::Max(1.7,1./unit);
    auto strike=[&](uint32 rgb,double dx,double dy,double opacity)
    {
        double left=x-width*anchor+dx;
        const double top=FMath::RoundToDouble((baseline-.75*shown+dy)*unit)/unit;
        for (TCHAR ch : text)
        {
            const int index=Glyph(ch);
            const double advance=V6::Type::Advance[face][index]*size/7400.;
            const double at=FMath::RoundToDouble((left-.125*shown)*unit)/unit;
            if (index>0)
                Picture(glyphs[face],at,top,shown,shown,rgb,opacity,0.,
                        (index%cols)*cell/2048.,((index/cols)*cell+row)/2048.,cell/2048.,cell/2048.);
            left+=advance+track;
        }
    };
    if (keyline)
    {
        if (app.Page==EFilmPage::Live)
        {
            // An even keyline stays legible when a moving highlight crosses a label.
            const double radius=FMath::Max(1.,FMath::RoundToDouble((pref.contrast?2.45:1.55)*unit))/unit;
            const double weight=alpha*(pref.contrast?1.:.865);
            strike(Coal,0.,radius,weight);strike(Coal,0.,-radius,weight);
            strike(Coal,-radius,0.,weight);strike(Coal,radius,0.,weight);
        }
        else
        {
            strike(Coal,offset,offset,alpha*.94);
            if (pref.contrast) strike(Coal,-offset,-offset,alpha*.84);
        }
    }
    strike(color,0,0,alpha);
}
double Ink::Paragraph(const FString& text,double x,double y,double w,double size,uint32 color,
                      double leading,double align,bool shadow,double alpha)
{
    TArray<FString> words;
    text.ParseIntoArrayWS(words);
    FString current;
    for (const auto& word : words)
    {
        const auto next=current.IsEmpty() ? word : current+TEXT(" ")+word;
        if (!current.IsEmpty() && Width(next,size)>w)
        {
            Line(current,x,y,size,color,Read,align,0.,alpha,shadow,w);
            current=word;y+=leading;
        }
        else current=next;
    }
    if (!current.IsEmpty())
    {
        Line(current,x,y,size,color,Read,align,0.,alpha,shadow,w);
        y+=leading;
    }
    return y;
}
void Ink::Hot(double x,double y,double w,double h,int id,int delta)
{
    app.Hot.Add({x*unit,y*unit,w*unit,h*unit,id,delta});
}
void Ink::Emblem(double x,double y,double s,uint32 color)
{
    for (int i=0;i<7;++i)
    {
        const double r=s*(.24+i*.126);
        Arc(x,y,r,39.,280.,color,s*.069,1.,27);
    }
    Rule(x+s*.11,y,x+s*1.08,y,color,s*.084);
}
void Ink::Perforate(double x,double y,double width,int count,uint32 ink)
{
    for (int i=0;i<count;++i) Fill(x+i*width/count,y,width*.46/count,width*.32/count,ink);
}
void Ink::Draw()
{
    using Pg=EFilmPage;
    switch(app.Page)
    {
    case Pg::Title:Title();break;
    case Pg::Programme:
    case Pg::Confirm:Programme();break;
    case Pg::Live:Lens();break;
    case Pg::Map:Plan();break;
    case Pg::Curtain:ChapterCard();break;
    case Pg::Options:Settings();break;
    case Pg::Controls:Help();break;
    case Pg::Records:Records();break;
    case Pg::Ending:Conclusion();break;
    case Pg::Credits:Credits();break;
    default:Menu();break;
    }
    if (app.Broken)
    {
        Fill(0,H-53,W,53,Brick);
        Line(Tr("Záznam sa nepodarilo uložiť. Skontroluj voľné miesto.",
                "Could not save your checkpoint. Check available disk space."),
             cx,H-17,28,Snow,Read,.5);
    }
}
}
