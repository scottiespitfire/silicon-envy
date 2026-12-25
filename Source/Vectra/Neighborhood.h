#pragma once
#include "CoreMinimal.h"
#include "TabbyBond.h"

class AActor;
class UStaticMesh;
class UMaterialInterface;

namespace Vectra
{
    struct FInWorldTime;
    class FCompanySimulation;
    class FNeighborhood
    {
        struct FScene;
        TSharedPtr<FScene> Scene;
    public:
        void Setup(AActor* Office,UStaticMesh* Cube,UStaticMesh* Cylinder,UStaticMesh* Sphere,UMaterialInterface* Paint);
        // Stable shelf positions, left to right. Bits 0..2 are apples and
        // 3..5 are juice bottles (the right one is sparkling). Opening a
        // bottle consumes its usual bit. Zero gives a new company a full fridge.
        void Reset(uint8 UsedMask=0,bool Filled=false,double WorldSeconds=0.,const Tabby::FBond& SavedBond={},
                   bool MealAlreadyCounted=false);
        const Tabby::FBond& Bond() const;
        bool ConsumeBondChange();
        bool RenameCat(const char* Name);
        // Supply actual open clearances before Tick, including furniture at the landing.
        void SetCatAccess(bool Gate,bool Slider,bool InteriorClear);
        void SetCatRoom(FVector Bench,bool Installed,const FTransform& Desk,bool Editing,bool HasChair=false,FVector Chair=FVector::ZeroVector);
        void SetEmptyPizzaBox(bool bActive,FVector Spot);
        bool CatInPizzaBox() const;
        bool CatResting() const;
        FVector CatPetPoint() const;
        bool CatAtGate() const;
        bool CatAtSlider() const;
        bool CatInside() const;
        bool CatPlaying() const;
        bool CanPlay() const;
        FVector CatFoot() const;
        uint8 SnacksUsed() const;
        void RestockSnacks();
        void Tick(float Delta,const FInWorldTime& Time,FVector Eye,FRotator Look,bool Reduced,bool Muted=false,bool HandsFree=true);
        bool Interact(FVector Eye,FVector Aim,bool Pressed,FString& Prompt,FString& Status,FCompanySimulation& Sim,bool Play=false);
        void FoodAvailable(bool Available);
        bool Carrying() const;
        bool Open() const;
        int SnacksLeft(bool Juice) const;
        bool Food() const;
        bool MealAlreadyCounted() const;
        bool Visiting() const;
        bool Eating() const;
    };
}
