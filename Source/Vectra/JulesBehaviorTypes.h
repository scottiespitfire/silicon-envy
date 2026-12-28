#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SmartObjectDefinition.h"
#include "SmartObjectRuntime.h"
#include "StateTreeInstanceData.h"
#include "StateTreeSchema.h"
#include "StateTreeTaskBase.h"
#include "JulesBehaviorTypes.generated.h"

class UStateTree;
namespace Vectra { struct FJulesBehavior; }

UCLASS()
class UJulesMicDefinition : public USmartObjectBehaviorDefinition
{
    GENERATED_BODY()
};

USTRUCT()
struct FJulesMicPostureInstance
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category="Parameter")
    bool bSpeaking = false;
};

USTRUCT(meta=(DisplayName="Night Drive mic posture"))
struct FJulesMicPosture : public FStateTreeTaskCommonBase
{
    GENERATED_BODY()

    using FInstanceDataType = FJulesMicPostureInstance;
    FJulesMicPosture() { bShouldCallTick = false; }
    virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

    virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context,
        const FStateTreeTransitionResult& Transition) const override;
};

UCLASS()
class UJulesCallSchema : public UStateTreeSchema
{
    GENERATED_BODY()
public:
    virtual bool IsStructAllowed(const UScriptStruct* Struct) const override
    {
        return Struct == FJulesMicPosture::StaticStruct();
    }
};

// Not a ticking subsystem. One virtual off-site booth per solo world, with
// no apartment mesh, collision, level actor, navigation or scene capture.
UCLASS()
class UJulesStudio : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void OnWorldEndPlay(UWorld& World) override;
    virtual void PreDeinitialize() override;

private:
    friend struct FJulesMicPosture;
    friend struct Vectra::FJulesBehavior;
    uint32 Connect(UObject& Caller);
    void ChangeTurn(bool Speak);
    void Disconnect();
    bool Owns(uint32 Ticket) const;

    UPROPERTY(Transient)
    TObjectPtr<UStateTree> Tree;
    UPROPERTY(Transient)
    TObjectPtr<USmartObjectDefinition> Definition;
    UPROPERTY(Transient)
    FStateTreeInstanceData Instance;
    TWeakObjectPtr<UObject> Phone;
    FSmartObjectHandle Mic;
    FSmartObjectClaimHandle Claim;
    uint32 Serial = 0;
    bool bRunning = false;
    bool bTalking = false;
};
