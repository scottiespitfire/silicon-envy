#pragma once

#include "CoreMinimal.h"

class AActor;
class APlayerCameraManager;
class UAudioComponent;
class UMaterialInterface;
class UStaticMesh;
class UWorld;

namespace Vectra
{
    class FCompanySimulation;
    struct FCarryHandsInput;
    // Kitchen snapshots keep stable countertop states. The company owns
    // ingredient counts. A paid serving is charged on the first sip or bite.
    class FKitchen
    {
    public:
        void Setup(AActor* Office,UStaticMesh* Cube,UStaticMesh* Cylinder,UStaticMesh* Ball,UMaterialInterface* Surface);
        void Reset();
        uint16 Snapshot() const;
        static bool Valid(uint16 Bits);
        uint8 BreakfastSnapshot() const;
        uint8 Recipe() const;
        static bool ValidBreakfast(uint16 Bits,uint8 Breakfast,uint8 Dish=0);
        uint8 CoffeeProfile() const;
        void Restore(uint16 Bits,bool Egg=false,bool Basil=false,uint8 Breakfast=0,uint8 CoffeeProfileCode=0,uint8 Dish=0,
                     bool TrayAvailable=true);
        // Settle unattended cooking before the clock skip is saved.
        void SkipTime();
        void SetPaused(bool Paused,bool Muted);
#if !UE_BUILD_SHIPPING
        int32 VoiceCount(bool Paused) const;
        UAudioComponent* TestVoice() const;
#endif
        // Eye and Aim use office-local centimeters and a unit view direction.
        void Tick(float Delta,FVector Eye,FVector Aim,bool Muted,bool ReducedMotion);
        bool PoseHands(FCarryHandsInput& Hands,const APlayerCameraManager* CameraPOV) const;
        void Breeze(float WindowOpen,float DoorOpen,double Seconds,bool ReducedMotion);
        bool Interact(FVector Eye,FVector Aim,bool Pressed,bool Muted,FString& Prompt,FString& Status,FCompanySimulation& Sim,
                      bool TrayAvailable=true);
        static FVector CanHome() { return {-65.,170.,91.}; }
        static FVector Tray() { return {-394.,112.,58.}; }
        static FVector EggSpot() { return {-112.25,194.,93.}; }
        bool CarryingCan() const;
        bool HoldingMug() const;
        bool MugOnTray() const;
        bool HoldingBowl() const;
        bool BowlOnTray() const;
        // Hand-served bowl or plate. A bite counts when its lift starts.
        int32 BitesTaken() const;
        bool TakingBite() const;
        bool CarryingWater() const;
        bool Watering() const;
        void PourWater(FVector Soil,bool Desk);
        bool CanGarnish() const;
        bool BasilRamen() const;
        bool AddBasil(FVector From);
        void UpdateStock(const FCompanySimulation& Sim);
        bool Idle() const;
        bool CupboardOpen(int32 Index) const;
        bool Carrying() const;
        bool BeansLoaded() const;
        bool TankFull() const;
        bool PacketOpen() const;
        bool CoffeeReady() const;
        bool WaterReady() const;
        bool PotBoiling() const;
        bool RamenReady() const;
        // The sachet occupies the hand briefly. The flavor stays with the bowl.
        bool AddingChili() const;
        bool ChiliRamen() const;
        bool AddingEgg() const;
        bool EggRamen() const;
    private:
        struct FKitchenScene;
        TSharedPtr<FKitchenScene> Scene;
    };

    void PlayLabelPeel(UWorld* World);
    enum class ECourtSound { Ground, Rim, Board, Fence, Net, Gather, Throw };
    // Hand contacts and isolated fixtures can omit the world-space anchor.
    void PlayCourtImpact(UWorld* World,float Strength,ECourtSound Surface=ECourtSound::Ground,
        AActor* Office=nullptr,FVector LocalPoint=FVector::ZeroVector);
}
