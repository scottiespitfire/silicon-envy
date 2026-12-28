#pragma once

#include "CoreMinimal.h"
#include "GarageLife48.h"
#include "Sam54.h"

class UWorld;
class UAudioComponent;

namespace Vectra
{
    // Per-visit state. No timers advance the garage, and no audio is serialized.
    struct FGarageAudio49
    {
        void Reset();
        void Door(UWorld* World,FVector Origin,float OldSlide,float Slide,bool Muted);
        void Technician(UWorld* World,FVector Origin,const FGaragePose48& Pose,double Now,bool Audible);
        bool Denied=false;
        FSamShift54 Shift;

    private:
        TWeakObjectPtr<UAudioComponent> Rail;
        bool Opening=false;
        FGaragePose48 Previous{};
        double SampledAt=-1.,LastShoe=-1.;
        uint32 Shoe=0;
    };
}
