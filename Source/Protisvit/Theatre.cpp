#include "Theatre.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

namespace Film
{
namespace
{
FString Resource(const TCHAR* shelf,const FString& name)
{
    return FString::Printf(TEXT("/Game/Optics/%s%s.%s"),shelf,*name,*name);
}
}
void Stage::Open(APhotographer* actor) { owner=actor; }
void Stage::Fail(const FString& reason)
{
    if (trouble.IsEmpty()) trouble=reason;
    UE_LOG(LogTemp,Error,TEXT("PROTISVIT missing %s"),*reason);
}
void Stage::Clear()
{
    auto* actor=owner;
    for (auto* object : components) if (IsValid(object)) object->DestroyComponent();
    if (IsValid(actor)) actor->Collection.Reset();
    *this=Stage{};
    owner=actor;
}
void Stage::Install(const V6::Projection& play,const Options& options)
{
    Clear();
    location=play.site.index;
    grade=options.quality;
    bright=options.exposure;
    rain=location==2 || location==3;
    night=location>=4;
    outdoor=location==3;
    random.Initialize(82686+location);
    Colors();
    Build(play.site);
    Modules(play.site);
    FinishBatches();
    Illumination(play.site);
    Step(play,options,0.,false);
    UE_LOG(LogTemp,Display,TEXT("PROTISVIT Optics %d batches, %d meshes, %d materials, %d textures"),
           batches.Num(),geometry.Num(),palette.Num(),prints.Num());
}
void Stage::Step(const V6::Projection& play,const Options& options,double dt,bool cover)
{
    time+=dt;
    bright=options.exposure;
    View(play,options,dt,cover);
    Operate(play);
    Animate(play,cover);
    Effects(play,dt);
    if (!cover) Reflect(play);
}
UTexture2D* Stage::Texture(const FString& name)
{
    if (auto* previous=prints.Find(name)) return *previous;
    auto* item=LoadObject<UTexture2D>(nullptr,*Resource(TEXT("Textures/"),TEXT("T_")+name));
    if (!item) Fail(TEXT("Texture ")+name);
    owner->Collection.Add(item);
    prints.Add(name,item);
    return item;
}
UStaticMesh* Stage::Mesh(const FString& name)
{
    if (auto* previous=geometry.Find(name)) return *previous;
    auto* item=LoadObject<UStaticMesh>(nullptr,*Resource(TEXT("Meshes/"),TEXT("SM_")+name));
    if (!item) Fail(TEXT("Mesh ")+name);
    owner->Collection.Add(item);
    geometry.Add(name,item);
    return item;
}
UMaterialInterface* Stage::Shader(const FString& label)
{
    if (auto* previous=shaders.Find(label)) return *previous;
    auto* item=LoadObject<UMaterialInterface>(nullptr,*Resource(TEXT("Materials/"),TEXT("M_")+label));
    if (!item) Fail(TEXT("Material ")+label);
    owner->Collection.Add(item);
    shaders.Add(label,item);
    return item;
}
Dye* Stage::Create(const FString& parent)
{
    auto* instance=UMaterialInstanceDynamic::Create(Shader(parent),owner);
    if (!instance) Fail(TEXT("Instance ")+parent);
    owner->Collection.Add(instance);
    return instance;
}
Dye* Stage::Unique(const FString& parent,uint32 rgb,float power)
{
    auto* instance=Create(parent);
    Tint(instance,rgb);
    Power(instance,power);
    return instance;
}
void Stage::Flat(const FString& name,uint32 color,float rough,float metal,float emit,
                 const FString& type,float opacity)
{
    auto* layer=Unique(type,color,emit);
    if (!layer) return;
    if (type==TEXT("Bare") || type==TEXT("Leaf") || type==TEXT("Glass"))
    {
        layer->SetScalarParameterValue(TEXT("Metal"),metal);
        layer->SetScalarParameterValue(TEXT("Rough"),rough);
    }
    if (type==TEXT("Glass") || type==TEXT("Aura")) layer->SetScalarParameterValue(TEXT("Opacity"),opacity);
    palette.Add(name,layer);
}
void Stage::Map(const FString& name,const FString& source,uint32 color,float rough,float metal,
                float u,float v,float minimum)
{
    auto* layer=Unique(TEXT("Surface"),color);
    if (!layer) return;
    layer->SetTextureParameterValue(TEXT("Color"),Texture(source+TEXT("_Color")));
    layer->SetTextureParameterValue(TEXT("Normals"),Texture(source+TEXT("_Normal")));
    layer->SetTextureParameterValue(TEXT("ARM"),Texture(source+TEXT("_Mask")));
    layer->SetScalarParameterValue(TEXT("Metal"),metal);
    layer->SetScalarParameterValue(TEXT("Rough"),rough);
    layer->SetScalarParameterValue(TEXT("MinRough"),minimum);
    layer->SetScalarParameterValue(TEXT("TileU"),u);
    layer->SetScalarParameterValue(TEXT("TileV"),v);
    palette.Add(name,layer);
}
void Stage::Paper(const FString& name,const FString& source,float power,float rough)
{
    auto* layer=Unique(TEXT("Print"),0xffffff,power);
    if (!layer) return;
    layer->SetTextureParameterValue(TEXT("Color"),Texture(source));
    layer->SetScalarParameterValue(TEXT("Rough"),rough);
    palette.Add(name,layer);
}
Dye* Stage::Paint(const FString& name)
{
    if (auto* dye=palette.Find(name)) return *dye;
    Fail(TEXT("Palette ")+name);
    return palette.FindRef(TEXT("Ink"));
}
void Stage::Bind(Piece* p,const FString& paint)
{
    const UStaticMesh* mesh=p->GetStaticMesh();
    if (!mesh) return;
    const auto& channels=mesh->GetStaticMaterials();
    for (int i=0;i<channels.Num();++i)
    {
        const auto key=paint.IsEmpty() ? channels[i].MaterialSlotName.ToString() : paint;
        p->SetMaterial(i,Paint(key));
    }
}
void Stage::Slot(Piece* p,const FString& label,UMaterialInterface* finish)
{
    if (!p || !p->GetStaticMesh()) return;
    const int slot=p->GetMaterialIndex(FName(*label));
    if (slot==INDEX_NONE) { Fail(TEXT("Slot ")+label); return; }
    p->SetMaterial(slot,finish);
}
void Stage::Finish(USceneComponent* c)
{
    if (!c->GetAttachParent()) c->SetupAttachment(owner->GetRootComponent());
    c->RegisterComponent();
    components.Add(c);
}
void Stage::Add(const FString& model,const FTransform& t,const FString& paint,bool shadow)
{
    const FString label=model+TEXT("/")+paint+(shadow ? TEXT("*") : TEXT(""));
    auto*& p=batches.FindOrAdd(label);
    if (!p)
    {
        p=NewObject<UInstancedStaticMeshComponent>(owner);
        p->SetMobility(EComponentMobility::Movable);
        p->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        p->SetGenerateOverlapEvents(false);
        p->SetCanEverAffectNavigation(false);
        p->SetCastShadow(shadow);
        p->SetStaticMesh(Mesh(model));
        Bind(p,paint);
    }
    p->AddInstance(t,false);
}
void Stage::FinishBatches()
{
    for (const auto& pair : batches) Finish(pair.Value);
}
Piece* Stage::Moving(const FString& model,const FString& paint,bool shadow,bool personal)
{
    auto* p=NewObject<Piece>(owner);
    p->SetMobility(EComponentMobility::Movable);
    p->SetGenerateOverlapEvents(false);
    p->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    p->SetCanEverAffectNavigation(false);
    p->SetCastShadow(shadow);
    if (personal)
    {
        p->SetHiddenInSceneCapture(true);
        p->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    }
    p->SetStaticMesh(Mesh(model));
    Bind(p,paint);
    Finish(p);
    return p;
}
void Stage::Wall(Pos center,Pos size,const FString& hue,double yaw,bool shadow,bool edge)
{
    Add(edge ? TEXT("Stone") : TEXT("Block"),Pose(center,Yaw(yaw),size*.01),hue,shadow);
}
void Stage::Sign(Pos center,double width,double height,const FString& hue,double yaw,bool shadow)
{
    Add(TEXT("Print"),Pose(center,Yaw(yaw),{1,width*.01,height*.01}),hue,shadow);
}
void Stage::Cable(Pos a,Pos b,double radius,const FString& hue,bool shadow)
{
    if (V6::Range(a,b)<.01) return;
    Add(TEXT("Wire"),Between(a,b,radius),hue,shadow);
}
UPointLightComponent* Stage::Lamp(Pos p,uint32 color,double intensity,double range,double radius,bool shadow)
{
    auto* c=NewObject<UPointLightComponent>(owner);
    c->SetMobility(EComponentMobility::Movable);
    c->SetRelativeLocation(U(p));
    c->SetCastShadows(shadow);
    c->SetIntensityUnits(ELightUnits::Candelas);
    c->SetIntensity(float(intensity));
    c->SetLightColor(Pigment(color));
    c->SetSourceRadius(float(radius));
    c->SetAttenuationRadius(float(range));
    c->SetVolumetricScatteringIntensity(.27f);
    Finish(c);
    return c;
}
void Stage::Spot(Pos p,Pos direction,uint32 color,double power,double range,double cone)
{
    auto* c=NewObject<USpotLightComponent>(owner);
    c->SetMobility(EComponentMobility::Movable);
    c->SetRelativeLocation(U(p));
    c->SetRelativeRotation(U(direction).Rotation());
    c->SetCastShadows(false);
    c->SetIntensityUnits(ELightUnits::Candelas);
    c->SetIntensity(float(power));
    c->SetLightColor(Pigment(color));
    c->SetSourceRadius(21.f);
    c->SetAttenuationRadius(float(range));
    c->SetInnerConeAngle(float(cone*.57));
    c->SetOuterConeAngle(float(cone));
    c->SetVolumetricScatteringIntensity(.6f);
    Finish(c);
}
}
