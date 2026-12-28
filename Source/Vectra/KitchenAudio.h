#pragma once
#include "Containers/Array.h"
#include "Engine/TimerHandle.h"
#include "Math/Vector.h"

class AActor;
class UWorld;
class UAudioComponent;

namespace Vectra
{
    enum class EKitchenCue
    {
        FillCup, FillPan, Pour, Sip, Grinder, Boil, Noodles, Eat, SetDown,
        Cupboard, Bag, Beans, Tank, Tear, FillTank, PanDown, StickDown, CloseCupboard,
        FillCan, CanDown, Egg
    };
    enum class EFridgeCue { Apple, Juice, LiftTin, ReturnTin, FillBowl };
    UAudioComponent* PlayFridgeCue(UWorld* World,EFridgeCue Cue,AActor* Room=nullptr);
    UAudioComponent* PlayPeelAt(UWorld* World,AActor* Office,const FVector& LocalPoint,FTimerHandle* Cleanup=nullptr);
    struct FKitchenLoop
    {
        TArray<float> Recording, Tail;
        int32 Cursor=0;
    };
    UAudioComponent* PlayKitchenCue(UWorld* World,EKitchenCue Cue,float Gain,AActor* Room=nullptr,int32 Cabinet=0,
        FTimerHandle* Cleanup=nullptr,bool OnTray=false);
    UAudioComponent* UpdateSimmer(UWorld* World,UAudioComponent* Voice,float Gain,AActor* Room,FKitchenLoop& Loop);
}
