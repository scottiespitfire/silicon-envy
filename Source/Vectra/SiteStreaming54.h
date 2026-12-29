#pragma once

#include "CoreMinimal.h"
#include "Async/Future.h"
#include "UObject/SoftObjectPath.h"

class UWorld;
class ULevelStreamingDynamic;
struct FStreamableHandle;

namespace Vectra
{
    enum class ESite54 : uint8 { Garage, Laboratory, Campus, Count };

    // Optional additive *visual* levels only. The persistent world always owns
    // traversal, collision, the company ledger, staff decisions and equipment.
    // Only trusted cooked content under /Game/Sites/<site>/ may be registered.
    struct FSiteVisuals54
    {
        FSoftObjectPath Level;
        TArray<FSoftObjectPath> Assets;
        FVector Origin = FVector::ZeroVector;
        double EnterCm = 1400.;
        double LeaveCm = 1650.;
        bool ValidFor(ESite54 Site) const;
    };

    struct FSiteStreaming54
    {
        // A shift starts with the existing procedural shell. Authoring a new
        // site requires a content/cook review and one explicit registration.
        bool RegisterVisuals(ESite54 Site, FSiteVisuals54 Definition);
        void UpdateSite(UWorld* World, ESite54 Site, bool bUnlocked, double DistanceCm);
        void UpdateGarage(UWorld* World, bool bLeased, const FVector& Room, bool bHired=false);
        void Reset();

        // The .sev banks are non-UObject UFS files. Keep them out of the
        // asset registry. References are borrowed until the next Reset.
        struct FTechnician
        {
            TArray<uint8> Data;
            bool bLegacy = false;
        };
        const FTechnician& Technician();

        static bool WantsVisuals(bool bUnlocked, bool bResident, double DistanceCm,
                                 double EnterCm, double LeaveCm);

    private:
        struct FSlot
        {
            FSiteVisuals54 Definition;
            TSharedPtr<FStreamableHandle> Assets;
            TWeakObjectPtr<ULevelStreamingDynamic> Level;
            TWeakObjectPtr<UWorld> Owner;
            bool bRequested = false;
            bool bFailed = false;
            void Release();
        };
        FSlot Slots[int32(ESite54::Count)];
        TFuture<FTechnician> Pending;
        FTechnician Cached;
        bool bRead = false;
    };
}
