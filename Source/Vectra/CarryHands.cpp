#include "CarryHands.h"
#include "KitchenGeometry.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace Vectra::CarryHandsDetail
{
    struct FSection { FVector At; double W, H; };

    static void Sweep(KitchenGeometry::FShape& Shape, std::initializer_list<FSection> Rows, bool bMirrorY)
    {
        constexpr int32 Sides = 22;
        const int32 BaseVert = Shape.Points.Num();
        const int32 Last = int32(Rows.size()) - 1;
        const FSection* Row = Rows.begin();
        // The palm and sleeve are swept toward the wrist (-X), unlike the fingers.
        // A near-180 degree transport from +X used to rotate the palm edge-on,
        // leaving the thumb and little finger visibly detached from their bases.
        FVector Axis = Row[1].At.X<Row[0].At.X ? -FVector::ForwardVector : FVector::ForwardVector;
        FVector Wide = FVector::RightVector;
        for (int32 I = 0; I <= Last; ++I)
        {
            const auto& A = Row[FMath::Max(0, I - 1)];
            const auto& B = Row[FMath::Min(Last, I + 1)];
            FVector AtA = A.At, AtB = B.At, At = Row[I].At;
            if (bMirrorY) { AtA.Y = -AtA.Y; AtB.Y = -AtB.Y; At.Y = -At.Y; }
            const FVector Delta = AtB - AtA;
            const FVector Next = Delta.GetSafeNormal();
            if (!Next.IsNearlyZero())
            {
                Wide = FQuat::FindBetweenNormals(Axis, Next).RotateVector(Wide);
                Axis = Next;
            }
            const FVector Across = Axis ^ Wide;
            for (int32 J = 0; J <= Sides; ++J)
            {
                const double Angle = J * 2. * UE_DOUBLE_PI / Sides;
                const double C = FMath::Cos(Angle), S = FMath::Sin(Angle);
                const FVector Rim = Wide * (C * Row[I].W) + Across * (S * Row[I].H);
                const FVector N = (Wide * (C * Row[I].H) + Across * (S * Row[I].W)).GetSafeNormal();
                Shape.Vertex(At + Rim, N, Axis ^ N, J, Sides, I);
            }
        }
        for(int32 J=1;J<Sides-1;++J)
        {
            const int32 End=BaseVert+Last*(Sides+1);
            Shape.Indices.Append({BaseVert,BaseVert+J,BaseVert+J+1,End,End+J+1,End+J});
        }
    }

    static UMaterialInstanceDynamic* MakeMat(AActor* Owner, UMaterialInterface* Paint,
                                              FLinearColor Tone, float Rough, float Slot, float Detail, float Emit)
    {
        auto* M = UMaterialInstanceDynamic::Create(Paint, Owner);
        M->SetVectorParameterValue(TEXT("Color"), Tone);
        M->SetScalarParameterValue(TEXT("Roughness"), Rough);
        M->SetScalarParameterValue(TEXT("Detail"), Detail);
        M->SetScalarParameterValue(TEXT("SurfaceSlot"), Slot);
        M->SetScalarParameterValue(TEXT("Metallic"), 0.f);
        M->SetScalarParameterValue(TEXT("Emission"), Emit);
        return M;
    }

    static void BuildOneSide(AActor* OwnerOffice, UMaterialInterface* Paint, bool bLeft, FCarryHandsRig::FSide& Out)
    {
        if (!OwnerOffice || !OwnerOffice->GetWorld() || !Paint) return;
        AActor* Hand = OwnerOffice->GetWorld()->SpawnActor<AActor>();
        if (!Hand) return;
        auto* Root = NewObject<USceneComponent>(Hand);
        Root->SetMobility(EComponentMobility::Movable);
        Hand->SetRootComponent(Root);
        Root->RegisterComponent();
        Hand->SetActorHiddenInGame(true);

        // Local space (Right hand): palm faces inward (-Y), fingers extend toward +X,
        // wrist & woven sleeve exit backward toward -X / +Y / -Z.
        KitchenGeometry::FShape PalmSkin, Sleeve, ThumbSkin, ThumbNail, FingerSkin, FingerNail;
        const bool M = bLeft;

        // Sculpted anatomical palm & tapered forearm wrist.
        Sweep(PalmSkin, {
            {{3.1, 0.11, 0.05}, 1.13, 3.50},
            {{1.6, 0.18, 0.02}, 1.38, 3.38},
            {{0.0, 0.22, -0.05}, 1.56, 3.45},
            {{-2.4, 0.30, -0.35}, 1.68, 3.22},
            {{-5.2, 0.52, -0.78}, 1.84, 2.98},
            {{-8.4, 0.85, -1.28}, 2.08, 3.06},
            {{-11.6, 1.25, -1.85}, 2.34, 3.28},
        }, M);
        // Dark-charcoal woven jacket sleeve cuff.
        Sweep(Sleeve, {
            {{-10.4, 1.05, -1.62}, 2.65, 3.55},
            {{-15.2, 1.85, -2.55}, 3.12, 4.08},
            {{-24.2, 3.45, -4.45}, 3.68, 4.68},
        }, M);

        // Pivots for articulated thumb & 4 fingers seated cleanly INSIDE the palm.
        auto* ThumbPivot = NewObject<USceneComponent>(Hand);
        ThumbPivot->SetupAttachment(Root);
        ThumbPivot->SetMobility(EComponentMobility::Movable);
        ThumbPivot->SetRelativeLocation(FVector(-1.2, M ? 0.65 : -0.65, 2.2));
        ThumbPivot->RegisterComponent();

        Sweep(ThumbSkin, {
            {{-1.2, 0.36, -0.68}, 1.42, 1.32},
            {{0.4, -0.20, 0.10}, 1.18, 1.06},
            {{2.0, -0.62, 0.68}, 0.92, 0.82},
            {{3.5, -0.88, 0.86}, 0.80, 0.72},
            {{4.9, -0.96, 0.86}, 0.72, 0.64},
            {{5.9, -0.90, 0.78}, 0.60, 0.52},
            {{6.5, -0.78, 0.68}, 0.18, 0.18},
        }, M);
        Sweep(ThumbNail, {
            {{5.55, -1.32, 1.08}, 0.06, 0.10},
            {{5.95, -1.28, 1.04}, 0.11, 0.32},
            {{6.28, -1.20, 0.98}, 0.07, 0.22},
        }, M);

        auto* FingersPivot = NewObject<USceneComponent>(Hand);
        FingersPivot->SetupAttachment(Root);
        FingersPivot->SetMobility(EComponentMobility::Movable);
        FingersPivot->SetRelativeLocation(FVector(1.5, M ? -0.10 : 0.10, 0.0));
        FingersPivot->RegisterComponent();

        // Four tapered anatomical fingers embedded smoothly into the palm knuckle ridge.
        const double FingerLen[4] = {6.6, 7.3, 6.8, 5.5};
        for (int32 F = 0; F < 4; ++F)
        {
            const double Z = 2.48 - F * 1.66;
            const double R = 0.86 - F * 0.05;
            const double L = FingerLen[F];
            Sweep(FingerSkin, {
                {{-1.1, 0.05, Z}, R * 1.18, R * 1.08},
                {{0.2, 0.00, Z}, R * 1.10, R * 1.00},
                {{L * .30, -0.24, Z}, R * 0.98, R * 0.90},
                {{L * .52, -0.56, Z}, R * 1.00, R * 0.90},
                {{L * .74, -0.96, Z}, R * 0.86, R * 0.78},
                {{L * .92, -1.28, Z}, R * 0.76, R * 0.68},
                {{L, -1.42, Z}, 0.16, 0.16},
            }, M);
            Sweep(FingerNail, {
                {{L * .80, -0.92, Z}, 0.06, R * 0.28},
                {{L * .89, -1.06, Z}, 0.10, R * 0.42},
                {{L * .96, -1.16, Z}, 0.06, R * 0.28},
            }, M);
        }

        // Match Phone3D.cpp warm natural skin (slightly deeper albedo so sunlit hands don't wash out).
        auto* SkinMat = MakeMat(Hand, Paint, {.54f, .30f, .20f}, .62f, 11.f, .06f, .01f);
        auto* NailMat = MakeMat(Hand, Paint, {.66f, .44f, .34f}, .32f, 0.f, .04f, .01f);
        auto* SleeveMat = MakeMat(Hand, Paint, {.08f, .105f, .115f}, .88f, 0.f, .45f, 0.f);

        KitchenGeometry::FBuilder Maker{Hand, Paint, nullptr};
        auto Mount = [&](USceneComponent* Parent, UMaterialInstanceDynamic* Mat, const KitchenGeometry::FShape& Shape)
        {
            if (Shape.Points.IsEmpty()) return;
            auto* Mesh = Maker.Skin(Parent, Mat, Shape);
            Mesh->SetCastShadow(false);
            Mesh->SetLightingChannels(true, true, true);
        };
        Out.Look.Hand=SkinMat;
        Out.Look.Nail=NailMat;
        Out.Look.Cuff=SleeveMat;
        Mount(Root, SkinMat, PalmSkin);
        Mount(Root, SleeveMat, Sleeve);
        Mount(ThumbPivot, SkinMat, ThumbSkin);
        Mount(ThumbPivot, NailMat, ThumbNail);
        Mount(FingersPivot, SkinMat, FingerSkin);
        Mount(FingersPivot, NailMat, FingerNail);

        Out.Actor = Hand;
        Out.Root = Root;
        Out.ThumbPivot = ThumbPivot;
        Out.FingersPivot = FingersPivot;
    }

    static void UpdateSide(FCarryHandsRig::FSide& Side, UCameraComponent* Eyes, bool bShow,
                           const FVector& TargetPos, const FRotator& TargetRot, float TargetOpen,
                           double Lens, bool bLeft, float Delta, bool bReducedMotion, bool bOrganizer)
    {
        if (!Side.Actor || !Eyes) return;
        const float WantRaise = bShow ? 1.f : 0.f;
        Side.Raise = bReducedMotion ? WantRaise : FMath::FInterpConstantTo(Side.Raise, WantRaise, FMath::Max(Delta, 0.f), 5.2f);
        if (Side.Raise <= 0.005f)
        {
            if (!Side.Actor->IsHidden()) Side.Actor->SetActorHiddenInGame(true);
            Side.bInit = false;
            return;
        }
        if (Side.Root->GetAttachParent() != Eyes)
            Side.Root->AttachToComponent(Eyes, FAttachmentTransformRules::SnapToTargetNotIncludingScale);

        const FVector SafeTarget(FMath::Max(14.5, TargetPos.X), TargetPos.Y, TargetPos.Z);
        if (!Side.bInit || bReducedMotion)
        {
            Side.Pos = SafeTarget;
            Side.Rot = TargetRot;
            Side.Openness = TargetOpen;
            Side.bInit = true;
        }
        else
        {
            Side.Pos = FMath::VInterpTo(Side.Pos, SafeTarget, Delta, 14.f);
            Side.Rot = FMath::RInterpTo(Side.Rot, TargetRot, Delta, 14.f);
            Side.Openness = FMath::FInterpTo(Side.Openness, TargetOpen, Delta, 12.f);
        }

        const float S = bReducedMotion ? Side.Raise : Side.Raise * Side.Raise * (3.f - 2.f * Side.Raise);
        // The wide parts carrier is already at eye height during pickup.
        // Approach the lip from outside instead of passing up through it.
        const FVector Lowered(24.0, (bLeft ? -16.5 : 16.5) * Lens, -27.5 * Lens);
        const double Away=1.-S;
        Side.Actor->SetActorRelativeLocation(bOrganizer ?
            Side.Pos+FVector(-9.*Away,(bLeft ? -6. : 6.)*Away,-9.*FMath::Square(FMath::Square(Away))) :
            FMath::Lerp(Lowered, Side.Pos, S));
        Side.Actor->SetActorRelativeRotation(bOrganizer ? Side.Rot :
            FMath::Lerp(FRotator(-22.f, bLeft ? 18.f : -18.f, 0.f), Side.Rot, S));

        // Curl fingers & thumb gently based on grip openness (0 closed, 1 open).
        const float YawSign = bLeft ? -1.f : 1.f;
        const float FingerCurl = FMath::Lerp(-52.f, 6.f, FMath::Clamp(Side.Openness, 0.f, 1.f)) * YawSign;
        const float ThumbCurl = (bOrganizer ? -28.f :
            FMath::Lerp(-32.f, 14.f, FMath::Clamp(Side.Openness, 0.f, 1.f))) * YawSign;
        if (Side.FingersPivot) Side.FingersPivot->SetRelativeRotation(FRotator(0.f, FingerCurl, 0.f));
        if (Side.ThumbPivot) Side.ThumbPivot->SetRelativeRotation(FRotator(0.f, ThumbCurl, bLeft ? 10.f : -10.f));

        if (Side.Actor->IsHidden()) Side.Actor->SetActorHiddenInGame(false);
    }
}

void Vectra::FCarryHandsRig::Build(AActor* OwnerOffice, UMaterialInterface* Paint)
{
    CarryHandsDetail::BuildOneSide(OwnerOffice, Paint, true, Left);
    CarryHandsDetail::BuildOneSide(OwnerOffice, Paint, false, Right);
}

void Vectra::FCarryHandsRig::Hide()
{
    Left.Raise = Right.Raise = 0.f;
    Left.bInit = Right.bInit = false;
    PlaceTimer = 0.f;
    if (Left.Actor && !Left.Actor->IsHidden()) Left.Actor->SetActorHiddenInGame(true);
    if (Right.Actor && !Right.Actor->IsHidden()) Right.Actor->SetActorHiddenInGame(true);
}

void Vectra::FCarryHandsRig::Update(UCameraComponent* Eyes, double Now, float Delta, const FCarryHandsInput& Input)
{
    if (!Eyes) return;
    if (Input.bTriggerPlace && !Input.bReducedMotion) PlaceTimer = 0.28f;
    else if (Input.bReducedMotion) PlaceTimer = 0.f;
    else if (PlaceTimer > 0.f) PlaceTimer = FMath::Max(0.f, PlaceTimer - FMath::Max(Delta, 0.f));

    EHandGrip Grip = Input.Grip;
    if (Grip == EHandGrip::None && PlaceTimer > 0.f) Grip = EHandGrip::PlaceGesture;
    if (Grip != EHandGrip::None && Grip != EHandGrip::PlaceGesture) LastGrip = Grip;

    const double Lens = FMath::Tan(FMath::DegreesToRadians(double(Eyes->FieldOfView) * .5)) / .94896;
    const double Sway = Input.bReducedMotion ? 0. : FMath::Sin(Now * 1.45) * .16;
    const double Bob = Input.bReducedMotion ? 0. : FMath::Cos(Now * .95) * .12;

    bool ShowL = false, ShowR = false;
    FVector PosL(28., -13., -12.), PosR(28., 13., -12.);
    FRotator RotL(8., 14., -8.), RotR(8., -14., 8.);
    float OpenL = 0.35f, OpenR = 0.35f;

    const FVector Anchor = Input.bUseItemAnchor ? Input.ItemLocalToEyes.GetLocation() : FVector(34., 0., -15.);
    const FVector Half = Input.ItemHalf;
    const bool bOrganizer=Grip==EHandGrip::BoxCradle && Input.bUseItemAnchor &&
        Half.Equals(FVector(15.,22.,2.58),.01);

    switch (Grip)
    {
    case EHandGrip::BoxCradle:
    {
        ShowL = ShowR = true;
        if(bOrganizer)
        {
            // Match the 44 cm mould. Fingers lie along the outside wall,
            // thumbs hook over the clear centre of the two label rails.
            // The organizer is rigidly camera-mounted, so lock the grip too.
            const double Spread=Half.Y+3.18;
            PosL=Anchor+FVector(-1.9,-Spread,-1.22);
            PosR=Anchor+FVector(-1.9, Spread,-1.22);
            RotL=FRotator(-4., 8.,-5.);
            RotR=FRotator(-4.,-8., 5.);
            OpenL=OpenR=.82f;
            break;
        }
        const double HY = FMath::Clamp(Half.Y > 1. ? Half.Y + 2.4 : 17.5, 13.0, 24.0);
        const double HZ = FMath::Clamp(Half.Z > 0.5 ? Half.Z * 0.58 + 0.6 : 3.8, 2.0, 8.2);
        PosL = FVector(FMath::Max(24., Anchor.X - 3.6), Anchor.Y - HY + Sway, Anchor.Z - HZ + Bob);
        PosR = FVector(FMath::Max(24., Anchor.X - 3.6), Anchor.Y + HY + Sway, Anchor.Z - HZ + Bob);
        RotL = FRotator(14.f, 18.f, -26.f);
        RotR = FRotator(14.f, -18.f, 26.f);
        OpenL = OpenR = 0.42f;
        break;
    }
    case EHandGrip::FlatTray:
    {
        ShowL = ShowR = true;
        const double HY = FMath::Clamp(Half.Y > 1. ? Half.Y + 2.2 : 17.2, 12.8, 22.0);
        const double HX = FMath::Clamp(Anchor.X - Half.X * 0.22, 22.0, 42.0);
        PosL = FVector(HX, Anchor.Y - HY + Sway, Anchor.Z - 2.2 + Bob);
        PosR = FVector(HX, Anchor.Y + HY + Sway, Anchor.Z - 2.2 + Bob);
        RotL = FRotator(4.f, 10.f, -12.f);
        RotR = FRotator(4.f, -10.f, 12.f);
        OpenL = OpenR = 0.52f;
        break;
    }
    case EHandGrip::HandleRight:
    {
        ShowR = true;
        const double HY = FMath::Max(3.4, Half.Y * 0.78 + 1.2);
        PosR = FVector(FMath::Max(20., Anchor.X - 2.2), Anchor.Y + HY + Sway, Anchor.Z - 1.4 + Bob);
        RotR = FRotator(6.f, -22.f, 10.f);
        OpenR = 0.12f;
        break;
    }
    case EHandGrip::PinchRight:
    {
        ShowR = true;
        PosR = FVector(FMath::Max(19., Anchor.X - 1.6), Anchor.Y + FMath::Max(3.0, Half.Y * 0.72 + 1.1) + Sway, Anchor.Z - 0.8 + Bob);
        RotR = FRotator(10.f, -26.f, 16.f);
        OpenR = 0.22f;
        break;
    }
    case EHandGrip::KeyRing:
    {
        ShowR=true;
        RotR=FRotator(9.,-41.,9.);
        OpenR=.69f;
        PosR=Anchor-RotR.RotateVector(FVector(5.3,-1.88,2.65));
        break;
    }
    case EHandGrip::PaintRoller:
    {
        ShowR = true;
        if (Input.bUseWorldTarget)
        {
            const FVector Local = Eyes->GetComponentTransform().InverseTransformPosition(Input.WorldTarget);
            PosR = FVector(FMath::Clamp(Local.X - 4., 18., 52.), FMath::Clamp(Local.Y + 2., -24., 26.), FMath::Clamp(Local.Z - 2., -22., 18.));
        }
        else PosR = FVector(30., 10. * Lens + Sway, -9. * Lens + Bob);
        RotR = FRotator(-18.f, -14.f, 8.f);
        OpenR = 0.08f;
        break;
    }
    case EHandGrip::BallRight:
    {
        ShowR = true;
        PosR = FVector(FMath::Max(24., Anchor.X - 3.2), Anchor.Y + 12.2 + Sway, Anchor.Z - 2.4 + Bob);
        RotR = FRotator(12.f, -28.f, 22.f);
        OpenR = 0.62f;
        break;
    }
    case EHandGrip::PlaceGesture:
    {
        const float P = 1.f - PlaceTimer / 0.28f;
        const float Push = FMath::Sin(P * UE_PI) * 5.5f;
        ShowL = ShowR = true;
        PosL = FVector(28. + Push, -13.5, -13. - P * 2.5);
        PosR = FVector(28. + Push, 13.5, -13. - P * 2.5);
        RotL = FRotator(-8.f, 14.f, -12.f);
        RotR = FRotator(-8.f, -14.f, 12.f);
        OpenL = OpenR = 0.90f;
        break;
    }
    default:
        break;
    }

    CarryHandsDetail::UpdateSide(Left, Eyes, ShowL, PosL, RotL, OpenL, Lens, true, Delta, Input.bReducedMotion,bOrganizer);
    CarryHandsDetail::UpdateSide(Right, Eyes, ShowR, PosR, RotR, OpenR, Lens, false, Delta, Input.bReducedMotion || Grip==EHandGrip::KeyRing,bOrganizer);
}
