#pragma once

#include "CoreMinimal.h"

class AActor;
class UCameraComponent;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMesh;
class UWidgetComponent;

namespace Vectra
{
    // Real app-based smartphone OS:
    // App == 0: Home Screen (2x3 app grid)
    // App == 1: Mail, 2: Orders, 3: Slice (Pizza), 4: Move-In, 5: Shop (Paid Gear), 6: Goals
    struct FPhoneScreenState
    {
        int32 App = 0;
        int32 HomeCursor = 0; // 0..5 on Home Screen grid
        int32 PizzaRow = 0; // 0 Cheese, 1 Pepperoni, 2 Veggie
        int32 MoveRow = 0; // 0..6 moving boxes
        int32 ShopRow = 0; // 0 Telescope ($120), 1 Weather Station ($95)
        uint8 MoveInBits = 0x7F;
        uint8 RailOwned = 3;
        uint8 PizzaState = 0;
        uint8 PizzaKind = 0;
        uint8 PizzaSlices = 0;
        int32 PizzaEta = 0;
        int32 Cash = 0;
        int32 ShopBudget = 0;
        int32 UnpackedCount = 7;
        int32 GoalsDone = 0;
        int32 GoalsPage = 0; // 0 Checklist, 1 GPU Personal Records & Badges
        float FastestFPS = 0.f;
        float BestEfficiency = 0.f;
        float QuietestDBA = 0.f;
        int32 BestProfitUSD = 0;
        uint8 Badges = 0;
        uint16 BonusEarnedUSD = 0;
        FString ActiveChallenge;
        bool HasAlert = false;
        bool HasDelivery = false;
        bool HasPizzaOrdered = false;
        bool StarterDone = false;
        FString Clock;
        FString Sender;
        FString Subject;
        FString NextStep;
        FString GearOrder;
        FString GpuOrder;
        FString GroceryOrder;
        FString Feedback;

        bool operator==(const FPhoneScreenState&) const = default;
    };

    struct FPhone3DRig
    {
        AActor* Actor = nullptr;
        UWidgetComponent* Screen = nullptr;
        UPointLightComponent* ScreenGlow = nullptr;
        float ScreenGlowIntensity = 1.35f;
        float Raise = 0.f;

        void Build(AActor* OwnerOffice, UStaticMesh* Cube, UStaticMesh* Cylinder, UMaterialInterface* Paint);
        void Update(UCameraComponent* Eyes, bool bOpen, double Now, float Delta, bool bReducedMotion, const FPhoneScreenState& State);
        // Raycasts a world-space cursor ray onto the 360x720 phone widget plane.
        bool HitScreen(const FVector& RayOrigin, const FVector& RayDir, FVector2D& OutPixel) const;
    };
}
