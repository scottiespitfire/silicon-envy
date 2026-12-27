#pragma once

#include "CoreMinimal.h"
#include "FounderLook.h"

class AActor;
class UCameraComponent;
class UMaterialInterface;
class USceneComponent;

namespace Vectra
{
    enum class EHandGrip : uint8
    {
        None,        // Both hands lowered & hidden
        BoxCradle,   // Two-handed side/under cradle: kit, parcel, equipment box, lamp
        FlatTray,    // Two-handed flat edge hold: pizza box, ramen bowl/plate, GPU card
        HandleRight, // Right-hand handle/body hold: mug, watering can, cat tin, juice
        PinchRight,  // Right-hand pinch: shipping label, beans bag, ramen packet, apple
        PaintRoller, // Right-hand upright grip tracking wall roller
        BallRight,   // Right-hand cupped palm for patio basketball
        KeyRing,     // Pinch the top of the ring while inspecting the keys
        PlaceGesture // Brief open-palm release impulse
    };

    struct FCarryHandsInput
    {
        EHandGrip Grip = EHandGrip::None;
        FTransform ItemLocalToEyes = FTransform::Identity;
        FVector ItemHalf = FVector::ZeroVector;
        bool bUseItemAnchor = false;
        bool bUseWorldTarget = false;
        FVector WorldTarget = FVector::ZeroVector;
        bool bReducedMotion = false;
        bool bTriggerPlace = false;
    };

    // Reusable anatomical Left + Right first-person hands & sleeved forearms
    // matching Phone3D.cpp's lofting style (Sides = 22, warm skin, charcoal cuff).
    struct FCarryHandsRig
    {
        struct FSide
        {
            FFounderMaterials Look;
            AActor* Actor = nullptr;
            USceneComponent* Root = nullptr;
            USceneComponent* ThumbPivot = nullptr;
            USceneComponent* FingersPivot = nullptr;
            float Raise = 0.f;
            FVector Pos = FVector::ZeroVector;
            FRotator Rot = FRotator::ZeroRotator;
            float Openness = 0.f;
            bool bInit = false;
        };

        FSide Left;
        FSide Right;
        float PlaceTimer = 0.f;
        EHandGrip LastGrip = EHandGrip::None;

        void Build(AActor* OwnerOffice, UMaterialInterface* Paint);
        void Update(UCameraComponent* Eyes, double Now, float Delta, const FCarryHandsInput& Input);
        void Hide();
    };
}
