#include "JulesBehavior.h"
#include "JulesBehaviorTypes.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/PackageName.h"
#include "NativeGameplayTags.h"
#include "SmartObjectSubsystem.h"
#include "StateTree.h"
#include "StateTreeExecutionContext.h"

#if WITH_EDITOR
#include "Misc/CommandLine.h"
#include "StateTreeCompiler.h"
#include "StateTreeCompilerLog.h"
#include "StateTreeEditorData.h"
#include "StateTreeState.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#endif

namespace
{
    UE_DEFINE_GAMEPLAY_TAG_STATIC(JulesReply, "NightDrive.Call.Reply");
    UE_DEFINE_GAMEPLAY_TAG_STATIC(JulesListen, "NightDrive.Call.Listen");
    constexpr TCHAR CallPackage[] = TEXT("/Game/JulesBehavior/Call");

#if WITH_EDITOR
    // Same two event-driven states in a source checkout and in the cook.
    // Only the explicit QA authoring switch may write a new asset.
    UStateTree* AuthorJulesTree()
    {
        const bool Bake = FParse::Param(FCommandLine::Get(), TEXT("BakeJulesBehavior52"));
        UPackage* Package = Bake ? CreatePackage(CallPackage) : GetTransientPackage();
        UStateTree* Tree = Bake
            ? NewObject<UStateTree>(Package, TEXT("Call"), RF_Public | RF_Standalone)
            : NewObject<UStateTree>(Package);
        UStateTreeEditorData* Data = NewObject<UStateTreeEditorData>(Tree);
        Tree->EditorData = Data;
        Data->Schema = NewObject<UJulesCallSchema>(Data);
        auto& Root = Data->AddRootState();
        auto& Listen = Root.AddChildState(TEXT("Listen"));
        auto& Reply = Root.AddChildState(TEXT("On mic"));
        Listen.AddTask<FJulesMicPosture>().GetInstanceData().bSpeaking = false;
        Reply.AddTask<FJulesMicPosture>().GetInstanceData().bSpeaking = true;
        Listen.AddTransition(EStateTreeTransitionTrigger::OnEvent, JulesReply,
            EStateTreeTransitionType::GotoState, &Reply);
        Reply.AddTransition(EStateTreeTransitionTrigger::OnEvent, JulesListen,
            EStateTreeTransitionType::GotoState, &Listen);

        FStateTreeCompilerLog Log;
        FStateTreeCompiler Compiler(Log);
        if (!Compiler.Compile(*Tree) || !Tree->IsReadyToRun())
        {
            Log.DumpToLog(LogTemp);
            return nullptr;
        }
        if (Bake)
        {
            const FString Path = FPackageName::LongPackageNameToFilename(
                CallPackage, FPackageName::GetAssetPackageExtension());
            FSavePackageArgs Args;
            Args.TopLevelFlags = RF_Public | RF_Standalone;
            Args.SaveFlags = SAVE_NoError;
            if (!IFileManager::Get().FileExists(*Path) &&
                IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true) &&
                UPackage::SavePackage(Package, Tree, *Path, Args))
            {
                UE_LOG(LogTemp, Display, TEXT("JULES_TREE52 baked %s"), CallPackage);
            }
            else
            {
                UE_LOG(LogTemp, Error, TEXT("JULES_TREE52 could not save new Call asset"));
            }
        }
        return Tree;
    }
#endif
}

void UJulesStudio::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (!World.IsGameWorld() || !World.IsNetMode(NM_Standalone)) return;
    if (FPackageName::DoesPackageExist(CallPackage))
        Tree = LoadObject<UStateTree>(nullptr, TEXT("/Game/JulesBehavior/Call.Call"));
#if WITH_EDITOR
    else
        Tree = AuthorJulesTree();
#endif
    if (!Tree || !Tree->IsReadyToRun())
    {
        UE_LOG(LogTemp, Warning, TEXT("JULES_TREE52 unavailable, using phone fallback"));
    }
    else
    {
        UE_LOG(LogTemp, Display, TEXT("JULES_TREE52 ready %s"), *Tree->GetPathName());
    }
}

EStateTreeRunStatus FJulesMicPosture::EnterState(FStateTreeExecutionContext& Context,
    const FStateTreeTransitionResult&) const
{
    auto* Studio = Cast<UJulesStudio>(static_cast<UObject*>(Context.GetOwner()));
    if (!Studio || !Studio->Claim.IsValid()) return EStateTreeRunStatus::Failed;
    Studio->bTalking = Context.GetInstanceData(*this).bSpeaking;
    UE_LOG(LogTemp, Display, TEXT("JULES_TREE52 entered %s"), Studio->bTalking ? TEXT("reply") : TEXT("listen"));
    return EStateTreeRunStatus::Running;
}

uint32 UJulesStudio::Connect(UObject& Caller)
{
    // A second phone can neither acquire a live slot nor disconnect its owner.
    if (Phone.IsValid()) return 0;
    Disconnect();
    UWorld* World = GetWorld();
    if (!World || !World->HasBegunPlay() || !World->IsNetMode(NM_Standalone)) return 0;
    auto* Objects = USmartObjectSubsystem::GetCurrent(World);
    if (!Objects) return 0;
    const auto* Disabled = IConsoleManager::Get().FindConsoleVariable(TEXT("ai.smartobject.DisableRuntime"));
    if (Disabled && Disabled->GetBool()) return 0;
    if (!Definition)
    {
        Definition = NewObject<USmartObjectDefinition>(this);
        // Studio-local coordinates, twenty cm from the capsule at seated height.
        auto& Slot = Definition->DebugAddSlot();
        Slot.Offset = FVector3f(-20.f, 0.f, 0.f);
        Slot.BehaviorDefinitions.Add(NewObject<UJulesMicDefinition>(Definition.Get()));
    }
    if (!Definition->GetWorldConditionSchema() || !Definition->Validate()) return 0;
    Mic = Objects->CreateSmartObject(*Definition, FTransform(FVector(0., 0., 128.)), {});
    if (!Mic.IsValid()) return 0;
    TArray<FSmartObjectSlotHandle> Slots;
    Objects->GetAllSlots(Mic, Slots);
    if (Slots.Num() == 1)
        Claim = Objects->MarkSlotAsClaimed(Slots[0], ESmartObjectClaimPriority::Normal);
    if (!Claim.IsValid() || !Objects->MarkSlotAsOccupied<UJulesMicDefinition>(Claim))
    {
        Disconnect();
        return 0;
    }
    // Never destroy a Smart Object from inside its own abort notification.
    // Invalidate immediately, then let the phone's next update do the cleanup.
    Objects->RegisterSlotInvalidationCallback(Claim, FOnSlotInvalidated::CreateWeakLambda(this,
        [this](const FSmartObjectClaimHandle& Lost, ESmartObjectSlotState)
        {
            if (Claim == Lost) Claim.Invalidate();
        }));
    Phone = &Caller;
    if (++Serial == 0) ++Serial;
    if (Tree && Tree->IsReadyToRun())
    {
        FStateTreeExecutionContext Context(*this, *Tree, Instance);
        bRunning = Context.Start() == EStateTreeRunStatus::Running;
    }
    UE_LOG(LogTemp, Display, TEXT("JULES_MIC52 occupied ticket=%u tree=%d"), Serial, bRunning);
    return Serial;
}

bool UJulesStudio::Owns(uint32 Ticket) const
{
    return Ticket != 0 && Ticket == Serial && Phone.IsValid() && Claim.IsValid();
}

void UJulesStudio::ChangeTurn(bool Speak)
{
    if (bTalking == Speak) return;
    if (bRunning)
    {
        FStateTreeExecutionContext Context(*this, *Tree, Instance);
        Context.SendEvent(Speak ? JulesReply : JulesListen);
        if (Context.Tick(0.f) == EStateTreeRunStatus::Running && bTalking == Speak) return;
        Context.Stop();
        bRunning = false;
        UE_LOG(LogTemp, Warning, TEXT("JULES_TREE52 missed turn, using phone fallback"));
    }
    bTalking = Speak;
}

void UJulesStudio::Disconnect()
{
    if (bRunning)
    {
        FStateTreeExecutionContext Context(*this, *Tree, Instance);
        Context.Stop();
    }
    Instance.Reset();
    bRunning = bTalking = false;
    Phone.Reset();
    if (!Mic.IsValid()) return;
    if (auto* Objects = USmartObjectSubsystem::GetCurrent(GetWorld()))
    {
        bool Freed = false;
        if (Claim.IsValid() && Objects->IsClaimedSmartObjectValid(Claim))
        {
            Objects->UnregisterSlotInvalidationCallback(Claim);
            Freed = Objects->MarkSlotAsFree(Claim);
        }
        const bool Removed = Objects->IsSmartObjectValid(Mic) && Objects->DestroySmartObject(Mic);
        UE_LOG(LogTemp, Display, TEXT("JULES_MIC52 closed ticket=%u released=%d removed=%d"), Serial, Freed, Removed);
    }
    Claim.Invalidate();
    Mic.Invalidate();
}

void UJulesStudio::OnWorldEndPlay(UWorld& World)
{
    Disconnect();
    Super::OnWorldEndPlay(World);
}

void UJulesStudio::PreDeinitialize()
{
    Disconnect();
    Super::PreDeinitialize();
}

namespace Vectra
{
    void FJulesBehavior::Update(UObject& Owner, bool Open, bool Speaking, double Now)
    {
        if (!Open)
        {
            if (Requested) Reset();
            return;
        }
        if (!Requested)
        {
            Requested = true;
            Last = Now;
            if (UWorld* World = Owner.GetWorld())
                Studio = World->GetSubsystem<UJulesStudio>();
            if (Studio.IsValid()) Ticket = Studio->Connect(Owner);
        }
        if (!HasMic())
        {
            if (Ticket) Reset();
            return;
        }
        Studio->ChangeTurn(Speaking);
        const float Delta = static_cast<float>(FMath::Clamp(Now - Last, 0., .15));
        Last = Now;
        Amount = FMath::FInterpTo(Amount, Studio->bTalking ? 1.f : .18f, Delta, Studio->bTalking ? 9.f : 5.f);
    }

    void FJulesBehavior::Reset()
    {
        if (Ticket && Studio.IsValid() && Ticket == Studio->Serial) Studio->Disconnect();
        Studio.Reset();
        Ticket = 0;
        Requested = false;
        Amount = 0.f;
    }

    bool FJulesBehavior::HasMic() const { return Ticket && Studio.IsValid() && Studio->Owns(Ticket); }
    bool FJulesBehavior::IsSpeaking() const { return HasMic() && Studio->bTalking; }
    bool FJulesBehavior::IsTreeActive() const { return HasMic() && Studio->bRunning; }
}
