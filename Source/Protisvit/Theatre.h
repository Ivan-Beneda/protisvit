#pragma once
#include "OpticGame.h"
#include "Glasshouse/Optics.h"
#include "Glasshouse/Journal.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"

class UInstancedStaticMeshComponent;
class UDirectionalLightComponent;
class UPointLightComponent;
class USkyLightComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

namespace Film
{
using Pos=V6::Vec;
using Piece=UStaticMeshComponent;
using Dye=UMaterialInstanceDynamic;
inline FVector U(Pos p) { return {p.x,p.y,p.z}; }
inline FRotator Yaw(double angle) { return FRotator(0.,angle,0.); }
inline FLinearColor Pigment(uint32 rgb,float opacity=1.f)
{
    auto c=FLinearColor::FromSRGBColor(FColor(uint8(rgb>>16),uint8(rgb>>8),uint8(rgb)));
    c.A=opacity;
    return c;
}
inline FTransform Pose(Pos p,FRotator q=FRotator::ZeroRotator,Pos scale={1,1,1})
{
    return FTransform(q,U(p),U(scale));
}
inline FTransform Look(Pos p,Pos direction,Pos scale={1,1,1})
{
    return Pose(p,U(direction).Rotation(),scale);
}
inline FTransform Between(Pos a,Pos b,double radius)
{
    const FVector d=U(b-a);
    return FTransform(FRotationMatrix::MakeFromZ(d).ToQuat(),U((a+b)*.5),
        FVector(radius*.02,radius*.02,d.Size()*.01));
}
inline void Set(Piece* p,const FTransform& t)
{
    if (p) p->SetWorldTransform(t,false,nullptr,ETeleportType::TeleportPhysics);
}
inline void Show(USceneComponent* p,bool visible)
{
    if (p && p->IsVisible()!=visible) p->SetVisibility(visible);
}
inline void Tint(Dye* d,uint32 rgb) { if (d) d->SetVectorParameterValue(TEXT("Tint"),Pigment(rgb)); }
inline void Power(Dye* d,float n) { if (d) d->SetScalarParameterValue(TEXT("Power"),n); }

using Options=V6::Preferences;
struct Fixture
{
    Piece* body=nullptr;
    Piece* plate=nullptr;
    Piece* gauge=nullptr;
    Dye* lamp=nullptr;
    Dye* lens=nullptr;
    UPointLightComponent* bulb=nullptr;
};
struct Marionette
{
    Piece* body=nullptr;
    Piece* core=nullptr;
    Piece* arm[4]={};
    Piece* shield=nullptr;
    Dye* lamp=nullptr;
    Dye* arc=nullptr;
    Dye* stripe=nullptr;
};
struct Rig
{
    Piece* body=nullptr;
    Piece* barrel=nullptr;
    Piece* hand=nullptr;
    Piece* grip=nullptr;
    Piece* needle=nullptr;
    Dye* cells[6]={};
    Dye* pilot=nullptr;
    UPointLightComponent* flash=nullptr;
    UPointLightComponent* bounce=nullptr;
};
struct Rim
{
    Pos where;
    double radius=0.;
    uint32 rgb=0;
};
struct Spark
{
    Pos p,v;
    double life,span,width;
    int style;
};
struct Stage
{
    APhotographer* owner=nullptr;
    TMap<FString,UStaticMesh*> geometry;
    TMap<FString,UTexture2D*> prints;
    TMap<FString,UMaterialInterface*> shaders;
    TMap<FString,Dye*> palette;
    TMap<FString,UInstancedStaticMeshComponent*> batches;
    TArray<USceneComponent*> components;
    TArray<TObjectPtr<UObject>> localAssets;
    TArray<Fixture> mirrors, relays, pads;
    TArray<Marionette> actors;
    Fixture negative;
    Rig projector;
    Piece* doors[2]={};
    Dye* indication=nullptr;
    UPointLightComponent* exitLight=nullptr;
    TArray<Piece*> dartPool,sparkPool,ripplePool,beamPool;
    TArray<Rim> corona;
    TArray<Spark> sparks;
    USkyLightComponent* sky=nullptr;
    UDirectionalLightComponent* sun=nullptr;
    USceneCaptureComponent2D* reflection=nullptr;
    UTextureRenderTarget2D* silver=nullptr;
    UInstancedStaticMeshComponent* weather=nullptr;
    Pos camera;
    FRotator look=FRotator::ZeroRotator;
    FRandomStream random{61893};
    double angle=90.,time=0.,nextReflect=0.;
    int location=-1, grade=2, bright=0, captured=-1;
    bool rain=false,night=false,outdoor=false;
    FString trouble;
    void Open(APhotographer* actor);
    void Install(const V6::Projection& play,const Options& options);
    void Clear();
    void Step(const V6::Projection& play,const Options& options,double dt,bool cover);
    void Build(const V6::Salon& site);
    void Interior(const V6::Salon& site);
    void Surroundings(const V6::Salon& site);
    void Illumination(const V6::Salon& site);
    void Modules(const V6::Salon& site);
    void Collection(const V6::Salon& site);
    void Details(const V6::Salon& site);
    void Weather(const V6::Salon& site);
    void Catalogue(const V6::Salon& site);
    void Operate(const V6::Projection& play);
    void Animate(const V6::Projection& play,bool cover);
    void View(const V6::Projection& play,const Options& options,double dt,bool cover);
    void Effects(const V6::Projection& play,double dt);
    void Reflect(const V6::Projection& play);
    void Colors();
    void FinishBatches();
    void Fail(const FString& reason);
    void Finish(USceneComponent* c);
    UTexture2D* Texture(const FString& name);
    UStaticMesh* Mesh(const FString& name);
    UMaterialInterface* Shader(const FString& label);
    Dye* Create(const FString& parent);
    Dye* Unique(const FString& parent,uint32 rgb,float power=0.f);
    Dye* Paint(const FString& name);
    void Flat(const FString& name,uint32 color,float rough,float metal=0.f,float emit=0.f,
              const FString& type=TEXT("Bare"),float opacity=1.f);
    void Map(const FString& name,const FString& source,uint32 color,float rough,float metal,
             float u=1.f,float v=1.f,float minimum=.14f);
    void Paper(const FString& name,const FString& source,float power=0.f,float rough=.59f);
    void Bind(Piece* p,const FString& paint);
    void Slot(Piece* p,const FString& label,UMaterialInterface* finish);
    void Add(const FString& model,const FTransform& t,const FString& paint={},bool shadow=true);
    Piece* Moving(const FString& model,const FString& paint={},bool shadow=true,bool personal=false);
    void Wall(Pos center,Pos size,const FString& hue,double yaw=0.,bool shadow=true,bool edge=true);
    void Sign(Pos center,double width,double height,const FString& hue,double yaw=0.,bool shadow=false);
    void Cable(Pos a,Pos b,double radius,const FString& hue,bool shadow=false);
    UPointLightComponent* Lamp(Pos p,uint32 color,double intensity,double range,double radius=13.,
                                bool shadow=false);
    void Spot(Pos p,Pos direction,uint32 color,double power,double range,double angle);
};
}
