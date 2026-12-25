#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace Vectra
{
    struct FMoveInBoxSpec
    {
        int32 Bit;
        const TCHAR* Name;
        const TCHAR* Label;
        FVector Pos; // Base-center in apartment cm.
        FVector Size; // Length(X), Width(Y), Height(Z) cm.
        float Yaw;
    };

    inline const FMoveInBoxSpec MoveInBoxSpecs[7] = {
        {0, TEXT("Sofa & Throw"),       TEXT("SOFA &\nTHROW"),      {-386., -32.,  0.}, {62., 48., 44.},  6.f},
        {1, TEXT("TV, Console & Radio"),TEXT("TV + MEDIA\nRADIO"),  {-382.,  24.,  0.}, {56., 38., 38.}, -8.f},
        {2, TEXT("Area Rug"),           TEXT("AREA RUG"),           {-206.,  88.,  0.}, {92., 22., 22.}, 14.f},
        {3, TEXT("Desk Chair"),         TEXT("DESK\nCHAIR"),        {-188.,-124.,  0.}, {50., 44., 46.}, 18.f},
        {4, TEXT("Reading & Bed Lamps"),TEXT("LAMPS"),              {-382.,  24., 38.}, {36., 32., 30.},  9.f},
        {5, TEXT("Art & Books"),        TEXT("ART +\nBOOKS"),       {-386., -32., 44.}, {46., 34., 26.},-12.f},
        {6, TEXT("Houseplants"),        TEXT("PLANTS"),             {-186.,-124., 46.}, {34., 32., 32.}, -9.f},
    };

    struct FMoveInProps
    {
        USceneComponent* Roots[7]{};

        void Build(AActor* Office, UStaticMesh* Cube, UMaterialInterface* Paint)
        {
            if (!Office || !Office->GetRootComponent() || !Cube || !Paint) return;
            auto MakeMat = [&](FLinearColor Color, float Rough, float Detail)
            {
                auto* M = UMaterialInstanceDynamic::Create(Paint, Office);
                M->SetVectorParameterValue(TEXT("Color"), Color);
                M->SetScalarParameterValue(TEXT("Roughness"), Rough);
                M->SetScalarParameterValue(TEXT("Detail"), Detail);
                M->SetScalarParameterValue(TEXT("Grain"), 0.f);
                M->SetScalarParameterValue(TEXT("Metallic"), 0.f);
                M->SetScalarParameterValue(TEXT("Emission"), 0.f);
                return M;
            };
            auto* Kraft = MakeMat({.47f, .33f, .19f}, .86f, .42f);
            auto* KraftEdge = MakeMat({.34f, .22f, .12f}, .90f, .36f);
            auto* Tape = MakeMat({.66f, .54f, .36f}, .38f, .10f);
            auto* Sticker = MakeMat({.86f, .84f, .78f}, .72f, .18f);
            auto* Handle = MakeMat({.05f, .04f, .035f}, .95f, .10f);

            auto AddPart = [&](USceneComponent* Parent, UMaterialInterface* Mat, FVector Center, FVector Size, bool Shadow = false)
            {
                auto* Batch = NewObject<UInstancedStaticMeshComponent>(Office);
                Batch->SetupAttachment(Parent);
                Batch->SetMobility(EComponentMobility::Movable);
                Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Batch->SetCanEverAffectNavigation(false);
                Batch->SetLightingChannels(true, true, false);
                Batch->SetCastShadow(Shadow);
                Batch->SetStaticMesh(Cube);
                Batch->SetMaterial(0, Mat);
                Batch->AddInstance(FTransform(FRotator::ZeroRotator, Center, Size / 100.));
                Batch->RegisterComponent();
            };

            for (int32 I = 0; I < 7; ++I)
            {
                const auto& Spec = MoveInBoxSpecs[I];
                auto* Root = NewObject<USceneComponent>(Office);
                Root->SetupAttachment(Office->GetRootComponent());
                Root->SetMobility(EComponentMobility::Movable);
                Root->SetRelativeLocationAndRotation(Spec.Pos, FRotator(0.f, Spec.Yaw, 0.f));
                Root->RegisterComponent();
                Roots[I] = Root;

                const FVector S = Spec.Size;
                // Main corrugated carton body & slightly recessed top seam flaps.
                AddPart(Root, Kraft, {0., 0., S.Z * .5}, S, true);
                AddPart(Root, KraftEdge, {0., 0., S.Z + .12}, {S.X - .4, .35, .28});
                // Clear packing tape across top center seam and folded down front/back.
                AddPart(Root, Tape, {0., 0., S.Z + .16}, {S.X + .3, 5.2, .16});
                AddPart(Root, Tape, {S.X * .5 + .08, 0., S.Z - 4.5}, {.16, 5.2, 9.2});
                AddPart(Root, Tape, {-S.X * .5 - .08, 0., S.Z - 4.5}, {.16, 5.2, 9.2});
                // Cutout side handles on shorter ends when tall enough.
                if (S.Z >= 28.)
                {
                    for (double Side : {-1., 1.})
                        AddPart(Root, Handle, {0., Side * (S.Y * .5 + .06), S.Z * .70}, {10.5, .14, 3.2});
                }
                // White shipping sticker & bold stencil label facing into the room (+X).
                const double LabelZ = S.Z * .52;
                const double LabelW = FMath::Min(22., S.Y * .72);
                const double LabelH = FMath::Min(15., S.Z * .56);
                AddPart(Root, Sticker, {S.X * .5 + .08, 0., LabelZ}, {.14, LabelW, LabelH});

                auto* Text = NewObject<UTextRenderComponent>(Office);
                Text->SetupAttachment(Root);
                Text->SetMobility(EComponentMobility::Movable);
                Text->SetRelativeLocationAndRotation({S.X * .5 + .22, 0., LabelZ}, FRotator(0., 0., 0.));
                Text->SetHorizontalAlignment(EHTA_Center);
                Text->SetVerticalAlignment(EVRTA_TextCenter);
                Text->SetTextRenderColor(FColor(20, 26, 28));
                Text->SetWorldSize(S.Z < 24. ? 3.2f : 4.2f);
                Text->SetCastShadow(false);
                Text->SetCanEverAffectNavigation(false);
                Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Text->SetText(FText::FromString(Spec.Label));
                Text->RegisterComponent();
            }
        }

        void Sync(uint8 MoveInBits) const
        {
            for (int32 I = 0; I < 7; ++I)
                if (Roots[I]) Roots[I]->SetVisibility((MoveInBits & (1u << I)) == 0, true);
        }

        int32 Aim(FVector LocalEye, FVector Dir, uint8 MoveInBits) const
        {
            if (MoveInBits == 0x7F || LocalEye.X > 7. || LocalEye.Y > 220.) return INDEX_NONE;
            int32 Best = INDEX_NONE;
            double BestDist = 235.;
            for (int32 I = 0; I < 7; ++I)
            {
                if ((MoveInBits & (1u << I)) != 0) continue;
                const auto& Spec = MoveInBoxSpecs[I];
                const FVector Center = Spec.Pos + FVector(0., 0., Spec.Size.Z * .5);
                const FVector To = Center - LocalEye;
                const double Along = To.Dot(Dir);
                if (Along <= 0. || Along >= BestDist) continue;
                const double HitR = FMath::Max(Spec.Size.Y, Spec.Size.Z) * .56 + 6.;
                if ((To - Dir * Along).SizeSquared() < HitR * HitR)
                {
                    Best = I;
                    BestDist = Along;
                }
            }
            return Best;
        }
    };
}
