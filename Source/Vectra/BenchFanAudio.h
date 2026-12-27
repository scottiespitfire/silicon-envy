#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "BenchFanAudio.generated.h"

class UAudioComponent;
class UWorld;
struct FBenchFanMotor;

UCLASS(Transient)
class UBenchFanWave final : public USoundWaveProcedural
{
    GENERATED_BODY()
public:
    void InitializeFan(float RPM,float Demand);
    void SetFanSpeed(float RPM,float Demand);
    virtual Audio::EAudioMixerStreamDataFormat::Type GetGeneratedPCMDataFormat() const override
    {
        return Audio::EAudioMixerStreamDataFormat::Float;
    }
    virtual int32 GeneratePCMData(uint8* PCMData,const int32 SamplesNeeded) override;

private:
    TSharedPtr<FBenchFanMotor,ESPMode::ThreadSafe> Motor;
};

namespace Vectra
{
    // Game thread. Pass only live benchmark telemetry. Zero releases this voice.
    void UpdateBenchFan(UWorld* World,UAudioComponent*& Voice,FVector Location,float RPM,float UsagePercent=0.f);
}
