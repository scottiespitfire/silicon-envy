#pragma once
#include "CoreMinimal.h"

class UAudioComponent;
class UWorld;
namespace Vectra::Cast54
{
    // Immutable while held. Read on the game thread only. The audio thread
    // consumes its own copy, never a streamed or evictable pointer.
    TSharedPtr<const TArray<int16>> Samples(const TCHAR* Name);
    const TCHAR* Caption(const TCHAR* Name);
    const TCHAR* Speaker(const TCHAR* Name);
    int32 Frames(const TCHAR* Name);
    bool Available(const TCHAR* Name);
    UAudioComponent* Play(UWorld* World,const TCHAR* Key,float Gain,const FVector* Location=nullptr,bool Preview=false);
    UAudioComponent* SampleBus(UWorld* World,int32 Bus,float Level);
}
