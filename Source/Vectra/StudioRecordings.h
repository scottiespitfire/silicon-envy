#pragma once
#include "CoreMinimal.h"
#include "Containers/Array.h"

class UWorld;

namespace Vectra
{
    // Game thread only. 48 kHz, mono, floating point with headroom.
    bool CopyRecording(const TCHAR* Name, TArray<float>& Mono);
    void PlayFixture(UWorld* World,const TCHAR* Name,FVector Location,float Gain=.25f,float Speed=1.f);
    void ReadStudioMix(UWorld* World);
    float FxGain(UWorld* World);
    float AmbienceGain(UWorld* World);
    float NoticeGain(UWorld* World);
    void SetFxGain(UWorld* World, float Level);
    void SetAmbienceGain(UWorld* World, float Level);
    void SetNoticeGain(UWorld* World, float Level);
}
