#pragma once
#include "CoreMinimal.h"
#include "Containers/Array.h"

class UWorld;
class UAudioComponent;

namespace Vectra
{
    // Game thread only. 48 kHz, mono, floating point with headroom.
    // Optional private bank. Immutable until module unload, opened on the game thread.
    const TArray<int16>* StudioMaster(const TCHAR* Name);
    // Read-only interleaved stereo. Lifetime matches the studio bank.
    TConstArrayView<int16> StudioProgram(const TCHAR* Name);
    bool CopyRecording(const TCHAR* Name, TArray<float>& Mono);
    // A moving fixture can fade its previous take when travel reverses.
    UAudioComponent* PlayFixture(UWorld* World,const TCHAR* Name,FVector Location,float Gain=.25f,float Speed=1.f);
    void ReadStudioMix(UWorld* World);
    float MachineGain54(UWorld* World);
    float DialogueGain54(UWorld* World);
    float MediaGain54(UWorld* World);
    void SetMachineGain54(UWorld* World,float Level);
    void SetDialogueGain54(UWorld* World,float Level);
    void SetMediaGain54(UWorld* World,float Level);
    float FxGain(UWorld* World);
    float AmbienceGain(UWorld* World);
    float NoticeGain(UWorld* World);
    void SetFxGain(UWorld* World, float Level);
    void SetAmbienceGain(UWorld* World, float Level);
    void SetNoticeGain(UWorld* World, float Level);
}
