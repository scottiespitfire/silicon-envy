#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Sound/SoundWaveProcedural.h"
#include "EnvironmentalAudio.generated.h"

struct FEnvironmentStream;
struct FEnvironmentBank;
class AActor;
class UAudioComponent;

UCLASS(Transient)
class UEnvironmentalWave final : public USoundWaveProcedural
{
    GENERATED_BODY()
public:
    void InitializeStream(TSharedPtr<FEnvironmentStream,ESPMode::ThreadSafe> InStream);
    virtual Audio::EAudioMixerStreamDataFormat::Type GetGeneratedPCMDataFormat() const override
    {
        return Audio::EAudioMixerStreamDataFormat::Float;
    }
    virtual int32 GeneratePCMData(uint8* PCMData,const int32 SamplesNeeded) override;
private:
    TSharedPtr<FEnvironmentStream,ESPMode::ThreadSafe> Stream;
};

namespace Vectra
{
    struct FInWorldTime;
    class FCompanySimulation;

    // Game thread only. Door, window and motor positions are fractions.
    struct FEnvironmentalAudio
    {
        enum : uint8 { RoomTone46=1, DeskMotor46=2, Wind46=4, Rain46=8, All46=15 };
        uint8 Audible46=All46;
        void Update(UWorld* World,FVector OfficeOrigin,FVector LocalEar,FVector LocalFan,
                    const FInWorldTime& Time,float DoorOpen,float WindowOpen,float FanSpeed01,
                    bool bMuted,bool bPaused,bool bRadioPlaying,bool bNeighborhood=false);
        void UpdateGarage(UWorld* World,FVector Origin,const FCompanySimulation& Company,bool bMuted,bool bPaused,
                          FVector LocalTechnician);
        // Effects bus. Use the committed desk and desk-local printer center, even during previews.
        void UpdatePrinter(AActor* Office,const FTransform& Desk,bool Feed,bool Peel,bool Muted,
                           FVector PrinterSpot=FVector(-20.,53.,83.));
        void SetPrinterPaused(bool Paused,bool Muted=false);
#if !UE_BUILD_SHIPPING
        UAudioComponent* PrinterVoice(bool Paper) const;
        FTimerHandle PrinterCleanup(bool Paper) const;
#endif
        void Suspend();
        void Stop();
        int32 Voices() const;
    private:
        float BeginMix(UWorld* World,bool bGarage,bool bSilent);
        TSharedPtr<FEnvironmentBank> Bank;
        struct FPrinterContact
        {
            TWeakObjectPtr<UAudioComponent> Voice;
            TWeakObjectPtr<UWorld> World;
            FTimerHandle Cleanup;
            void Stop();
        };
        FPrinterContact PrinterMotor,PaperPeel;
        bool bPrinterPaused=false;
    };
}
