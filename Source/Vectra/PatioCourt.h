#pragma once

#include "CoreMinimal.h"

class AActor;
class AWorkshopPawn;
class UMaterialInterface;
class UStaticMesh;

namespace Vectra
{
    // The gate and court belong to the current visit, independent of the company.
    // Position arguments are in office-local cm. Aim is the unit camera direction.
    class FPatioCourt
    {
    public:
        void Setup(AActor* Office,UStaticMesh* Cube,UStaticMesh* Cylinder,UStaticMesh* Sphere,UMaterialInterface* Paint);
        void Reset();
        void Tick(float Delta,AWorkshopPawn* Walker,bool bReducedMotion,bool bMuted,bool bNight);
        FString Prompt(FVector Eye,FVector Aim) const;
        bool Use(FVector Eye,FVector Aim);
        bool Shoot(FVector Eye,FVector Aim);
        bool Held() const;
        bool GateOpen() const;
        void SetGate(bool Open);
        bool AtGate(FVector Eye,FVector Aim) const;
        int32 Score() const;
        bool Dribbling() const;
        int32 Dribbles() const;
        int32 Attempts() const;
        int32 Streak() const;
        int32 BestStreak() const;
        void RestoreBest(int32 SavedBest);
        bool ToggleFreeThrows();
        bool FreeThrows() const;
        void NextRound();
        void NextSkin();
        int32 SkinIndex() const;
        int32 ModeIndex() const;
        int32 RoundMakes() const;
        int32 RoundAttempts() const;
        bool RoundComplete() const;
        FString ChallengeHint() const;
        bool LastBasketBanked() const;
        FVector BallLocation() const;

    private:
        struct FCourtScene;
        TSharedPtr<FCourtScene> Scene;
    };
}
