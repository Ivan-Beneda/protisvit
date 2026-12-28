#include "Session.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "InputKeyEventArgs.h"

namespace
{
using Act=EFilmAction;
using PageId=EFilmPage;
double Axis(double v) { return FMath::Abs(v)<.17 ? 0. : FMath::Sign(v)*V6::Sat((FMath::Abs(v)-.17)/.83); }
int Cycle(int value,int step,int width) { return (value+step+width)%width; }
}
void FProtisvit::Input(const FInputKeyEventArgs& args)
{
    if (args.Event==IE_Axis)
    {
        const double v=args.AmountDepressed;
        if (args.Key==EKeys::MouseX) MouseX+=v;
        if (args.Key==EKeys::MouseY) MouseY+=v;
        if (args.Key==EKeys::Gamepad_LeftX) LeftX=Axis(v);
        if (args.Key==EKeys::Gamepad_LeftY) LeftY=Axis(v);
        if (args.Key==EKeys::Gamepad_RightX) RightX=Axis(v);
        if (args.Key==EKeys::Gamepad_RightY) RightY=Axis(v);
        if (FMath::Abs(v)>.25) Gamepad=args.Key.IsGamepadKey();
    }
    else if (args.Event==IE_Pressed || args.Event==IE_DoubleClick)
    {
        Gamepad=args.Key.IsGamepadKey();
        Held.Add(args.Key);
        Pressed.Add(args.Key);
    }
    else if (args.Event==IE_Released) Held.Remove(args.Key);
    else if (args.Event==IE_Repeat && AtDesk() &&
             (args.Key==EKeys::Down || args.Key==EKeys::Up ||
              args.Key==EKeys::Right || args.Key==EKeys::Left)) Pressed.Add(args.Key);
}
void FProtisvit::Go(EFilmPage page,int index)
{
    Page=page; Selected=index;Elapsed=0.;Feedback=0.;
    MouseX=MouseY=LeftX=LeftY=RightX=RightY=0.;
    Held.Reset();Pressed.Reset();Hot.Reset();
    if (Quiet || !Controller) return;
    if (Page==PageId::Live)
    {
        Controller->bShowMouseCursor=false;
        FInputModeGameOnly play;
        play.SetConsumeCaptureMouseDown(false);
        Controller->SetInputMode(play);
    }
    else
    {
        Controller->bShowMouseCursor=true;
        FInputModeGameAndUI menu;
        menu.SetHideCursorDuringCapture(false);
        menu.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        Controller->SetInputMode(menu);
    }
}
TArray<EFilmAction> FProtisvit::Choices() const
{
    switch(Page)
    {
    case PageId::Title:
    {
        TArray<Act> list;
        if (Album.exists) list.Add(Act::Continue);
        list.Append({Act::Start,Act::Archive,Act::Settings,Act::Input,Act::Staff,Act::Quit});
        return list;
    }
    case PageId::Programme:
        if (Album.finishes) return {Act::Guided,Act::Standard,Act::Reverse,Act::Back};
        return {Act::Guided,Act::Standard,Act::Back};
    case PageId::Confirm: return {Act::Reject,Act::Approve};
    case PageId::Pause: return {Act::Resume,Act::ViewMap,Act::Restart,Act::Settings,Act::Input,Act::ReturnTitle};
    case PageId::Down: return {Act::Restart,Act::Settings,Act::ReturnTitle};
    case PageId::Ending: return {Act::Staff,Act::Gallery};
    case PageId::Controls:
    case PageId::Map:
    case PageId::Credits:
    case PageId::Records: return {Act::Back};
    default:return {};
    }
}
void FProtisvit::Lobby()
{
    Active=false;Back=PageId::Title;
    V6::Run demo;
    Play.begin(demo,Prefs.controls);
    if (Set.location!=0) Set.Install(Play,Prefs);
    Go(PageId::Title);
}
void FProtisvit::PlayRoom(V6::Run run)
{
    Active=true; Caption=-1;Recent=-99.;Banner=0.;
    Play.begin(run,Prefs.controls);
    if (Set.location!=run.room) Set.Install(Play,Prefs);
    Set.sparks.Reset();
    Store();
    Go(PageId::Curtain);
    if (Rehearsing()) Probe(FString::Printf(TEXT("checkpoint.%d"),run.room+1));
}
void FProtisvit::Campaign(V6::Difficulty mode)
{
    V6::Run run;
    run.mode=mode;
    Prefs.controls.mode=mode;
    PlayRoom(run);
}
void FProtisvit::Live()
{
    Play.closeUp=Play.held=false;
    Go(PageId::Live);
}
void FProtisvit::Pause()
{
    if (Page!=PageId::Live) return;
    Store();
    Go(PageId::Pause);
}
void FProtisvit::Leave()
{
    if (Page==PageId::Curtain) { if (Elapsed>.35) Live(); return; }
    if (Page==PageId::Pause || Page==PageId::Map) { Live();return; }
    if (Page==PageId::Programme || Page==PageId::Confirm) { Go(PageId::Title);return; }
    if (Page==PageId::Credits)
    {
        if (Back==PageId::Ending) Lobby();
        else Go(Back);
        return;
    }
    if (Page==PageId::Ending) { Accept(Act::Staff); return; }
    if (Page==PageId::Title || Page==PageId::Down) return;
    if (Page==PageId::Options)
    {
        if (Dirty) { Apply(true); Store(); }
    }
    Go(Back);
}
void FProtisvit::Accept(EFilmAction action)
{
    switch(action)
    {
    case Act::Continue:
        if (Album.exists) PlayRoom(Album.resume);
        break;
    case Act::Start:
        if (Album.exists) Go(PageId::Confirm);
        else Go(PageId::Programme,1);
        break;
    case Act::Reject: Go(PageId::Title);break;
    case Act::Approve: Go(PageId::Programme,1);break;
    case Act::Guided: Campaign(V6::Difficulty::Studio);break;
    case Act::Standard: Campaign(V6::Difficulty::Public);break;
    case Act::Reverse: if (Album.finishes) Campaign(V6::Difficulty::Inverted);break;
    case Act::Resume: Live();break;
    case Act::ViewMap: Go(PageId::Map);break;
    case Act::Restart: PlayRoom(Play.checkpoint());break;
    case Act::ReturnTitle: Store();Lobby();break;
    case Act::Settings: Back=Page;Tab=0;Go(PageId::Options);break;
    case Act::Input: Back=Page;Tab=0;Go(PageId::Controls);break;
    case Act::Gallery:
    case Act::Archive: Back=Page;Negative=0;Go(PageId::Records);break;
    case Act::Staff: Back=Page;Go(PageId::Credits);break;
    case Act::Quit:
        Store(false);
        if (!Quiet) UKismetSystemLibrary::QuitGame(Controller,Controller,EQuitPreference::Quit,false);
        break;
    case Act::Back: Leave();break;
    default:break;
    }
}
void FProtisvit::Adjust(int direction)
{
    if (Page==PageId::Controls) { Tab=Cycle(Tab,direction,2); return; }
    if (Page==PageId::Records) { Negative=Cycle(Negative,direction,V6::Rooms); return; }
    if (Page!=PageId::Options) return;
    auto& p=Prefs;
    auto& c=p.controls;
    switch(Tab*8+Selected)
    {
    case 0:p.english=!p.english;break;
    case 1:p.quality=Cycle(p.quality,direction,4);break;
    case 2:p.resolution=Cycle(p.resolution,direction,4);break;
    case 3:p.fullscreen=!p.fullscreen;break;
    case 4:p.limiter=Cycle(p.limiter,direction,5);break;
    case 5:p.vSync=!p.vSync;break;
    case 6:p.exposure=FMath::Clamp(p.exposure+direction,-6,6);break;
    case 7:p.fov=FMath::Clamp(p.fov+direction*2,74,112);break;
    case 8:p.volume=FMath::Clamp(p.volume+direction*5,0,100);break;
    case 9:p.ambience=FMath::Clamp(p.ambience+direction*5,0,100);break;
    case 10:p.sensitivity=FMath::Clamp(p.sensitivity+direction*4,5,120);break;
    case 11:c.invert=!c.invert;break;
    case 12:c.toggleFocus=!c.toggleFocus;break;
    case 13:c.steadyAim=!c.steadyAim;break;
    case 14:c.reduceMotion=!c.reduceMotion;break;
    case 15:p.guide=!p.guide;break;
    case 16:p.size=Cycle(p.size,direction,3);break;
    case 17:p.captions=!p.captions;break;
    case 18:p.contrast=!p.contrast;break;
    case 19:p.timer=!p.timer;break;
    default:break;
    }
    Dirty=true;
}
void FProtisvit::Navigate()
{
    const bool confirm=Edge(EKeys::Enter) || Edge(EKeys::SpaceBar) || Edge(EKeys::Gamepad_FaceButton_Bottom);
    const bool clicked=Edge(EKeys::LeftMouseButton);
    const bool cancel=Edge(EKeys::Escape) || Edge(EKeys::Gamepad_FaceButton_Right) || Edge(EKeys::BackSpace);
    const bool tabbed=Edge(EKeys::Tab) || Edge(EKeys::Gamepad_Special_Left);
    const bool menu=Edge(EKeys::Gamepad_Special_Right);
    if (Page==PageId::Live)
    {
        if (cancel && !Edge(EKeys::Gamepad_FaceButton_Right)) Pause();
        else if (menu) Pause();
        else if (tabbed) Go(PageId::Map);
        else if (Edge(EKeys::F1)) { Back=PageId::Pause;Tab=0;Go(PageId::Controls); }
        return;
    }
    if (Page==PageId::Curtain)
    {
        if ((confirm || clicked || cancel) && Elapsed>.35) { Synth.switchButton(true); Live(); }
        return;
    }
    if (Edge(EKeys::L))
    {
        Prefs.english=!Prefs.english;
        Dirty=true;
        if (Page!=PageId::Options) Store(false);
    }
    if (cancel || (Page==PageId::Map && tabbed) || (Page==PageId::Pause && menu))
    {
        Synth.switchButton(false);
        Leave();
        return;
    }
    if (Page==PageId::Down && Elapsed<.51) return;
    const bool settings=Page==PageId::Options;
    const bool read=Page==PageId::Records || Page==PageId::Controls;
    auto rows=Choices();
    const int count=settings ? (Tab==2 ? 4 : 8) : rows.Num();
    if (count<=0) return;
    const int vertical=int(Edge(EKeys::S)||Edge(EKeys::Down)||Edge(EKeys::Gamepad_DPad_Down))-
                       int(Edge(EKeys::W)||Edge(EKeys::Up)||Edge(EKeys::Gamepad_DPad_Up));
    const int side=int(Edge(EKeys::D)||Edge(EKeys::Right)||Edge(EKeys::Gamepad_DPad_Right))-
                   int(Edge(EKeys::A)||Edge(EKeys::Left)||Edge(EKeys::Gamepad_DPad_Left));
    int section=int(tabbed || Edge(EKeys::Gamepad_RightShoulder) || Edge(EKeys::E))-
                int(Edge(EKeys::Gamepad_LeftShoulder)||Edge(EKeys::Q));
    if (vertical)
    {
        Selected=Cycle(Selected,vertical,count);
        Synth.switchButton(false);
    }
    int adjust=side;
    bool pick=confirm;
    float x=0,y=0;
    const bool pointer=Rehearsing() && Test.Pointer;
    if (pointer)
    {
        x=Test.PointX;y=Test.PointY;Test.Pointer=false;
    }
    if (pointer || (!Quiet && Controller->GetMousePosition(x,y)))
    {
        bool moved=FMath::Abs(PointerX-x)>.4 || FMath::Abs(PointerY-y)>.4;
        if (moved || clicked)
        {
            for (const auto& area : Hot)
            {
                if (!area.Contains(x,y)) continue;
                if (area.row>=0 && area.row<count)
                {
                    if (Selected!=area.row) Synth.switchButton(false);
                    Selected=area.row;
                }
                if (!clicked) continue;
                if (area.row==-1) { Synth.switchButton(false); Leave(); return; }
                if (area.row==-2) { section=area.delta;break; }
                if (area.row==-3) { adjust=area.delta;break; }
                if (area.row==-4) { Prefs.english=!Prefs.english; Store(false);return; }
                if (area.row==-5) { Negative=area.delta;return; }
                if (area.row==-6) { Tab=area.delta;Selected=0;return; }
                if (settings) adjust=area.delta ? area.delta : 1;
                else pick=true;
                break;
            }
        }
        PointerX=x;PointerY=y;
    }
    if ((settings || read) && section!=0)
    {
        if (settings) { Tab=Cycle(Tab,section,3);Selected=0; }
        else Adjust(section);
        Synth.switchButton(false);
        return;
    }
    if (Page==PageId::Ending && side)
    {
        Selected=Cycle(Selected,side,count);Synth.switchButton(false);
    }
    if ((settings || read) && (adjust || (pick && settings)))
    {
        Adjust(adjust?adjust:1);
        Synth.switchButton(false);
        return;
    }
    if (pick && rows.IsValidIndex(Selected))
    {
        Synth.switchButton(true);
        Accept(rows[Selected]);
    }
}
V6::Controls FProtisvit::Commands(double dt) const
{
    V6::Controls keys;
    const double multiplier=Prefs.sensitivity*.00231*(1.-Play.aim*.34);
    keys.drive=double(Down(EKeys::W))-double(Down(EKeys::S))+LeftY;
    keys.strafe=double(Down(EKeys::D))-double(Down(EKeys::A))+LeftX;
    keys.yaw=MouseX*multiplier+dt*128.*(double(Down(EKeys::Right))-double(Down(EKeys::Left))+RightX);
    keys.pitch=MouseY*multiplier+dt*88.*(double(Down(EKeys::Up))-double(Down(EKeys::Down))+RightY);
    keys.fire=Down(EKeys::LeftMouseButton)||Edge(EKeys::LeftMouseButton)||
        Down(EKeys::Gamepad_RightTrigger)||Edge(EKeys::Gamepad_RightTrigger)||
        Down(EKeys::X)||Edge(EKeys::X);
    keys.focus=Down(EKeys::RightMouseButton)||Edge(EKeys::RightMouseButton)||
        Down(EKeys::Gamepad_LeftTrigger)||Edge(EKeys::Gamepad_LeftTrigger)||Down(EKeys::V)||Edge(EKeys::V);
    keys.run=Down(EKeys::LeftShift)||Down(EKeys::RightShift)||Down(EKeys::Gamepad_LeftThumbstick);
    keys.jump=Edge(EKeys::SpaceBar)||Edge(EKeys::Gamepad_FaceButton_Bottom);
    keys.dash=Edge(EKeys::LeftControl)||Edge(EKeys::RightControl)||Edge(EKeys::Gamepad_FaceButton_Right);
    keys.vent=Edge(EKeys::R)||Edge(EKeys::Gamepad_FaceButton_Left);
    keys.cycle=Edge(EKeys::C)||Edge(EKeys::Gamepad_RightThumbstick);
    keys.use=Edge(EKeys::F)||Edge(EKeys::Enter)||Edge(EKeys::Gamepad_FaceButton_Top);
    keys.turn=int(Edge(EKeys::E)||Edge(EKeys::MouseScrollUp)||Edge(EKeys::Gamepad_RightShoulder))-
              int(Edge(EKeys::Q)||Edge(EKeys::MouseScrollDown)||Edge(EKeys::Gamepad_LeftShoulder));
    return keys;
}
void FProtisvit::Operate(double dt)
{
    auto keys=Commands(dt);
    const int steps=FMath::Clamp(FMath::CeilToInt(dt*120.-.00001),1,10);
    const double y=keys.yaw/steps,z=keys.pitch/steps;
    for (int i=0;i<steps;++i)
    {
        keys.yaw=y;keys.pitch=z;
        Play.advance(keys,dt/steps);
        keys.releaseEdges();
    }
    Captioning();
}
void FProtisvit::Captioning()
{
    using R=V6::Response;
    for (const auto& e : Play.events)
    {
        int kind=-1;
        switch(e.sound)
        {
        case R::Film: kind=0;Store();break;
        case R::Lock: kind=1;break;
        case R::Gate: kind=2;break;
        case R::Burn: if (e.amount>=1.) kind=3;break;
        case R::Deflected: kind=4;break;
        case R::Warning: kind=5;break;
        case R::Shock: kind=6;break;
        case R::Damage: kind=7;break;
        case R::Align: kind=8;break;
        case R::Bounce: if (e.amount<1.) kind=9;break;
        default:break;
        }
        if (kind>=0 && (kind<3 || Caption<0 || Clock-Recent>.58 || kind==6 || kind==7))
        {
            Caption=kind;Recent=Clock;
            const double side=(e.p-Play.origin()).unit().dot(Play.forward().flat().unit().right());
            Arrow=FMath::Abs(side)<.41 ? 0 : side>0. ? 1 : -1;
        }
    }
}
void FProtisvit::Dispatch()
{
    if (Page!=PageId::Live || Play.state==V6::Outcome::Active) return;
    if (Play.state==V6::Outcome::Blank) { Store();Go(PageId::Down);return; }
    if (Play.state==V6::Outcome::Exit) { PlayRoom(Play.run);return; }
    Album.finish(Play.run);
    Active=false;
    Store(false);
    Go(PageId::Ending);
}
