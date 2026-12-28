#pragma once
#include "Session.h"
#include "Engine/Canvas.h"

namespace Film
{
enum Face : int { Read=0, Display=1, Numeric=2 };
inline constexpr uint32
    Cream=0xfff0ce, Snow=0xfff9ee, Sand=0xe6cf9e, Amber=0xffaf42, Lemon=0xffdc77,
    Sea=0x65e0d1, Ember=0xff6941, Ice=0x9bd2e4, Soot=0x10191b, Coal=0x060c0e,
    Grey=0xbac7c2, Teal=0x1e514e, Brick=0x9f351c, PrintBlack=0x152427, Pulp=0xe9dfc3;
struct Ink
{
    FProtisvit& app;
    UCanvas& c;
    const V6::Projection& play;
    Stage& world;
    const Options& pref;
    double unit,W,H,L,R,T,B,cx,cy,ui;
    UTexture2D* glyphs[3]={};
    UTexture2D *white=nullptr,*shade=nullptr,*frame=nullptr,*veil=nullptr;
    explicit Ink(FProtisvit& game,UCanvas& target);
    FString Tr(const char* sk,const char* en) const;
    FString Section(int index) const;
    FString Chapter(int index) const;
    FString Story(int index) const;
    FString Caption(int index) const;
    FString Pace(V6::Difficulty mode) const;
    FString Label(EFilmAction action) const;
    FString Choice(int id) const;
    FString Value(int id) const;
    FString Prompt(V6::Cue cue) const;
    FString Elapsed(double t) const;
    FString Pad(const char* key,const char* pad) const;
    void Picture(UTexture2D* texture,double x,double y,double w,double h,uint32 color=0xffffff,
                 double opacity=1.,double rotation=0.,double u=0.,double v=0.,double du=1.,double dv=1.);
    void Feather(double x,double y,double rx,double ry,double density);
    void Fill(double x,double y,double w,double h,uint32 color,double opacity=1.);
    void Rule(double x,double y,double xx,double yy,uint32 color,double weight=1.75,double opacity=1.);
    void Arc(double x,double y,double r,double start,double extent,uint32 color,double weight=2.,
             double opacity=1.,int segments=30);
    void Cross(double x,double y,double r,uint32 color,double opacity=1.);
    void Frame(double x,double y,double w,double h,double side,uint32 color,double opacity=1.,double pen=2.);
    double Width(const FString& text,double size,Face face=Read,double tracking=0.) const;
    void Line(const FString& text,double x,double baseline,double size,uint32 color,
              Face face=Read,double anchor=0.,double track=0.,double alpha=1.,bool keyline=false,double cap=0.);
    double Paragraph(const FString& text,double x,double y,double w,double size,uint32 color,
                     double leading,double align=0.,bool shadow=false,double alpha=1.);
    void Hot(double x,double y,double w,double h,int id,int delta=0);
    void Emblem(double x,double y,double scale,uint32 color);
    void Perforate(double x,double y,double width,int count,uint32 ink);
    void Chrome(const FString& title,const FString& overline);
    void Bottom(const FString& value);
    void List(double x,double y,double w,double gap,double size);
    void Draw();
    void Title();
    void Programme();
    void Menu();
    void Settings();
    void Help();
    void Records();
    void Credits();
    void ChapterCard();
    void Conclusion();
    void Plan();
    void Lens();
    void Guidance();
    void Markers();
    void Telemetry();
    void FilmGate();
    bool Project(Pos p,double& x,double& y,double& d) const;
};
}
