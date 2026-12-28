#include "Session.h"
#include "InputKeyEventArgs.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "AudioMixerBlueprintLibrary.h"

void FProtisvit::Probe(const FString& tag)
{
    if (!Rehearsing()) return;
    const auto row=FString::Printf(TEXT("%s,%d,%d,%d,%d,%d,%d,%d,%d,%.3f,%.2f,%.2f,%d,%d"),
        *tag,Frame,int(Page),Play.site.index+1,Play.run.film,Play.run.kills,Play.run.shots,
        Play.run.banks,Play.run.falls,Play.run.time,Play.pos.x,Play.pos.y,int(Issue),Play.opponents());
    Test.Report.Add(row);
    UE_LOG(LogTemp,Display,TEXT("PROTISVIT rehearsal %s"),*row);
}
void FProtisvit::EndProof(const FString& status)
{
    if (!Rehearsing() || Test.Complete) return;
    Test.Complete=true;
    Probe(status);
    FString folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Proof"));
    IFileManager::Get().MakeDirectory(*folder,true);
    FString file=folder/(Test.Script+TEXT(".csv"));
    FString data=TEXT("event,frame,page,salon,film,kills,shots,banks,falls,seconds,x,y,save,alive\n");
    data+=FString::Join(Test.Report,TEXT("\n"))+TEXT("\n");
    if (!IFileManager::Get().FileExists(*file))
        FFileHelper::SaveStringToFile(data,*file,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    FPlatformMisc::RequestExit(false);
}
void FProtisvit::Deliver(FKey key,EInputEvent event,float value)
{
    if (!Rehearsing() || !Controller) return;
    auto* viewport=GEngine && GEngine->GameViewport ? GEngine->GameViewport->Viewport : nullptr;
    FInputKeyEventArgs args(viewport,FInputDeviceId::CreateFromInternalId(0),key,event,value,false,0);
    Controller->InputKey(args);
}
void FProtisvit::Press(FKey key)
{
    Deliver(key,IE_Pressed); Deliver(key,IE_Released);
}
void FProtisvit::Tap(FKey key,bool down)
{
    if (down && !Down(key)) Deliver(key,IE_Pressed);
    if (!down && Down(key)) Deliver(key,IE_Released);
}
void FProtisvit::Perform(const V6::Controls& keys,double dt)
{
    const double scale=Prefs.sensitivity*.00231*(1.-Play.aim*.34);
    Deliver(EKeys::MouseX,IE_Axis,float(keys.yaw/scale));
    Deliver(EKeys::MouseY,IE_Axis,float(keys.pitch/scale));
    Tap(EKeys::W,keys.drive>.2);Tap(EKeys::S,keys.drive<-.2);
    Tap(EKeys::D,keys.strafe>.2);Tap(EKeys::A,keys.strafe<-.2);
    const bool alternate=Test.Script==TEXT("Choice");
    Tap(EKeys::LeftShift,keys.run);
    Tap(alternate?EKeys::X:EKeys::LeftMouseButton,keys.fire);
    Tap(alternate?EKeys::V:EKeys::RightMouseButton,keys.focus);
    if (keys.vent) Press(EKeys::R);
    if (keys.jump) Press(EKeys::SpaceBar);
    if (keys.dash) Press(EKeys::LeftControl);
    if (keys.use) Press(EKeys::F);
    if (keys.cycle) Press(EKeys::C);
    if (keys.turn) Press(keys.turn>0 ? EKeys::E : EKeys::Q);
}
void FProtisvit::Trial(double dt)
{
    if (Test.Complete) return;
    const auto& script=Test.Script;
    const bool film=script==TEXT("Film"), desk=script==TEXT("Desk");
    const bool load=script==TEXT("Resume"),split=script==TEXT("Split");
    const bool loss=script==TEXT("Loss"),analysis=script==TEXT("Profile");
    const bool reverse=script==TEXT("Inversion"),choice=script==TEXT("Choice");
    Test.SceneTime+=dt;
    ++Test.Frames;
    if (Frame>8400) { EndProof(TEXT("timeout"));return; }
    if (Broken || !Set.trouble.IsEmpty()) { EndProof(TEXT("asset-or-save-error"));return; }
    auto capture=[&](const FString& tag)
    {
        if (!FScreenshotRequest::IsScreenshotRequested())
            Capture(script+TEXT("_")+tag);
    };
    if (script==TEXT("Audio"))
    {
        if (Frame==6)
        {
            if (!Mixer || UAudioMixerBlueprintLibrary::GetAudioDeviceRenderMode(Controller)==EAudioDeviceRenderMode::Realtime)
            {
                EndProof(TEXT("offline-mixer-required"));return;
            }
            UAudioMixerBlueprintLibrary::StartRecordingOutput(Controller,14.f);
            Probe(TEXT("audio.start"));
        }
        if (Frame==390)
        {
            const auto folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Proof"));
            IFileManager::Get().MakeDirectory(*folder,true);
            UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(Controller,
                EAudioRecordingExportType::WavFile,TEXT("Output"),folder);
            Probe(TEXT("audio.stop"));
        }
        if (Frame==495) { EndProof(Test.Hits>0 ? TEXT("PASS") : TEXT("expected-combat"));return; }
    }
    if (film && Frame>45 && Frame<=6200)
        Capture(FString::Printf(TEXT("reel_%05d"),Frame-46));
    using Pg=EFilmPage;
    if (script==TEXT("Pointer"))
    {
        // Use positions from the actual rendered menu. No desktop cursor or
        // operating system event is needed for this test.
        auto hit=[&](int row,int delta=0)
        {
            for (const auto& area : Hot)
            {
                if (area.row!=row || area.delta!=delta) continue;
                Test.PointX=float(area.x+area.w*.47);
                Test.PointY=float(area.y+area.h*.45);
                Test.Pointer=true;
                Press(EKeys::LeftMouseButton);
                return;
            }
            EndProof(TEXT("missing-control"));
        };
        if (Frame==54 || Frame==63) hit(-4);
        if (Frame==70) hit(2);
        if (Frame==82) hit(-6,2);
        if (Frame==89) hit(0,1);
        if (Frame==98) hit(2,1);
        if (Frame==111 && Page==Pg::Options) capture(TEXT("Contrast"));
        if (Frame==124) hit(-1);
        if (Frame==148) hit(3);
        if (Frame==154) Press(EKeys::Gamepad_RightShoulder);
        if (Frame==162 && Page==Pg::Controls) capture(TEXT("Pad"));
        if (Frame==171) Press(EKeys::Gamepad_FaceButton_Right);
        if (Frame==182) hit(0);
        if (Frame==194) hit(1);
        if (Frame==220 && Page==Pg::Curtain) capture(TEXT("Entry"));
        if (Frame==228) Press(EKeys::Gamepad_FaceButton_Bottom);
        if (Frame==236) Deliver(EKeys::Gamepad_LeftY,IE_Axis,1.f);
        if (Frame==259) Deliver(EKeys::Gamepad_LeftY,IE_Axis,0.f);
        if (Frame==264) Press(EKeys::Gamepad_RightTrigger);
        if (Frame==266 && Page==Pg::Live) capture(TEXT("Trigger"));
        if (Frame==281) Press(EKeys::Gamepad_Special_Right);
        if (Frame==294 && Page==Pg::Pause) capture(TEXT("Freeze"));
        if (Frame==304) hit(1);
        if (Frame==317 && Page==Pg::Map) capture(TEXT("Map"));
        if (Frame==324) Press(EKeys::Gamepad_Special_Left);
        if (Frame==333)
        {
            const bool ok=Page==Pg::Live && Issue>2 && Play.run.shots>0 &&
                V6::Ground(Play.pos,Play.site.start)>95. && Prefs.contrast && Prefs.size==2;
            EndProof(ok?TEXT("PASS"):TEXT("pointer-failed"));
        }
        return;
    }
    if (desk || analysis)
    {
        if (Frame==45) capture(TEXT("Title"));
        if (Frame==58) Press(EKeys::L);
        if (Frame==72) capture(TEXT("Language"));
        if (Frame==80) Press(EKeys::L);
        if (Frame==84 || Frame==86) Press(EKeys::Down);
        if (Frame==88) Press(EKeys::Enter);
        if (Frame==104 && Page==Pg::Options) capture(TEXT("Options"));
        if (Frame==108) Press(EKeys::Tab);
        if (Frame==112) Press(EKeys::Left);
        if (Frame==116) Press(EKeys::Right);
        if (Frame==124 && Page==Pg::Options) capture(TEXT("Input"));
        if (Frame==129) Press(EKeys::Tab);
        if (Frame==136) capture(TEXT("Access"));
        if (Frame==143) Press(EKeys::Escape);
        if (Frame==148 || Frame==150 || Frame==152) Press(EKeys::Down);
        if (Frame==154) Press(EKeys::Enter);
        if (Frame==163 && Page==Pg::Controls) capture(TEXT("Keys"));
        if (Frame==168) Press(EKeys::Right);
        if (Frame==176 && Page==Pg::Controls) capture(TEXT("Pad"));
        if (Frame==183) Press(EKeys::Escape);
        if (Frame==187) Press(EKeys::Down);
        if (Frame==191) Press(EKeys::Enter);
        if (Frame==201 && Page==Pg::Records) capture(TEXT("Negative"));
        if (Frame==207) Press(EKeys::Escape);
        if (Frame==211) EndProof(Page==Pg::Title && Issue>0 && !Broken ? TEXT("PASS") : TEXT("desk-failed"));
        return;
    }
    if (choice && Frame<70)
    {
        if (Frame==28 || Frame==29) Press(EKeys::Down);
        if (Frame==30) Press(EKeys::Enter);
        if (Frame==33 || Frame==36) Press(EKeys::Tab);
        if (Frame==40 || Frame==49) Press(EKeys::Right);
        if (Frame==42 || Frame==46) Press(EKeys::Down);
        if (Frame==54 && Page==Pg::Options) capture(TEXT("Settings"));
        if (Frame==59) Press(EKeys::Escape);
        return;
    }
    if (Frame<48) return;
    if (Page==Pg::Title)
    {
        if (Frame==51) capture(TEXT("Title"));
        if (Frame>=75 && Test.Phase==0)
        {
            if (load && (!Album.exists || Album.resume.room!=3 || Album.resume.film!=7))
            {
                EndProof(TEXT("resume-invalid"));return;
            }
            if (!load && Album.exists) { EndProof(TEXT("fresh-profile-required"));return; }
            if (reverse && (!Album.finishes || !Album.records[1]))
                { EndProof(TEXT("need-standard-run"));return; }
            Press(EKeys::Enter);Test.Phase=1;
        }
    }
    else if (Page==Pg::Programme)
    {
        if (Elapsed>.35 && Elapsed<.38) capture(TEXT("Mode"));
        if (Elapsed>.59)
        {
            if (choice && Selected!=0) Press(EKeys::Up);
            else if (reverse && Selected!=2) Press(EKeys::Down);
            else Press(EKeys::Enter);
        }
    }
    else if (Page==Pg::Curtain)
    {
        if (Elapsed>.5 && Test.Step==0)
        {
            Test.Step=1;
            capture(FString::Printf(TEXT("Chapter%d"),Play.site.index+1));
        }
        if (split && Play.site.index==3 && Elapsed>.82)
        {
            EndProof(Album.exists && Album.resume.room==3 && Album.resume.film==7 ?
                     TEXT("PASS") : TEXT("split-failed"));
            return;
        }
        if (Elapsed>(film?2.3:.95))
        {
            ++Test.Rooms;
            Test.Step=0;Test.Photo=0;
            Press(EKeys::Enter);
        }
    }
    else if (Page==Pg::Live)
    {
        if (!film && !Play.site.index && Test.Phase==1 && Play.time>.25)
        {
            Test.Phase=2;Press(EKeys::Escape);return;
        }
        const int room=Play.site.index;
        auto frame=[&](int bit,const TCHAR* caption)
        {
            if (Test.Photo&bit) return;
            Test.Photo|=bit;
            if (film) Probe(FString::Printf(TEXT("angle.%s"),caption));
            capture(FString::Printf(TEXT("%d_%s"),room+1,caption));
        };
        if (Play.time>.36) frame(1,TEXT("Entry"));
        if (Play.time<(film?1.34:.92)) return;
        if (loss && room==1 && Test.Phase<8)
        {
            if (!Play.awake) Tap(EKeys::W,true);
            else Tap(EKeys::W,false);
            if (Play.time>81.) EndProof(TEXT("loss-missing"));
            return;
        }
        const int before=Visitor.stage;
        const auto keys=Visitor.decide(Play,dt);
        if (film && Visitor.stage!=before) Probe(FString::Printf(TEXT("move.%d"),Visitor.stage));
        if (Play.focusedMirror()>=0 && Play.aim>.75)
        {
            frame(2,TEXT("Mirror"));
            if (Play.preview.banked() && (Play.preview.end().kind==V6::Target::Core ||
                Play.preview.end().kind==V6::Target::Relay)) frame(4,TEXT("Bank"));
        }
        if (Play.opponents() && Visitor.stage==1 && Play.marker>.04) frame(8,TEXT("Action"));
        if (Play.scan>.38) frame(16,TEXT("Film"));
        if (Play.goal && Play.gap()<816.) frame(32,TEXT("Door"));
        if (Play.phase>0 && room==5 && Play.site.machines[0].guard) frame(64,TEXT("Umbra"));
        if (Frame%180==0) Probe(FString::Printf(TEXT("visitor.%d"),Visitor.stage));
        if (Play.time>98.) { EndProof(TEXT("salon-timeout"));return; }
        Perform(keys,dt);
    }
    else if (Page==Pg::Pause && Elapsed>.34)
    {
        if (Test.Phase==2)
        {
            capture(TEXT("Pause"));Test.Phase=3;Press(EKeys::Down);
        }
        else if (Test.Phase==3 && Elapsed>.57) { Test.Phase=4;Press(EKeys::Enter); }
    }
    else if (Page==Pg::Map)
    {
        if (Elapsed>.28 && Test.Phase==4) { capture(TEXT("Plan"));Test.Phase=5; }
        if (Elapsed>.65) Press(EKeys::Escape);
    }
    else if (Page==Pg::Down)
    {
        if (Elapsed>.72)
        {
            capture(TEXT("Loss"));
            if (loss && Test.Phase<8)
            {
                Test.Phase=8;Visitor=V6::Visitor{};Press(EKeys::Enter);
            }
            else EndProof(TEXT("unexpected-loss"));
        }
    }
    else if (Page==Pg::Ending)
    {
        if (!Test.Ending && Elapsed>.73)
        {
            capture(TEXT("Ending"));Probe(TEXT("ending"));Test.Ending=true;
        }
        if (Elapsed>(film?3.4:1.55)) Press(EKeys::Enter);
    }
    else if (Page==Pg::Credits)
    {
        if (Elapsed>.76 && Test.Phase!=9) { capture(TEXT("Credits"));Test.Phase=9; }
        if (Elapsed>(film?3.6:1.5))
        {
            const bool ok=Test.Ending && Play.run.complete && Play.run.kills==37 &&
                !Album.exists && Album.finishes>0 && Play.run.film==(Visitor.collect?V6::FullFilm:0) &&
                Test.Rooms>=(load ? 3 : 6) && (!loss || Play.run.falls==1) &&
                (!reverse || (Play.run.mode==V6::Difficulty::Inverted && Album.records[2]>0.)) &&
                (!choice || (Play.run.mode==V6::Difficulty::Studio && Prefs.contrast && Prefs.size==2));
            EndProof(ok ? TEXT("PASS") : TEXT("ending-invalid"));
        }
    }
}
