#pragma once
#include "AfterHoursKeys.h"
#include "StudioRecordings.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"

namespace Vectra::AfterHours
{
    inline void PlayKey(UWorld* World,int Id)
    {
        if (!World || Id<0 || Id>=24) return;
        const float Gain=.52f*Vectra::FxGain(World);
        if(Gain<=0.f) return;
        TArray<int16> PCM;
        PCM.SetNumUninitialized(FKeys::Samples);
        for(int I=0;I<PCM.Num();++I) PCM[I]=FKeys::Sample(Id,I);
        auto* Sound=NewObject<USoundWaveProcedural>();
        Sound->SetSampleRate(FKeys::Rate);
        Sound->NumChannels=1;
        Sound->Duration=float(FKeys::Samples)/FKeys::Rate;
        Sound->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
        if(auto* Speaker=UGameplayStatics::SpawnSound2D(World,Sound,Gain))
        {
            FTimerHandle Cleanup;
            World->GetTimerManager().SetTimer(Cleanup,FTimerDelegate::CreateWeakLambda(Speaker,
                [Speaker](){ Speaker->Stop(); }),Sound->Duration+.08f,false);
        }
    }
}
