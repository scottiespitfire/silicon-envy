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
        double Arc=0.;
        for (int32 I = 0; I <= Last; ++I)
        {
            if(I) Arc+=(Row[I].At-Row[I-1].At).Size();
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
            const double Run=FMath::Max(.001,Delta.Size());
            for (int32 J = 0; J <= Sides; ++J)
            {
                const double Angle = J * 2. * UE_DOUBLE_PI / Sides;
                const double C = FMath::Cos(Angle), S = FMath::Sin(Angle);
                const FVector Rim = Wide * (C * Row[I].W) + Across * (S * Row[I].H);
                // The normal follows the taper into the fingertip and the
                // fabric folds. A radial normal lights every end like a tube.
                const FVector Radial=Wide*(C*Row[I].H)+Across*(S*Row[I].W);
                const FVector Slope=Wide*(C*(B.W-A.W))+Across*(S*(B.H-A.H));
                const FVector N=(Radial-Axis*((Radial|Slope)/Run)).GetSafeNormal();
                Shape.Vertex(At + Rim, N, (Axis ^ N).GetSafeNormal(), J, Sides, I);
                // Keep fine pores and weft continuous through tightly spaced
                // rows at knuckles, nails and the cuff.
                Shape.UV.Last().Y=Arc*.081;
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

    // In palm space X points along the fingers, -Y faces the object. Each
    // grip has its own contact centre and phalange arcs. Build once, then
    // rigidly attach the selected skin to the actual animated prop.
    static FVector Seat50(EKitchenHold Pose)
    {
        if(Pose==EKitchenHold::Mug) return {3.75,-3.46,2.31};
        if(Pose==EKitchenHold::Pan) return {3.62,-3.48,1.67};
        return {3.21,-2.32,1.14};
    }

    static void Sculpt50(EKitchenHold Pose,bool Mirror,KitchenGeometry::FShape& Skin,
                         KitchenGeometry::FShape& Nails,KitchenGeometry::FShape& Lines)
    {
        const bool Mug=Pose==EKitchenHold::Mug,Pan=Pose==EKitchenHold::Pan;
        const bool Pack=Pose==EKitchenHold::Pouch;
        const auto Seat=Seat50(Pose);
        // Thenar pad, metacarpal, flexed IP joint and flattened contact pad.
        const FVector End=Mug ? FVector(3.46,-3.93,4.20) : Pan ? FVector(4.08,-3.97,3.02) :
            Pack ? FVector(-.37,-4.16,1.66) : FVector(.58,-4.10,1.32);
        const FVector Knuckle=Pack || Pose==EKitchenHold::Tank ? FVector(-1.65,-2.84,2.34) :
            FVector(1.03,-2.68,3.84);
        const FVector Mid=FMath::Lerp(Knuckle,End,.52)+FVector(0.,-.08,.17);
        Sweep(Skin,{
            {{-3.79,-.34,1.21},.72,.86},{{-2.84,-.78,1.86},1.15,1.32},
            {{-1.93,-1.24,2.38},1.14,1.36},
            {FMath::Lerp(FVector(-1.93,-1.24,2.38),Knuckle,.55),1.01,1.04},
            {Knuckle,.99,.92},{Mid,.86,.78},{FMath::Lerp(Mid,End,.62),.84,.71},
            {End,.70,.60},{End+(End-Mid).GetSafeNormal()*.36,.39,.33},
            {End+(End-Mid).GetSafeNormal()*.47,.08,.06}},Mirror);
        const auto TipNormal=FVector::UpVector;
        const auto ThumbAxis=(End-Mid).GetSafeNormal();
        const auto Bed=(TipNormal-ThumbAxis*ThumbAxis.Z).GetSafeNormal();
        Sweep(Nails,{{Mid+Bed*.72,.16,.045},{Mid+ThumbAxis*.25+Bed*.725,.47,.078},
            {End-ThumbAxis*.14+Bed*.64,.43,.073},{End+Bed*.566,.27,.055}},Mirror);
        for(int32 I=0;I<4;++I)
        {
            const double Z=2.45-1.61*I;
            const double R=.845-.048*I;
            const double Length=I==0 ? 0. : I==1 ? .39 : I==2 ? .08 : -.78;
            // The small espresso loop takes one finger. The three lower
            // pads curl against its underside. The pan is supported below.
            const double H=Mug ? (I==0 ? Seat.Z : .14-1.31*(I-1)) :
                Pan ? Z-2.12+.29*I : Z-.27;
            const FVector PIP=Mug ? FVector(5.01+Length,-1.04,Z-.12) :
                Pan ? FVector(4.56+Length,-1.17,Z-1.32) :
                FVector(5.19+Length,-.52,Z+.06);
            const FVector DIP=Mug ? FVector(5.04+Length,-3.41,H) :
                Pan ? FVector(4.82+Length,-3.56,H) :
                Pack ? FVector(6.76+Length,-2.22,H) : FVector(7.01+Length,-1.01,H);
            const FVector Tip=Mug ? FVector(3.54+.52*Length,I==0 ? -4.65 : -4.42,H+.03) :
                Pan ? FVector(4.03+Length,-5.29,H+.72) :
                Pack ? FVector(6.67+.82*Length,-4.04,H+.19) : FVector(8.53+Length,-1.55,H-.08);
            const FVector Start(1.58,.03,Z),Along=(Tip-DIP).GetSafeNormal();
            const FVector N=(-Along.Y*FVector::ForwardVector+Along.X*FVector::RightVector).GetSafeNormal();
            Sweep(Skin,{{{.11,.04,Z*.91},R*1.09,R*1.16},{Start,R*1.16,R*1.05},
                {FMath::Lerp(Start,PIP,.42),R*1.01,R*.97},{FMath::Lerp(Start,PIP,.83),R*.99,R*.92},
                {PIP,R*1.03,R*.98},{FMath::Lerp(PIP,DIP,.21),R*.97,R*.91},
                {FMath::Lerp(PIP,DIP,.74),R*.87,R*.8},{DIP,R*.91,R*.86},
                {DIP+Along*.37,R*.81,R*.76},{Tip-Along*.31,R*.79,R*.73},
                {Tip,R*.74,R*.67},{Tip+Along*.32,R*.48,R*.45},
                {Tip+Along*.46,R*.14,R*.14}},Mirror);
            Sweep(Nails,{{Tip-Along*.92+N*R*.7,.06,R*.2},
                {Tip-Along*.71+N*R*.77,.09,R*.44},{Tip-Along*.14+N*R*.72,.081,R*.43},
                {Tip+Along*.094+N*R*.63,.066,R*.29}},Mirror);
            const auto Axis=(DIP-Start).GetSafeNormal();
            const auto Ridge=(FVector::UpVector^Axis).GetSafeNormal();
            const auto Peak=PIP+Ridge*R*.995;
            Sweep(Lines,{{Peak-Axis*.11,.021,R*.14},{Peak,.039,R*.33},{Peak+Axis*.08,.027,R*.21}},Mirror);
        }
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
        KitchenGeometry::FShape PalmSkin, Cuff, Sleeve, ThumbSkin, ThumbNail, FingerSkin[2], FingerNail[2], Creases[2];
        const bool M = bLeft;

        // Sculpted anatomical palm & tapered forearm wrist.
        Sweep(PalmSkin, {
            {{2.55, 0.04, 0.05}, .92, 3.16},
            {{1.6, 0.18, 0.02}, 1.38, 3.38},
            {{0.0, 0.22, -0.05}, 1.56, 3.45},
            {{-2.4, 0.30, -0.35}, 1.68, 3.22},
            {{-5.2, 0.52, -0.78}, 1.84, 2.98},
            {{-8.4, 0.85, -1.28}, 2.08, 3.06},
            // End the wrist inside the stitched band, even at full flexion.
            {{-9.60, .98, -1.48}, 2.16, 3.11},
            {{-10.35, 1.05, -1.61}, 1.96, 2.77},
        }, M);
        // Flesh at the base of the thumb fills the web as the thumb opposes
        // the fingers. Leave a shallow notch above the wrist bone.
        Sweep(PalmSkin, {
            {{.94,-.62,1.75},.49,.58},
            {{-.34,-.75,1.96},.84,1.22},
            {{-1.6,-.70,1.85},.98,1.46},
            {{-3.2,-.41,1.38},.87,1.28},
            {{-5.5,.08,.74},.54,.81},
        }, M);
        // The stitched cuff stays on the wrist when the forearm bends.
        Sweep(Cuff, {
            {{-9.26,.94,-1.43}, 2.34,3.14},
            {{-9.44,.96,-1.47}, 2.59,3.43},
            {{-9.62,.98,-1.50}, 2.57,3.41},
            {{-9.77,1.,-1.53}, 2.47,3.32},
            {{-10.78,1.14,-1.72}, 2.65,3.53},
            {{-11.10,1.17,-1.78}, 2.77,3.61},
            {{-11.42,1.21,-1.83}, 2.66,3.50},
            {{-12.11,1.32,-1.95}, 2.31,2.95},
            {{-12.75,1.43,-2.07}, 1.66,2.21},
            {{-13.07,1.48,-2.14}, .81,1.23},
        }, M);
        auto* SleevePivot = NewObject<USceneComponent>(Hand);
        SleevePivot->SetupAttachment(Root);
        SleevePivot->SetMobility(EComponentMobility::Movable);
        SleevePivot->SetRelativeLocation({-10.4,M ? -1.05 : 1.05,-1.62});
        SleevePivot->SetRelativeRotation(FRotator(11.4,M ? 9.9 : -9.9,0.));
        SleevePivot->RegisterComponent();
        Sweep(Sleeve, {
            {{0.,0.,0.},2.44,3.23},
            {{-1.42,0.,0.},2.94,3.77},
            {{-2.18,0.,0.},3.08,3.94},
            {{-3.12,0.,0.},2.99,3.84},
            {{-5.04,0.,0.},3.21,4.12},
            {{-10.76,0.,-.12},3.91,4.53},
            {{-12.05,0.,-.14},4.04,4.66},
            {{-12.7,0.,-.11},3.87,4.53},
            {{-13.28,0.,-.04},4.12,4.71},
            {{-14.3,0.,0.},3.92,4.52},
            {{-14.86,0.,0.},3.55,4.07},
            {{-15.28,0.,0.},2.58,2.85},
            {{-15.53,0.,0.},.8,.97},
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
            {{5.9, -0.90, 0.78}, 0.64, 0.56},
            {{6.26, -0.84, 0.72}, 0.49, 0.43},
            {{6.5, -0.78, 0.68}, 0.18, 0.18},
        }, M);
        Sweep(ThumbNail, {
            {{4.96, -.96, 1.46}, .16, .05},
            {{5.22, -.96, 1.45}, .44, .10},
            {{5.95, -.90, 1.31}, .41, .11},
            {{6.22, -.84, 1.16}, .28, .07},
        }, M);

        auto* FingersPivot = NewObject<USceneComponent>(Hand);
        FingersPivot->SetupAttachment(Root);
        FingersPivot->SetMobility(EComponentMobility::Movable);
        FingersPivot->SetRelativeLocation(FVector(1.5, M ? -0.10 : 0.10, 0.0));
        FingersPivot->RegisterComponent();

        // Ring and little fingers share a second knuckle arc. They settle
        // before the index and middle fingers and can support a pinch.
        auto* SupportPivot=NewObject<USceneComponent>(Hand);
        SupportPivot->SetupAttachment(FingersPivot);
        SupportPivot->SetMobility(EComponentMobility::Movable);
        SupportPivot->RegisterComponent();
        // Four tapered anatomical fingers embedded smoothly into the palm knuckle ridge.
        const double FingerLen[4] = {6.6, 7.3, 6.8, 5.5};
        for (int32 F = 0; F < 4; ++F)
        {
            const double Z = 2.48 - F * 1.66;
            const double R = 0.86 - F * 0.05;
            const double L = FingerLen[F];
            const double Bend = 1.34 + .25 * F;
            Sweep(FingerSkin[F/2], {
                {{-1.1, 0.05, Z}, R * 1.18, R * 1.08},
                {{0.2, 0.00, Z}, R * 1.10, R * 1.00},
                {{L * .30, -0.24, Z}, R * 0.98, R * 0.90},
                {{L * .49, -.48, Z}, R * 1.02, R * .94},
                {{L * .54, -.52, Z}, R * .96, R * .87},
                {{L * .59, -.62, Z}, R * .96, R * .86},
                {{L * .74, -Bend*.69, Z}, R * .86, R * .78},
                {{L * .84, -Bend*.81, Z}, R * .81, R * .74},
                {{L * .92, -Bend*.90, Z}, R * .76, R * .68},
                {{L * .977, -Bend*.97, Z}, R * .54, R * .49},
                {{L, -Bend, Z}, R * .22, R * .19},
            }, M);
            // Low relief at the knuckle, built once in finger space. The
            // crease uses the founder's complexion, including after a change.
            Sweep(Creases[F/2],{
                {{L*.523,-.51+R*.91,Z},.022,R*.15},
                {{L*.541,-.52+R*.94,Z},.043,R*.26},
                {{L*.552,-.54+R*.9,Z},.026,R*.16},
            },M);
            Sweep(FingerNail[F/2], {
                {{L * .79, -Bend*.75+R*.78, Z}, .07, R*.22},
                {{L * .84, -Bend*.81+R*.77, Z}, .11, R*.44},
                {{L * .92, -Bend*.90+R*.71, Z}, .12, R*.44},
                {{L * .97, -Bend*.96+R*.57, Z}, .07, R*.31},
            }, M);
        }

        // Match Phone3D.cpp warm natural skin (slightly deeper albedo so sunlit hands don't wash out).
        auto* SkinMat = MakeMat(Hand, Paint, {.54f, .30f, .20f}, .65f, 11.f, .27f, .005f);
        auto* CreaseMat = MakeMat(Hand, Paint, {.405f,.225f,.15f}, .65f, 11.f, .09f, .01f);
        auto* NailMat = MakeMat(Hand, Paint, {.66f, .44f, .34f}, .43f, 11.f, .09f, .005f);
        auto* SleeveMat = MakeMat(Hand, Paint, {.08f, .105f, .115f}, .87f, 2.f, .45f, 0.f);
        SleeveMat->SetScalarParameterValue(TEXT("Fabric"),.41f);

        KitchenGeometry::FBuilder Maker{Hand, Paint, nullptr};
        auto Mount = [&](USceneComponent* Parent, UMaterialInstanceDynamic* Mat, const KitchenGeometry::FShape& Shape)
        {
            if (Shape.Points.IsEmpty()) return;
            auto* Mesh = Maker.Skin(Parent, Mat, Shape);
            Mesh->SetCastShadow(false);
            Mesh->SetLightingChannels(true, true, true);
        };
        Out.Look.Hand=SkinMat;
        Out.Look.Crease=CreaseMat;
        Out.Look.Nail=NailMat;
        Out.Look.Cuff=SleeveMat;
        Mount(Root, SkinMat, PalmSkin);
        Mount(Root, SleeveMat, Cuff);
        Mount(SleevePivot, SleeveMat, Sleeve);
        // Two sleeves share a wrist pivot. Keep the elbow cap rounded and
        // overlap the forearm so the seam stays closed on a deep counter reach.
        KitchenGeometry::FShape Upper;
        Sweep(Upper,{
            {{1.6,0.,0.},1.2,1.2},
            {{1.1,0.,0.},3.35,3.6},
            {{0.,0.,0.},4.51,4.86},
            {{-1.36,0.,0.},4.83,5.09},
            {{-2.22,0.,0.},4.56,4.97},
            {{-4.4,0.,0.},4.96,5.31},
            {{-16.,0.,0.},5.42,5.79},
        },M);
        Mount(SleevePivot,SleeveMat,Upper);
        SleevePivot->GetChildComponent(1)->SetVisibility(false);
        Mount(ThumbPivot, SkinMat, ThumbSkin);
        Mount(ThumbPivot, NailMat, ThumbNail);
        for(int32 Pair=0;Pair<2;++Pair)
        {
            auto* Joint=Pair ? SupportPivot : FingersPivot;
            Mount(Joint,SkinMat,FingerSkin[Pair]);
            Mount(Joint,CreaseMat,Creases[Pair]);
            Mount(Joint,NailMat,FingerNail[Pair]);
        }
        for(int32 I=1;I<int32(EKitchenHold::Count);++I)
        {
            const auto Pose=EKitchenHold(I);
            if(bLeft && Pose!=EKitchenHold::Pan) continue;
            auto* Group=NewObject<USceneComponent>(Hand);
            Group->SetupAttachment(Root);
            Group->SetMobility(EComponentMobility::Movable);
            Group->RegisterComponent();
            KitchenGeometry::FShape Digits, Beds, Folds;
            Sculpt50(Pose,M,Digits,Beds,Folds);
            Mount(Group,SkinMat,Digits);
            Mount(Group,NailMat,Beds);
            Mount(Group,CreaseMat,Folds);
            Group->SetVisibility(false,true);
            Out.Grips[int32(Pose)]=Group;
        }

        Out.Actor = Hand;
        Out.Root = Root;
        Out.ThumbPivot = ThumbPivot;
        Out.FingersPivot = FingersPivot;
        Out.SupportPivot = SupportPivot;
        Out.SleevePivot = SleevePivot;
    }

    static void SelectGrip(FCarryHandsRig::FSide& Side,EKitchenHold Pose)
    {
        if(Side.ActivePose==Pose) return;
        if(auto* Prev=Side.Grips[int32(Side.ActivePose)]) Prev->SetVisibility(false,true);
        auto* Next=Side.Grips[int32(Pose)];
        if(Next) Next->SetVisibility(true,true);
        Side.FingersPivot->SetVisibility(!Next,true);
        Side.ThumbPivot->SetVisibility(!Next,true);
        Side.ActivePose=Pose;
    }

    static void Articulate(FCarryHandsRig::FSide& Side, bool bLeft, float Openness, bool bOrganizer,
                           float Pinch=0.f,float Support=0.f)
    {
        const float Sign = bLeft ? -1.f : 1.f;
        const float Open = FMath::Clamp(Openness, 0.f, 1.f);
        const float Curl = FMath::Lerp(-52.f, 6.f, Open) * Sign;
        const float Thumb = FMath::Lerp(bOrganizer ? -28.f : FMath::Lerp(-32.f, 14.f, Open),-63.f,Pinch) * Sign;
        Side.FingersPivot->SetRelativeRotation(FRotator(0., Curl, 0.));
        Side.SupportPivot->SetRelativeRotation(FRotator(0.,-Sign*Support,0.));
        Side.ThumbPivot->SetRelativeRotation(FRotator(-8.*Pinch, Thumb, (-10.f-18.f*Pinch) * Sign));
    }

    static void LiveContact(FCarryHandsRig::FSide& Side, bool bLeft, const FTransform& View,float ViewSlope,
                            const FHandContact& Contact)
    {
        if (!Side.Actor) return;
        Side.Raise = 0.f;
        Side.bInit = false;
        if (!Contact.bActive)
        {
            if (!Side.Actor->IsHidden()) Side.Actor->SetActorHiddenInGame(true);
            return;
        }

        // The sofa and walking camera can be metres apart during a blend.
        // Keep the finger pad locked in world space, including during a pour.
        if (Side.Root->GetAttachParent())
            Side.Root->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
        if(!Side.Root->GetComponentScale().Equals(FVector::OneVector)) Side.Root->SetWorldScale3D(FVector::OneVector);
        SelectGrip(Side,Contact.Pose);
        if(Contact.Pose==EKitchenHold::Free) Articulate(Side,bLeft,Contact.Openness,false,Contact.Pinch,6.f*Contact.Pinch);
        const double Sign = bLeft ? -1. : 1.;
        const FVector Local = View.InverseTransformPosition(Contact.Point);
        // Reach forward from the shoulder at a distant work surface. Keep
        // the end of the sleeve below even a square crop of the active FOV.
        const double Depth=FMath::Max(2.,(Local.X-40.)*.56);
        const double Clearance=6.2*FMath::Sqrt(1.+FMath::Square(double(ViewSlope)));
        const double Extend=FMath::SmoothStep(49.,86.,Local.X);
        const FVector Shoulder(Depth,Sign*FMath::Max(25.+17.*Extend,Sign*Local.Y*.52+9.),
            -FMath::Max(33.,Depth*ViewSlope+Clearance));
        const FVector Outward=FMath::Lerp(Local,Shoulder,.51)+FVector(0.,Sign*9.,4.);
        FVector Elbow=FMath::Lerp(Shoulder,Outward,Extend);
        if (Contact.SinkReach>0.f)
        {
            // A camera-space bend puts the elbow inside the pot when looking
            // down across the hob. Approach the basin from above its near lip.
            const FRotator Level(0.,(Contact.Point-View.GetLocation()).Rotation().Yaw,0.);
            const FVector Route=Level.RotateVector({-42.,Sign*17.,17.});
            Elbow=FMath::Lerp(Elbow,Local+View.InverseTransformVectorNoScale(Route),
                Contact.SinkReach*FMath::SmoothStep(54.,84.,Local.X)*.68);
        }
        const FRotator Reach = (Local-Elbow).Rotation();
        const FRotator Palm(FMath::Clamp(Reach.Pitch*.67,-23.,23.),
            Sign*FMath::Clamp(Sign*Reach.Yaw,-35.,11.),Sign*Contact.Roll);
        FQuat Hand = View.GetRotation()*Palm.Quaternion();
        FVector Pad = Side.FingersPivot->GetRelativeTransform().TransformPosition({3.58,-Sign*1.20,.78});
        if(Contact.Pose!=EKitchenHold::Free)
        {
            Pad=Seat50(Contact.Pose);
            Pad.Y*=Sign;
            const auto Out=Contact.Axis*Sign;
            // Use the horizontal tangent to the handle for +X. The wrist
            // stays on the outside of the rim as the camera pans.
            const auto Tangent=(Out^FVector::UpVector).GetSafeNormal();
            if(!Tangent.IsNearlyZero())
            {
                const auto Basis=FRotationMatrix::MakeFromXY(Tangent,Out).ToQuat();
                const double Blend=FMath::SmoothStep(-.53,.46,
                    Tangent.Dot(View.GetRotation().GetForwardVector()));
                Hand=FQuat::Slerp(Hand,Basis,Blend);
            }
        }
        const FVector Origin = Contact.Point-Hand.RotateVector(Pad);
        Side.Actor->SetActorLocationAndRotation(Origin,Hand);
        // The sleeve exits through the lower edge even for a deep sink reach.
        // Extend only along the cloth axis, preserving cuff and hand thickness.
        const FVector Arm = Hand.UnrotateVector(View.TransformPosition(Elbow)-Origin)
            -Side.SleevePivot->GetRelativeLocation();
        const FQuat Bend = FQuat::FindBetweenNormals(-FVector::ForwardVector, Arm.GetSafeNormal());
        Side.SleevePivot->SetRelativeRotation(Bend);
        auto* Forearm=Side.SleevePivot->GetChildComponent(0);
        auto* Upper=Side.SleevePivot->GetChildComponent(1);
        const double Length=FMath::Max(14.3,Arm.Size());
        Forearm->SetRelativeScale3D({Length/14.3,1.,1.});
        const FVector Back=Bend.UnrotateVector(Hand.UnrotateVector(View.TransformVector(Shoulder-Elbow)));
        const bool Visible=Back.SizeSquared()>4.;
        if (Visible)
        {
            const FQuat Turn=FQuat::FindBetweenNormals(-FVector::ForwardVector,Back.GetSafeNormal());
            Upper->SetRelativeTransform(FTransform(Turn,FVector(-Length,0.,0.),
                FVector(FMath::Max(.75,Back.Size()/16.),1.,1.)));
        }
        if (Upper->IsVisible()!=Visible) Upper->SetVisibility(Visible);
        if (Side.Actor->IsHidden()) Side.Actor->SetActorHiddenInGame(false);
    }

    static void ResetSleeve(FCarryHandsRig::FSide& Side,bool bLeft)
    {
        if (!Side.SleevePivot) return;
        SelectGrip(Side,EKitchenHold::Free);
        Side.SleevePivot->SetRelativeRotation(FRotator(11.4,bLeft ? 9.9 : -9.9,0.));
        Side.SleevePivot->GetChildComponent(0)->SetRelativeScale3D(FVector::OneVector);
        Side.SleevePivot->GetChildComponent(1)->SetVisibility(false);
    }

    static void UpdateSide(FCarryHandsRig::FSide& Side, UCameraComponent* Eyes, bool bShow,
                           const FVector& TargetPos, const FRotator& TargetRot, float TargetOpen,
                           double Lens, bool bLeft, float Delta, bool bReducedMotion, bool bOrganizer,
                           EHandGrip Grip, bool Anchored, double Projection)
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

        // Use the same near-wall projection as the parcel, including the
        // wrist and sleeve. Otherwise the tips drift through a tucked card.
        if(bShow && !Side.Root->GetRelativeScale3D().Equals(FVector(Projection)))
            Side.Root->SetRelativeScale3D(FVector(Projection));
        const FVector SafeTarget(FMath::Max(14.5*Projection, TargetPos.X), TargetPos.Y, TargetPos.Z);
        if (!Side.bInit || bReducedMotion || (bShow && Anchored))
        {
            Side.Pos = SafeTarget;
            Side.Rot = TargetRot;
            Side.Openness = TargetOpen;
            Side.bInit = true;
        }
        else if (bShow)
        {
            Side.Pos = FMath::VInterpTo(Side.Pos, SafeTarget, Delta, 14.f);
            Side.Rot = FMath::RInterpTo(Side.Rot, TargetRot, Delta, 14.f);
            Side.Openness = FMath::FInterpTo(Side.Openness, TargetOpen, Delta, 12.f);
        }

        const float S=FMath::SmoothStep(0.f,1.f,Side.Raise);
        const double Sign=bLeft ? -1. : 1.;
        const double Away=1.-S;
        const bool Cradle=bOrganizer || Grip==EHandGrip::BoxCradle || Grip==EHandGrip::FlatTray;
        // Arc around the outside of the carton. A hand that is being
        // lowered releases in place before withdrawing, never through it.
        const FVector Lowered(24.,Sign*16.5*Lens,-27.5*Lens);
        const auto At=Cradle ? Side.Pos+FVector(-9.*Away,Sign*6.*Away,-12.*Away*Away) :
            FMath::Lerp(Lowered,Side.Pos,S)+FVector(0.,Sign*2.8,-1.6)*(4.*S*Away);
        const auto Turn=FRotator(-14.*Away,Sign*6.*Away,Sign*10.*Away).Quaternion();
        Side.Root->SetRelativeLocationAndRotation(At,Side.Rot.Quaternion()*Turn);
        // The support hand takes the load first. Fingers yield sooner
        // on release so the parcel clears the knuckles as it leaves.
        // Both fully seated poses remain exactly on their item sockets.
        const float Anticipate=Cradle && !bReducedMotion ? (bLeft ? -.08f : .04f) : 0.f;
        const float Settle=FMath::SmoothStep((Cradle && !bShow ? .63f : .45f)+Anticipate,1.f,Side.Raise);
        const float LowerCurl=FMath::SmoothStep(.21f+Anticipate,.84f+Anticipate,Side.Raise);
        const float Open=FMath::Lerp(.93f,Side.Openness,Settle);
        const float Support=Grip==EHandGrip::KeyRing || Grip==EHandGrip::PinchRight ? 19.f :
            Cradle ? (bOrganizer ? 0.f : 4.f) : Grip==EHandGrip::BallRight ? 6.f : 3.f;
        Articulate(Side,bLeft,Open,bOrganizer,Grip==EHandGrip::PinchRight ? .167f : 0.f,
            Support*LowerCurl+17.f*(LowerCurl-Settle));
        // Keep the cuff inside the rolled seam as the palm rotates down.
        const double Brace=Cradle ? 4.*Settle*(1.-Settle) : 0.;
        const FRotator Sleeve(11.4+11.*Away+3.7*Brace,-Sign*(9.9+8.*Away),-Sign*(5.*Away+4.6*Brace));
        // On a deep reach the short wrist mesh can end in midair. Bend at the
        // cuff and elbow, with the shoulder behind the camera's near plane.
        auto* Cloth=Side.SleevePivot->GetChildComponent(0);
        auto* UpperCloth=Side.SleevePivot->GetChildComponent(1);
        // Keep the arm connected until the last visible frame of the label release.
        if(!bLeft && Grip==EHandGrip::PinchRight && (Anchored || !bShow))
        {
            const FTransform WristPose=Side.Root->GetRelativeTransform();
            const FVector Joint=Side.SleevePivot->GetRelativeLocation();
            const FVector Target=WristPose.InverseTransformPosition({-5.,Sign*29.,-36.})-Joint;
            const double Reach=FMath::Max(1.,Target.Size());
            const FVector Axis=Target/Reach;
            const FVector PivotOffset=WristPose.GetRotation().UnrotateVector(FVector(0.,Sign*7.,-2.));
            const FVector Elbow=Target*.48+PivotOffset-Axis*FVector::DotProduct(Axis,PivotOffset);
            const auto SleeveBend=FQuat::FindBetweenNormals(-FVector::ForwardVector,Elbow.GetSafeNormal());
            const FVector Back=SleeveBend.UnrotateVector(Target-Elbow);
            Side.SleevePivot->SetRelativeRotation(SleeveBend);
            Cloth->SetRelativeScale3D({Elbow.Size()/14.3,1.,1.});
            UpperCloth->SetRelativeTransform(FTransform(
                FQuat::FindBetweenNormals(-FVector::ForwardVector,Back.GetSafeNormal()),
                FVector(-Elbow.Size(),0.,0.),FVector(Back.Size()/16.,1.,1.)));
            if(!UpperCloth->IsVisible()) UpperCloth->SetVisibility(true);
        }
        else
        {
            if(UpperCloth->IsVisible()) UpperCloth->SetVisibility(false);
            if(!Cloth->GetRelativeScale3D().Equals(FVector::OneVector)) Cloth->SetRelativeScale3D(FVector::OneVector);
            if(!Side.SleevePivot->GetRelativeRotation().Equals(Sleeve,.001))
                Side.SleevePivot->SetRelativeRotation(Sleeve);
        }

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
    if (Input.LeftContact.bActive || Input.RightContact.bActive)
    {
        PlaceTimer = 0.f;
        bLiveContact = true;
        CarryHandsDetail::LiveContact(Left,true,Input.View,Input.ViewSlope,Input.LeftContact);
        CarryHandsDetail::LiveContact(Right,false,Input.View,Input.ViewSlope,Input.RightContact);
        return;
    }
    if (bLiveContact)
    {
        Hide();
        CarryHandsDetail::ResetSleeve(Left,true);
        CarryHandsDetail::ResetSleeve(Right,false);
        bLiveContact = false;
    }
    if (!Eyes) return;
    if (Input.bTriggerPlace && !Input.bReducedMotion) PlaceTimer = 0.28f;
    else if (Input.bReducedMotion) PlaceTimer = 0.f;
    else if (PlaceTimer > 0.f) PlaceTimer = FMath::Max(0.f, PlaceTimer - FMath::Max(Delta, 0.f));

    EHandGrip Grip = Input.Grip;
    if (Grip == EHandGrip::None && PlaceTimer > 0.f) Grip = EHandGrip::PlaceGesture;
    if (Grip != EHandGrip::None && Grip != EHandGrip::PlaceGesture) LastGrip = Grip;

    const double Lens = FMath::Tan(FMath::DegreesToRadians(double(Eyes->FieldOfView) * .5)) / .94896;
    const double Sway = Input.bReducedMotion || Input.bUseItemAnchor ? 0. : FMath::Sin(Now * 1.45) * .16;
    const double Bob = Input.bReducedMotion || Input.bUseItemAnchor ? 0. : FMath::Cos(Now * .95) * .12;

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
        const double HY = FMath::Clamp(Half.Y > 1. ? Half.Y + 3.15 : 17.5, 13.0, 24.0);
        const double HZ = FMath::Clamp(Half.Z > 0.5 ? Half.Z - 1.3 : 3.8, 2.0, 10.5);
        PosL = FVector(Anchor.X - 3.6, Anchor.Y - HY + Sway, Anchor.Z - HZ + Bob);
        PosR = FVector(Anchor.X - 3.6, Anchor.Y + HY + Sway, Anchor.Z - HZ + Bob);
        RotL = FRotator(-12.f, 3.f, -4.f);
        RotR = FRotator(-12.f, -3.f, 4.f);
        OpenL = OpenR = 0.84f;
        break;
    }
    case EHandGrip::FlatTray:
    {
        ShowL = ShowR = true;
        const double HY = FMath::Clamp(Half.Y > 1. ? Half.Y + 2.2 : 17.2, 12.8, 22.0);
        const double HX = Anchor.X - Half.X * 0.22;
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
        // Grip the right edge in waybill space. The thumb rests on the
        // printed face and the four fingers curl behind the 0.082 cm stock.
        PosR = Anchor + FVector(-3.3, Half.Y + 3.6, .53);
        RotR = FRotator(-35., -55., 60.);
        OpenR = .80f;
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

    const bool Anchored=Input.bUseItemAnchor && Grip!=EHandGrip::KeyRing;
    const double Projection=Anchored ? FMath::Clamp(Input.ItemLocalToEyes.GetScale3D().X,.41,1.) : 1.;
    if(Anchored)
    {
        // Contact sockets above are in item space. Align both hands with
        // the actual item after its rotation, collision tuck and FOV fit.
        const auto Align=[&](FVector& Pos,FRotator& Rot){
            Pos=Input.ItemLocalToEyes.TransformPosition(Pos-Anchor);
            Rot=(Input.ItemLocalToEyes.GetRotation()*Rot.Quaternion()).Rotator();
        };
        if(ShowL) Align(PosL,RotL);
        if(ShowR) Align(PosR,RotR);
    }
    const auto MotionGrip=Grip==EHandGrip::None ? LastGrip : Grip;
    CarryHandsDetail::UpdateSide(Left,Eyes,ShowL,PosL,RotL,OpenL,Lens,true,Delta,
        Input.bReducedMotion,bOrganizer,MotionGrip,Anchored,Projection);
    CarryHandsDetail::UpdateSide(Right,Eyes,ShowR,PosR,RotR,OpenR,Lens,false,Delta,
        Input.bReducedMotion || Grip==EHandGrip::KeyRing || Grip==EHandGrip::PinchRight,
        bOrganizer,MotionGrip,Anchored,Projection);
}
