#include "WorkshopPawn.h"
#include "GaragePlan44.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

#include "WorkshopMovement.h"

namespace WorkshopMovement
{
    // Integrate exponential acceleration over the frame to keep travel and key
    // turning consistent at different frame rates, including short taps.
    FVector2D Integrate(FVector2D& Rate, FVector2D Target, double Response, double Seconds)
    {
        const FVector2D Difference = Rate - Target;
        const double Decay = FMath::Exp(-Response * Seconds);
        Rate = Target + Difference * Decay;
        return Target * Seconds + Difference * ((1. - Decay) / Response);
    }
}

AWorkshopPawn::AWorkshopPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Body")));
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Camera->SetupAttachment(GetRootComponent());
    BaseEyeHeight = 75.f;
    Camera->SetRelativeLocation(FVector(0., 0., BaseEyeHeight));
    Camera->SetFieldOfView(87.f);
}

void AWorkshopPawn::BeginPlay()
{
    Super::BeginPlay();
    Bindings.Load();
    OfficeOrigin = GetActorLocation() - SpawnOffset();
}

void AWorkshopPawn::SetWalking(bool bActive)
{
    if (bActive == bWalking) return;
    bWalking = bActive;
    WalkVelocity = FVector2D::ZeroVector;
    KeyLookRate = FVector2D::ZeroVector;
    bSkipMouseSample = true; // Discard cursor recentering when the viewport captures the mouse.
    SetActorTickEnabled(bActive);
    if (bActive) ApplyLook();
}

FVector AWorkshopPawn::EyeLocation() const
{
    // Reach tests are always at the accepted location, independent of view lag.
    if(bVisitControlled) return GetActorLocation()+FVector(0.,0.,BaseEyeHeight);
    return Camera->GetComponentLocation();
}

void AWorkshopPawn::SetVisitOffset(const FVector& Offset)
{
    if(!bVisitControlled) return;
    Camera->SetRelativeLocation(FVector(0.,0.,BaseEyeHeight)+GetActorQuat().UnrotateVector(Offset));
}

void AWorkshopPawn::SetLook(float YawDegrees, float PitchDegrees)
{
    KeyLookRate = FVector2D::ZeroVector;
    LookYaw = YawDegrees;
    LookPitch = PitchDegrees;
    ApplyLook();
}

void AWorkshopPawn::ApplyLook()
{
    LookYaw = FMath::UnwindDegrees(LookYaw);
    LookPitch = FMath::Clamp(LookPitch, -80.f, 80.f);
    SetActorRotation(FRotator(0., LookYaw, 0.));
    Camera->SetRelativeRotation(FRotator(LookPitch, 0., 0.));
    if (AController* PC = GetController())
        PC->SetControlRotation(FRotator(LookPitch, LookYaw, 0.));
}

void AWorkshopPawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!bWalking || !PC || DeltaSeconds <= 0.f) return;

    if(bInAlbum)
    {
        KeyLookRate=WalkVelocity=FVector2D::ZeroVector;
        bSkipMouseSample=true;
        return;
    }
    if(bUsingCamera) KeyLookRate=FVector2D::ZeroVector;
    const auto Axis = [this,PC](const FKey& Positive, const FKey& Negative)
    {
        const auto Down=[this,PC](const FKey& Key){
            if(bUsingCamera && (Key==EKeys::Left || Key==EKeys::Right || Key==EKeys::Down ||
                Key==EKeys::Up || Key==EKeys::G || Key==EKeys::Enter)) return false;
            return PC->IsInputKeyDown(Key);
        };
        return double(Down(Bindings.Key(Positive))) - double(Down(Bindings.Key(Negative)));
    };
    const FVector2D TurnTarget=bUsingCamera ? FVector2D::ZeroVector :
        FVector2D(Axis(EKeys::Right, EKeys::Left)*112.,Axis(EKeys::Up, EKeys::Down)*78.);
    const FVector2D Turn = WorkshopMovement::Integrate(KeyLookRate, TurnTarget, 24., DeltaSeconds);
    float MouseX = 0.f, MouseY = 0.f;
    if (!bSkipMouseSample) PC->GetInputMouseDelta(MouseX, MouseY);
    bSkipMouseSample = false;
    // Mouse deltas already include Unreal's sensitivity and smoothing.
    LookYaw += float(Turn.X) + MouseX * 1.5f * MouseSpeed;
    LookPitch += float(Turn.Y) + MouseY * 1.5f * MouseSpeed;
    ApplyLook();

    const FVector2D Keys(Axis(EKeys::W, EKeys::S), Axis(EKeys::D, EKeys::A));
    const double Speed = PC->IsInputKeyDown(Bindings.Key(EKeys::LeftShift)) ? 330. : 205.;
    const FVector2D Target = Keys.GetSafeNormal().GetRotated(LookYaw) * Speed;
    if (bVisitControlled)
    {
        VisitIntent=Target/330.;
        return; // The host resolves travel. The view still turns locally.
    }
    MoveInOffice(WorkshopMovement::Integrate(WalkVelocity, Target, Keys.IsZero() ? 24. : 16., DeltaSeconds));
}

void AWorkshopPawn::MoveInOffice(FVector2D Delta)
{
    if (Delta.IsNearlyZero()) return;
    if(bGarage44)
    {
        FVector Inside=GetActorLocation()-GarageOrigin44();
        Vectra::FGaragePlan44::Move(Inside.X,Inside.Y,Delta.X,Delta.Y,GarageCart45);
        SetActorLocation(GarageOrigin44()+Inside);
        return;
    }
    const FVector Local=GetActorLocation()-OfficeOrigin;
    WorkshopMovement::FTravel Travel{Local.X,Local.Y};
    Travel.Move(Delta.X,Delta.Y,bBalconyAccess,bCourtAccess,bHoldingBall,ChairState,bHasBench,BenchShift.X,BenchShift.Y,DeskX,BenchYaw,&Seats,MoveInBits);
    if (Travel.BlockedX) WalkVelocity.X=0.;
    if (Travel.BlockedY) WalkVelocity.Y=0.;
    SetActorLocation(OfficeOrigin+FVector(Travel.X,Travel.Y,90.-Travel.Drop()));
}
