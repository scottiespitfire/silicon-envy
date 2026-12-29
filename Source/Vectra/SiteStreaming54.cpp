#include "SiteStreaming54.h"

#include "Async/Async.h"
#include "Engine/AssetManager.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

namespace Vectra
{
    namespace SiteAssets54
    {
        static const TCHAR* Root(ESite54 Site)
        {
            switch (Site)
            {
            case ESite54::Garage: return TEXT("/Game/Sites/Garage/");
            case ESite54::Laboratory: return TEXT("/Game/Sites/Laboratory/");
            case ESite54::Campus: return TEXT("/Game/Sites/Campus/");
            default: return nullptr;
            }
        }

        static FSiteStreaming54::FTechnician ReadTechnician(const FString& Folder)
        {
            TRACE_CPUPROFILER_EVENT_SCOPE(SiliconEnvy_ReadTechnician);
            FSiteStreaming54::FTechnician Result;
            Result.bLegacy = !FFileHelper::LoadFileToArray(Result.Data, *(Folder / TEXT("Sam50.sev")));
            if (Result.bLegacy && !FFileHelper::LoadFileToArray(Result.Data, *(Folder / TEXT("Cast3.sev"))))
                Result.Data.Reset();
            return Result;
        }
    }

    bool FSiteVisuals54::ValidFor(ESite54 Site) const
    {
        const TCHAR* Root = SiteAssets54::Root(Site);
        if (!Root || Origin.ContainsNaN() || !FMath::IsFinite(EnterCm) || !FMath::IsFinite(LeaveCm)
            || EnterCm <= 0. || LeaveCm <= EnterCm) return false;
        const auto Allowed = [Root](const FSoftObjectPath& Path)
        {
            if (!Path.IsAsset()) return false;
            const FString Package = Path.GetLongPackageName();
            return Package.StartsWith(Root, ESearchCase::CaseSensitive)
                && FPackageName::IsValidLongPackageName(Package)
                && Path.GetAssetName() == FPackageName::GetShortName(Package);
        };
        if (!Allowed(Level)) return false;
        for (const FSoftObjectPath& Asset : Assets)
            if (Asset == Level || !Allowed(Asset)) return false;
        return true;
    }

    bool FSiteStreaming54::WantsVisuals(bool bUnlocked, bool bResident, double DistanceCm,
                                       double EnterCm, double LeaveCm)
    {
        return bUnlocked && FMath::IsFinite(DistanceCm) && DistanceCm >= 0.
            && FMath::IsFinite(EnterCm) && FMath::IsFinite(LeaveCm) && EnterCm > 0.
            && LeaveCm > EnterCm && DistanceCm <= (bResident ? LeaveCm : EnterCm);
    }

    bool FSiteStreaming54::RegisterVisuals(ESite54 Site, FSiteVisuals54 Definition)
    {
        check(IsInGameThread());
        // Reject uncooked packages once, outside the walk update. No probing
        // speculative laboratory/campus paths in builds with no authored maps.
        if (!Definition.ValidFor(Site) ||
            !FPackageName::DoesPackageExist(Definition.Level.GetLongPackageName())) return false;
        for (const FSoftObjectPath& Asset : Definition.Assets)
            if (!FPackageName::DoesPackageExist(Asset.GetLongPackageName())) return false;
        FSlot& Slot = Slots[int32(Site)];
        if (Slot.bRequested) return false;
        Slot.Definition = MoveTemp(Definition);
        Slot.bFailed = false;
        return true;
    }

    void FSiteStreaming54::FSlot::Release()
    {
        if (!bRequested) return;
        if (ULevelStreamingDynamic* Stream = Level.Get())
        {
            if (Owner.IsValid() && !Owner->bIsTearingDown)
            {
                Stream->SetShouldBeVisible(false);
                Stream->SetShouldBeLoaded(false);
                Stream->SetIsRequestingUnloadAndRemoval(true);
            }
        }
        // Retain only a weak reference until removal to avoid a duplicate
        // instance when the player doubles back before the unload completes.
        Owner.Reset();
        if (Assets)
        {
            if (Assets->HasLoadCompleted()) Assets->ReleaseHandle();
            else Assets->CancelHandle();
            Assets.Reset();
        }
        bRequested = false;
    }

    void FSiteStreaming54::UpdateSite(UWorld* World, ESite54 Site, bool bUnlocked, double DistanceCm)
    {
        check(IsInGameThread());
        if (Site >= ESite54::Count) return;
        FSlot& Slot = Slots[int32(Site)];
        const FSiteVisuals54& Def = Slot.Definition;
        if (Def.Level.IsNull() || Slot.bFailed) return;

        if (!IsValid(World) || World->bIsTearingDown || !World->IsGameWorld() ||
            World->GetNetMode() != NM_Standalone || (Slot.bRequested && Slot.Owner.Get()!=World)
            || !WantsVisuals(bUnlocked, Slot.bRequested, DistanceCm, Def.EnterCm, Def.LeaveCm))
        {
            Slot.Release();
            return;
        }

        if (!Slot.bRequested)
        {
            if (Slot.Level.IsValid() && Slot.Level->GetLevelStreamingState()!=ELevelStreamingState::Removed)
                return;
            Slot.Level.Reset();
            if (!UAssetManager::IsInitialized()) return;
            Slot.Owner = World;
            Slot.bRequested = true;
            if (!Def.Assets.IsEmpty())
            {
                TRACE_CPUPROFILER_EVENT_SCOPE(SiliconEnvy_RequestSiteAssets);
                Slot.Assets = UAssetManager::GetStreamableManager().RequestAsyncLoad(Def.Assets);
                if (!Slot.Assets)
                {
                    Slot.Release();
                    Slot.bFailed = true;
                    UE_LOG(LogTemp, Warning, TEXT("Optional site asset request rejected (%d)"), int32(Site));
                    return;
                }
            }
        }

        if (Slot.Assets)
        {
            if (Slot.Assets->WasCanceled() || Slot.Assets->HasError())
            {
                Slot.Release();
                Slot.bFailed = true;
                UE_LOG(LogTemp, Warning, TEXT("Optional site assets unavailable (%d)"), int32(Site));
                return;
            }
            if (!Slot.Assets->HasLoadCompleted()) return;
        }

        if (const ULevelStreamingDynamic* Stream = Slot.Level.Get())
        {
            if (Stream->GetLevelStreamingState()!=ELevelStreamingState::FailedToLoad) return;
        }
        else
        {
            TRACE_CPUPROFILER_EVENT_SCOPE(SiliconEnvy_RequestSiteLevel);
            bool bAccepted = false;
            Slot.Level = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(World,
                TSoftObjectPtr<UWorld>(Def.Level), Def.Origin, FRotator::ZeroRotator, bAccepted);
            if (bAccepted && Slot.Level.IsValid()) return;
        }
        Slot.Release();
        Slot.bFailed = true;
        UE_LOG(LogTemp, Warning, TEXT("Optional site failed to stream (%d)"), int32(Site));
    }

    void FSiteStreaming54::UpdateGarage(UWorld* World, bool bLeased, const FVector& Room, bool bHired)
    {
        check(IsInGameThread());
        if (!Slots[int32(ESite54::Garage)].Definition.Level.IsNull())
            UpdateSite(World, ESite54::Garage, bLeased, Room.Size2D());

        // Acquire the non-UObject mesh once at lease time before a possible
        // hire. An immediately restored employee uses the existing direct path.
        if (bLeased && !bHired && !bRead && !Pending.IsValid() && IsValid(World)
            && !World->bIsTearingDown && World->GetNetMode()==NM_Standalone)
        {
            const FString Folder = FPaths::ProjectContentDir() / TEXT("Founders");
            Pending = Async(EAsyncExecution::ThreadPool, [Folder]()
            {
                return SiteAssets54::ReadTechnician(Folder);
            });
        }
    }

    const FSiteStreaming54::FTechnician& FSiteStreaming54::Technician()
    {
        check(IsInGameThread());
        if (!bRead)
        {
            if (Pending.IsReady()) Cached = Pending.Consume();
            // A hire can land before the read finishes. Preserve the current
            // same-frame contract without waiting on a worker or game object.
            if (Cached.Data.IsEmpty())
                Cached = SiteAssets54::ReadTechnician(FPaths::ProjectContentDir() / TEXT("Founders"));
            Pending.Reset();
            bRead = !Cached.Data.IsEmpty();
        }
        return Cached;
    }

    void FSiteStreaming54::Reset()
    {
        check(IsInGameThread());
        for (FSlot& Slot : Slots)
        {
            Slot.Release();
            Slot.bFailed = false;
        }
        // Detached work only owns a path and private bytes. No callback can
        // publish data into a later company or touch a destroyed world.
        Pending.Reset();
        Cached = FTechnician{};
        bRead = false;
    }
}
