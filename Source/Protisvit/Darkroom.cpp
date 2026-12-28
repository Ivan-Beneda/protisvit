#include "Session.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/FileHelper.h"
#include "HAL/IConsoleManager.h"

namespace
{
FString Folder() { return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Darkroom")); }
FString JournalPath(unsigned page)
{
    return Folder()/(page&1u ? TEXT("StripB.v6") : TEXT("StripA.v6"));
}
bool ReadStrip(const FString& path,V6::Journal& record)
{
    const int64 size=IFileManager::Get().FileSize(*path);
    if (size<43 || size>2048) return false;
    TArray<uint8> bytes;
    if (!FFileHelper::LoadFileToArray(bytes,*path)) return false;
    return V6::Journal::read(std::string(reinterpret_cast<const char*>(bytes.GetData()),bytes.Num()),record);
}
}
void FProtisvit::OpenJournal()
{
    bool found=false;
    V6::Journal newest;
    for (unsigned i=0;i<2;++i)
    {
        const auto file=JournalPath(i);
        V6::Journal loaded;
        if (!ReadStrip(file,loaded)) continue;
        if (!found || loaded.issue>newest.issue) { newest=loaded; found=true; }
    }
    if (found)
    {
        Album=newest.album;
        Prefs=newest.options;
        Issue=newest.issue;
    }
}
void FProtisvit::Store(bool progress)
{
    if (Proof>=0) return;
    if (progress && HasFilm())
    {
        Album.resume=Play.checkpoint();
        Album.plates|=Play.run.film;
        Album.exists=true;
    }
    const auto path=JournalPath(Issue+1);
    V6::Journal record{Album,Prefs,Issue+1};
    const auto data=record.print();
    const auto* begin=reinterpret_cast<const uint8*>(data.data());
    IFileManager::Get().MakeDirectory(*Folder(),true);
    V6::Journal read;
    Broken=!FFileHelper::SaveArrayToFile(MakeArrayView(begin,int32(data.size())),*path) ||
           !ReadStrip(path,read) || read.issue!=record.issue || read.print()!=data;
    if (!Broken)
    {
        ++Issue;
        LastSave=Clock;
        Dirty=false;
    }
}
void FProtisvit::Apply(bool resize)
{
    auto* config=GEngine ? GEngine->GetGameUserSettings() : nullptr;
    if (!config) return;
    const int quality=FMath::Clamp(Prefs.quality,0,3);
    const float cap[]={0.f,30.f,60.f,90.f,120.f};
    const float scale[]={60.f,73.f,85.f,100.f};
    config->SetOverallScalabilityLevel(quality);
    config->SetResolutionScaleValueEx(scale[FMath::Clamp(Prefs.resolution,0,3)]);
    config->SetFrameRateLimit(Quiet?0.f:cap[FMath::Clamp(Prefs.limiter,0,4)]);
    config->SetVSyncEnabled(Prefs.vSync && !Quiet);
    config->ApplyNonResolutionSettings();
    if (resize && !Quiet)
    {
        const FIntPoint desktop=config->GetDesktopResolution();
        const int room=FMath::Clamp(FMath::Min(desktop.X-136,(desktop.Y-121)*16/9),960,1600);
        config->SetFullscreenMode(Prefs.fullscreen?EWindowMode::WindowedFullscreen:EWindowMode::Windowed);
        config->SetScreenResolution(Prefs.fullscreen ? desktop : FIntPoint(room,room*9/16));
        config->ApplyResolutionSettings(true);
    }
    if (Set.owner && Set.grade!=quality) Set.Install(Play,Prefs);
    Play.settings=Prefs.controls;
    Play.settings.mode=Play.run.mode;
}
