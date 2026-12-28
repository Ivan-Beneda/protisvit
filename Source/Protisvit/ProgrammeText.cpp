#include "Viewfinder.h"
namespace Film
{
FString Ink::Section(int index) const
{
    const char* sk[]={"Vstupné átrium","Most nad riekou","Zimná záhrada",
                      "Sochársky dvor","Archív svetla","Pod kupolou"};
    const char* en[]={"Entrance atrium","The river bridge","Winter garden",
                      "Sculpture court","Light archive","Under the dome"};
    const int i=FMath::Clamp(index,0,5);
    return Tr(sk[i],en[i]);
}
FString Ink::Chapter(int index) const
{
    if (index<2) return Tr("I    PO ZÁVEREČNEJ","I    AFTER HOURS");
    if (index<4) return Tr("II    DÁŽĎ NA SKLE","II    RAIN ON GLASS");
    return Tr("III    DLHÁ EXPOZÍCIA","III    LONG EXPOSURE");
}
FString Ink::Story(int index) const
{
    const char* sk[]={
        "Na záznamníku zostal odkaz od Zory. „Zajtra otvárame. Niekto pustil slnko pod kupolou o deň skôr. Vezmi svoj projektor a príď sám.“ O pol siedmej jej hlas zmĺkol.",
        "Vrátnica je prázdna. Po koľajniciach sa hýbu exponáty a na každom je vyrazené číslo z knihy zamestnancov. Prvé dve čísla patrili nočným strážnikom.",
        "Rieka stúpla po daždi až k spodnej hrane okien. Na skle sa zjavil Zorin rukopis. „Pod lampou má každý tieň. Nám už ostal iba na filme.“",
        "Reštaurátor zanechal pod plachtou súpis šiestich negatívov. Každý zachytil jednu minútu tej istej smeny. Posledný vyvolal tesne predtým, ako zmizol.",
        "Za stenou počuť starý prevíjací stôl. Pás beží späť. Zora zaznamenala postup, ako vrátiť svetlo do pôvodného obrazu. Každá zo šiestich minút má svoje miesto.",
        "Stroj nad kupolou napodobňuje pohyb slnka. Každú noc prehráva poslednú minútu Zorinej smeny. Otoč obe clony a zastav ho skôr, než sa znovu rozvidnie."
    };
    const char* en[]={
        "Zora left a message. “Opening night is tomorrow. Someone switched on the sun under the dome a day early. Bring your projector and come alone.” Her voice cut out at half past six.",
        "The guard desk is empty. The exhibits travel on their rails, each stamped with a number from the staff register. The first two belonged to the night watch.",
        "Rain has raised the river to the bottom of the windows. Zora wrote in the mist on the glass. “Everyone casts a shadow under a lamp. Ours only survive on film.”",
        "Under a sheet, the conservator left a list of six negatives. Each recorded one minute of the same shift. He developed the last print just before he disappeared.",
        "A film winder hums behind the wall. The reel is running backwards. Zora recorded a way to restore the missing light. All six minutes have to fall into place.",
        "The machine above the dome follows the sun. Every night it repeats the last minute of Zora’s shift. Turn both shutters and stop it before day breaks again."
    };
    const int i=FMath::Clamp(index,0,5);
    return Tr(sk[i],en[i]);
}
FString Ink::Caption(int index) const
{
    const char* sk[]={
        "18.25    Vrátnik zakladá nový list do knihy. V odraze sa za ním dvíha ruka.",
        "18.26    Strážnik drží dvere kolegovi. Oboch na skle vidieť dvakrát.",
        "18.27    Záhradníčka obracia listy k oknu. Kvapky padajú nahor.",
        "18.28    Sochár odpája kábel. Svetlo v kameni zostáva.",
        "18.29    Reštaurátor zakladá film do kazety. V ľavom rohu vidieť Zoru.",
        "18.30    Zora pozerá do objektívu. Za ňou stoja všetci piati."
    };
    const char* en[]={
        "18.25    The porter opens a new page in the book. A hand rises behind him in the reflection.",
        "18.26    The guard holds the door for a colleague. Both appear twice in the glass.",
        "18.27    The gardener turns the leaves to the window. Water drips upwards.",
        "18.28    The sculptor pulls a cable. The stone keeps glowing.",
        "18.29    The conservator loads a reel. Zora is just visible in the left corner.",
        "18.30    Zora looks into the lens. All five stand behind her."
    };
    const int i=FMath::Clamp(index,0,5);
    return Tr(sk[i],en[i]);
}
FString Ink::Pace(V6::Difficulty mode) const
{
    switch(mode)
    {
    case V6::Difficulty::Studio:return Tr("Reštaurovanie","Restoration");
    case V6::Difficulty::Inverted:return Tr("Inverzia","Inversion");
    default:return Tr("Nočná služba","Night shift");
    }
}
FString Ink::Label(EFilmAction action) const
{
    using A=EFilmAction;
    switch(action)
    {
    case A::Continue:return Tr("Pokračovať","Continue");
    case A::Start:return Tr("Nová hra","New game");
    case A::Resume:return Tr("Späť do hry","Resume");
    case A::Restart:return Tr("Od začiatku sály","Retry this room");
    case A::ReturnTitle:return Tr("Hlavné menu","Main menu");
    case A::Settings:return Tr("Nastavenia","Settings");
    case A::Input:return Tr("Ovládanie","Controls");
    case A::Staff:return Tr("Titulky","Credits");
    case A::Quit:return Tr("Ukončiť","Quit");
    case A::Archive:
    case A::Gallery:return Tr("Archív snímok","Contact sheet");
    case A::ViewMap:return Tr("Plán sály","Floor plan");
    case A::Guided:return Pace(V6::Difficulty::Studio);
    case A::Standard:return Pace(V6::Difficulty::Public);
    case A::Reverse:return Pace(V6::Difficulty::Inverted);
    case A::Approve:return Tr("Začať odznova","Start over");
    case A::Reject:return Tr("Zachovať pozíciu","Keep checkpoint");
    default:return Tr("Späť","Back");
    }
}
FString Ink::Choice(int id) const
{
    const char* sk[]={"Jazyk","Kvalita obrazu","Rozlíšenie scény","Režim obrazovky","Limit snímok",
        "Zvislá synchronizácia","Expozícia","Zorné pole","Celková hlasitosť","Hlasitosť prostredia",
        "Citlivosť myši","Obrátiť os Y","Zaostrenie","Pomoc s mierením","Obmedziť pohyb kamery",
        "Navigácia k cieľu","Veľkosť textu","Popisy zvukov","Zvýšený kontrast","Čas prechodu"};
    const char* en[]={"Language","Image quality","Render scale","Display mode","Frame limit",
        "Vertical sync","Exposure","Field of view","Master volume","Ambience",
        "Mouse sensitivity","Invert Y axis","Focus","Aim assist","Reduce camera motion",
        "Objective guidance","Text size","Sound captions","High contrast","Run timer"};
    return Tr(sk[id],en[id]);
}
FString Ink::Value(int id) const
{
    const auto& p=pref;
    const auto& s=p.controls;
    const int scale[]={60,73,85,100};
    const int cap[]={0,30,60,90,120};
    auto flag=[&](bool enabled){return enabled?Tr("Zapnuté","On"):Tr("Vypnuté","Off");};
    auto pct=[](int v){return FString::Printf(TEXT("%d %%"),v);};
    switch(id)
    {
    case 0:return Tr("Slovenčina","English");
    case 1:return p.quality==0?Tr("Nízka","Low"):p.quality==1?Tr("Stredná","Medium"):
                  p.quality==2?Tr("Vysoká","High"):Tr("Filmová","Cinematic");
    case 2:return pct(scale[p.resolution]);
    case 3:return p.fullscreen?Tr("Celá obrazovka","Borderless"):Tr("Okno","Windowed");
    case 4:return p.limiter?FString::Printf(TEXT("%d FPS"),cap[p.limiter]):Tr("Bez limitu","Uncapped");
    case 5:return flag(p.vSync);
    case 6:return FString::Printf(TEXT("%+.1f EV"),p.exposure*.22);
    case 7:return FString::Printf(TEXT("%d°"),p.fov);
    case 8:return pct(p.volume);
    case 9:return pct(p.ambience);
    case 10:return FString::FromInt(p.sensitivity);
    case 11:return flag(s.invert);
    case 12:return s.toggleFocus ? Tr("Prepnúť","Toggle") : Tr("Držať","Hold");
    case 13:return flag(s.steadyAim);
    case 14:return flag(s.reduceMotion);
    case 15:return flag(p.guide);
    case 16:return p.size==0?Tr("Menší","Small"):p.size==1?Tr("Bežný","Standard"):Tr("Väčší","Large");
    case 17:return flag(p.captions);
    case 18:return flag(p.contrast);
    default:return flag(p.timer);
    }
}
FString Ink::Prompt(V6::Cue cue) const
{
    using C=V6::Cue;
    switch(cue)
    {
    case C::Wake:return Tr("Vojdi do sály a sleduj pohyb exponátov.","Enter the room and watch the exhibits move.");
    case C::Reflection:return Tr("Postav sa do mosadzného kruhu na podlahe.","Stand in the brass circle on the floor.");
    case C::Anchor:return Tr("Nájdi značku podlahy pri aktívnom zrkadle.","Find the floor mark by the active mirror.");
    case C::Mirror:return Pad("RMB","LT")+Tr("   Zaostri na kríž uprostred zrkadla.","   Focus on the cross at the mirror’s centre.");
    case C::Adjust:
    case C::AdjustSecond:
    {
        const int mirror=play.focusedMirror();
        const int shift=mirror<0 ? 0 : int(play.site.mirrors[mirror].offset());
        const bool right=shift<0;
        const FString key=right?Pad("E","RB"):Pad("Q","LB");
        if (play.guide && shift)
            return key+Tr("   Otoč zrkadlo o ","   Turn the mirror by ")+FString::FromInt(FMath::Abs(shift))+
                (FMath::Abs(shift)==1?Tr(" krok."," stop."):Tr(" kroky."," stops."));
        return Pad("Q  E","LB  RB")+(cue==C::AdjustSecond ?
            Tr("   Natoč druhé zrkadlo na prijímač.","   Turn the second mirror towards the receiver."):
            Tr("   Otoč zrkadlo. Sleduj odrazený lúč.","   Rotate the mirror. Follow the reflected ray."));
    }
    case C::Shoot:return Pad("LMB","RT")+Tr("   Vyšli záblesk do zrkadla.","   Fire a pulse into the mirror.");
    case C::Shield:return Tr("Štít pohltí priamy zásah. Použi odraz.","The shield absorbs direct shots. Bank a pulse.");
    case C::Aim:return Pad("LMB","RT")+Tr("   Zasiahni svetlé jadro.","   Strike the bright core.");
    case C::Wind:return Pad("R","X")+Tr("   Vyvetraj komoru.","   Vent the chamber.");
    case C::Film:return Pad("RMB","LT")+Tr("   Priblíž sa a podrž záber na snímke.","   Move closer and keep the negative in focus.");
    case C::Steady:return Tr("Drž záber.","Hold the frame steady.");
    case C::Walk:return Tr("Priechod je voľný. Presuň sa k dverám.","Passage open. Move to the doors.");
    case C::Exit:return Pad("F","Y")+Tr("   Prejdi dverami.","   Use the passage.");
    case C::Jump:return Pad("SPACE","A")+Tr("   Preskoč vlnu.","   Jump over the shock wave.");
    case C::Cool:return Tr("Komora chladne. Kry sa.","Chamber cooling. Take cover.");
    case C::Expose:return Tr("Zasiahni jadrá pohyblivých exponátov.","Hit the cores of the moving exhibits.");
    default:return Tr("Preskúmaj sálu.","Survey the room.");
    }
}
}
