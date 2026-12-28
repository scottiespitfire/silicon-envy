#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace Vectra
{
    struct FPizzaBoxProp
    {
        AActor* Actor = nullptr;
        USceneComponent* Root = nullptr;
        USceneComponent* Lid = nullptr;
        USceneComponent* Slices[6]{};
        UProceduralMeshComponent* PepLayer[6]{};
        UProceduralMeshComponent* VegLayer[6]{};
        AActor* OfficeRef = nullptr;
        float LidOpen = 0.f;
        FVector PlacedPos = {-192., -164., .2};
        float PlacedYaw = -16.f;

        // The save stores an apartment-space pose. Recover the local frame
        // from the supporting surface on load so moving the desk carries dinner.
        enum class ESupport : uint8 { Fixed, Desk, Console };
        ESupport Support=ESupport::Fixed;
        FVector SupportPoint{};
        double SupportAngle=0.;

        bool PrinterConflict46(double X,double Y) const
        {
            return Support==ESupport::Desk && FMath::Abs(X-SupportPoint.X)<36. && FMath::Abs(Y-SupportPoint.Y)<40.;
        }

        void AtDoor()
        {
            Support=ESupport::Fixed;
            PlacedPos={-192.,-164.,.2};
            PlacedYaw=-16.f;
            LidOpen=0.f;
        }

        void BindSurface(const FTransform& Desk,const FTransform& Stand)
        {
            Support=ESupport::Fixed;
            const FVector D=Desk.InverseTransformPosition(PlacedPos);
            const FVector C=Stand.InverseTransformPosition(PlacedPos);
            if(FMath::Abs(D.Z-75.2)<.05 && FMath::Abs(D.X)<=40. && FMath::Abs(D.Y)<=90.)
                Support=ESupport::Desk;
            else if(FMath::Abs(C.Z-78.1)<.05 && FMath::Abs(C.X+43.)<=76. && FMath::Abs(C.Y+200.)<=15.)
                Support=ESupport::Console;
            if(Support==ESupport::Fixed) return;
            const auto& Parent=Support==ESupport::Desk ? Desk : Stand;
            SupportPoint=Parent.InverseTransformPosition(PlacedPos);
            SupportAngle=PlacedYaw-Parent.Rotator().Yaw;
        }

        FVector LocationOn(const FTransform& Desk,const FTransform& Stand,float& OutYaw) const
        {
            if(Support==ESupport::Fixed) { OutYaw=PlacedYaw; return PlacedPos; }
            const auto& Parent=Support==ESupport::Desk ? Desk : Stand;
            OutYaw=float(FRotator::NormalizeAxis(Parent.Rotator().Yaw+SupportAngle));
            return Parent.TransformPosition(SupportPoint);
        }

        void Build(AActor* Office, UStaticMesh* Cube, UStaticMesh* Cylinder, UMaterialInterface* Paint)
        {
            if (!Office || !Office->GetWorld() || !Cube || !Cylinder || !Paint) return;
            OfficeRef = Office;
            Actor = Office->GetWorld()->SpawnActor<AActor>();
            if (!Actor) return;
            Root = NewObject<USceneComponent>(Actor);
            Root->SetMobility(EComponentMobility::Movable);
            Actor->SetRootComponent(Root);
            Root->RegisterComponent();
            Actor->AttachToActor(Office, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
            Actor->SetActorRelativeLocation(PlacedPos);
            Actor->SetActorRelativeRotation(FRotator(0.f, PlacedYaw, 0.f));
            Actor->SetActorHiddenInGame(true);

            auto MakeMat = [&](FLinearColor Color, float Rough, float Detail = .35f, float Emit = 0.f)
            {
                auto* M = UMaterialInstanceDynamic::Create(Paint, Actor);
                M->SetVectorParameterValue(TEXT("Color"), Color);
                M->SetScalarParameterValue(TEXT("Roughness"), Rough);
                M->SetScalarParameterValue(TEXT("Detail"), Detail);
                M->SetScalarParameterValue(TEXT("Grain"), 0.f);
                M->SetScalarParameterValue(TEXT("Metallic"), 0.f);
                M->SetScalarParameterValue(TEXT("Emission"), Emit);
                return M;
            };
            auto* Kraft = MakeMat({.56f, .40f, .24f}, .84f, .38f);
            auto* Liner = MakeMat({.78f, .70f, .56f}, .76f, .26f);
            auto* Grease = MakeMat({.54f, .42f, .26f}, .58f, .48f);
            auto* Stripe = MakeMat({.74f, .15f, .11f}, .68f, .18f);
            auto* LimeStripe = MakeMat({.46f, .64f, .22f}, .64f, .18f);

            auto* Crust = MakeMat({.68f, .40f, .16f}, .72f, .54f);
            auto* Char = MakeMat({.22f, .11f, .05f}, .85f, .40f);
            auto* Sauce = MakeMat({.66f, .10f, .05f}, .36f, .26f);
            auto* Cheese = MakeMat({.97f, .79f, .31f}, .30f, .34f);
            auto* CheeseToast = MakeMat({.80f, .48f, .14f}, .44f, .32f);
            auto* Pep = MakeMat({.74f, .13f, .07f}, .28f, .30f);
            auto* PepRim = MakeMat({.48f, .07f, .04f}, .34f, .22f);
            auto* Olive = MakeMat({.06f, .065f, .07f}, .26f, .16f);
            auto* Pepper = MakeMat({.12f, .58f, .16f}, .28f, .18f);

            auto AddBox = [&](USceneComponent* Parent, UMaterialInterface* Mat, FVector Pos, FVector Size, FRotator Rot = FRotator::ZeroRotator, bool Shadow = false)
            {
                auto* B = NewObject<UInstancedStaticMeshComponent>(Actor);
                B->SetupAttachment(Parent);
                B->SetMobility(EComponentMobility::Movable);
                B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                B->SetCanEverAffectNavigation(false);
                B->SetLightingChannels(true, true, false);
                B->SetCastShadow(Shadow);
                B->SetStaticMesh(Cube);
                B->SetMaterial(0, Mat);
                B->AddInstance(FTransform(Rot, Pos, Size / 100.));
                B->RegisterComponent();
                return B;
            };
            auto AddDisc = [&](USceneComponent* Parent, UMaterialInterface* Mat, FVector Pos, FVector Size)
            {
                auto* B = NewObject<UInstancedStaticMeshComponent>(Actor);
                B->SetupAttachment(Parent);
                B->SetMobility(EComponentMobility::Movable);
                B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                B->SetCanEverAffectNavigation(false);
                B->SetLightingChannels(true, true, false);
                B->SetCastShadow(false);
                B->SetStaticMesh(Cylinder);
                B->SetMaterial(0, Mat);
                B->AddInstance(FTransform(FRotator::ZeroRotator, Pos, Size / 100.));
                B->RegisterComponent();
                return B;
            };

            struct FMeshBuf
            {
                TArray<FVector> Pts, Norms;
                TArray<FVector2D> UVs;
                TArray<int32> Tris;

                // In Unreal's left-handed ProceduralMeshComponent space, front-face
                // winding is clockwise viewed from the front: ((C - A) x (B - A)) points
                // along the visible surface normal. Enforce this on every triangle.
                void PushTri(int32 A, int32 B, int32 C, const FVector& ExpectedN)
                {
                    const FVector FaceN = FVector::CrossProduct(Pts[C] - Pts[A], Pts[B] - Pts[A]);
                    if (FVector::DotProduct(FaceN, ExpectedN) < 0.)
                        Swap(B, C);
                    Tris.Append({A, B, C});
                }

                void AddQuad(FVector A, FVector B, FVector C, FVector D, FVector N)
                {
                    const int32 S = Pts.Num();
                    for (const FVector& P : {A, B, C, D}) { Pts.Add(P); Norms.Add(N); UVs.Emplace(P.X * .1, P.Y * .1); }
                    PushTri(S, S + 1, S + 2, N);
                    PushTri(S, S + 2, S + 3, N);
                }

                // Sculpted curved cupped pepperoni disc (slightly upturned crispy edge).
                void AddCupDisc(FVector Center, double Radius, double Thickness, int32 Segs = 16, double Cup = 0.09)
                {
                    const int32 Base = Pts.Num();
                    Pts.Add(Center + FVector(0., 0., Thickness));
                    Norms.Add(FVector::UpVector);
                    UVs.Emplace(.5, .5);
                    for (int32 I = 0; I <= Segs; ++I)
                    {
                        const double A = (2. * UE_DOUBLE_PI * I) / Segs;
                        const FVector Dir(FMath::Cos(A), FMath::Sin(A), 0.);
                        Pts.Add(Center + Dir * Radius + FVector(0., 0., Thickness + Cup));
                        Norms.Add((FVector::UpVector - Dir * .24).GetSafeNormal());
                        UVs.Emplace(.5 + .5 * Dir.X, .5 + .5 * Dir.Y);
                    }
                    for (int32 I = 0; I < Segs; ++I)
                        PushTri(Base, Base + I + 1, Base + I + 2, FVector::UpVector);

                    // Outer rim thickness.
                    for (int32 I = 0; I < Segs; ++I)
                    {
                        const double A0 = (2. * UE_DOUBLE_PI * I) / Segs;
                        const double A1 = (2. * UE_DOUBLE_PI * (I + 1)) / Segs;
                        const FVector D0(FMath::Cos(A0), FMath::Sin(A0), 0.);
                        const FVector D1(FMath::Cos(A1), FMath::Sin(A1), 0.);
                        const FVector N = ((D0 + D1) * .5).GetSafeNormal();
                        AddQuad(Center + D0 * Radius + FVector(0., 0., 0.),
                                Center + D1 * Radius + FVector(0., 0., 0.),
                                Center + D1 * Radius + FVector(0., 0., Thickness + Cup),
                                Center + D0 * Radius + FVector(0., 0., Thickness + Cup), N);
                    }
                }

                // Hollow ring for sliced olives & bell pepper strips.
                void AddRing(FVector Center, double InnerR, double OuterR, double Height, int32 Segs = 14, double Arc = 2. * UE_DOUBLE_PI, double StartAng = 0.)
                {
                    for (int32 I = 0; I < Segs; ++I)
                    {
                        const double A0 = StartAng + (Arc * I) / Segs;
                        const double A1 = StartAng + (Arc * (I + 1)) / Segs;
                        const FVector D0(FMath::Cos(A0), FMath::Sin(A0), 0.);
                        const FVector D1(FMath::Cos(A1), FMath::Sin(A1), 0.);
                        const FVector N = ((D0 + D1) * .5).GetSafeNormal();
                        // Top
                        AddQuad(Center + D0 * InnerR + FVector(0., 0., Height),
                                Center + D0 * OuterR + FVector(0., 0., Height),
                                Center + D1 * OuterR + FVector(0., 0., Height),
                                Center + D1 * InnerR + FVector(0., 0., Height), FVector::UpVector);
                        // Outer side
                        AddQuad(Center + D0 * OuterR, Center + D1 * OuterR,
                                Center + D1 * OuterR + FVector(0., 0., Height),
                                Center + D0 * OuterR + FVector(0., 0., Height), N);
                        // Inner side
                        AddQuad(Center + D1 * InnerR, Center + D0 * InnerR,
                                Center + D0 * InnerR + FVector(0., 0., Height),
                                Center + D1 * InnerR + FVector(0., 0., Height), -N);
                    }
                }

                // Smooth curved wedge surface for sauce / cheese.
                void AddWedge(double InnerR, double OuterR, double HalfAngle, double ZBase, double ZWave, int32 Seed, int32 ArcSegs = 12, int32 RadSegs = 4)
                {
                    const int32 Base = Pts.Num();
                    const int32 Col = ArcSegs + 1;
                    for (int32 R = 0; R <= RadSegs; ++R)
                    {
                        const double RT = double(R) / RadSegs;
                        const double Rad = FMath::Lerp(InnerR, OuterR, RT);
                        for (int32 A = 0; A <= ArcSegs; ++A)
                        {
                            const double AT = double(A) / ArcSegs;
                            const double Ang = FMath::Lerp(-HalfAngle, HalfAngle, AT);
                            const double EdgeSoft = FMath::Sin(AT * UE_DOUBLE_PI) * (1. - FMath::Square(RT - .5) * .6);
                            const double Ripple = ZWave * (.55 * FMath::Sin(Rad * 1.1 + Seed * 1.7 + Ang * 5.) + .45 * FMath::Cos(Ang * 14. + Rad * .7)) * EdgeSoft;
                            const double Z = ZBase + Ripple;
                            Pts.Add(FVector(FMath::Cos(Ang) * Rad, FMath::Sin(Ang) * Rad, Z));
                            Norms.Add(FVector(-FMath::Sin(Ang) * .04 * ZWave, FMath::Cos(Ang) * .04 * ZWave, 1.).GetSafeNormal());
                            UVs.Emplace(Rad * .08, AT);
                        }
                    }
                    for (int32 R = 0; R < RadSegs; ++R)
                    {
                        for (int32 A = 0; A < ArcSegs; ++A)
                        {
                            const int32 P0 = Base + R * Col + A;
                            const int32 P1 = P0 + 1;
                            const int32 P2 = P0 + Col + 1;
                            const int32 P3 = P0 + Col;
                            PushTri(P0, P1, P2, FVector::UpVector);
                            PushTri(P0, P2, P3, FVector::UpVector);
                        }
                    }
                    // Sliced side walls down to Z = 0.08 so wedges look thick & delicious.
                    for (int32 Side : {0, 1})
                    {
                        const double Ang = Side ? HalfAngle : -HalfAngle;
                        const FVector WallN = FVector(-FMath::Sin(Ang), FMath::Cos(Ang), 0.) * (Side ? 1. : -1.);
                        const FVector Dir(FMath::Cos(Ang), FMath::Sin(Ang), 0.);
                        AddQuad(Dir * InnerR + FVector(0., 0., .08), Dir * OuterR + FVector(0., 0., .08),
                                Dir * OuterR + FVector(0., 0., ZBase), Dir * InnerR + FVector(0., 0., ZBase), WallN);
                    }
                }

                // Plump organic blistered cornicione crust arc along outer rim.
                void AddCrustArc(double MidR, double HalfAngle, double TubeR, double BaseZ, int32 Seed, int32 ArcSegs = 14, int32 RingSegs = 12)
                {
                    const int32 Base = Pts.Num();
                    const int32 Col = RingSegs + 1;
                    for (int32 A = 0; A <= ArcSegs; ++A)
                    {
                        const double AT = double(A) / ArcSegs;
                        const double Ang = FMath::Lerp(-HalfAngle, HalfAngle, AT);
                        const double EndTaper = .88 + .12 * FMath::Sin(AT * UE_DOUBLE_PI);
                        const double Puff = 1. + .11 * FMath::Sin(Ang * 19. + Seed * 2.1);
                        const double RLocal = TubeR * EndTaper * Puff;
                        const FVector Out(FMath::Cos(Ang), FMath::Sin(Ang), 0.);
                        const FVector Center = Out * MidR + FVector(0., 0., BaseZ + RLocal * .58);
                        for (int32 J = 0; J <= RingSegs; ++J)
                        {
                            const double Phi = (2. * UE_DOUBLE_PI * J) / RingSegs;
                            const FVector N = Out * FMath::Cos(Phi) + FVector::UpVector * (FMath::Sin(Phi) * .80);
                            const FVector NUnit = N.GetSafeNormal();
                            const double DZ = FMath::Sin(Phi) < 0. ? FMath::Sin(Phi) * RLocal * .52 : FMath::Sin(Phi) * RLocal * .82;
                            Pts.Add(Center + Out * (FMath::Cos(Phi) * RLocal * 1.16) + FVector::UpVector * DZ);
                            Norms.Add(NUnit);
                            UVs.Emplace(AT * 2., double(J) / RingSegs);
                        }
                    }
                    for (int32 A = 0; A < ArcSegs; ++A)
                        for (int32 J = 0; J < RingSegs; ++J)
                        {
                            const int32 P0 = Base + A * Col + J;
                            const int32 P1 = P0 + Col;
                            const int32 P2 = P0 + Col + 1;
                            const int32 P3 = P0 + 1;
                            const FVector AvgN = (Norms[P0] + Norms[P1] + Norms[P2] + Norms[P3]).GetSafeNormal();
                            PushTri(P0, P1, P2, AvgN);
                            PushTri(P0, P2, P3, AvgN);
                        }
                }
            };

            auto MakeProc = [&](USceneComponent* Parent, int32& Sec, UProceduralMeshComponent* Comp, const FMeshBuf& Buf, UMaterialInterface* Mat)
            {
                if (Buf.Pts.IsEmpty()) return;
                Comp->CreateMeshSection_LinearColor(Sec, Buf.Pts, Buf.Tris, Buf.Norms, Buf.UVs, {}, {}, false);
                Comp->SetMaterial(Sec, Mat);
                ++Sec;
            };

            // Crisp 34 x 34 x 4.2 cm corrugated pizza box + parchment wax liner.
            AddBox(Root, Kraft, {0., 0., .3}, {34., 34., .6}, FRotator::ZeroRotator, true);
            AddBox(Root, Liner, {0., 0., .64}, {32.6, 32.6, .12});
            AddDisc(Root, Grease, {0., 0., .72}, {28.2, 28.2, .06});
            for (double S : {-1., 1.})
            {
                AddBox(Root, Kraft, {S * 16.7, 0., 2.1}, {.6, 34., 3.6});
                AddBox(Root, Kraft, {0., S * 16.7, 2.1}, {34., .6, 3.6});
            }

            // Hinged branded lid.
            Lid = NewObject<USceneComponent>(Actor);
            Lid->SetupAttachment(Root);
            Lid->SetMobility(EComponentMobility::Movable);
            Lid->SetRelativeLocation(FVector(-17., 0., 3.9));
            Lid->RegisterComponent();
            AddBox(Lid, Kraft, {17., 0., .3}, {34., 34., .6}, FRotator::ZeroRotator, true);
            AddBox(Lid, Stripe, {17., -10.8, .64}, {29., 3.4, .08});
            AddBox(Lid, LimeStripe, {17., -8.6, .64}, {29., .9, .08});
            AddBox(Lid, LimeStripe, {17., 8.6, .64}, {29., .9, .08});
            AddBox(Lid, Stripe, {17., 10.8, .64}, {29., 3.4, .08});
            auto* Label = NewObject<UTextRenderComponent>(Actor);
            Label->SetupAttachment(Lid);
            Label->SetMobility(EComponentMobility::Movable);
            Label->SetRelativeLocationAndRotation({17., 0., .75}, FRotator(90., 180., 0.));
            Label->SetHorizontalAlignment(EHTA_Center);
            Label->SetVerticalAlignment(EVRTA_TextCenter);
            Label->SetTextRenderColor(FColor(145, 24, 18));
            Label->SetWorldSize(4.2f);
            Label->SetCastShadow(false);
            Label->SetCanEverAffectNavigation(false);
            Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Label->SetText(FText::FromString(TEXT("CHERRY HILL\nPIZZERIA")));
            Label->RegisterComponent();

            // 6 smooth sculpted circular pizza wedges!
            for (int32 I = 0; I < 6; ++I)
            {
                auto* SR = NewObject<USceneComponent>(Actor);
                SR->SetupAttachment(Root);
                SR->SetMobility(EComponentMobility::Movable);
                SR->SetRelativeLocationAndRotation(FVector(0., 0., .78), FRotator(0.f, I * 60.f, 0.f));
                SR->RegisterComponent();
                Slices[I] = SR;

                // Base slice procedural mesh: sauce + wavy cheese + blistered crust + golden char spots.
                auto* SliceMesh = NewObject<UProceduralMeshComponent>(Actor);
                SliceMesh->SetupAttachment(SR);
                SliceMesh->SetMobility(EComponentMobility::Movable);
                SliceMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                SliceMesh->SetLightingChannels(true, true, false);
                SliceMesh->SetCastShadow(false);

                FMeshBuf SauceBuf, CheeseBuf, CrustBuf, CharBuf, ToastBuf;
                constexpr double HalfA = FMath::DegreesToRadians(28.8); // crisp slight slice gap
                SauceBuf.AddWedge(0.45, 13.0, HalfA, .44, .03, I, 12, 3);
                CheeseBuf.AddWedge(0.75, 11.95, HalfA * .94, .66, .12, I + 7, 14, 5);
                CrustBuf.AddCrustArc(13.25, HalfA, 1.32, .20, I, 14, 12);
                // Organic toasted cheese bubbles & subtle artisan crust char spots.
                CharBuf.AddCupDisc({13.25, (I % 2 ? 2.4 : -2.2), 1.98}, .52, .05, 10, .01);
                CharBuf.AddCupDisc({13.05, (I % 2 ? -3.1 : 3.0), 1.96}, .38, .04, 10, .01);
                ToastBuf.AddCupDisc({7.4, (I % 2 ? 1.5 : -1.4), .75}, 1.05, .05, 12, .01);
                ToastBuf.AddCupDisc({10.1, (I % 2 ? -2.2 : 2.0), .73}, .85, .05, 12, .01);

                int32 S = 0;
                MakeProc(SR, S, SliceMesh, SauceBuf, Sauce);
                MakeProc(SR, S, SliceMesh, CheeseBuf, Cheese);
                MakeProc(SR, S, SliceMesh, CrustBuf, Crust);
                MakeProc(SR, S, SliceMesh, CharBuf, Char);
                MakeProc(SR, S, SliceMesh, ToastBuf, CheeseToast);
                SliceMesh->RegisterComponent();

                // Cupped Pepperoni layer (PizzaKind == 1).
                auto* PepMesh = NewObject<UProceduralMeshComponent>(Actor);
                PepMesh->SetupAttachment(SR);
                PepMesh->SetMobility(EComponentMobility::Movable);
                PepMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                PepMesh->SetLightingChannels(true, true, false);
                PepMesh->SetCastShadow(false);
                FMeshBuf PepCore, PepEdge;
                const FVector PepSpots[3] = {
                    {6.1, (I % 2 ? -.55 : .55), .79},
                    {9.4, 2.25, .78},
                    {9.1, -2.55, .78},
                };
                for (const FVector& Pos : PepSpots)
                {
                    PepCore.AddCupDisc(Pos, 1.55, .14, 18, .12);
                    PepEdge.AddRing(Pos + FVector(0., 0., .08), 1.38, 1.62, .16, 18);
                }
                int32 PS = 0;
                MakeProc(SR, PS, PepMesh, PepCore, Pep);
                MakeProc(SR, PS, PepMesh, PepEdge, PepRim);
                PepMesh->RegisterComponent();
                PepLayer[I] = PepMesh;

                // Garden Veggie layer (PizzaKind == 2): curved emerald pepper arcs + hollow olive rings.
                auto* VegMesh = NewObject<UProceduralMeshComponent>(Actor);
                VegMesh->SetupAttachment(SR);
                VegMesh->SetMobility(EComponentMobility::Movable);
                VegMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                VegMesh->SetLightingChannels(true, true, false);
                VegMesh->SetCastShadow(false);
                FMeshBuf PepperBuf, OliveBuf;
                PepperBuf.AddRing({7.8, -1.3, .76}, 1.25, 1.72, .22, 10, UE_DOUBLE_PI * .65, I * .6);
                PepperBuf.AddRing({10.1, 1.9, .76}, 1.15, 1.60, .22, 10, UE_DOUBLE_PI * .58, 1.8 + I * .5);
                OliveBuf.AddRing({5.6, .85, .76}, .42, .88, .20, 14);
                OliveBuf.AddRing({9.7, -2.4, .76}, .40, .86, .20, 14);
                int32 VS = 0;
                MakeProc(SR, VS, VegMesh, PepperBuf, Pepper);
                MakeProc(SR, VS, VegMesh, OliveBuf, Olive);
                VegMesh->RegisterComponent();
                VegLayer[I] = VegMesh;
            }
        }

        void Update(UCameraComponent* Eyes, uint8 PizzaState, uint8 PizzaKind, uint8 PizzaSlices, float Delta, bool bReducedMotion)
        {
            if (!Actor || !OfficeRef) return;
            const bool Visible = PizzaState >= 2 && PizzaState <= 5;
            if (!Visible)
            {
                if (!Actor->IsHidden()) Actor->SetActorHiddenInGame(true);
                return;
            }
            const bool Revealed = Actor->IsHidden();
            if (Revealed) Actor->SetActorHiddenInGame(false);

            const bool Carried = PizzaState == 3 && Eyes;
            if (Carried)
            {
                if (Root->GetAttachParent() != Eyes)
                    Actor->AttachToComponent(Eyes, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
            }
            else if (Root->GetAttachParent() != OfficeRef->GetRootComponent())
                Actor->AttachToActor(OfficeRef, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
            const FVector Position = Carried ? FVector(34., 0., -15.) : PlacedPos;
            const FRotator Rotation = Carried ? FRotator(-6., 0., 0.) : FRotator(0., PlacedYaw, 0.);
            if (Root->GetRelativeLocation()!=Position || !Root->GetRelativeRotation().Equals(Rotation,1.e-5))
                Root->SetRelativeLocationAndRotation(Position,Rotation);

            const float TargetLid = (PizzaState == 4 || PizzaState == 5) ? 102.f : 0.f;
            LidOpen = bReducedMotion ? TargetLid : FMath::FInterpConstantTo(LidOpen, TargetLid, FMath::Max(Delta, 0.f), 260.f);
            const FRotator Hinge(LidOpen, 0.f, 0.f);
            if (Lid && !Lid->GetRelativeRotation().Equals(Hinge,1.e-5)) Lid->SetRelativeRotation(Hinge);

            for (int32 I = 0; I < 6; ++I)
            {
                const bool Show = I < PizzaSlices;
                if (Slices[I] && (Revealed || Slices[I]->IsVisible()!=Show))
                    Slices[I]->SetVisibility(Show, true);
                // Revealing a slice also reveals both toppings. Check them
                // afterwards, including a recipe change at the same count.
                const bool Pepperoni = Show && PizzaKind == 1;
                const bool Vegetable = Show && PizzaKind == 2;
                if (PepLayer[I] && PepLayer[I]->IsVisible()!=Pepperoni) PepLayer[I]->SetVisibility(Pepperoni);
                if (VegLayer[I] && VegLayer[I]->IsVisible()!=Vegetable) VegLayer[I]->SetVisibility(Vegetable);
            }
        }

        bool Aim(FVector LocalEye, FVector Dir, uint8 PizzaState) const
        {
            if (PizzaState != 2 && PizzaState != 4 && PizzaState != 5) return false;
            // Intersect the tray itself. A sphere can steal an adjacent
            // monitor's prompt when the player is looking over the pizza.
            if(Dir.Z>=-.001) return false;
            const double T=(PlacedPos.Z+(PizzaState==2 ? 4.5 : 2.2)-LocalEye.Z)/Dir.Z;
            if(T<=0. || T>240.) return false;
            const FVector Hit=FRotator(0.,PlacedYaw,0.).UnrotateVector(LocalEye+Dir*T-PlacedPos);
            return FMath::Abs(Hit.X)<=17. && FMath::Abs(Hit.Y)<=17.;
        }
    };
}
