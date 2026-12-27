#pragma once

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RandomStream.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"

#include "StudioRecordings.h"
#include "CraftChime.h"

namespace Vectra
{
    enum EStudioCue : int32
    {
        UiNavigate, UiOpen, UiBack, UiAdjust, UiAdd, UiRemove, UiCheckout, UiConfirm,
        UiPin, UiCompare, UiInstrument, UiReady, UiBooked, UiMail, UiResearch, UiPaid,
        UiTile, UiBoost, UiMiss, UiReward, UiPhoneOpen, UiPhoneClose, UiPhoneTab, UiPhoneNotify,
        MachineSwitch, MachineSpin,
        CraftClick, CraftLift, CraftPeak, CraftRework, CraftFixed, CraftPass, CraftPaid,
        UiSale, UiReview, StudioCueCount
    };

    constexpr int32 RewardIndex(EStudioCue Kind)
    {
        return Kind==UiResearch?0:Kind==UiSale?1:Kind==UiReview?2:INDEX_NONE;
    }

    // Game thread only. Cache the dry gestures, never a player's mix level.
    inline const TArray<int16>& StudioSamples(EStudioCue Kind,bool Alternate=false)
    {
        constexpr int32 Rate=48000;
        const int32 Reward=RewardIndex(Kind);
        static TArray<int16> Bank[StudioCueCount+3];
        TArray<int16>& Data=Bank[Alternate && Reward>=0 ? int32(StudioCueCount)+Reward : int32(Kind)];
        if (!Data.IsEmpty()) return Data;
        if (Reward>=0 && Craft::ReadReward(Data,2*Reward+int32(Alternate))) return Data;

        const auto Extend=[&](int32 Size)
        {
            if (Size>Data.Num()) Data.AddZeroed(Size-Data.Num());
        };
        // Trim leader once. Most gestures need only the press, not the release.
        const auto Tap=[&](int32 At,int32 Length,float Speed,float Level)
        {
            static const TArray<float> Button=[](){
                TArray<float> Raw;
                CopyRecording(TEXT("Key"),Raw);
                float Peak=0.f;
                for (float V : Raw) Peak=FMath::Max(Peak,FMath::Abs(V));
                if (Peak<.001f) return TArray<float>();
                int32 Start=0;
                while (Start<Raw.Num() && FMath::Abs(Raw[Start])<Peak*.045f) ++Start;
                Raw.RemoveAt(0,FMath::Max(0,Start-24));
                for (float& V : Raw) V/=Peak;
                return Raw;
            }();
            FRandomStream Contact(3719);
            const int32 First=At*Rate/1000;
            const int32 Count=Length*Rate/1000;
            Extend(First+Count);
            float Felt=0.f;
            for (int32 I=0; I<Count; ++I)
            {
                const float Pos=float(I)*Speed;
                const float Tail=1.f-float(I)/(Count-1);
                float Sample=0.f;
                if (Button.IsEmpty())
                {
                    Felt+=.45f*(Contact.FRandRange(-1.f,1.f)-Felt);
                    const float T=Pos/Rate;
                    Sample=(.45f*FMath::Sin(2.f*UE_PI*T*(654.f-2800.f*T))+.65f*Felt)*Tail*Tail;
                }
                else if (int32(Pos)+1<Button.Num())
                    Sample=FMath::Lerp(Button[int32(Pos)],Button[int32(Pos)+1],Pos-int32(Pos));
                Data[First+I]+=int16(Level*Sample*FMath::Min(1.f,I/24.f)*FMath::Min(1.f,Tail*4.f));
            }
        };
        const auto Tone=[&](int32 At,int32 Length,float Hz,float Level)
        {
            const int32 First=At*Rate/1000;
            const int32 Count=Length*Rate/1000;
            Extend(First+Count);
            for (int32 I=0; I<Count; ++I)
            {
                const float T=float(I)/Rate;
                const float Phase=2.f*UE_PI*Hz*T;
                const float Tail=1.f-float(I)/(Count-1);
                const float Env=FMath::Min(1.f,T*250.f)*Tail*Tail;
                Data[First+I]+=int16(Level*Env*(FMath::Sin(Phase)+.13f*Tail*FMath::Sin(2.01f*Phase)));
            }
        };
        // Quiet movements, directional basket feedback, and a separate payment cadence.
        switch (Kind)
        {
        case CraftClick: case CraftLift: case CraftPeak: case CraftRework:
        case CraftFixed: case CraftPass: case CraftPaid:
            Craft::RenderStrike(Data,int32(Kind)-int32(CraftClick));
            break;
        case UiNavigate:   Tap(0,44,1.f,2150.f); break;
        case UiOpen:       Tap(0,78,.93f,2650.f); break;
        case UiBack:       Tap(0,56,.76f,1950.f); break;
        case UiAdjust:     Tap(0,28,1.12f,1640.f); break;
        case UiAdd:        Tap(0,41,1.f,2200.f); Tone(16,74,739.99f,940.f); break;
        case UiRemove:     Tap(0,41,.84f,2200.f); Tone(16,74,369.99f,940.f); break;
        case UiCheckout:   Tap(0,57,.91f,2750.f); Tap(65,69,.75f,2450.f); Tone(65,132,329.63f,1480.f); break;
        case UiConfirm:    Tone(0,128,369.99f,1510.f); Tone(76,164,554.37f,1320.f); break;
        case UiPin:        Tap(0,35,1.f,2750.f); Tone(24,116,659.26f,1410.f); break;
        case UiCompare:    Tap(0,34,.83f,1720.f); Tap(38,30,1.1f,1550.f); break;
        case UiInstrument: Tap(0,54,.88f,2320.f); Tone(25,127,440.f,1040.f); break;
        case UiReady:      Tone(0,139,659.26f,1730.f); Tone(97,169,659.26f,1600.f); break;
        case UiBooked:     Tone(0,223,493.88f,2160.f); Tone(104,297,659.26f,2110.f); break;
        case UiResearch:
        case UiReview:
        case UiMail:
            Tone(0,221,987.77f,2080.f);
            Tone(104,290,739.99f,2100.f);
            if (Kind==UiResearch) Tone(224,244,1108.73f,1620.f);
            break;
        case UiSale:
        case UiPaid:
            Tone(0,265,440.f,2320.f); Tone(90,301,554.37f,2250.f); Tone(180,380,659.26f,2150.f);
            break;
        case UiTile:       Tap(0,34,1.15f,1960.f); Tone(0,46,493.88f,890.f); break;
        case UiBoost:      Tone(0,106,554.37f,1120.f); Tone(52,138,1108.73f,1260.f); break;
        case UiMiss:       Tone(0,103,220.f,1890.f); Tone(49,136,146.83f,1870.f); break;
        case UiReward:     Tone(0,85,880.f,1380.f); Tone(38,116,1318.51f,1060.f); break;
        case UiPhoneOpen:  Tap(0,26,1.22f,1350.f); Tone(0,68,587.33f,680.f); Tone(42,96,880.f,760.f); break;
        case UiPhoneClose: Tap(0,24,.90f,1180.f); Tone(0,64,659.26f,540.f); Tone(32,76,440.f,520.f); break;
        case UiPhoneTab:   Tap(0,22,1.38f,1020.f); Tone(0,36,783.99f,380.f); break;
        case UiPhoneNotify:
        {
            // Muted double-pulse pocket haptic buzz + crisp tiny OLED chime.
            Extend(FMath::RoundToInt(.44f*Rate));
            for (int32 Pulse=0; Pulse<2; ++Pulse)
            {
                const int32 Start=FMath::RoundToInt((Pulse==0 ? .01f : .19f)*Rate);
                const int32 Len=FMath::RoundToInt(.11f*Rate);
                for (int32 I=0; I<Len; ++I)
                {
                    const float U=float(I)/Len;
                    const float Env=FMath::Sin(UE_PI*U);
                    const float T=float(I)/Rate;
                    Data[Start+I]+=int16(1350.f*Env*(.72f*FMath::Sin(2.f*UE_PI*142.f*T)+.28f*FMath::Sin(2.f*UE_PI*284.f*T)));
                }
            }
            Tone(14,88,1046.5f,620.f);
            Tone(92,120,1318.5f,580.f);
            break;
        }
        case MachineSwitch:
        case MachineSpin:
        {
            const bool Motor=Kind==MachineSpin;
            const float Length=Motor ? .84f : .11f;
            Extend(FMath::RoundToInt(Length*Rate));
            FRandomStream Noise(17);
            float Phase=0.f;
            for (int32 I=0;I<Data.Num();++I)
            {
                const float T=float(I)/Rate;
                const float Hiss=Noise.FRandRange(-1.f,1.f);
                float Amp=(Hiss*.44f+FMath::Sin(2.f*UE_PI*840.f*T))*FMath::Exp(-T*67.f);
                if (Motor)
                {
                    const float Load=FMath::Sin(UE_PI*T/Length);
                    Phase+=2.f*UE_PI*(86.f+Load*148.f)/Rate;
                    Amp+=Load*(.29f*FMath::Sin(Phase)+.1f*FMath::Sin(Phase*2.f)+.13f*Hiss);
                }
                Data[I]=int16(Amp*4600.f);
            }
            break;
        }
        default: break;
        }
        return Data;
    }

    inline void PlayStudioCue(UWorld* World,EStudioCue Kind)
    {
        static const bool bSilent=FParse::Param(FCommandLine::Get(),TEXT("nosound"));
        if (bSilent || !IsValid(World) || World->bIsTearingDown || !World->AllowAudioPlayback()) return;
        if (Kind<0 || Kind>=StudioCueCount) return;
        const float Gain=(Kind==MachineSwitch || Kind==MachineSpin) ? FxGain(World) : NoticeGain(World);
        if (Gain<=0.f) return;

        constexpr int32 Rate=48000;
        static bool Alternate[3]{};
        const int32 Reward=RewardIndex(Kind);
        const auto& Samples=StudioSamples(Kind,Reward>=0 && Alternate[Reward]);
        auto* Wave=NewObject<USoundWaveProcedural>();
        Wave->SetSampleRate(Rate);
        Wave->NumChannels=1;
        Wave->Duration=float(Samples.Num())/Rate;
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
        if (auto* Voice=UGameplayStatics::SpawnSound2D(World,Wave,Gain))
        {
            if (Reward>=0) Alternate[Reward]=!Alternate[Reward];
            FTimerHandle Stop;
            World->GetTimerManager().SetTimer(Stop,FTimerDelegate::CreateWeakLambda(Voice,
                [Voice](){ Voice->Stop(); }),Wave->Duration+.08f,false);
        }
    }

    // Title and the audio fixture also call this without the workshop HUD.
    inline void PlayStudioCue(UWorld* World,bool bCommit)
    {
        PlayStudioCue(World,bCommit ? UiConfirm : UiNavigate);
    }
}
