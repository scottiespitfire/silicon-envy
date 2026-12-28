#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "WorkshopRadioAudio.generated.h"

class UAudioComponent;
class UWorld;
struct FWorkshopSynth;

struct FLocalBroadcast;
UCLASS(Transient)
class UWorkshopRadioWave final : public USoundWaveProcedural
{
    GENERATED_BODY()
public:
    void InitializeRadio(int32 Station);
    void SetBulletin(const FLocalBroadcast& Program);
    void Tune(int32 Station,float Gain,bool bIntro=false,float Pan=0.f,float LowPassHz=0.f,double Seconds=0.,bool RecentSale=false);
    virtual Audio::EAudioMixerStreamDataFormat::Type GetGeneratedPCMDataFormat() const override
    {
        return Audio::EAudioMixerStreamDataFormat::Float;
    }
    virtual int32 GeneratePCMData(uint8* PCMData, const int32 SamplesNeeded) override;

private:
    TSharedPtr<FWorkshopSynth, ESPMode::ThreadSafe> Synth;
};

// One mixer voice for apartment music and speech. Tuning both devices to
// the same report never starts a second, slightly delayed copy.
struct FLocalBroadcast
{
    int32 Clip=0;
    float Level=0.f, Pan=0.f, Cutoff=16000.f;
    double Seconds=0.;
    bool Dialogue54=false;
};

struct FListenerEvents47
{
    double JulesAge=-1.;
    bool RecentSale=false;
    int32 Call=0;
    double CallAge=0.;
    float CallLevel=0.f;
    bool Dialogue54=false;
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
                         float DoorOpen,double Seconds=0.,const FTransform& RigToOffice=FTransform::Identity,
                         int32 Report=0,int32 TV=0,FVector Screen=FVector::ZeroVector,float TVLevel=0.f,
                         int32 Feature=0,double ShotAge=0.,FListenerEvents47 Events={});
    void StopRadio(UAudioComponent* Channel);
}
