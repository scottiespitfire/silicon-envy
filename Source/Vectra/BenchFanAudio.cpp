#include "BenchFanAudio.h"
#include "StudioRecordings.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundAttenuation.h"
#include <atomic>

namespace
{
    struct FBenchFanTake
    {
        TArray<float> Samples;

        // Game thread, once. Fold the last 320 ms into the beginning.
        // Equal-power weights keep the uncorrelated airflow at a steady level.
        FBenchFanTake()
        {
            constexpr int32 Overlap=15360;
            if(!Vectra::CopyRecording(TEXT("GPUFan"),Samples) || Samples.Num()<3*Overlap)
            {
                Samples.Reset();
                return;
            }
            const int32 End=Samples.Num()-Overlap;
            for(int32 I=0;I<Overlap;++I)
            {
                float Head,Tail;
                FMath::SinCos(&Head,&Tail,.5f*UE_PI*float(I)/(Overlap-1));
                Samples[I]=Tail*Samples[End+I]+Head*Samples[I];
            }
            Samples.SetNum(End,EAllowShrinking::No);
        }
    };
}

// Only RPM and normalized GPU demand cross threads. The recorded airflow is
// immutable and each mixer voice keeps its own read position and phases.
struct FBenchFanMotor
{
    static constexpr int32 Rate=48000;
    TSharedPtr<const FBenchFanTake,ESPMode::ThreadSafe> Take;
    double Cursor=0.;
    float Rumble=0.f;
    std::atomic<float> Target{0.f};
    std::atomic<float> TargetDemand{0.f};
    float Speed=0.f, Gain=0.f, Demand=0.f;
    float Air=0.f, Low=0.f, Body=0.f;
    uint32 Rotor=0, Twin=0, Seed=251607u;
    float Table[1025]{};

    FBenchFanMotor(float RPM,float InitialDemand) : Target(RPM), TargetDemand(InitialDemand), Speed(RPM*.62f)
    {
        static const auto Recording=MakeShared<FBenchFanTake,ESPMode::ThreadSafe>();
        Take=Recording;
        for (int32 I=0;I<=1024;++I) Table[I]=FMath::Sin(I*(2.f*UE_PI/1024.f));
    }

    float Tone(uint32 Phase) const
    {
        const uint32 I=Phase>>22;
        return Table[I]+(Table[I+1]-Table[I])*float(Phase&4194303u)*(1.f/4194304.f);
    }

    void Render(float* Out,int32 Count)
    {
        const float Requested=Target.load(std::memory_order_relaxed);
        const float Utilization=TargetDemand.load(std::memory_order_relaxed);
        const auto& PCM=Take->Samples;
        for (int32 I=0;I<Count;++I)
        {
            Speed+=.00045f*(Requested-Speed);
            // Load changes faster than rotor speed. Keep the tonal center locked
            // to RPM and let the airflow open up before the blades catch up.
            Demand+=(Utilization>Demand?.00060f:.00016f)*(Utilization-Demand);
            const float Load=FMath::Min(1.f,Speed/2300.f)+FMath::Max(0.f,Speed-2300.f)*.0001f;
            Gain+=.00085f*((.004f+.029f*Load*Load)*(.82f+.36f*Demand)-Gain);
            Seed=1664525u*Seed+1013904223u;
            const float White=float(Seed>>8)*(1.f/8388608.f)-1.f;
            // Open the air band gradually under load. Remove low rumble.
            Air+=(.105f+.128f*Load+.036f*Demand)*(White-Air);
            Body+=.064f*(Air-Body);
            Low+=.016f*(Body-Low);
            const float Wash=.79f*(Air-Low)+.37f*(Body-Low);

            // Physical blade pass at 11 x RPM / 60, independent of the
            // deliberately slower on-screen rotation. Slight rotor mismatch.
            const uint32 Step=uint32(Speed*(4294967296.f/(60.f*Rate)));
            Rotor+=Step;
            Twin+=Step+Step/138u;
            const float Blades=.042f*Tone(11u*Rotor)+.027f*Tone(11u*Twin);
            const float MotorTone=.040f*Tone(4u*Rotor)+.012f*Tone(22u*Rotor)+.009f*Demand*Tone(33u*Rotor);
            if(PCM.IsEmpty())
            {
                Out[I]=1.75f*Gain*(Wash+Blades+MotorTone);
                continue;
            }
            // Pitch the air modestly. The two blade-pass frequencies above
            // follow real telemetry across the full speed range.
            const int32 A=int32(Cursor), B=A+1<PCM.Num() ? A+1 : 0;
            const float Recorded=FMath::Lerp(PCM[A],PCM[B],float(Cursor-A));
            Cursor+=.71+.34*Load;
            if(Cursor>=PCM.Num()) Cursor-=PCM.Num();
            Rumble+=.0045f*(Recorded-Rumble);
            Out[I]=Gain*(3.6f*(Recorded-Rumble)+.32f*Wash+Blades+MotorTone);
        }
    }
};

void UBenchFanWave::InitializeFan(float RPM,float Demand)
{
    SetSampleRate(FBenchFanMotor::Rate);
    NumChannels=1;
    bLooping=true;
    bCanProcessAsync=true;
    VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
    Motor=MakeShared<FBenchFanMotor,ESPMode::ThreadSafe>(RPM,Demand);
}

void UBenchFanWave::SetFanSpeed(float RPM,float Demand)
{
    if (!Motor) return;
    Motor->Target.store(RPM,std::memory_order_relaxed);
    Motor->TargetDemand.store(Demand,std::memory_order_relaxed);
}

int32 UBenchFanWave::GeneratePCMData(uint8* PCMData,const int32 SamplesNeeded)
{
    if (!Motor || !PCMData || SamplesNeeded<=0) return 0;
    Motor->Render(reinterpret_cast<float*>(PCMData),SamplesNeeded);
    return SamplesNeeded*int32(sizeof(float));
}

void Vectra::UpdateBenchFan(UWorld* World,UAudioComponent*& Voice,FVector Location,float RPM,float UsagePercent)
{
    static const bool bDisabled=FParse::Param(FCommandLine::Get(),TEXT("nosound"));
    static TMap<TWeakObjectPtr<UWorld>,double> NextStart;
    if (bDisabled || !FMath::IsFinite(RPM) || RPM<=0.f || !IsValid(World) ||
        World->bIsTearingDown || !World->AllowAudioPlayback() || Location.ContainsNaN())
    {
        if (IsValid(Voice))
        {
            Voice->FadeOut(.067f,0.f);
            if (double* When=NextStart.Find(TWeakObjectPtr<UWorld>(Voice->GetWorld())))
                *When=FPlatformTime::Seconds()+.075;
        }
        Voice=nullptr;
        return;
    }
    RPM=FMath::Min(RPM,4500.f);
    const float Demand=FMath::IsFinite(UsagePercent)?FMath::Clamp(UsagePercent*.01f,0.f,1.f):0.f;
    const float Level=.81f*FxGain(World);
    if (IsValid(Voice))
    {
        auto* Wave=Cast<UBenchFanWave>(Voice->Sound.Get());
        if (Wave && Voice->GetWorld()==World && Voice->IsPlaying())
        {
            Wave->SetFanSpeed(RPM,Demand);
            if(!FMath::IsNearlyEqual(Voice->VolumeMultiplier,Level)) Voice->SetVolumeMultiplier(Level);
            if (!Voice->GetComponentLocation().Equals(Location,.5)) Voice->SetWorldLocation(Location);
            return;
        }
        Voice->Stop();
    }
    Voice=nullptr;
    if (Level<=0.f) return;
    // Bound retries if the mixer rejects the voice or loses its device.
    const TWeakObjectPtr<UWorld> Key(World);
    const double Now=FPlatformTime::Seconds();
    if (const double* Deadline=NextStart.Find(Key); Deadline && Now<*Deadline) return;
    for (auto It=NextStart.CreateIterator();It;++It)
        if (!It.Key().IsValid()) It.RemoveCurrent();
    NextStart.Add(Key,Now+1.);
    auto* Wave=NewObject<UBenchFanWave>();
    Wave->InitializeFan(RPM,Demand);
    auto* Range=NewObject<USoundAttenuation>(Wave);
    auto& Settings=Range->Attenuation;
    Settings.bSpatialize=true;
    Settings.bAttenuate=true;
    Settings.AttenuationShape=EAttenuationShape::Sphere;
    Settings.DistanceAlgorithm=EAttenuationDistanceModel::Linear;
    Settings.AttenuationShapeExtents=FVector(90.,0.,0.);
    Settings.FalloffDistance=560.f;
    Voice=UGameplayStatics::SpawnSoundAtLocation(World,Wave,Location,FRotator::ZeroRotator,Level,1.f,0.f,Range,nullptr,true);
}
