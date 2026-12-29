#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class APlayerController;
#if WITH_DEV_AUTOMATION_TESTS
class FUE54Controls;
#endif

namespace Vectra
{
    // Default keys are action identifiers at the existing input sites.
    // Only resolve inside the relevant context. Menus and text fields use raw input.
    struct FWorkshopBindings
    {
        static constexpr int32 Apartment=9, BenchStart=14, Count=28, Total=118;
        FWorkshopBindings();
        void Load();
        const FKey& Key(const FKey& Default) const;
        const FKey& Bench(const FKey& Default) const;
        FString Label(const FKey& Default) const;
        static bool RelayReserved(const FKey& Candidate);
        FKey Relay(const FKey& Default) const;
        FString RelayLabel(const FKey& Default) const;
        FString BenchLabel(const FKey& Default) const;
        FString Display(int32 Index) const;
        const TCHAR* Action(int32 Index) const;

        // Physical bindings live here. Raw text and recovery keys never translate.
        int32 Selected=0, Page=0;
        bool bToggleSprint=false, bToggleZoom=false, bToggleTools=false;
        bool bInvertX=false, bInvertY=false, bKeyboardMouse=false;
        void Save() const;
        void ClearSelected();
        const FKey& Resolve(const FKey& Default,int32 Start,int32 End) const;
        const FKey& Pointer(const FKey& K) const { return Resolve(K,29,34); }
        const FKey& Build(const FKey& K) const { return Resolve(K,40,58); }
        const FKey& Monitor(const FKey& K) const { return Resolve(K,58,68); }
        const FKey& Photo(const FKey& K) const { return Resolve(K,68,78); }
        const FKey& Desk(const FKey& K) const { return Resolve(K,78,88); }
        bool BuildUses(const FKey& K) const
        {
            for(int32 I=40;I<58;++I) if(Values[I]==K) return true;
            return false;
        }
        FString PointerLabel() const;
        FString BuildLabel(const FKey& K) const;
        FString PhotoLabel(const FKey& K) const;
        FString MonitorLabel(const FKey& K) const;
        FString DeskLabel(const FKey& K) const;
        const FKey& ArcadeKey(const FKey& K) const {return Resolve(K,88,98);}
        const FKey& AppKey(const FKey& K) const {return Resolve(K,98,108);}
        const FKey& PhoneKey(const FKey& K) const {return Resolve(K,108,Total);}
        FString ArcadeLabel(const FKey& K) const;
        FString AppLabel(const FKey& K) const;
        FString PhoneLabel(const FKey& K) const;
        FString ArcadeHint(const TCHAR* Hint) const;
        bool bCapture=false, bReset=false, bReference=false;
        FString Notice;
        bool Waiting() const { return bCapture || bReset; }
        void Cancel();
        void Restore();
        void Capture(APlayerController* Player);

    private:
#if WITH_DEV_AUTOMATION_TESTS
        friend class ::FUE54Controls;
#endif
        FKey Values[Total];

        FString Problem(int32 Index,const FKey& Proposed) const;
        void Defaults();
    };
}
