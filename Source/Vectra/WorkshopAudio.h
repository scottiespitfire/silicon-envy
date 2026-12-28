#pragma once

#include "CoreTypes.h"
#include "Engine/TimerHandle.h"
#include "Containers/Array.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "Math/Vector.h"

class UWorld;
class AActor;
class UAudioComponent;
class USceneComponent;

namespace Vectra
{
    // Short procedural recordings own a game-time cleanup timer as well
    // as a mixer voice. Both must pause together while Settings is open.
    struct FContactAudio
    {
        struct FVoice { TWeakObjectPtr<UAudioComponent> Audio; FTimerHandle Cleanup; float DryGain=1.f; bool bMachine=false; };
        TArray<FVoice> Voices;
        void Pause(bool Paused,bool Muted);
        void Track(UAudioComponent* Voice,FTimerHandle Timer,float DryGain=1.f,bool bMachine=false);
    };

    enum class EFooting : uint8 { Wood, Carpet, Outdoor, Patio, Yard, Tile = Wood, Concrete = Outdoor };
    void PrimeWorkshopAudio(UWorld* World);
    void PlayStep(UWorld* World, EFooting Footing, bool bQuick, int32 StepIndex, float Rain01 = 0.f);
    void TriggerNoticeDuck(UWorld* World, float HoldSeconds = 0.9f);
    float NoticeDuck(UWorld* World, bool bRadio);
    // 1 GPU package, 2 one memory chip, 3 heatsink, 4 fans, 5 test harness.
    void PlayAssembly(UWorld* World, int32 Stage, bool bUndo, float SeatDelay = 0.f,
                      const FVector* WorldPoint=nullptr);
    void PlayThermalPrep(UWorld* World, bool bPaste,int32 Pads,bool bReduced);
    void PlayPlasticPeel(UWorld* World);
    // Item -1 opens the box. Items 0-4 follow PartsCatalog. False lifts a part, true sets it down.
    void PlayUnpack(UWorld* World, int32 Item, bool bStowing);
    // One contact on successful installation. Local is relative to the office.
    void PlayInstall(UWorld* World,AActor* Office,FVector Local,bool Printer);
    // Items 1-6. Set Moved only for a committed change to an installed item's location.
    void PlayWorktop(UWorld* World,AActor* Office,FVector Local,int32 Item,bool Moved);
    void PlayRatchet(UWorld* World,int32 Corner,float TurnSeconds=.21f,bool bReverse=false,FContactAudio* Contacts=nullptr);
    // Committed office-local contact points. Water uses the soil surface.
    void PlayPlanter(UWorld* World,AActor* Office,FVector Local,bool Picking);
    void PlayDeskSettle(UWorld* World,AActor* Office,FVector Local);
    void PlayWaterPlant(UWorld* World,FContactAudio* Contacts=nullptr,
                        AActor* Office=nullptr,FVector Local=FVector::ZeroVector);
    // One draw and release per gesture. The optional draw stops on release or mute.
    void UpdateBreakAudio(UWorld* World,bool bActive,bool bDrawing,float Breath);
    // One passing gust. Trigger with the foliage motion, at least 3 s apart.
    UAudioComponent* PlayLeafWind(UWorld* World, float Strength,float Rain=0.f);
    // Trigger once when the gate changes direction. Zero time is reduced motion.
    void PlayGate(UWorld* World,USceneComponent* Gate,bool bOpening,float TravelSeconds);
    void PlayScanner48(UWorld* World,const FVector& At);
    void PlayPatioSlider(UWorld* World,FVector Point,bool Opening);
    void PlayDelivery(UWorld* World,AActor* Office=nullptr);
    void PlayPack(UWorld* World);
    UAudioComponent* PlayPrint(UWorld* World,const FVector* WorldPoint=nullptr,FTimerHandle* Cleanup=nullptr);
    void PlaySeal(UWorld* World);
}
