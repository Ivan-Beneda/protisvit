#include "Theatre.h"
#include "Camera/CameraComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/Scene.h"

namespace Film
{
void Stage::Illumination(const V6::Salon& site)
{
    const double L=site.width,W=site.breadth*.5,H=site.ceiling;
    sun=NewObject<UDirectionalLightComponent>(owner);
    sun->SetMobility(EComponentMobility::Movable);
    sun->SetRelativeRotation(FRotator(night?-39.:rain?-47.:-21.,night?-137.:rain?55.:124.,0));
    sun->SetLightSourceAngle(night?1.26f:rain?4.8f:1.04f);
    sun->SetCastShadows(true);
    sun->SetLightColor(Pigment(night ? 0x94bbde : rain ? 0xbfd9fc : 0xffc991));
    sun->SetIntensity(night ? 1.53f : rain ? 3.38f : 8.3f);
    sun->SetIndirectLightingIntensity(1.09f);
    sun->SetVolumetricScatteringIntensity(rain ? 1.1f : .45f);
    Finish(sun);

    auto* mist=NewObject<UExponentialHeightFogComponent>(owner);
    mist->SetMobility(EComponentMobility::Movable);
    mist->SetRelativeLocation(FVector(L*.5,0,-328));
    mist->SetFogDensity(rain ? .046f : night ? .018f : .021f);
    mist->SetFogHeightFalloff(.29f);
    mist->SetFogInscatteringColor(Pigment(night?0x25445d:rain?0x788d99:0xb68b6f));
    mist->SetFogMaxOpacity(rain?.69f:.53f);
    mist->SetVolumetricFog(grade>=2);
    mist->SetVolumetricFogDistance(12200.f);
    mist->SetVolumetricFogStartDistance(21.f);
    mist->SetVolumetricFogScatteringDistribution(.41f);
    mist->SetVolumetricFogExtinctionScale(rain?.78f:.49f);
    Finish(mist);

    sky=NewObject<USkyLightComponent>(owner);
    sky->SetMobility(EComponentMobility::Movable);
    sky->SetRelativeLocation(FVector(L*.5,0,350));
    sky->SkyDistanceThreshold=22000.f;
    sky->SourceType=SLS_CapturedScene;
    sky->bCaptureEmissiveOnly=true;
    sky->bLowerHemisphereIsBlack=true;
    sky->SetLowerHemisphereColor(Pigment(night?0x192132:rain?0x252c31:0x493729));
    sky->SetIntensity(night?2.54f:rain?1.17f:1.21f);
    sky->SetCastShadows(grade>0);
    Finish(sky);
    sky->RecaptureSky();

    Lamp({L+203,site.exit.y,223},0xffedcc,139.,447.,56.);
    exitLight=Lamp({L-181,site.exit.y,229},0xffb354,17.,443.,27.);
    for (const auto& item : site.plan)
    {
        const auto shape=item.shape;
        if (shape==V6::Fixture::Fold || shape==V6::Fixture::Harp || shape==V6::Fixture::Spiral)
        {
            const Pos spot=item.center+Pos(-297,224,371);
            Spot(spot,item.center-spot,night?0xffbe7a:0xffe1b4,night?255.:147.,910.,34.);
        }
        else if (shape==V6::Fixture::Garden)
        {
            const Pos spot=item.center+Pos(83,-79,74);
            Spot(spot,{-1.,1.,3.8},0xffdf8f,night?97.:51.,677.,45.);
        }
        else if (shape==V6::Fixture::Case)
        {
            Lamp(item.center+Pos(0.,0.,138.),0xffdba8,4.7,189.,11.);
        }
    }
    if (location==0)
    {
        for (int i=0;i<3;++i)
            Lamp({735,(i-1)*749.,609},0xffcd92,69.,816.,61.);
    }
    if (night)
    {
        for (int i=0;i<5;++i)
        {
            const Pos p{482+(L-964)*i/4.,0,FMath::Min(653.,H-105.)};
            const double level=location==5?172.:94.;
            Spot(p,{0,0,-1},0x9edaff,level,979.,47.);
        }
        for (double side : {-1.,1.})
            Spot({L-225,(W-314)*side,72},{1.,0.,1.7},0xffb373,103.,822.,39.);
    }
}

void Stage::View(const V6::Projection& play,const Options& options,double dt,bool cover)
{
    const double movement=options.controls.reduceMotion ? 0. : 1.;
    const double pace=movement*play.pace*(1.-play.aim*.71);
    const double sway=movement*FMath::Sin(time*1.78)*.19;
    const double bob=pace*FMath::Sin(play.stride*2.)*1.04;
    const double kick=movement*(play.recoil*.73+play.wound*.88);
    camera=play.origin()+Pos(0,0,sway+bob);
    look=FRotator(play.pitch+kick,play.yaw,pace*FMath::Sin(play.stride)*.36);
    angle=FMath::Lerp(double(options.fov),double(options.fov)*.758,play.aim);
    if (cover)
    {
        camera={731.+68.*FMath::Sin(time*.084)*movement,207.,161.};
        look=FRotator(4.5,-62.2+2.7*FMath::Sin(time*.053)*movement,0.);
        angle=68.;
    }
    auto* finder=owner->Finder.Get();
    finder->SetWorldLocationAndRotation(U(camera),look);
    finder->SetFieldOfView(float(angle));
    finder->SetFirstPersonFieldOfView(float(90.-play.aim*7.));
    finder->SetFirstPersonScale(.48f);
    auto& fx=finder->PostProcessSettings;
    fx.bOverride_AutoExposureMethod=true;
    fx.AutoExposureMethod=AEM_Manual;
    fx.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    fx.AutoExposureApplyPhysicalCameraExposure=false;
    fx.bOverride_AutoExposureBias=true;
    fx.AutoExposureBias=float((night?.69:rain?.31:-.29)+options.exposure*.22);
    fx.bOverride_BloomIntensity=true;
    fx.BloomIntensity=night?.33f:.21f;
    fx.bOverride_VignetteIntensity=true;
    fx.VignetteIntensity=float(.26+play.aim*.18+play.wound*.42);
    fx.bOverride_MotionBlurAmount=true;
    fx.MotionBlurAmount=0.f;
    fx.bOverride_AmbientOcclusionIntensity=true;
    fx.AmbientOcclusionIntensity=.78f;
    fx.bOverride_ColorSaturation=true;
    fx.ColorSaturation=FVector4(1.,1.,1.,rain?.88:.94);
    fx.bOverride_SceneFringeIntensity=true;
    fx.SceneFringeIntensity=0.;
}
}
