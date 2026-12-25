#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "WorkshopRadioAudio.generated.h"

class UAudioComponent;
class UWorld;
struct FWorkshopSynth;

// Each world has one receiver. Menu and apartment share the same playhead.
UCLASS(Transient)
class UWorkshopRadioWave final : public USoundWaveProcedural
{
    GENERATED_BODY()
public:
    void InitializeRadio(int32 Station);
    void Tune(int32 Station,float Gain,bool bIntro=false,float Pan=0.f,float LowPassHz=0.f,double Seconds=0.);
    virtual Audio::EAudioMixerStreamDataFormat::Type GetGeneratedPCMDataFormat() const override
    {
        return Audio::EAudioMixerStreamDataFormat::Float;
    }
    virtual int32 GeneratePCMData(uint8* PCMData, const int32 SamplesNeeded) override;

private:
    TSharedPtr<FWorkshopSynth, ESPMode::ThreadSafe> Synth;
};

namespace Vectra
{
    const TCHAR* RadioStationName(int32 Station);
    UAudioComponent* StartRadio(UWorld* World, int32 Station);
    // Nonpositive cutoff keeps the unprocessed stereo score. Pan is -1 left to +1 right.
    void UpdateRadio(UAudioComponent* Channel,int32 Station,float Gain,bool bIntro=false,float Pan=0.f,float LowPassHz=0.f,double Seconds=0.);
    // Ear and Facing are in the office frame. Only the source moves with the
    // console. Identity keeps the original layout for the isolated mixer test.
    void UpdateRoomRadio(UAudioComponent* Channel,int32 Station,float Gain,FVector Ear,FRotator Facing,
                         float DoorOpen,double Seconds=0.,const FTransform& RigToOffice=FTransform::Identity);
    void StopRadio(UAudioComponent* Channel);
}
