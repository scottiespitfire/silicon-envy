#pragma once
#include "StudioRecordings.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// Short interface foley. Map the attack of the recorded latch onto damped metal
// and ceramic modes. Leave room for the actual pad, film or fan sounds under it.
namespace Vectra::Craft
{
    // Three events, two distinct 500 ms, 48 kHz mono PCM16 edits per event.
    inline bool ReadReward(TArray<int16>& Out,int32 Take)
    {
        constexpr int32 Frames=24000;
        static const TArray<uint8> Bank=[](){
            TArray<uint8> Bytes;
            if (!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("WorkshopAudio/Rewards.pcm"))) ||
                Bytes.Num()!=4+6*Frames*2 || FMemory::Memcmp(Bytes.GetData(),"EVR1",4)!=0) Bytes.Reset();
            return Bytes;
        }();
        if (Take<0 || Take>=6 || Bank.IsEmpty()) return false;
        Out.SetNumUninitialized(Frames);
        FMemory::Memcpy(Out.GetData(),Bank.GetData()+4+Take*Frames*2,Frames*2);
        return true;
    }

    inline void RenderStrike(TArray<int16>& Out,int32 Index)
    {
        constexpr int32 Rate=48000;
        const bool Repair=Index==3, Corrected=Index==4, Pass=Index==5, Paid=Index==6;
        const float Base=Repair?218.f:Corrected?546.f:Pass?607.f:Paid?719.f:Index==2?818.f:Index==1?731.f:648.f;
        const int32 Length=Paid?654:Pass?489:Repair?207:Corrected?248:204;
        Out.Init(0,Length*48);
        // Six 150 ms one-shots, loaded once with the other interface cues.
        static const TArray<uint8> Bank=[](){
            TArray<uint8> Bytes;
            if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("WorkshopAudio/Craft.pcm"))) ||
                Bytes.Num()!=86404 || FMemory::Memcmp(Bytes.GetData(),"EVC1",4)!=0) Bytes.Reset();
            return Bytes;
        }();
        TArray<float> Contact;
        if(!Repair && Bank.Num())
        {
            const int32 Take=Index>=4?Index-1:Index;
            Contact.SetNumUninitialized(7200);
            for(int32 N=0;N<7200;++N)
            {
                int16 Value16;
                FMemory::Memcpy(&Value16,Bank.GetData()+4+Take*14400+N*2,2);
                Contact[N]=float(Value16)/32768.f;
            }
        }
        else
            CopyRecording(Repair?TEXT("WoodSettle0"):TEXT("ClampLock0"),Contact);
        float High=0.f;
        for(const float V:Contact) High=FMath::Max(High,FMath::Abs(V));
        int32 Head=0;
        while(Head<Contact.Num() && FMath::Abs(Contact[Head])<.08f*High) ++Head;
        const auto Impact=[&](int32 Start,float RateFactor,float Strength,float Sustain)
        {
            const float Hz=Base*RateFactor;

            for(int32 N=0;N<Out.Num()-Start;++N)
            {
                const float T=float(N)/Rate;
                const float Tail=FMath::Clamp(float(Out.Num()-Start-N-1)/960.f,0.f,1.f);
                const float Attack=FMath::Min(1.f,T*390.f);
                const float Phase=UE_TWO_PI*Hz*T;
                // The initial fleck dies out first. Two close modes in the body
                // create a small, natural movement without a pitch sweep.
                const float Body=FMath::Exp(-T/Sustain)*(.65f*FMath::Sin(Phase)+.24f*FMath::Sin(1.006f*Phase));
                const float Rim=FMath::Exp(-T*48.f)*(.24f*FMath::Sin(Phase*2.67f)+.092f*FMath::Sin(Phase*4.18f));
                const float Sample=(Body+(Repair?.18f:1.f)*Rim)*Attack;
                const int32 I=Start+N;
                Out[I]=int16(FMath::Clamp(float(Out[I])+Sample*Strength*Tail*FMath::Min(1.f,N/24.f),-5200.f,5200.f));
            }
        };
        if(Repair) { Impact(0,1.13f,2030.f,.040f); Impact(52*48,.78f,1800.f,.041f); }
        else if(Paid) { Impact(0,.69f,1820.f,.061f); Impact(66*48,1.f,2420.f,.110f); Impact(151*48,1.505f,1770.f,.110f); }
        else if(Pass) { Impact(0,1.f,2210.f,.068f); Impact(86*48,1.496f,2010.f,.090f); }
        else if(Corrected) { Impact(0,.80f,1490.f,.030f); Impact(55*48,1.f,1680.f,.050f); }
        else Impact(14*48,1.f,1040.f,.032f);
        float Filter=0.f;
        Head=FMath::Max(0,Head-64);
        for(int32 I=0;I<7200 && Head+I<Contact.Num() && High>.0001f;++I)
        {
            Filter+=(Repair?.41f:.70f)*(Contact[Head+I]/High-Filter);
            const float Fade=FMath::Clamp(FMath::Min(7200-I,Contact.Num()-Head-I)/620.f,0.f,1.f);
            const float Level=Repair?3500.f:Paid?4450.f:4050.f;
            Out[I]=int16(FMath::Clamp(float(Out[I])+Filter*Level*Fade*FMath::Min(1.f,I/32.f),-5500.f,5500.f));
        }
    }
}
