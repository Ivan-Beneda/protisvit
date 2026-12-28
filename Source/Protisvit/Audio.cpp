#include "Session.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Misc/FileHelper.h"

void FProtisvit::OpenSound()
{
    const bool disabled=FParse::Param(FCommandLine::Get(),TEXT("NoSound")) ||
        (Quiet && !FParse::Param(FCommandLine::Get(),TEXT("NonRealtimeAudio")) &&
         !FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio")));
    if (disabled) return;
    Mixer=NewObject<USoundWaveProcedural>(Controller);
    Mixer->SetSampleRate(48000);
    Mixer->NumChannels=2;
    Mixer->Duration=INDEFINITELY_LOOPING_DURATION;
    Mixer->SoundGroup=SOUNDGROUP_Effects;
    Mixer->bLooping=false;
    Speaker=NewObject<UAudioComponent>(Controller);
    Speaker->bAutoActivate=false;
    Speaker->bAutoDestroy=false;
    Speaker->bIsUISound=true;
    Speaker->bAllowSpatialization=false;
    Speaker->SetSound(Mixer);
    Speaker->RegisterComponent();
    Sound(0.);
    Speaker->Play();
}
void FProtisvit::Sound(double dt)
{
    if (!Mixer && !RecordSound) return;
    Synth.level(Play.site.index,Prefs.volume*.01,Prefs.ambience*.01,Page!=EFilmPage::Live);
    for (const auto& event : Play.events)
        Synth.event(event,Play.origin(),Play.forward());
    int queue=0;
    if (Mixer) queue=FMath::Clamp(3840-Mixer->GetAvailableAudioByteCount()/4,0,8192);
    if (RecordSound)
    {
        AudioCarry+=dt*48000.;
        queue=FMath::Min(8192,int(AudioCarry));
        AudioCarry-=queue;
    }
    if (queue<=0) return;
    AudioBlock.SetNumUninitialized(queue*2);
    Synth.render(AudioBlock.GetData(),queue);
    const auto* samples=reinterpret_cast<const uint8*>(AudioBlock.GetData());
    if (Mixer) Mixer->QueueAudio(samples,queue*4);
    if (RecordSound && PCM.Num()<210*48000*4) PCM.Append(samples,queue*4);
}
void FProtisvit::CloseSound()
{
    if (IsValid(Speaker))
    {
        Speaker->Stop();
        Speaker->DestroyComponent();
    }
    Speaker=nullptr; Mixer=nullptr;
    if (!Quiet || !RecordSound || PCM.IsEmpty()) return;
    FString path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Proof/Ambience.s16"));
    if (!IFileManager::Get().FileExists(*path)) FFileHelper::SaveArrayToFile(PCM,*path);
}
