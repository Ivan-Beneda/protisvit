#include "Theatre.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"

namespace Film
{
void Stage::Reflect(const V6::Projection& play)
{
    const int focused=play.focusedMirror();
    int chosen=-1;
    double priority=-1.;
    const Pos facing=V6::Forward(look.Yaw,look.Pitch);
    for (int i=0;i<mirrors.Num();++i)
    {
        const auto& m=play.site.mirrors[i];
        Power(mirrors[i].lamp,float(1.34+(focused==i?1.43:0.)+m.flash*9.));
        if (!grade || (grade==1 && play.aim<.24)) continue;
        const Pos v=m.p-camera;
        const double a=facing.dot(v.unit());
        if (a<.45 || v.length()>3400. || !play.clear(camera,m.p)) continue;
        if (FMath::Abs(v.dot(m.normal()))<28.) continue;
        const double rank=1500.*a/v.length()+(focused==i?8.:0.);
        if (rank>priority) { chosen=i; priority=rank; }
    }
    // One virtual eye is enough. Never capture through a second live surface.
    // The puzzle ray itself always uses the analytic plane intersection.
    const bool changed=chosen!=captured;
    if (changed && mirrors.IsValidIndex(captured)) Slot(mirrors[captured].plate,"Silver",Paint("Silver"));
    if (chosen<0) { captured=-1;return; }
    if (!changed && time<nextReflect) return;
    if (!reflection)
    {
        const uint32 pixels=grade==3 ? 512 : grade==2 ? 320 : 224;
        silver=NewObject<UTextureRenderTarget2D>(owner);
        owner->Collection.Add(silver);
        silver->ClearColor=FLinearColor(.19f,.21f,.23f,1.f);
        silver->InitCustomFormat(pixels,pixels,PF_FloatRGBA,true);
        silver->UpdateResourceImmediate(true);
        reflection=NewObject<USceneCaptureComponent2D>(owner);
        reflection->SetMobility(EComponentMobility::Movable);
        reflection->TextureTarget=silver;
        reflection->CaptureSource=ESceneCaptureSource::SCS_SceneColorHDRNoAlpha;
        reflection->bCaptureEveryFrame=false;
        reflection->bCaptureOnMovement=false;
        reflection->bAlwaysPersistRenderingState=false;
        reflection->FOVAngle=161.f;
        reflection->bUseCustomProjectionMatrix=true;
        reflection->LODDistanceFactor=1.84f;
        reflection->ShowFlags.SetLumenGlobalIllumination(false);
        reflection->ShowFlags.SetLumenReflections(false);
        reflection->ShowFlags.SetScreenSpaceReflections(false);
        reflection->ShowFlags.SetVolumetricFog(false);
        reflection->ShowFlags.SetAntiAliasing(false);
        reflection->ShowFlags.SetAmbientOcclusion(false);
        if (grade<3) reflection->ShowFlags.SetDynamicShadows(false);
        Finish(reflection);
    }
    const auto& mirror=play.site.mirrors[chosen];
    auto& face=mirrors[chosen];
    if (!face.lens)
    {
        face.lens=Unique("Reflection",0xd3e0e6,night?1.32f:rain?1.08f:.85f);
        if (!face.lens) return;
        face.lens->SetTextureParameterValue(TEXT("Color"),silver);
    }
    const Pos delta=camera-mirror.p;
    Pos n=mirror.normal();
    if (delta.dot(n)<0.) n=-n;
    const double distance=delta.dot(n);
    const Pos lateral=n.right();
    const Pos reflected=camera-n*(distance*2.);
    // The image plane covers exactly the front of the glass, including when
    // observed obliquely. The reversed-Z near plane clips its rear half space.
    const double w=V6::MirrorHalf,h=V6::MirrorTall;
    reflection->CustomProjectionMatrix=FMatrix(
        FPlane(distance/w,0.,0.,0.),FPlane(0.,distance/h,0.,0.),
        FPlane(delta.dot(lateral)/w,delta.z/h,0.,1.),
        FPlane(0.,0.,distance+1.6,0.));
    reflection->SetWorldLocationAndRotation(U(reflected),U(n).Rotation());
    if (changed)
    {
        reflection->ClearHiddenComponents();
        reflection->HideComponent(face.plate);
        reflection->HideComponent(face.body);
        reflection->HideComponent(face.gauge);
    }
    reflection->CaptureScene();
    if (changed) Slot(face.plate,"Silver",face.lens);
    captured=chosen;
    nextReflect=time+(grade==1 ? .078 : focused==chosen || grade==3 ? .033 : .072);
}
}
