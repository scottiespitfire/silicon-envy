#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "WorkshopMovement.h"
#include "GarageRoute49.h"
#include "WorkshopBindings.h"
#include "WorkshopPawn.generated.h"

class UCameraComponent;

UCLASS()
class AWorkshopPawn : public APawn
{
    GENERATED_BODY()

public:
    AWorkshopPawn();
    static FVector SpawnOffset() { return FVector(-295., -32., 90.); }
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    bool bBalconyAccess = false;
    bool bCourtAccess = false;
    bool bHoldingBall = false;
    bool bUsingCamera=false, bInAlbum=false;
    bool bGarage44=false, bGarageOpen49=false;
    float GarageSlide49=0.f;
    uint32 GarageRevision49=0;
    uint8 GarageCart45=0;
    static FVector GarageOrigin44() {return FVector(3000.+Vectra::FGarageRoute49::CenterX,Vectra::FGarageRoute49::CenterY,-14.);}
    bool bVisitControlled=false;
    FVector2D VisitIntent=FVector2D::ZeroVector;
    bool bHasBench=true;
    uint8 MoveInBits=0x7F;
    double DeskX=0., BenchYaw=0.;
    WorkshopMovement::FSeats Seats;
    FVector BenchShift=FVector::ZeroVector;
    WorkshopMovement::EChair ChairState = WorkshopMovement::EChair::Home;
    float MouseSpeed = 1.f;
    Vectra::FWorkshopBindings Bindings;
    void SetWalking(bool bActive);
    void SetLook(float YawDegrees, float PitchDegrees);
    FVector EyeLocation() const;
    void SetVisitOffset(const FVector& Offset);

private:
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    FVector OfficeOrigin = FVector::ZeroVector;
    FVector2D WalkVelocity = FVector2D::ZeroVector;
    FVector2D KeyLookRate = FVector2D::ZeroVector;
    float LookYaw = 0.f;
    float LookPitch = 0.f;
    bool bSprint54=false;
    bool bWalking = false;
    bool bSkipMouseSample = false;

    void ApplyLook();
    void MoveInOffice(FVector2D Delta);
};
