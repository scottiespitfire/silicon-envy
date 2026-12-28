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
            {TEXT("Tape"),TEXT("Barrier tape"),EKeys::B}
        };
        static_assert(UE_ARRAY_COUNT(Rows)==FWorkshopBindings::Count);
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
            EKeys::SpaceBar,EKeys::Enter,EKeys::BackSpace,EKeys::Home,EKeys::End
        };
        return Keys;
    }
    FString KeyCaption(const FKey& Key)
    {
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
    for (int32 I=0;I<Count;++I) Values[I]=BindingRow(I).Initial;
}
const FKey& FWorkshopBindings::Key(const FKey& Default) const
{
    for (int32 I=0;I<BenchStart;++I) if (BindingRow(I).Initial==Default) return Values[I];
    // Preserve user-bound movement and actions. Insert, Delete and Backslash are
    // outside the assignable list and never trigger UE view-mode commands.
    if(Default==EKeys::N || Default==EKeys::Q || Default==EKeys::V)
        for(int32 I=0;I<BenchStart;++I)
            if(Values[I]==Default) return Default==EKeys::N ? EKeys::Insert : Default==EKeys::Q ? EKeys::Delete : EKeys::Backslash;
    return Default;
}
const FKey& FWorkshopBindings::Bench(const FKey& Default) const
{
    for (int32 I=BenchStart;I<Count;++I) if (BindingRow(I).Initial==Default) return Values[I];
    return Default;
}
FString FWorkshopBindings::Label(const FKey& Default) const { return KeyCaption(Key(Default)); }
FString FWorkshopBindings::BenchLabel(const FKey& Default) const { return KeyCaption(Bench(Default)); }
FString FWorkshopBindings::Display(int32 Index) const { return KeyCaption(Values[Index]); }
const TCHAR* FWorkshopBindings::Action(int32 Index) const { return BindingRow(Index).Caption; }

FString FWorkshopBindings::Problem(int32 Index,const FKey& Proposed) const
{
    if (!AssignableKeys().Contains(Proposed)) return TEXT("Choose a supported keyboard key.");
    const bool AtBench=Index>=BenchStart;
    const bool Arrow=Proposed==EKeys::Right || Proposed==EKeys::Left || Proposed==EKeys::Up || Proposed==EKeys::Down;
    if (AtBench && (Arrow || Proposed==EKeys::One || Proposed==EKeys::Two || Proposed==EKeys::Three))
        return TEXT("The bench uses arrows to rotate and 1 to 3 for layouts.");
    if (!AtBench && BindingRow(Index).Initial==EKeys::B &&
        (Arrow || Proposed==EKeys::Enter || Proposed==EKeys::F || Proposed==EKeys::R || Proposed==EKeys::Z || Proposed==EKeys::T ||
         Proposed==EKeys::W || Proposed==EKeys::A || Proposed==EKeys::S || Proposed==EKeys::D))
        return TEXT("That key adjusts the room while decorating. Choose another key.");
    for (int32 I=AtBench ? BenchStart : 0;I<(AtBench ? Count : BenchStart);++I)
        if (I!=Index && Values[I]==Proposed)
            return KeyCaption(Proposed)+TEXT(" is assigned to ")+Action(I)+TEXT(". Choose another key.");
    return {};
}

void FWorkshopBindings::Load()
{
    Defaults();
    if (!GConfig) return;
    // Load the complete set before checking collisions so swaps survive restart.
    for (int32 I=0;I<Count;++I)
    {
        FString Saved;
        if (GConfig->GetString(BindingSection,BindingRow(I).Id,Saved,GGameUserSettingsIni))
            Values[I]=FKey(FName(*Saved));
        else if (I>=Count-4 && !Problem(I,Values[I]).IsEmpty())
        {
            // Adding a new service action must not discard an older custom key map.
            for(const auto& Candidate : AssignableKeys())
                if(Problem(I,Candidate).IsEmpty()) { Values[I]=Candidate; break; }
        }
    }
    for (int32 I=0;I<Count;++I)
        if (!Problem(I,Values[I]).IsEmpty()) { Defaults(); return; }
}

void FWorkshopBindings::Save() const
{
    if (!GConfig) return;
    for (int32 I=0;I<Count;++I)
        GConfig->SetString(BindingSection,BindingRow(I).Id,*Values[I].ToString(),GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}
void FWorkshopBindings::Cancel()
{
    bCapture=bReset=false;
    Notice=TEXT("Cancelled. Your keys are unchanged.");
}
void FWorkshopBindings::Restore()
{
    Defaults();
    Save();
    bReset=false;
    Notice=TEXT("Default walking and workbench keys restored.");
}
void FWorkshopBindings::Capture(APlayerController* Player)
{
    if (Player->IsInputKeyDown(EKeys::LeftControl) || Player->IsInputKeyDown(EKeys::RightControl) ||
        Player->IsInputKeyDown(EKeys::LeftAlt) || Player->IsInputKeyDown(EKeys::RightAlt))
    {
        Notice=TEXT("Choose a single key without Ctrl or Alt.");
        return;
    }
    if (Player->WasInputKeyJustPressed(EKeys::Tab) || Player->WasInputKeyJustPressed(EKeys::Delete))
    {
        Notice=TEXT("Tab and Delete are reserved for the Controls page.");
        return;
    }
    for (const FKey& Candidate : AssignableKeys())
    {
        if (!Player->WasInputKeyJustPressed(Candidate)) continue;
        Notice=Problem(Selected,Candidate);
        if (!Notice.IsEmpty()) return;
        Values[Selected]=Candidate;
        bCapture=false;
        Save();
        const bool SharedHint=(Selected<7) && (
            Candidate==EKeys::One || Candidate==EKeys::Two || Candidate==EKeys::Three ||
            Candidate==EKeys::Four || Candidate==EKeys::Five || Candidate==EKeys::Six);
        Notice=SharedHint
            ? FString(Action(Selected))+TEXT("   /   ")+Display(Selected)+TEXT("   /   Also used by TV")
            : FString(Action(Selected))+TEXT("   /   ")+Display(Selected)+TEXT("   /   Saved for all companies");
        return;
    }
    if (Player->WasInputKeyJustPressed(EKeys::AnyKey))
        Notice=TEXT("Use a letter, digit, arrow, Shift, Enter, Space, Backspace, Home or End.");
}
}
