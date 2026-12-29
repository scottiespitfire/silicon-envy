#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SmartObjectDefinition.h"
#include "SmartObjectRuntime.h"
#include "StateTreeInstanceData.h"
#include "StateTreeSchema.h"
#include "StateTreeTaskBase.h"
#include "EmployeeDutyPolicy54.h"
#include "EmployeeDuty54.generated.h"

class UStateTree;

UCLASS()
class UGarageStation54 : public USmartObjectBehaviorDefinition
{
    GENERATED_BODY()
};

UENUM()
enum class EGarageDuty54 : uint8 { Available, Production, Break, Review };

USTRUCT()
struct FGarageTaskData54
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category="Parameter")
    EGarageDuty54 Duty = EGarageDuty54::Available;
};

USTRUCT(meta=(DisplayName="Garage station duty"))
struct FGarageTask54 : public FStateTreeTaskCommonBase
{
    GENERATED_BODY()

    using FInstanceDataType = FGarageTaskData54;
    FGarageTask54() { bShouldCallTick = false; }
    virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
    virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context,
        const FStateTreeTransitionResult& Transition) const override;
};

UCLASS()
class UGarageSchema54 : public UStateTreeSchema
{
    GENERATED_BODY()
public:
    virtual bool IsStructAllowed(const UScriptStruct* Struct) const override
    {
        return Struct == FGarageTask54::StaticStruct();
    }
};

// A world-local reservation for Sam. Never share state with the phone booth.
UCLASS()
class UEmployeeDuty54 : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void OnWorldEndPlay(UWorld& World) override;
    virtual void PreDeinitialize() override;

    void Observe(AActor& Room, Vectra::EDutyStation54 Wanted, double Seconds);
    bool Present(const AActor& Room, const Vectra::FLine45& Line, double Now,
                 Vectra::FGaragePose48& Pose, bool Talking, bool Reduced) const;
    void Leave();

private:
    friend struct FGarageTask54;
    friend class FGarageClaims54;
    bool Start(AActor& Room);
    void Release();
    void Enter(EGarageDuty54 Next);

    UPROPERTY(Transient)
    TObjectPtr<UStateTree> Tree;
    UPROPERTY(Transient)
    TObjectPtr<USmartObjectDefinition> Definition;
    UPROPERTY(Transient)
    FStateTreeInstanceData Instance;

    TWeakObjectPtr<AActor> Garage;
    TArray<FSmartObjectSlotHandle> Slots;
    FSmartObjectHandle Floor;
    FSmartObjectClaimHandle Claim;
    Vectra::EDutyStation54 Target = Vectra::EDutyStation54::None;
    EGarageDuty54 Duty = EGarageDuty54::Available;
    double RetryAt = 0.;
    bool bRunning = false;
};
