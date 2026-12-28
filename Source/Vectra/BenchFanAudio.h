#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "BenchFault47.h"
#include "BenchFanAudio.generated.h"

class UAudioComponent;
class UWorld;
struct FBenchFanMotor;

UCLASS(Transient)
class UBenchFanWave final : public USoundWaveProcedural
{
    GENERATED_BODY()
public:
    void InitializeFan(float RPM,float Demand,int32 Cooler,Vectra::EBenchCue47 Cue,float Drive);
    void SetFanSpeed(float RPM,float Demand,Vectra::EBenchCue47 Cue,float Drive);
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
    // FEdition::Cooler selects stock dual, single or triple at motor start.
    void UpdateBenchFan(UWorld* World,UAudioComponent*& Voice,FVector Location,float RPM,
                        float UsagePercent=0.f,int32 Cooler=0,EBenchCue47 Cue=EBenchCue47::None,float Drive=0.f);
}
