#include "WorkshopBindings.h"

#include "GameFramework/PlayerController.h"
#include "Misc/ConfigCacheIni.h"

namespace Vectra
{
namespace
{
    constexpr const TCHAR* BindingSection=TEXT("Workshop.Bindings");
    struct FBindingRow { const TCHAR* Id; const TCHAR* Caption; FKey Initial; };
    const FBindingRow& BindingRow(int32 Index)
    {
        // Keep stable config IDs independent of labels and row order.
        static const FBindingRow Rows[]={
            {TEXT("Forward"),TEXT("Forward"),EKeys::W},
            {TEXT("Left"),TEXT("Move left"),EKeys::A},
            {TEXT("Back"),TEXT("Backward"),EKeys::S},
            {TEXT("Right"),TEXT("Move right"),EKeys::D},
            {TEXT("Quick"),TEXT("Move faster"),EKeys::LeftShift},
            {TEXT("LookUp"),TEXT("Look up"),EKeys::Up},
            {TEXT("LookLeft"),TEXT("Look left"),EKeys::Left},
            {TEXT("LookDown"),TEXT("Look down"),EKeys::Down},
            {TEXT("LookRight"),TEXT("Look right"),EKeys::Right},

            {TEXT("Interact"),TEXT("Interact / unpack"),EKeys::E},
            {TEXT("Hints"),TEXT("Show controls"),EKeys::H},
            {TEXT("Build"),TEXT("Decorate / build"),EKeys::B},
            {TEXT("Revisit"),TEXT("Revisit card / TV"),EKeys::R},
            {TEXT("Secondary"),TEXT("Shoot / smoke"),EKeys::SpaceBar},

            {TEXT("Tool"),TEXT("Align / fit / use tool"),EKeys::Enter},
            {TEXT("Cancel"),TEXT("Cancel placement"),EKeys::BackSpace},
            {TEXT("Guide"),TEXT("Field guide"),EKeys::H},
            {TEXT("Undo"),TEXT("Undo / disconnect"),EKeys::U},
            {TEXT("FastFit"),TEXT("Quick fit"),EKeys::F},
            {TEXT("Layers"),TEXT("Show layers"),EKeys::E},
            {TEXT("Run"),TEXT("Run benchmark"),EKeys::SpaceBar},
            {TEXT("Pin"),TEXT("Pin result"),EKeys::M},
            {TEXT("Results"),TEXT("View results"),EKeys::T},
            {TEXT("ResetView"),TEXT("Reset view"),EKeys::R},
            {TEXT("Rework"),TEXT("Rework joints"),EKeys::J},
            {TEXT("Swab"),TEXT("Clean die"),EKeys::C},
            {TEXT("Peel"),TEXT("Peel film"),EKeys::P},
            {TEXT("Tape"),TEXT("Barrier tape"),EKeys::B},
            {TEXT("WorldQ"),TEXT("Phone"),EKeys::Q},
            {TEXT("WorldLeftMouseButton"),TEXT("Primary / drag"),EKeys::LeftMouseButton},
            {TEXT("WorldRightMouseButton"),TEXT("Secondary / zoom"),EKeys::RightMouseButton},
            {TEXT("WorldMiddleMouseButton"),TEXT("Reset bench view"),EKeys::MiddleMouseButton},
            {TEXT("WorldMouseScrollUp"),TEXT("Wheel up / turn right"),EKeys::MouseScrollUp},
            {TEXT("WorldMouseScrollDown"),TEXT("Wheel down / turn left"),EKeys::MouseScrollDown},
            {TEXT("WorldN"),TEXT("Local board"),EKeys::N},
            {TEXT("WorldV"),TEXT("Peek"),EKeys::V},
            {TEXT("WorldF7"),TEXT("Photo album"),EKeys::F7},
            {TEXT("WorldF8"),TEXT("Camera"),EKeys::F8},
            {TEXT("WorldX"),TEXT("Quick menu"),EKeys::X},
            {TEXT("WorldF"),TEXT("Toss felt ball"),EKeys::F},
            {TEXT("BuildQ"),TEXT("Rotate left"),EKeys::Q},
            {TEXT("BuildE"),TEXT("Rotate right"),EKeys::E},
            {TEXT("BuildZ"),TEXT("Undo preview"),EKeys::Z},
            {TEXT("BuildEnter"),TEXT("Stage / apply"),EKeys::Enter},
            {TEXT("BuildR"),TEXT("Reset"),EKeys::R},
            {TEXT("BuildG"),TEXT("Grid"),EKeys::G},
            {TEXT("BuildM"),TEXT("Room / move"),EKeys::M},
            {TEXT("BuildC"),TEXT("Sofa / printer corner"),EKeys::C},
            {TEXT("BuildN"),TEXT("Plants"),EKeys::N},
            {TEXT("BuildK"),TEXT("Tools"),EKeys::K},
            {TEXT("BuildL"),TEXT("Layouts"),EKeys::L},
            {TEXT("BuildP"),TEXT("Printer"),EKeys::P},
            {TEXT("BuildV"),TEXT("Cabinet"),EKeys::V},
            {TEXT("BuildX"),TEXT("Swap"),EKeys::X},
            {TEXT("BuildLeft"),TEXT("Nudge left"),EKeys::Left},
            {TEXT("BuildRight"),TEXT("Nudge right"),EKeys::Right},
            {TEXT("BuildUp"),TEXT("Nudge up"),EKeys::Up},
            {TEXT("BuildDown"),TEXT("Nudge down"),EKeys::Down},
            {TEXT("MonitorD"),TEXT("Instruments"),EKeys::D},
            {TEXT("MonitorH"),TEXT("History"),EKeys::H},
            {TEXT("MonitorB"),TEXT("Workbench"),EKeys::B},
            {TEXT("MonitorI"),TEXT("Inspect silicon"),EKeys::I},
            {TEXT("MonitorL"),TEXT("Help"),EKeys::L},
            {TEXT("MonitorR"),TEXT("Stock settings"),EKeys::R},
            {TEXT("MonitorV"),TEXT("Best profile"),EKeys::V},
            {TEXT("MonitorC"),TEXT("Channel"),EKeys::C},
            {TEXT("MonitorF"),TEXT("Jump to fault"),EKeys::F},
            {TEXT("MonitorP"),TEXT("Play trace"),EKeys::P},
            {TEXT("PhotoEnter"),TEXT("Take photo"),EKeys::Enter},
            {TEXT("PhotoG"),TEXT("Grid / guides"),EKeys::G},
            {TEXT("PhotoF"),TEXT("Hang on wall"),EKeys::F},
            {TEXT("PhotoP"),TEXT("Fridge"),EKeys::P},
            {TEXT("PhotoF6"),TEXT("Export photo"),EKeys::F6},
            {TEXT("PhotoDelete"),TEXT("Remove photo"),EKeys::Delete},
            {TEXT("PhotoEquals"),TEXT("Exposure up"),EKeys::Equals},
            {TEXT("PhotoHyphen"),TEXT("Exposure down"),EKeys::Hyphen},
            {TEXT("PhotoLeft"),TEXT("Focus / previous"),EKeys::Left},
            {TEXT("PhotoRight"),TEXT("Focus / next"),EKeys::Right},
            {TEXT("DesktopW"),TEXT("Workshop"),EKeys::W},
            {TEXT("DesktopA"),TEXT("After Hours"),EKeys::A},
            {TEXT("DesktopF"),TEXT("Foundry"),EKeys::F},
            {TEXT("DesktopR"),TEXT("Service"),EKeys::R},
            {TEXT("DesktopY"),TEXT("Company"),EKeys::Y},
            {TEXT("DesktopG"),TEXT("Pantry"),EKeys::G},
            {TEXT("DesktopS"),TEXT("Second Spin"),EKeys::S},
            {TEXT("DesktopP"),TEXT("Roadmap"),EKeys::P},
            {TEXT("DesktopI"),TEXT("Studio"),EKeys::I},
            {TEXT("DesktopHome"),TEXT("Desktop"),EKeys::Home},
            {TEXT("ArcadeW"),TEXT("Move up"),EKeys::W},
            {TEXT("ArcadeA"),TEXT("Move left"),EKeys::A},
            {TEXT("ArcadeS"),TEXT("Move down"),EKeys::S},
            {TEXT("ArcadeD"),TEXT("Move right"),EKeys::D},
            {TEXT("ArcadeSpaceBar"),TEXT("Action / play"),EKeys::SpaceBar},
            {TEXT("ArcadeR"),TEXT("Restart round"),EKeys::R},
            {TEXT("ArcadeP"),TEXT("Pause / resume"),EKeys::P},
            {TEXT("ArcadeB"),TEXT("Back to shelf"),EKeys::B},
            {TEXT("ArcadeH"),TEXT("Hobbies"),EKeys::H},
            {TEXT("ArcadeT"),TEXT("Next shelf"),EKeys::T},
            {TEXT("AppA"),TEXT("Add parts"),EKeys::A},
            {TEXT("AppB"),TEXT("Checkout / setup"),EKeys::B},
            {TEXT("AppF"),TEXT("Blueprint"),EKeys::F},
            {TEXT("AppP"),TEXT("Print / view photo"),EKeys::P},
            {TEXT("AppS"),TEXT("Book pickup"),EKeys::S},
            {TEXT("AppT"),TEXT("Wait for reply"),EKeys::T},
            {TEXT("AppH"),TEXT("Buyer history"),EKeys::H},
            {TEXT("AppR"),TEXT("Research"),EKeys::R},
            {TEXT("AppL"),TEXT("Cash flow"),EKeys::L},
            {TEXT("AppBackSpace"),TEXT("Remove part"),EKeys::BackSpace},
            {TEXT("PhoneW"),TEXT("Move up"),EKeys::W},
            {TEXT("PhoneA"),TEXT("Move left"),EKeys::A},
            {TEXT("PhoneS"),TEXT("Move down"),EKeys::S},
            {TEXT("PhoneD"),TEXT("Move right"),EKeys::D},
            {TEXT("PhoneC"),TEXT("Call archive"),EKeys::C},
            {TEXT("PhoneT"),TEXT("Toggle guidance"),EKeys::T},
            {TEXT("PhoneR"),TEXT("Choose rent"),EKeys::R},
            {TEXT("PhoneU"),TEXT("Utilities / setup"),EKeys::U},
            {TEXT("PhoneEnter"),TEXT("Activate / play"),EKeys::Enter},
            {TEXT("PhoneBackSpace"),TEXT("Phone home"),EKeys::BackSpace}
        };
        static_assert(UE_ARRAY_COUNT(Rows)==FWorkshopBindings::Total);
        return Rows[Index];
    }

    const TArray<FKey>& AssignableKeys()
    {
        static const TArray<FKey> Keys={
            EKeys::A,EKeys::B,EKeys::C,EKeys::D,EKeys::E,EKeys::F,EKeys::G,EKeys::H,EKeys::I,
            EKeys::J,EKeys::K,EKeys::L,EKeys::M,EKeys::N,EKeys::O,EKeys::P,EKeys::Q,EKeys::R,
            EKeys::S,EKeys::T,EKeys::U,EKeys::V,EKeys::W,EKeys::X,EKeys::Y,EKeys::Z,
            EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,
            EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,
            EKeys::Up,EKeys::Left,EKeys::Down,EKeys::Right,EKeys::LeftShift,EKeys::RightShift,
            EKeys::SpaceBar,EKeys::Enter,EKeys::BackSpace,EKeys::Home,EKeys::End,
            EKeys::LeftMouseButton,EKeys::RightMouseButton,EKeys::MiddleMouseButton,
            EKeys::ThumbMouseButton,EKeys::ThumbMouseButton2,EKeys::MouseScrollUp,EKeys::MouseScrollDown,
            EKeys::PageUp,EKeys::PageDown,EKeys::Delete,EKeys::Backslash,EKeys::Hyphen,EKeys::Equals,
            EKeys::Semicolon,EKeys::Comma,EKeys::Period,EKeys::Slash,EKeys::LeftBracket,EKeys::RightBracket,
            EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,
            EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine,
            EKeys::Add,EKeys::Subtract,EKeys::Multiply,EKeys::Divide,EKeys::Decimal,EKeys::Apostrophe,
            EKeys::F6,EKeys::F7,EKeys::F8,EKeys::Insert
        };
        return Keys;
    }
    FString KeyCaption(const FKey& Key)
    {
        if(Key==EKeys::LeftMouseButton) return TEXT("LMB");
        if(Key==EKeys::RightMouseButton) return TEXT("RMB");
        if(Key==EKeys::MiddleMouseButton) return TEXT("MMB");
        if(Key==EKeys::ThumbMouseButton) return TEXT("Mouse 4");
        if(Key==EKeys::ThumbMouseButton2) return TEXT("Mouse 5");
        if(Key==EKeys::MouseScrollUp) return TEXT("Wheel up");
        if(Key==EKeys::MouseScrollDown) return TEXT("Wheel down");
        if (Key==EKeys::SpaceBar) return TEXT("Space");
        if (Key==EKeys::LeftShift) return TEXT("L Shift");
        if (Key==EKeys::RightShift) return TEXT("R Shift");
        if (Key==EKeys::BackSpace) return TEXT("Backspace");
        if (Key==EKeys::Up) return TEXT("Up");
        if (Key==EKeys::Down) return TEXT("Down");
        if (Key==EKeys::Left) return TEXT("Left");
        if (Key==EKeys::Right) return TEXT("Right");
        return Key.GetDisplayName(false).ToString();
    }
}

FWorkshopBindings::FWorkshopBindings() { Defaults(); }

void FWorkshopBindings::Defaults()
{
    for (int32 I=0;I<Total;++I) Values[I]=BindingRow(I).Initial;
    bToggleSprint=bToggleZoom=bToggleTools=bInvertX=bInvertY=bKeyboardMouse=false;
}
const FKey& FWorkshopBindings::Resolve(const FKey& K,int32 Start,int32 End) const
{
    for(int32 I=Start;I<End;++I) if(BindingRow(I).Initial==K) return Values[I];
    if(Start!=29 && K.IsMouseButton()) return Pointer(K);
    if(Start!=29 && (K==EKeys::MouseScrollUp || K==EKeys::MouseScrollDown)) return Pointer(K);
    return K;
}
const FKey& FWorkshopBindings::Key(const FKey& K) const
{
    for(int32 I=0;I<BenchStart;++I) if(BindingRow(I).Initial==K) return Values[I];
    return Resolve(K,28,40);
}
const FKey& FWorkshopBindings::Bench(const FKey& K) const {return Resolve(K,BenchStart,Count);}
FString FWorkshopBindings::PointerLabel() const
{
    return Values[32]==EKeys::MouseScrollUp && Values[33]==EKeys::MouseScrollDown ?
        FString(TEXT("Wheel")) : Display(32)+TEXT("/")+Display(33);
}
FString FWorkshopBindings::BuildLabel(const FKey& K) const { return KeyCaption(Build(K)); }
FString FWorkshopBindings::MonitorLabel(const FKey& K) const { return KeyCaption(Monitor(K)); }
FString FWorkshopBindings::PhotoLabel(const FKey& K) const { return KeyCaption(Photo(K)); }
FString FWorkshopBindings::DeskLabel(const FKey& K) const { return KeyCaption(Desk(K)); }
FString FWorkshopBindings::ArcadeLabel(const FKey& K) const {return KeyCaption(ArcadeKey(K));}
FString FWorkshopBindings::AppLabel(const FKey& K) const {return KeyCaption(AppKey(K));}
FString FWorkshopBindings::PhoneLabel(const FKey& K) const {return KeyCaption(PhoneKey(K));}

// Only substitute command tokens in the cartridge instructions, never user text.
FString FWorkshopBindings::ArcadeHint(const TCHAR* Hint) const
{
    FString Result;
    const FString In(Hint);
    for(int32 I=0;I<In.Len();)
    {
        if(!FChar::IsAlpha(In[I])) { Result.AppendChar(In[I++]); continue; }
        const int32 Start=I;
        while(I<In.Len() && FChar::IsAlpha(In[I])) ++I;
        const FString Word=In.Mid(Start,I-Start);
        if(Word==TEXT("WASD")) Result+=Display(88)+TEXT("/")+Display(89)+TEXT("/")+Display(90)+TEXT("/")+Display(91);
        else if(Word==TEXT("Space")) Result+=Display(92);
        else if(Word.Len()==1 && FString(TEXT("WASDRPBHT")).Contains(Word,ESearchCase::CaseSensitive))
            Result+=ArcadeLabel(FKey(FName(*Word)));
        else Result+=Word;
    }
    return Result;
}
bool FWorkshopBindings::RelayReserved(const FKey& K)
{
    return K==EKeys::D || K==EKeys::H || K==EKeys::B || K==EKeys::I || K==EKeys::L ||
        K==EKeys::R || K==EKeys::V || K==EKeys::One || K==EKeys::Two || K==EKeys::Three ||
        K==EKeys::Four || K==EKeys::LeftShift || K==EKeys::RightShift || K==EKeys::Tab ||
        K==EKeys::Left || K==EKeys::Right || K==EKeys::Up || K==EKeys::Down;
}

FKey FWorkshopBindings::Relay(const FKey& Default) const
{
    const FKey Bound=Bench(Default);
    bool Conflict=false;
    for(int32 I=58;I<65;++I) Conflict|=Values[I]==Bound;
    if (!RelayReserved(Bound) && !Conflict) return Bound;
    // A legacy assignment is still valid on the mat. Preserve all preferences
    // and resolve just this conflicting action in the monitor context.
    const FKey Other=Default==EKeys::SpaceBar ? EKeys::M : EKeys::SpaceBar;
    return Bench(Other)==Default ? Other : Default;
}
FString FWorkshopBindings::RelayLabel(const FKey& Default) const { return KeyCaption(Relay(Default)); }
FString FWorkshopBindings::Label(const FKey& Default) const { return KeyCaption(Key(Default)); }
FString FWorkshopBindings::BenchLabel(const FKey& Default) const { return KeyCaption(Bench(Default)); }
FString FWorkshopBindings::Display(int32 Index) const { return KeyCaption(Values[Index]); }
const TCHAR* FWorkshopBindings::Action(int32 Index) const { return BindingRow(Index).Caption; }

FString FWorkshopBindings::Problem(int32 Index,const FKey& Proposed) const
{
    if(!AssignableKeys().Contains(Proposed)) return TEXT("Choose a key, wheel direction or mouse button.");
    const bool AtBench=Index>=BenchStart && Index<Count;
    const bool PointerKey=Index>=29 && Index<34;
    const bool Arrow=Proposed==EKeys::Right || Proposed==EKeys::Left || Proposed==EKeys::Up || Proposed==EKeys::Down;
    const bool Scroll=Proposed==EKeys::MouseScrollUp || Proposed==EKeys::MouseScrollDown;
    const bool Digit=Proposed==EKeys::One || Proposed==EKeys::Two || Proposed==EKeys::Three;
    const bool World=Index<BenchStart || Index==28 || (Index>=34 && Index<40);
    // Paint and trim still read physical keys while Build is open, even when
    // the player remaps the walking actions that use these defaults.
    if(Index<BenchStart && BindingRow(Index).Initial==EKeys::B &&
       (Proposed==EKeys::F || Proposed==EKeys::T || Proposed==EKeys::Enter || Arrow))
        return TEXT("That key adjusts the room while decorating. Choose another key.");
    if(Proposed==EKeys::Insert && !(World && Index==34)) return TEXT("Insert advances fields and tabs.");
    if(Scroll && (Index==9 || Index<9 || Index==29 || Index==30 || Index==14 || Index==18))
        return TEXT("Use a button you can hold for this action.");
    if(AtBench && (Arrow || Digit)) return TEXT("Bench rotation and layouts use arrows and 1 to 3.");
    if(Index>=40 && Index<58 && (Proposed==EKeys::LeftShift || Proposed==EKeys::RightShift ||
        Proposed==EKeys::W || Proposed==EKeys::A || Proposed==EKeys::S || Proposed==EKeys::D ||
        Proposed==EKeys::T || Proposed==EKeys::F))
        return TEXT("That key already adjusts a placement.");
    if(Index>=58 && Index<68 && (Arrow || Digit || Proposed==EKeys::Four || Proposed==EKeys::Enter ||
        Proposed==EKeys::LeftShift || Proposed==EKeys::RightShift)) return TEXT("Reserved for instrument controls.");
    if(((Index>=68 && Index<78) || Index==36 || Index==37) && (Proposed==EKeys::Home || Proposed==EKeys::Up || Proposed==EKeys::Down || Digit ||
        Proposed==EKeys::Four || Proposed==EKeys::Five)) return TEXT("Reserved for lens and target controls.");
    if(Index>=78 && Index<88 && (Arrow || Digit || Proposed==EKeys::Four || Proposed==EKeys::Five ||
        Proposed==EKeys::Six || Proposed==EKeys::Seven || Proposed==EKeys::Enter))
        return TEXT("Reserved for desktop navigation.");
    if(PointerKey && !Proposed.IsMouseButton() && !Scroll &&
        Proposed!=EKeys::Semicolon && Proposed!=EKeys::Apostrophe && Proposed!=EKeys::Backslash &&
        Proposed!=EKeys::Comma && Proposed!=EKeys::Period && Proposed!=EKeys::Slash &&
        Proposed!=EKeys::Multiply && Proposed!=EKeys::Divide && Proposed!=EKeys::Decimal)
        return TEXT("Use mouse buttons, punctuation or numpad operators for the shared pointer.");
    if(Proposed==EKeys::F6 && Index!=72) return TEXT("F6 controls the keyboard pointer.");
    if(Index>=88 && (Arrow || Digit || Proposed==EKeys::Four || Proposed==EKeys::Five ||
        Proposed==EKeys::Six || Proposed==EKeys::Seven || Proposed==EKeys::Eight ||
        Proposed==EKeys::Nine || Proposed==EKeys::Zero || Proposed==EKeys::Home ||
        Proposed==EKeys::LeftShift || Proposed==EKeys::RightShift ||
        Proposed.GetFName().ToString().StartsWith(TEXT("NumPad")) ||
        (Index<108 && Proposed==EKeys::Enter) || (Index<98 && Proposed==EKeys::BackSpace) ||
        (Index<98 && Scroll))) return TEXT("This key is needed by the current app or game.");
    if(Index>=108 && Values[28]==Proposed) return TEXT("This key already opens or closes the phone.");
    if((Index==38 || Index==34 || Index==35) && (Proposed==EKeys::Enter || Arrow || Digit || Proposed==EKeys::Four))
        return TEXT("This key navigates the overlay.");
    if(Index==28 && (Digit || Proposed==EKeys::Enter || Proposed==EKeys::BackSpace ||
        Proposed==EKeys::A || Proposed==EKeys::D || Proposed==EKeys::W || Proposed==EKeys::S ||
        Proposed==EKeys::C || Proposed==EKeys::U || (Proposed.GetFName().ToString().StartsWith(TEXT("NumPad"))) ||
        Proposed==EKeys::Four || Proposed==EKeys::Five || Proposed==EKeys::Six || Proposed==EKeys::Seven ||
        Proposed==EKeys::Eight || Proposed==EKeys::Nine || Proposed==EKeys::Zero || Arrow)) return TEXT("Already used inside the phone.");
    auto Group=[](int32 I){return I<14 ? 0 : I<28 ? 1 : I<40 ? 0 : I<58 ? 2 : I<68 ? 3 : I<78 ? 4 : I<88 ? 5 : I<98 ? 6 : I<108 ? 7 : 8;};
    for(int32 I=0;I<Total;++I)
    {
        if(I==Index || Values[I]!=Proposed) continue;
        if((Index==28 && I>=108) || PointerKey || (I>=29 && I<34) || Group(I)==Group(Index) ||
            ((I==20 || I==21) && Group(Index)==3) || ((Index==20 || Index==21) && Group(I)==3) ||
            ((I==36 || I==37 || I<5) && Group(Index)==4) ||
            ((Index==36 || Index==37 || Index<5) && Group(I)==4))
            return KeyCaption(Proposed)+TEXT(" is assigned to ")+Action(I)+TEXT(".");
    }
    return {};
}

void FWorkshopBindings::Load()
{
    Defaults();
    if(!GConfig) return;
    bool Stored[Total]{};
    for(int32 I=0;I<Total;++I)
    {
        FString Raw;
        if(GConfig->GetString(BindingSection,BindingRow(I).Id,Raw,GGameUserSettingsIni))
        {
            Values[I]=FKey(FName(*Raw));
            Stored[I]=true;
        }
    }
    // Resolve new rows first so a legacy map or a single damaged row never resets the profile.
    for(int32 Pass=0;Pass<2;++Pass)
        for(int32 I=Total-1;I>=0;--I)
        {
            if(Stored[I]!=bool(Pass) || Problem(I,Values[I]).IsEmpty()) continue;
            FKey Preferred=BindingRow(I).Initial;
            if(I==28) Preferred=EKeys::Delete;
            if(I==34) Preferred=EKeys::Insert;
            if(I==35) Preferred=EKeys::Backslash;
            if(Problem(I,Preferred).IsEmpty()) Values[I]=Preferred;
            else for(const auto& Candidate:AssignableKeys())
                if(Problem(I,Candidate).IsEmpty()) { Values[I]=Candidate; break; }
        }
    GConfig->GetBool(BindingSection,TEXT("bToggleSprint"),bToggleSprint,GGameUserSettingsIni);
    GConfig->GetBool(BindingSection,TEXT("bToggleZoom"),bToggleZoom,GGameUserSettingsIni);
    GConfig->GetBool(BindingSection,TEXT("bToggleTools"),bToggleTools,GGameUserSettingsIni);
    GConfig->GetBool(BindingSection,TEXT("bInvertX"),bInvertX,GGameUserSettingsIni);
    GConfig->GetBool(BindingSection,TEXT("bInvertY"),bInvertY,GGameUserSettingsIni);
    GConfig->GetBool(BindingSection,TEXT("bKeyboardMouse"),bKeyboardMouse,GGameUserSettingsIni);
}
void FWorkshopBindings::Save() const
{
    if(!GConfig) return;
    for(int32 I=0;I<Total;++I)
        GConfig->SetString(BindingSection,BindingRow(I).Id,*Values[I].ToString(),GGameUserSettingsIni);
    GConfig->SetBool(BindingSection,TEXT("bToggleSprint"),bToggleSprint,GGameUserSettingsIni);
    GConfig->SetBool(BindingSection,TEXT("bToggleZoom"),bToggleZoom,GGameUserSettingsIni);
    GConfig->SetBool(BindingSection,TEXT("bToggleTools"),bToggleTools,GGameUserSettingsIni);
    GConfig->SetBool(BindingSection,TEXT("bInvertX"),bInvertX,GGameUserSettingsIni);
    GConfig->SetBool(BindingSection,TEXT("bInvertY"),bInvertY,GGameUserSettingsIni);
    GConfig->SetBool(BindingSection,TEXT("bKeyboardMouse"),bKeyboardMouse,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}
void FWorkshopBindings::Cancel()
{
    bCapture=bReset=false;
    Notice=TEXT("Cancelled. Your controls are unchanged.");
}
void FWorkshopBindings::ClearSelected()
{
    const auto& Initial=BindingRow(Selected).Initial;
    if((Selected==29 || Selected==30) && Values[59-Selected]==Initial &&
        Values[Selected]==BindingRow(59-Selected).Initial)
    {
        Swap(Values[29],Values[30]);
        Save();
        Notice=TEXT("Default mouse buttons restored.");
        return;
    }
    Notice=Problem(Selected,Initial);
    if(!Notice.IsEmpty()) return;
    Values[Selected]=Initial;
    Save();
    Notice=FString(Action(Selected))+TEXT(" restored");
}
void FWorkshopBindings::Restore()
{
    Defaults();
    Save();
    bCapture=bReset=false;
    Notice=TEXT("Default controls restored.");
}
void FWorkshopBindings::Capture(APlayerController* Player)
{
    if(Player->IsInputKeyDown(EKeys::LeftControl) || Player->IsInputKeyDown(EKeys::RightControl) ||
       Player->IsInputKeyDown(EKeys::LeftAlt) || Player->IsInputKeyDown(EKeys::RightAlt))
    { Notice=TEXT("Choose one key without Ctrl or Alt."); return; }
    for(const FKey& K:AssignableKeys())
    {
        if(!Player->WasInputKeyJustPressed(K)) continue;
        if((Selected==20 || Selected==21) && RelayReserved(K))
        { Notice=TEXT("Relay already uses that key. Choose another for Run or Pin."); return; }
        // Let left-handed players swap buttons without temporarily unbinding the pointer.
        if((Selected==29 || Selected==30) && K==Values[59-Selected])
        {
            Swap(Values[29],Values[30]);
            bCapture=false;
            Save();
            Notice=TEXT("Primary and secondary buttons swapped.");
            return;
        }
        Notice=Problem(Selected,K);
        if(!Notice.IsEmpty()) return;
        Values[Selected]=K;
        bCapture=false;
        Save();
        Notice=FString(Action(Selected))+TEXT("   /   ")+Display(Selected)+TEXT("   /   Saved for all companies");
        return;
    }
    if(Player->WasInputKeyJustPressed(EKeys::AnyKey)) Notice=TEXT("Reserved shortcut. Try another key or mouse button.");
}
}
