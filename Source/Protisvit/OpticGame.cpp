#include "OpticGame.h"
#include "Session.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "ShaderPipelineCache.h"
#if WITH_EDITOR
#include "ProfilingDebugging/CsvProfiler.h"
#endif

AOpticGameMode::AOpticGameMode()
{
    DefaultPawnClass=nullptr;
    PlayerControllerClass=AOpticController::StaticClass();
    HUDClass=AOpticHUD::StaticClass();
}
APhotographer::APhotographer()
{
    PrimaryActorTick.bCanEverTick=false;
    auto* studio=CreateDefaultSubobject<USceneComponent>(TEXT("Dais"));
    SetRootComponent(studio);
    Finder=CreateDefaultSubobject<UCameraComponent>(TEXT("Viewfinder"));
    Finder->SetupAttachment(studio);
    Finder->SetEnableFirstPersonFieldOfView(true);
    Finder->SetEnableFirstPersonScale(true);
    Finder->SetFirstPersonScale(.48f);
    Finder->SetFirstPersonFieldOfView(90.f);
    Finder->SetConstraintAspectRatio(false);
    Finder->bUsePawnControlRotation=false;
    SetCanBeDamaged(false);
}
void AOpticController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController() || Session) return;
    FActorSpawnParameters spawn;
    spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* actor=GetWorld()->SpawnActor<APhotographer>(FVector::ZeroVector,FRotator::ZeroRotator,spawn);
    if (!actor) return;
    Possess(actor);
    SetViewTarget(actor);
    Session=new FProtisvit();
    Session->Start(this,actor);
}
void AOpticController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Session)
    {
        Session->Stop();
        delete Session;
        Session=nullptr;
    }
    Super::EndPlay(Reason);
}
bool AOpticController::InputKey(const FInputKeyEventArgs& Event)
{
    if (Session) Session->Input(Event);
    if (Session && Session->Rehearsing()) return true;
    return Super::InputKey(Event);
}
void AOpticController::PlayerTick(float Delta)
{
    Super::PlayerTick(Delta);
    if (Session) Session->Tick(Delta);
}
void AOpticHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* player=Cast<AOpticController>(PlayerOwner);
    if (player && player->Session && Canvas) player->Session->Draw(Canvas);
}

void FProtisvit::Start(AOpticController* player,APhotographer* actor)
{
    Controller=player;
    Artist=actor;
    Quiet=FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
    FString local;
    if (Quiet && FParse::Param(FCommandLine::Get(),TEXT("Unattended")) &&
        FParse::Value(FCommandLine::Get(),TEXT("UserDir="),local) && !local.IsEmpty())
    {
        FParse::Value(FCommandLine::Get(),TEXT("V6Study="),Proof);
        FString requested;
        if (FParse::Value(FCommandLine::Get(),TEXT("V6Proof="),requested))
        {
            for (const TCHAR* option : {TEXT("Full"),TEXT("Quick"),TEXT("Split"),TEXT("Resume"),TEXT("Desk"),
                                        TEXT("Film"),TEXT("Loss"),TEXT("Choice"),TEXT("Profile"),TEXT("Audio"),
                                        TEXT("Pointer"),TEXT("Inversion")})
                if (requested.Equals(option,ESearchCase::IgnoreCase)) Test.Script=option;
            if (Rehearsing()) Proof=-1;
        }
    }
#if WITH_EDITOR
    MeasureRoute=Rehearsing() && Test.Script==TEXT("Quick") &&
        FParse::Param(FCommandLine::Get(),TEXT("V6Measure"));
    WriteProofImages=!MeasureRoute || FParse::Param(FCommandLine::Get(),TEXT("V6WriteImages"));
#endif
    if (Proof<0) OpenJournal();
    if (Quiet)
    {
        int quality=Prefs.quality;
        if (FParse::Value(FCommandLine::Get(),TEXT("V6Quality="),quality))
            Prefs.quality=FMath::Clamp(quality,0,3);
        if (FParse::Param(FCommandLine::Get(),TEXT("V6English"))) Prefs.english=true;
        if (FParse::Param(FCommandLine::Get(),TEXT("V6Native"))) Prefs.resolution=3;
        RecordSound=Test.Script==TEXT("Film");
        Visitor.collect=Test.Script!=TEXT("Quick");
        Visitor.measured=RecordSound;
    }
    else
    {
        Lost=FCoreDelegates::ApplicationWillDeactivateDelegate.AddLambda([this]() { Pause(); });
    }
    Apply(true);
    V6::Run start;
    start.room=FMath::Clamp(Proof,0,V6::LastRoom);
    Play.begin(start,Prefs.controls);
    Set.Open(Artist);
    Set.Install(Play,Prefs);
    OpenSound();
    Go(Proof>=0 ? EFilmPage::Live : EFilmPage::Title);
    Probe(TEXT("started"));
    UE_LOG(LogTemp,Display,TEXT("PROTISVIT stage %d, %d components"),Play.site.index,Set.components.Num());
}
void FProtisvit::Stop()
{
    if (Lost.IsValid()) FCoreDelegates::ApplicationWillDeactivateDelegate.Remove(Lost);
    if (!Quiet && (HasFilm() || Dirty)) Store();
    CloseSound();
}
void FProtisvit::Capture(const FString& label)
{
    if (!Quiet) return;
#if WITH_EDITOR
    if (MeasureRoute) RequestedAt=Frame;
    if (!WriteProofImages) return;
#endif
    FString folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Proof"));
    IFileManager::Get().MakeDirectory(*folder,true);
    FString file=folder/(label+TEXT(".png"));
    if (!IFileManager::Get().FileExists(*file))
    {
        FScreenshotRequest::RequestScreenshot(file,false,false);
        UE_LOG(LogTemp,Display,TEXT("PROTISVIT capture %s frame %d"),*label,Frame);
    }
}
void FProtisvit::Tick(float elapsed)
{
    ++Frame;
    const double dt=Rehearsing()?1./30.:FMath::Clamp(double(elapsed),.0001,.075);
    Clock+=dt;Elapsed+=dt;
    // The title and chapter programme remain interactive while the driver
    // prepares pipeline states. This counter measures real work, not a timer.
    if (Page==EFilmPage::Title || Page==EFilmPage::Curtain)
    {
        PendingPipelines=FShaderPipelineCache::NumPrecompilesRemaining();
        PeakPipelines=FMath::Max(PendingPipelines,PeakPipelines);
    }
    if (Rehearsing()) Trial(dt);
#if WITH_EDITOR
    if (MeasureRoute)
    {
        // These are alignment labels only. Time comes from the engine's frame clock.
        CSV_CUSTOM_STAT_GLOBAL(V6Step,Frame,ECsvCustomStatOp::Set);
        CSV_CUSTOM_STAT_GLOBAL(V6Room,Play.site.index+1,ECsvCustomStatOp::Set);
        CSV_CUSTOM_STAT_GLOBAL(V6Live,Page==EFilmPage::Live ? 1 : 0,ECsvCustomStatOp::Set);
        CSV_CUSTOM_STAT_GLOBAL(V6Marker,RequestedAt==Frame ? 1 : 0,ECsvCustomStatOp::Set);
        CSV_CUSTOM_STAT_GLOBAL(V6Pictures,WriteProofImages ? 1 : 0,ECsvCustomStatOp::Set);
    }
#endif
    const bool playing=Page==EFilmPage::Live;
    Navigate();
    if (playing && Page==EFilmPage::Live && Proof<0) Operate(dt);
    const bool cover=Page==EFilmPage::Title || Page==EFilmPage::Programme || Page==EFilmPage::Confirm ||
        (!Active && (Page==EFilmPage::Options || Page==EFilmPage::Records ||
        Page==EFilmPage::Controls || Page==EFilmPage::Credits));
    Set.Step(Play,Prefs,Page==EFilmPage::Live || cover ? dt : 0.,cover);
    Sound(dt);
    if (Rehearsing())
    {
        for (const auto& event : Play.events)
        {
            if (event.sound==V6::Response::Hit) ++Test.Hits;
            if (event.sound==V6::Response::Film) ++Test.Collected;
        }
    }
    Play.events.clear();
    Dispatch();
    Pressed.Reset();MouseX=MouseY=0.;
    if (Proof>=0)
    {
        if (Frame==40) Capture(TEXT("First"));
        if (Frame==120) Capture(TEXT("Study"));
        if (Frame==137) FPlatformMisc::RequestExit(false);
    }
}
