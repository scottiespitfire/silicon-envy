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
        explicit FBenchFanTake(const TCHAR* Name)
        {
            constexpr int32 Overlap=15360;
            if(!Vectra::CopyRecording(Name,Samples) || Samples.Num()<3*Overlap)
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

        float Read(double& Cursor,double Pitch) const
        {
            const int32 A=int32(Cursor), B=A+1<Samples.Num() ? A+1 : 0;
            const float Recorded=FMath::Lerp(Samples[A],Samples[B],float(Cursor-A));
            Cursor+=Pitch;
            if(Cursor>=Samples.Num()) Cursor-=Samples.Num();
            return Recorded;
        }
    };

    struct FBenchRecordings
    {
        FBenchFanTake Airflow{TEXT("GPUFan")};
        FBenchFanTake Bearings[3]={FBenchFanTake(TEXT("Bearing0")),FBenchFanTake(TEXT("Bearing1")),
                                   FBenchFanTake(TEXT("Bearing2"))};
        FBenchFanTake Electrical[2]={FBenchFanTake(TEXT("Coil0")),FBenchFanTake(TEXT("Coil1"))};
        FBenchFanTake Rattle{TEXT("FaultBearing")}, Strain{TEXT("FaultHeat")};
        FBenchFanTake Buzz{TEXT("FaultBuzz")}, Pulse{TEXT("Oscillate")};

        const FBenchFanTake* Diagnostic(Vectra::EBenchCue47 Cue) const
        {
            using E=Vectra::EBenchCue47;
            switch(Cue)
            {
                case E::Bearing: return &Rattle;
                case E::Heat: return &Strain;
                case E::Buzz: return &Buzz;
                case E::Pulse: return &Pulse;
                default: return nullptr;
            }
        }
    };
}

// Only RPM, demand, tuning and the leading symptom cross threads. The recordings
// are immutable and each mixer voice keeps its own read positions and phases.
struct FBenchFanMotor
{
    static constexpr int32 Rate=48000;
    TSharedPtr<const FBenchRecordings,ESPMode::ThreadSafe> Takes;
    int32 Profile,CoilIndex;
    double Cursor=0.,BearingCursor=0.,CoilCursor=0.;
    float Rumble=0.f;
    std::atomic<float> Target{0.f};
    std::atomic<float> TargetDemand{0.f},TargetDrive{0.f};
    std::atomic<Vectra::EBenchCue47> TargetCue{Vectra::EBenchCue47::None};
    const FBenchFanTake* Symptom=nullptr;
    double SymptomCursor=0.;
    float SymptomGain=0.f;
    using ECue=Vectra::EBenchCue47;
    ECue Audible=ECue::None;
    float Drive=0.f,Tick=0.f,TickGain=0.f;
    uint32 TickSeed=245813u, Breath=0;
    float Speed=0.f, Gain=0.f, Demand=0.f;
    float Air=0.f, Low=0.f, Body=0.f;
    uint32 Rotor=0, Twin=0, Third=0, Seed=251607u;
    float Table[1025]{};

    FBenchFanMotor(float RPM,float InitialDemand,int32 Cooler,Vectra::EBenchCue47 InitialCue,float InitialDrive)
        : Profile(FMath::Clamp(Cooler,0,2)), Target(RPM), TargetDemand(InitialDemand),
          TargetDrive(InitialDrive), TargetCue(InitialCue), Drive(InitialDrive), Speed(RPM*.62f)
    {
        // A card change requires spinning down first. Keep the selected
        // cooler stable through load changes, throttling and benchmark idle.
        static const auto Recordings=MakeShared<FBenchRecordings,ESPMode::ThreadSafe>();
        static uint32 Starts=0;
        Takes=Recordings;
        CoilIndex=int32(Starts++ & 1u);
        UE_LOG(LogTemp,Verbose,TEXT("BENCH_AUDIO cooler=%d bearing=%d coil=%d"),Profile,
            Takes->Bearings[Profile].Samples.Num(),Takes->Electrical[CoilIndex].Samples.Num());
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
        const auto Cue=TargetCue.load(std::memory_order_relaxed);
        const float Trim=TargetDrive.load(std::memory_order_relaxed);
        const float Color=Profile==1 ? 1.06f : Profile==2 ? .89f : 1.f;
        const auto* Next=Takes->Diagnostic(Cue);
        if(Next && Next->Samples.IsEmpty()) Next=nullptr;
        const auto& Airflow=Takes->Airflow;
        const auto& Bearing=Takes->Bearings[Profile];
        const auto& Coil=Takes->Electrical[CoilIndex];
        const bool Stock=!Airflow.Samples.IsEmpty();
        const bool HasBearing=!Bearing.Samples.IsEmpty();
        const bool HasCoil=!Coil.Samples.IsEmpty();
        for (int32 I=0;I<Count;++I)
        {
            // Cooling alarm spools up sharply. Give the rotor a little
            // overrun on release, without falsifying reported RPM.
            const float Response=Requested<Speed ? .00017f :
                (Cue==ECue::Pulse || Cue==ECue::Heat) ? .00089f : .00045f;
            Speed+=Response*(Requested-Speed);
            Drive+=.00029f*(Trim-Drive);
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
            const uint32 Prior=Rotor;
            Rotor+=Step;
            Breath+=62154u; // 0.695 Hz load/recovery cycle at 48 kHz
            Twin+=Step+Step/138u;
            Third+=Step-Step/107u;
            float Blades=.042f*Tone(11u*Rotor);
            if(Profile!=1) Blades+=.027f*Tone(11u*Twin);
            if(Profile==2) Blades+=.018f*Tone(11u*Third);
            const float MotorTone=.040f*Tone(4u*Rotor)+.012f*Tone(22u*Rotor)+.009f*Demand*Tone(33u*Rotor);
            // Change the bearing timbre without stacking two full-volume
            // fans. The old recording and synthesis stay available alone.
            float Recorded=Stock ? Airflow.Read(Cursor,.71+.34*Load) : 0.f;
            if(HasBearing)
            {
                // Small rotors sound brighter than three large slow blades.
                // Keep the blade-pass frequency tied to the actual shaft speed.
                const float Size=Profile==1 ? 1.10f : Profile==2 ? .89f : 1.f;
                const float Detail=Bearing.Read(BearingCursor,(.73+.31*Load)*Size);
                Recorded=Stock ? .63f*Recorded+.86f*Detail : Detail;
            }
            Rumble+=.0045f*(Recorded-Rumble);
            float Mix=(Stock || HasBearing) ? 3.6f*(Recorded-Rumble)+.32f*Wash+Blades+MotorTone
                                             : 1.75f*(Wash+Blades+MotorTone);
            // Electrical noise responds to demand, never just high RPM.
            // Keep the faint upper partial below the airflow in this voice.
            if(HasCoil && Demand>.68f)
            {
                const float Excite=FMath::SmoothStep(.68f,1.f,Demand);
                Mix+=(.25f+.19f*Drive)*Excite*Coil.Read(CoilCursor,.84+.16*Demand+.12*Drive);
            }
            Mix*=Color;
            // Fade through silence when changing faults. Never stack loops,
            // restart on successive frames or boost an idle diagnostic voice.
            float Sample=Gain*Mix;
            if(Next || Symptom)
            {
                if(Next!=Symptom)
                {
                    SymptomGain=FMath::Max(0.f,SymptomGain-1.f/1200.f);
                    if(SymptomGain<=0.f)
                    {
                        Symptom=Next;
                        SymptomCursor=0.;
                        Audible=Cue;
                        Tick=0.f;
                    }
                }
                if(Symptom)
                {
                    if(Symptom==Next) SymptomGain=FMath::Min(1.f,SymptomGain+1.f/2400.f);
                    // Electrical contact can fail before the fan spins up.
                    // Mechanical detail follows the rotor, including inertia.
                    const bool Electrical=Audible==ECue::Buzz;
                    const double Pitch=Electrical ? .96+.06*Demand+.085*Drive : .76+.25*Load;
                    const float Level=Electrical ? .115f+.025f*Demand : .088f+.09f*Load;
                    float Detail=Symptom->Read(SymptomCursor,Pitch);
                    if(Audible==ECue::Bearing)
                    {
                        // An uneven seat catches on some revolutions. Use a
                        // separate random stream so recovery restores the fan.
                        if(Rotor<Prior)
                        {
                            TickSeed=1664525u*TickSeed+1013904223u;
                            if((TickSeed>>30)!=0)
                            {
                                Tick=1.f;
                                TickGain=.07f+.11f*float((TickSeed>>12)&255u)/255.f;
                            }
                        }
                        Detail+=Tick*TickGain*(White+.53f*Tone(45u*Rotor));
                        Tick*=.986f;
                    }
                    else if(Audible==ECue::Heat)
                    {
                        const float Surge=.5f+.5f*Tone(Breath);
                        Detail*=.61f+.55f*Surge;
                        Sample*=1.f+SymptomGain*(.35f*Surge-.13f);
                    }
                    Sample=Sample*(1.f-.24f*SymptomGain)+SymptomGain*Level*Detail;
                }
            }
            Out[I]=Sample;
        }
    }
};

void UBenchFanWave::InitializeFan(float RPM,float Demand,int32 Cooler,Vectra::EBenchCue47 Cue,float Drive)
{
    SetSampleRate(FBenchFanMotor::Rate);
    NumChannels=1;
    bLooping=true;
    bCanProcessAsync=true;
    VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
    Motor=MakeShared<FBenchFanMotor,ESPMode::ThreadSafe>(RPM,Demand,Cooler,Cue,Drive);
}

void UBenchFanWave::SetFanSpeed(float RPM,float Demand,Vectra::EBenchCue47 Cue,float Drive)
{
    if (!Motor) return;
    Motor->Target.store(RPM,std::memory_order_relaxed);
    Motor->TargetDemand.store(Demand,std::memory_order_relaxed);
    Motor->TargetDrive.store(Drive,std::memory_order_relaxed);
    Motor->TargetCue.store(Cue,std::memory_order_relaxed);
}

int32 UBenchFanWave::GeneratePCMData(uint8* PCMData,const int32 SamplesNeeded)
{
    if (!Motor || !PCMData || SamplesNeeded<=0) return 0;
    Motor->Render(reinterpret_cast<float*>(PCMData),SamplesNeeded);
    return SamplesNeeded*int32(sizeof(float));
}

void Vectra::UpdateBenchFan(UWorld* World,UAudioComponent*& Voice,FVector Location,float RPM,float UsagePercent,
                            int32 Cooler,EBenchCue47 Cue,float Drive)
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
    Drive=FMath::IsFinite(Drive) ? FMath::Clamp(Drive,-1.f,1.f) : 0.f;
    const float Level=.81f*MachineGain54(World);
    if (IsValid(Voice))
    {
        auto* Wave=Cast<UBenchFanWave>(Voice->Sound.Get());
        if (Wave && Voice->GetWorld()==World && Voice->IsPlaying())
        {
            Wave->SetFanSpeed(RPM,Demand,Cue,Drive);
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
    Wave->InitializeFan(RPM,Demand,Cooler,Cue,Drive);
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
