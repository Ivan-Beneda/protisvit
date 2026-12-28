#pragma once
#include "Theatre.h"
#include "Glasshouse/Rehearsal.h"
#include "Glasshouse/Foley.h"

class UAudioComponent;
class USoundWaveProcedural;

enum class EFilmPage : uint8
{
    Title, Programme, Options, Controls, Records, Confirm, Curtain, Live, Map,
    Pause, Down, Ending, Credits
};
enum class EFilmAction : uint8
{
    Back,Continue,Start,Resume,ReturnTitle,Restart,Quit,Archive,Settings,Input,Pause,ViewMap,
    Staff,Guided,Standard,Reverse,Approve,Reject,Next,Gallery,Read
};
struct FHotArea
{
    double x,y,w,h;
    int row,delta;
    bool Contains(double u,double v) const { return u>=x && u<x+w && v>=y && v<y+h; }
};
struct FPlayback
{
    FString Script;
    int Phase=0,Frames=0,Photo=0,Rooms=0,Step=0;
    int Want=0,Collected=0,Hits=0;
    bool Ending=false,Complete=false,Pointer=false;
    float PointX=0.f,PointY=0.f;
    FString Note;
    double SceneTime=0.,Stamp=0.;
    TArray<FString> Report;
    TSet<FKey> Physical;
};
struct FProtisvit
{
    AOpticController* Controller=nullptr;
    APhotographer* Artist=nullptr;
    Film::Options Prefs;
    Film::Stage Set;
    V6::Projection Play;
    V6::Archive Album;
    V6::Visitor Visitor;
    V6::Foley Synth;
    UAudioComponent* Speaker=nullptr;
    USoundWaveProcedural* Mixer=nullptr;
    TArray<int16> AudioBlock;
    TArray<uint8> PCM;
    double AudioCarry=0.;
    bool RecordSound=false;
    EFilmPage Page=EFilmPage::Title;
    TSet<FKey> Held,Pressed;
    double MouseX=0.,MouseY=0.,Clock=0.,Elapsed=0.;
    int Frame=0,Proof=-1;
    uint32 PendingPipelines=0,PeakPipelines=0;
    bool Quiet=false;
#if WITH_EDITOR
    // Isolate automated screenshot overhead in an explicit offscreen measurement.
    bool MeasureRoute=false,WriteProofImages=true;
    int RequestedAt=-1;
#endif
    int Selected=0,Tab=0,Negative=0,Hint=-1,Caption=-1,Arrow=0;
    EFilmPage Back=EFilmPage::Title;
    TArray<FHotArea> Hot;
    double PointerX=-1.,PointerY=-1.,LeftX=0.,LeftY=0.,RightX=0.,RightY=0.;
    double Feedback=0.,Recent=-99.,Banner=0.,ScoreStamp=0.,LastSave=0.;
    unsigned Issue=0;
    bool Broken=false,Dirty=false,Gamepad=false,Active=false,Over=false;
    FPlayback Test;
    FDelegateHandle Lost;
    void OpenJournal();
    void Store(bool progress=true);
    void Apply(bool resize);
    void Go(EFilmPage page,int index=0);
    void Live();
    void Lobby();
    void PlayRoom(V6::Run run);
    void Campaign(V6::Difficulty mode);
    void Pause();
    void Leave();
    void Adjust(int direction);
    void Accept(EFilmAction action);
    void Navigate();
    TArray<EFilmAction> Choices() const;
    V6::Controls Commands(double dt) const;
    void Operate(double dt);
    void Dispatch();
    void Captioning();
    void Trial(double dt);
    void Probe(const FString& tag);
    void EndProof(const FString& state);
    void Deliver(FKey key,EInputEvent event,float value=1.f);
    void Press(FKey key);
    void Tap(FKey key,bool down);
    void Perform(const V6::Controls& keys,double dt);
    bool Down(const FKey& k) const { return Held.Contains(k); }
    bool Edge(const FKey& k) const { return Pressed.Contains(k); }
    bool IsScene() const { return Page==EFilmPage::Live || Page==EFilmPage::Map; }
    bool AtDesk() const { return Page!=EFilmPage::Live && Page!=EFilmPage::Curtain; }
    bool HasFilm() const { return Active && !Play.run.complete; }
    bool Rehearsing() const { return Quiet && !Test.Script.IsEmpty(); }
    void Start(AOpticController* player,APhotographer* actor);
    void Stop();
    void OpenSound();
    void Sound(double dt);
    void CloseSound();
    void Input(const FInputKeyEventArgs& args);
    void Tick(float elapsed);
    void Draw(UCanvas* page);
    void Capture(const FString& label);
};
