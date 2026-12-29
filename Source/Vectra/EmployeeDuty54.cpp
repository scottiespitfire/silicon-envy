#include "EmployeeDuty54.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Misc/PackageName.h"
#include "NativeGameplayTags.h"
#include "SmartObjectSubsystem.h"
#include "StateTree.h"
#include "StateTreeExecutionContext.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

#if WITH_EDITOR
#include "Misc/CommandLine.h"
#include "StateTreeCompiler.h"
#include "StateTreeCompilerLog.h"
#include "StateTreeEditorData.h"
#include "StateTreeState.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Misc/CommandLine.h"
#endif

namespace GarageDuty54
{
    using EStation = Vectra::EDutyStation54;
    using EDuty = EGarageDuty54;
    constexpr TCHAR PackageName[] = TEXT("/Game/JulesBehavior/GarageDuty54");
    UE_DEFINE_GAMEPLAY_TAG_STATIC(Available, "Garage.Staff.Available");
    UE_DEFINE_GAMEPLAY_TAG_STATIC(Production, "Garage.Staff.Production");
    UE_DEFINE_GAMEPLAY_TAG_STATIC(BreakTime, "Garage.Staff.Break");
    UE_DEFINE_GAMEPLAY_TAG_STATIC(Review, "Garage.Staff.Review");

    FGameplayTag Event(EDuty Duty)
    {
        switch (Duty)
        {
            case EDuty::Production: return Production;
            case EDuty::Break: return BreakTime;
            case EDuty::Review: return Review;
            default: return Available;
        }
    }

    EDuty Mode(EStation Station)
    {
        switch (Station)
        {
            case EStation::None: return EDuty::Available;
            case EStation::Cup: return EDuty::Break;
            case EStation::Log: return EDuty::Review;
            default: return EDuty::Production;
        }
    }

#if WITH_EDITOR
    // Director-only authoring in an isolated editor workspace. Never replace
    // an existing asset or compile a tree during normal gameplay.
    UStateTree* Bake()
    {
        const FString Path = FPackageName::LongPackageNameToFilename(
            PackageName, FPackageName::GetAssetPackageExtension());
        if (IFileManager::Get().FileExists(*Path)) return nullptr;
        UPackage* Package = CreatePackage(PackageName);
        auto* Tree = NewObject<UStateTree>(Package, TEXT("GarageDuty54"), RF_Public | RF_Standalone);
        auto* Data = NewObject<UStateTreeEditorData>(Tree);
        Tree->EditorData = Data;
        Data->Schema = NewObject<UGarageSchema54>(Data);
        auto& Root = Data->AddRootState();
        UStateTreeState* States[] = {
            &Root.AddChildState(TEXT("Available")), &Root.AddChildState(TEXT("Production")),
            &Root.AddChildState(TEXT("Break")), &Root.AddChildState(TEXT("Review"))
        };
        for (int32 I=0; I<4; ++I)
        {
            States[I]->AddTask<FGarageTask54>().GetInstanceData().Duty = static_cast<EDuty>(I);
            for (int32 J=0; J<4; ++J)
                if (I != J)
                    States[I]->AddTransition(EStateTreeTransitionTrigger::OnEvent, Event(static_cast<EDuty>(J)),
                        EStateTreeTransitionType::GotoState, States[J]);
        }
        FStateTreeCompilerLog Log;
        FStateTreeCompiler Compiler(Log);
        if (!Compiler.Compile(*Tree) || !Tree->IsReadyToRun())
        {
            Log.DumpToLog(LogTemp);
            return nullptr;
        }
        FSavePackageArgs Args;
        Args.TopLevelFlags = RF_Public | RF_Standalone;
        Args.SaveFlags = SAVE_NoError;
        if (!IFileManager::Get().FileExists(*Path) && UPackage::SavePackage(Package, Tree, *Path, Args))
        {
            UE_LOG(LogTemp, Display, TEXT("GARAGE_DUTY54 baked %s"), PackageName);
            return Tree;
        }
        return nullptr;
    }
#endif
}

void UEmployeeDuty54::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (!World.IsGameWorld() || !World.IsNetMode(NM_Standalone)) return;
    if (FPackageName::DoesPackageExist(GarageDuty54::PackageName))
        Tree = LoadObject<UStateTree>(nullptr, TEXT("/Game/JulesBehavior/GarageDuty54.GarageDuty54"));
#if WITH_EDITOR
    else if (FParse::Param(FCommandLine::Get(), TEXT("BakeGarageDuty54")))
    {
        Tree = GarageDuty54::Bake();
        if (!Tree) UE_LOG(LogTemp, Error, TEXT("GARAGE_DUTY54 authoring failed"));
    }
#endif
    if (Tree && Tree->IsReadyToRun())
    {
        UE_LOG(LogTemp, Display, TEXT("GARAGE_DUTY54 ready"));
    }
    else
    {
        Tree = nullptr;
        UE_LOG(LogTemp, Display, TEXT("GARAGE_DUTY54 using existing line animation"));
    }
}

EStateTreeRunStatus FGarageTask54::EnterState(FStateTreeExecutionContext& Context,
    const FStateTreeTransitionResult&) const
{
    auto* Staff = Cast<UEmployeeDuty54>(static_cast<UObject*>(Context.GetOwner()));
    if (!Staff) return EStateTreeRunStatus::Failed;
    Staff->Enter(Context.GetInstanceData(*this).Duty);
    return EStateTreeRunStatus::Running;
}

bool UEmployeeDuty54::Start(AActor& Room)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(GarageDuty54_Start);
    UWorld* World = GetWorld();
    if (!Tree || !World || !World->HasBegunPlay() || !World->IsNetMode(NM_Standalone) ||
        Room.GetWorld() != World) return false;
    auto* Objects = USmartObjectSubsystem::GetCurrent(World);
    const auto* Disabled = IConsoleManager::Get().FindConsoleVariable(TEXT("ai.smartobject.DisableRuntime"));
    if (!Objects || (Disabled && Disabled->GetBool())) return false;
    if (!Definition)
    {
        Definition = NewObject<USmartObjectDefinition>(this);
        using FLife = Vectra::FGarageLife48;
        // One set of contact positions, shared with the existing walking path.
        constexpr Vectra::FGaragePose48 Locations[] = {
            FLife::Bins, FLife::Mat, FLife::Tester, FLife::Scale, FLife::Cup, {202., -277., -90.}
        };
        static_assert(UE_ARRAY_COUNT(Locations) == int32(Vectra::EDutyStation54::None));
        for (const auto& Point : Locations)
        {
            auto& Slot = Definition->DebugAddSlot();
            Slot.Offset = FVector3f(float(Point.X), float(Point.Y), 0.f);
            Slot.BehaviorDefinitions.Add(NewObject<UGarageStation54>(Definition.Get()));
        }
    }
    if (!Definition->GetWorldConditionSchema() || !Definition->Validate()) return false;
    Floor = Objects->CreateSmartObject(*Definition, Room.GetActorTransform(), {});
    if (!Floor.IsValid()) return false;
    Objects->GetAllSlots(Floor, Slots);
    if (Slots.Num() != int32(Vectra::EDutyStation54::None)) return false;
    Garage = &Room;
    FStateTreeExecutionContext Context(*this, *Tree, Instance);
    bRunning = Context.Start() == EStateTreeRunStatus::Running;
    return bRunning;
}

void UEmployeeDuty54::Release()
{
    if (!Claim.IsValid()) return;
    if (auto* Objects = USmartObjectSubsystem::GetCurrent(GetWorld()))
        if (Objects->IsClaimedSmartObjectValid(Claim))
        {
            Objects->UnregisterSlotInvalidationCallback(Claim);
            Objects->MarkSlotAsFree(Claim);
        }
    Claim.Invalidate();
}

void UEmployeeDuty54::Enter(EGarageDuty54 Next)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(GarageDuty54_Enter);
    Release();
    Duty = Next;
    if (Next == EGarageDuty54::Available || Next != GarageDuty54::Mode(Target) ||
        !Slots.IsValidIndex(int32(Target))) return;
    auto* Objects = USmartObjectSubsystem::GetCurrent(GetWorld());
    if (!Objects || !Objects->IsSmartObjectValid(Floor)) return;
    Claim = Objects->MarkSlotAsClaimed(Slots[int32(Target)], ESmartObjectClaimPriority::Normal);
    if (!Claim.IsValid()) return;
    if (!Objects->MarkSlotAsOccupied<UGarageStation54>(Claim))
    {
        Release();
        return;
    }
    Objects->RegisterSlotInvalidationCallback(Claim, FOnSlotInvalidated::CreateWeakLambda(this,
        [this](const FSmartObjectClaimHandle& Lost, ESmartObjectSlotState)
        {
            if (Claim == Lost) Claim.Invalidate();
        }));
}

void UEmployeeDuty54::Observe(AActor& Room, Vectra::EDutyStation54 Wanted, double Seconds)
{
    if (!Tree) return;
    if (bRunning && Garage.Get() != &Room) Leave();
    if (bRunning && !Claim.IsValid() && Target != Vectra::EDutyStation54::None && Seconds >= RetryAt)
    {
        auto* Objects = USmartObjectSubsystem::GetCurrent(GetWorld());
        if (!Objects || !Objects->IsSmartObjectValid(Floor)) Leave();
    }
    if (!bRunning)
    {
        if (Seconds < RetryAt || Wanted == Vectra::EDutyStation54::None) return;
        if (!Start(Room))
        {
            Leave();
            RetryAt = Seconds + 2.;
            return;
        }
    }
    if (Wanted == Target &&
        (Wanted == Vectra::EDutyStation54::None || Claim.IsValid() || Seconds < RetryAt)) return;
    const EGarageDuty54 Next = GarageDuty54::Mode(Wanted);
    Target = Wanted;
    RetryAt = Seconds + .35;
    // A transfer or abort can change the station inside the same duty.
    if (Next == Duty) Enter(Next);
    else
    {
        FStateTreeExecutionContext Context(*this, *Tree, Instance);
        Context.SendEvent(GarageDuty54::Event(Next));
        if (Context.Tick(0.f) != EStateTreeRunStatus::Running || Duty != Next)
        {
            Leave();
            Tree = nullptr;
            UE_LOG(LogTemp, Warning, TEXT("GARAGE_DUTY54 transition failed, using existing line animation"));
        }
    }
}

bool UEmployeeDuty54::Present(const AActor& Room, const Vectra::FLine45& Line, double Now,
                             Vectra::FGaragePose48& Pose, bool Talking, bool Reduced) const
{
    if (!bRunning || Reduced || Garage.Get() != &Room) return true;
    if (Pose.Task != Vectra::FGaragePose48::ETask::Stand && (Pose.Yielding || !Claim.IsValid()))
    {
        Pose.Yielding = true;
        return false;
    }
    if (!Talking && Duty == EGarageDuty54::Review && Claim.IsValid() &&
        Pose.Task == Vectra::FGaragePose48::ETask::Stand)
        Pose.Glance = 39. * Vectra::FEmployeeDutyPolicy54::ReviewWeight(Line, Now);
    return true;
}

void UEmployeeDuty54::Leave()
{
    if (!bRunning && !Floor.IsValid() && !Claim.IsValid())
    {
        RetryAt = 0.;
        return;
    }
    if (bRunning)
    {
        FStateTreeExecutionContext Context(*this, *Tree, Instance);
        Context.Stop();
    }
    bRunning = false;
    Instance.Reset();
    Release();
    if (Floor.IsValid())
    {
        if (auto* Objects = USmartObjectSubsystem::GetCurrent(GetWorld()))
            if (Objects->IsSmartObjectValid(Floor)) Objects->DestroySmartObject(Floor);
        Floor.Invalidate();
    }
    Garage.Reset();
    Slots.Reset();
    Target = Vectra::EDutyStation54::None;
    Duty = EGarageDuty54::Available;
    RetryAt = 0.;
}

void UEmployeeDuty54::OnWorldEndPlay(UWorld& World)
{
    Leave();
    Super::OnWorldEndPlay(World);
}

void UEmployeeDuty54::PreDeinitialize()
{
    Leave();
    Super::PreDeinitialize();
}


#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGarageClaims54, "SiliconEnvy.Garage.Sam.Claims",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FGarageClaims54::RunTest(const FString&)
{
    using S = Vectra::EDutyStation54;
    if (!FParse::Param(FCommandLine::Get(),TEXT("UE54Scratch"))) return false;
    UWorld* World=nullptr;
    for (const auto& Entry : GEngine->GetWorldContexts())
        if(Entry.WorldType==EWorldType::Game && Entry.World() && Entry.World()->IsNetMode(NM_Standalone))
            World=Entry.World();
    if(!TestNotNull(TEXT("Standalone game world"),World)) return false;
    auto* Staff=World->GetSubsystem<UEmployeeDuty54>();
    auto* Objects=USmartObjectSubsystem::GetCurrent(World);
    if(!Staff || !Objects || !TestNotNull(TEXT("Authored StateTree loaded"),Staff->Tree.Get()) ||
       !TestFalse(TEXT("No occupied live session"),Staff->bRunning)) return false;
    AActor* Room=World->SpawnActor<AActor>();
    if(!Room) return false;
    int32 Time=1;
    for(const auto Station : {S::Bins,S::Jig,S::Tester,S::None,S::Cup,S::Log,S::None})
    {
        const auto Previous=Staff->Claim;
        Staff->Observe(*Room,Station,Time++);
        TestTrue(TEXT("Running duty tree"),Staff->bRunning);
        TestTrue(TEXT("Correct duty"),Staff->Duty==GarageDuty54::Mode(Station));
        if(Previous.IsValid()) TestTrue(TEXT("Previous station freed"),Objects->GetSlotState(Previous.SlotHandle)==ESmartObjectSlotState::Free);
        if(Station!=S::None)
        {
            TestTrue(TEXT("Station occupied"),Staff->Claim.IsValid() && Objects->IsClaimedSmartObjectValid(Staff->Claim) &&
                Objects->GetSlotState(Staff->Claim.SlotHandle)==ESmartObjectSlotState::Occupied);
            const auto Current=Staff->Claim;
            Staff->Observe(*Room,Station,Time++);
            TestTrue(TEXT("Stable same-station claim"),Current==Staff->Claim);
        }
        else TestFalse(TEXT("No station while in transit"),Staff->Claim.IsValid());
    }
    const auto Floor=Staff->Floor;
    Staff->Leave();
    TestFalse(TEXT("No lingering station after exit"),Floor.IsValid() && Objects->IsSmartObjectValid(Floor));
    Room->Destroy();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGarageDutyRoute54, "SiliconEnvy.Garage.Sam.Production",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::EngineFilter)

bool FGarageDutyRoute54::RunTest(const FString&)
{
    using FLine = Vectra::FLine45;
    using FLife = Vectra::FGarageLife48;
    using EStation = Vectra::EDutyStation54;
    FLine Line;
    Line.Phase = FLine::Assembling;
    Line.Started = 10.;
    Line.Auto = 1;
    Line.Active = 0;
    const FLine Before = Line;
    const auto DutyAt = [&](double Age, bool Interrupt=false, bool Talking=false, bool Reduced=false){
        const double Time = Line.Started + Age;
        return Vectra::FEmployeeDutyPolicy54::Station(Line, Time, FLife::Sample(Line,Time,Reduced),
                                                     Interrupt,Talking,Reduced);
    };
    TestTrue(TEXT("Fetch stock"), DutyAt(1.3)==EStation::Bins);
    TestTrue(TEXT("Release stock while carrying kit"), DutyAt(1.9)==EStation::None);
    TestTrue(TEXT("Use the assembly jig"), DutyAt(4.)==EStation::Jig);
    TestTrue(TEXT("Drop occupancy for garage setup"), DutyAt(4.,true)==EStation::None);
    TestTrue(TEXT("Speaking does not abort assembly"), DutyAt(4.,false,true)==EStation::Jig);
    TestTrue(TEXT("No extra motion in accessibility mode"), DutyAt(4.,false,false,true)==EStation::None);
    TestTrue(TEXT("Leave jig during transfer"), DutyAt(10.)==EStation::None);
    TestTrue(TEXT("Resume at tester from restored record"), DutyAt(13.)==EStation::Tester);
    TestTrue(TEXT("Carry passed board"), DutyAt(19.)==EStation::None);
    TestTrue(TEXT("Use dispatch scale"), DutyAt(20.8)==EStation::Scale);
    TestTrue(TEXT("Tested board awaits player"), DutyAt(21.)==EStation::None);
    TestTrue(TEXT("Identical record after repeated sampling"), Before==Line);
    Line.Auto = 0;
    TestTrue(TEXT("Owner's manual work retains priority"), DutyAt(4.)==EStation::None);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGarageDutyIdle54, "SiliconEnvy.Garage.Sam.Interruptions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::EngineFilter)

bool FGarageDutyIdle54::RunTest(const FString&)
{
    using FPolicy = Vectra::FEmployeeDutyPolicy54;
    using FLife = Vectra::FGarageLife48;
    using EStation = Vectra::EDutyStation54;
    const Vectra::FLine45 Line;
    const auto Review = FLife::Sample(Line,10.,false);
    auto Coffee = FLife::Sample(Line,28.,false);
    TestTrue(TEXT("Review log between jobs"), FPolicy::Station(Line,10.,Review,false,false,false)==EStation::Log);
    TestTrue(TEXT("Look up for owner"), FPolicy::Station(Line,10.,Review,false,true,false)==EStation::None);
    TestTrue(TEXT("Break after review"), FPolicy::Station(Line,28.,Coffee,false,false,false)==EStation::Cup);
    TestTrue(TEXT("Hold station while lowering mug to reply"), FPolicy::Station(Line,28.,Coffee,false,true,false)==EStation::Cup);
    Coffee.Yielding = true;
    TestTrue(TEXT("Owner blocks counter"), FPolicy::Station(Line,28.,Coffee,false,false,false)==EStation::None);
    TestTrue(TEXT("No log glance during break"), FPolicy::ReviewWeight(Line,28.)==0.);
    return true;
}
#endif
