#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class APlayerController;

namespace Vectra
{
    // Default keys are action identifiers at the existing input sites.
    // Only resolve inside the relevant context. Menus and text fields use raw input.
    struct FWorkshopBindings
    {
        static constexpr int32 Apartment=9, BenchStart=14, Count=28;
        FWorkshopBindings();
        void Load();
        const FKey& Key(const FKey& Default) const;
        const FKey& Bench(const FKey& Default) const;
        FString Label(const FKey& Default) const;
        FString BenchLabel(const FKey& Default) const;
        FString Display(int32 Index) const;
        const TCHAR* Action(int32 Index) const;

        int32 Selected=0;
        bool bCapture=false, bReset=false, bReference=false;
        FString Notice;
        bool Waiting() const { return bCapture || bReset; }
        void Cancel();
        void Restore();
        void Capture(APlayerController* Player);

    private:
        FKey Values[Count];
        void Save() const;
        FString Problem(int32 Index,const FKey& Proposed) const;
        void Defaults();
    };
}
