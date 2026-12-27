#include "EnvironmentalAudio.h"
#include "WorkshopAudio.h"
#include "BenchHeatAudio.h"
#include "BenchHeatDSP.h"
#include "KitchenAudio.h"
#include "WorkshopAudio.h"
#include "StudioRecordings.h"
#include "WorldClock.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"
#include <atomic>

void Vectra::PlayReflow(UWorld* World,FVector Mat,FContactAudio& Contacts)
{
    if (!IsValid(World) || World->bIsTearingDown || !World->AllowAudioPlayback() ||
        Mat.ContainsNaN() || FxGain(World)<=0.f) return;
    // Cache only the finished mono take. The source clip is released once.
    static const TArray<int16> Cycle=[]()
    {
        TArray<float> Fan;
        Vectra::CopyRecording(TEXT("DeskFan"),Fan);
        TArray<int16> PCM;
        PCM.SetNumUninitialized(ReflowSound::Frames);
        ReflowSound::Render(PCM.GetData(),Fan.GetData(),Fan.Num());
        return PCM;
    }();
    constexpr float Length=float(ReflowSound::Frames)/ReflowSound::Rate;
    auto* Wave=NewObject<USoundWaveProcedural>();
    Wave->SetSampleRate(ReflowSound::Rate);
    Wave->NumChannels=1;
    Wave->Duration=Length;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Cycle.GetData()),Cycle.Num()*sizeof(int16));
    auto* Range=NewObject<USoundAttenuation>(Wave);
    auto& S=Range->Attenuation;
    S.bSpatialize=true;
    S.bAttenuate=true;
    S.DistanceAlgorithm=EAttenuationDistanceModel::Linear;
    S.AttenuationShapeExtents=FVector(95.,0.,0.);
    S.FalloffDistance=560.f;
    S.NonSpatializedRadiusStart=105.f;
    S.NonSpatializedRadiusEnd=25.f;
    if (auto* Voice=UGameplayStatics::SpawnSoundAtLocation(World,Wave,Mat,FRotator::ZeroRotator,
                                                         FxGain(World),1.f,0.f,Range))
    {
        FTimerHandle Timer;
        World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Voice,
            [Voice](){ Voice->Stop(); }),Length+.09f,false);
        Contacts.Track(Voice,Timer,1.f);
    }
}

namespace Vectra::Acoustics
{
    constexpr int32 Rate=48000;
    enum ELayer : int32 { Room, Motor, Wind, Rain, Layers };
    constexpr const TCHAR* Names[]={TEXT("Room"),TEXT("DeskFan"),TEXT("Wind"),TEXT("Rain")};

    // The desk can be on either side of the bedroom partition. Test the
    // actual sightline through the opening in WorkshopRooms, easing across
    // each jamb so walking past it doesn't switch the filter in one frame.
    static float PartitionShade(const FVector& MotorPoint,const FVector& Ear)
    {
        const double A=MotorPoint.Y-220.,B=Ear.Y-220.;
        if(A*B>=0.) return 0.f;
        const double X=FMath::Lerp(MotorPoint.X,Ear.X,A/(A-B));
        const double Through=FMath::SmoothStep(-374.,-326.,X)*(1.-FMath::SmoothStep(-149.,-101.,X));
        return float((1.-Through)*FMath::SmoothStep(0.,40.,FMath::Min(FMath::Abs(A),FMath::Abs(B))));
    }

    // Share one immutable recording across all apertures. Splice the tail
    // into the head once, so the mixer never plays across a hard seam.
    struct FLoop
    {
        TArray<float> PCM;
        float Trim=1.f;

        // A single strong gust near the tail otherwise becomes a regular
        // accent every lap. Ride its broad envelope once, keeping the faster
        // movement of the leaves and a continuous gain across the splice.
        void ShapeWind()
        {
            const int32 N=PCM.Num();
            const int32 Bins=FMath::Max(1,N/(Rate/4));
            TArray<float,TInlineAllocator<96>> Levels;
            for(int32 B=0;B<Bins;++B)
            {
                float Power=0.f;
                int32 Samples=0;
                for(int32 I=B*N/Bins;I<(B+1)*N/Bins;I+=12)
                {
                    Power+=PCM[I]*PCM[I];
                    ++Samples;
                }
                const float RMS=FMath::Sqrt(Power/Samples);
                Levels.Add(FMath::Clamp(FMath::Sqrt(.063f/FMath::Max(.001f,RMS)),.68f,1.36f));
            }
            float From=.5f*(Levels.Last()+Levels[0]);
            for(int32 B=0;B<Bins;++B)
            {
                const float To=.5f*(Levels[B]+Levels[(B+1)%Bins]);
                const int32 First=B*N/Bins,Last=(B+1)*N/Bins;
                const float Step=(To-From)/(Last-First);
                for(int32 I=First;I<Last;++I) PCM[I]*=From+(I-First)*Step;
                From=To;
            }
        }

        explicit FLoop(ELayer Layer)
        {
            if(!CopyRecording(Names[Layer],PCM) || PCM.Num()<Rate/2)
            {
                PCM.Reset();
                return;
            }
            // The studio room take has a short isolated transient at 11 s.
            // Keep an uninterrupted section of room tone and crossfade the seam.
            if(Layer==Room && PCM.Num()==147*Rate/10) PCM.SetNum(10*Rate,EAllowShrinking::No);
            // The wind take ends in a strong gust. Let that gust settle into
            // the quieter head, keeping the shorter splice for rain and motors.
            const int32 Fade=FMath::Min(Layer==Wind ? 2*Rate : Rate/2,PCM.Num()/5), End=PCM.Num()-Fade;
            for(int32 I=0;I<Fade;++I)
            {
                const float U=FMath::SmoothStep(0.f,1.f,float(I)/Fade);
                // Equal power for uncorrelated ambience. Keep the existing
                // linear overlap on the pitched motor.
                const float Scale=Layer==Motor ? 1.f : FMath::InvSqrt(U*U+(1.f-U)*(1.f-U));
                PCM[I]=FMath::Lerp(PCM[End+I],PCM[I],U)*Scale;
            }
            PCM.SetNum(End,EAllowShrinking::No);
            if(Layer==Wind) ShapeWind();
            double Energy=0.;
            int32 Count=0;
            for(int32 I=0;I<End;I+=17) { Energy+=PCM[I]*PCM[I]; ++Count; }
            const float RMS=float(FMath::Sqrt(Energy/Count));
            if(!FMath::IsFinite(RMS) || RMS<.0001f) PCM.Reset();
            else Trim=FMath::Clamp(.105f/RMS,.18f,3.f);
        }
    };
}

// Only targets cross from game to mixer. Cursors, noise and filter memories
// belong to each spatial voice even when sharing a recording.
struct FEnvironmentStream
{
    using FLoop=Vectra::Acoustics::FLoop;
    using ELayer=Vectra::Acoustics::ELayer;
    TSharedPtr<const FLoop,ESPMode::ThreadSafe> Loop;
    ELayer Layer;
    std::atomic<float> Volume{0.f},Cutoff{.1f},Pitch{1.f};
    std::atomic<bool> Resume{false};
    double Cursor=0.;
    float Gain=0.f,Filter=.1f,Speed=1.f,Stage=0.f,Tone=0.f;
    float Air=0.f,Body=0.f,Hum=0.f,Tick=0.f;
    uint32 Noise;

    FEnvironmentStream(TSharedPtr<const FLoop,ESPMode::ThreadSafe> Source,ELayer Type,int32 Index)
        : Loop(MoveTemp(Source)),Layer(Type),Noise(19775u+uint32(Index)*91079u)
    {
        Cursor=Loop->PCM.Num()*FMath::Fmod(.13+.381966*Index,1.);
    }

    void Aim(float Level,float Hz,float SpeedTarget)
    {
        Volume.store(Level,std::memory_order_relaxed);
        Cutoff.store(1.f-FMath::Exp(-2.f*UE_PI*Hz/Vectra::Acoustics::Rate),std::memory_order_relaxed);
        Pitch.store(SpeedTarget,std::memory_order_relaxed);
    }

    float Fallback()
    {
        using namespace Vectra::Acoustics;
        Noise=Noise*1664525u+1013904223u;
        const float White=float(Noise>>8)*(1.f/8388608.f)-1.f;
        Air+=(Layer==Rain ? .81f : Layer==Motor ? .22f : .074f)*(White-Air);
        Body+=.012f*(Air-Body);
        if(Layer==Rain)
        {
            Tick=White>.994f ? .53f : Tick*.991f;
            return .20f*Air+Tick*White;
        }
        if(Layer==Wind) return .71f*(Air-Body)+.34f*Body;
        Hum+=2.f*UE_PI*(Layer==Motor ? 74.f*Speed : 60.f)/Rate;
        if(Hum>=2.f*UE_PI) Hum-=2.f*UE_PI;
        return Layer==Motor ? .48f*(Air-Body)+.059f*FMath::Sin(Hum)+.021f*FMath::Sin(2.f*Hum)
                            : .62f*Air+.019f*FMath::Sin(Hum);
    }

    void Render(float* Out,int32 Count)
    {
        const bool Restart=Resume.exchange(false,std::memory_order_acquire);
        const float Level=Volume.load(std::memory_order_relaxed);
        const float Frequency=Cutoff.load(std::memory_order_relaxed);
        const float Target=Pitch.load(std::memory_order_relaxed);
        if(Restart)
        {
            // Keep the recording cursor, but fade in at the current motor
            // speed and cutoff even if the listener moved while muted.
            Gain=0.f;
            Filter=Frequency;
            Speed=Target;
        }
        const auto& PCM=Loop->PCM;
        if(Level<=0.f && Gain<.000001f)
        {
            Gain=0.f;
            FMemory::Memzero(Out,Count*sizeof(float));
            return;
        }
        for(int32 I=0;I<Count;++I)
        {
            Gain+=.00037f*(Level-Gain);
            Filter+=.00046f*(Frequency-Filter);
            Speed+=.00019f*(Target-Speed);
            float Sample;
            if(PCM.IsEmpty()) Sample=Fallback();
            else
            {
                const int32 A=int32(Cursor), B=A+1<PCM.Num() ? A+1 : 0;
                Sample=FMath::Lerp(PCM[A],PCM[B],float(Cursor-A))*Loop->Trim;
                Cursor+=Speed;
                if(Cursor>=PCM.Num()) Cursor-=PCM.Num();
            }
            // Two poles soften transmitted highs through closed glazing.
            Stage+=Filter*(Sample-Stage);
            Tone+=Filter*(Stage-Tone);
            // Only the strongest individual drops reach the knee. Round
            // those peaks off before the old .90 ceiling, leaving the rest
            // of the rain bed and its distance response unchanged.
            const float Excess=FMath::Abs(Tone)-.67f;
            Out[I]=Gain*(Excess>0.f ? FMath::Sign(Tone)*(.67f+Excess/(1.f+Excess/.23f)) : Tone);
        }
    }
};

void UEnvironmentalWave::InitializeStream(TSharedPtr<FEnvironmentStream,ESPMode::ThreadSafe> InStream)
{
    SetSampleRate(Vectra::Acoustics::Rate);
    NumChannels=1;
    bLooping=true;
    bCanProcessAsync=true;
    VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
    Stream=MoveTemp(InStream);
}

int32 UEnvironmentalWave::GeneratePCMData(uint8* PCMData,const int32 SamplesNeeded)
{
    if(!Stream || !PCMData || SamplesNeeded<=0) return 0;
    Stream->Render(reinterpret_cast<float*>(PCMData),SamplesNeeded);
    return SamplesNeeded*int32(sizeof(float));
}

struct FEnvironmentBank
{
    struct FChannel
    {
        TWeakObjectPtr<UAudioComponent> Voice;
        TSharedPtr<FEnvironmentStream,ESPMode::ThreadSafe> Stream;
        double RetryAt=0.;
        float QuietSeconds=0.f;
    };
    FChannel Channels[8];
    TSharedPtr<Vectra::Acoustics::FLoop,ESPMode::ThreadSafe> Clips[Vectra::Acoustics::Layers];
    TWeakObjectPtr<UWorld> World;
    bool Paused=false;
    float PeelInitialFx=1.f;

    explicit FEnvironmentBank(UWorld* Context) : World(Context) {}

    void Pause(bool Value)
    {
        if(Paused==Value) return;
        Paused=Value;
        for(auto& Channel:Channels)
            if(auto* Voice=Channel.Voice.Get())
            {
                if(!Value && Channel.Stream) Channel.Stream->Resume.store(true,std::memory_order_release);
                Voice->SetPaused(Value);
            }
    }

    void Mix(int32 Index,Vectra::Acoustics::ELayer Layer,FVector Point,float Gain,float Hz,float Pitch)
    {
        using namespace Vectra::Acoustics;
        auto& Channel=Channels[Index];
        auto* Voice=Channel.Voice.Get();
        if(Voice && Voice->GetPlayState()!=EAudioComponentPlayState::Stopped)
        {
            // Let the mixer finish the ramp before releasing a dry rain bed,
            // stopped fan or distant court. Brief reversals reuse the voice.
            Channel.QuietSeconds=Gain<=0.f ? Channel.QuietSeconds+World->GetDeltaSeconds() : 0.f;
            if(Channel.QuietSeconds>1.f)
            {
                Voice->Stop();
                Channel=FChannel{};
                return;
            }
            Channel.Stream->Aim(Gain,Hz,Pitch);
            if(!Voice->GetComponentLocation().Equals(Point,.5)) Voice->SetWorldLocation(Point);
            return;
        }
        if(Gain<=0.f || FPlatformTime::Seconds()<Channel.RetryAt) return;
        Channel.RetryAt=FPlatformTime::Seconds()+2.;
        Channel.QuietSeconds=0.f;
        if(!Clips[Layer])
        {
            Clips[Layer]=MakeShared<FLoop,ESPMode::ThreadSafe>(Layer);
            UE_LOG(LogTemp,Display,TEXT("ENV_AUDIO source=%s samples=%d"),Names[Layer],Clips[Layer]->PCM.Num());
        }
        Channel.Stream=MakeShared<FEnvironmentStream,ESPMode::ThreadSafe>(Clips[Layer],Layer,Index);
        Channel.Stream->Aim(Gain,Hz,Pitch);
        auto* Wave=NewObject<UEnvironmentalWave>();
        Wave->InitializeStream(Channel.Stream);
        auto* Range=NewObject<USoundAttenuation>(Wave);
        auto& Settings=Range->Attenuation;
        Settings.bSpatialize=true;
        Settings.bAttenuate=true;
        Settings.AttenuationShape=EAttenuationShape::Sphere;
        Settings.DistanceAlgorithm=EAttenuationDistanceModel::Linear;
        Settings.AttenuationShapeExtents=FVector(Layer==Motor ? 80. : 170.,0.,0.);
        Settings.FalloffDistance=Layer==Motor ? 760.f : 2000.f;
        Settings.NonSpatializedRadiusStart=Layer==Motor ? 48.f : Layer==Room ? 660.f : 360.f;
        Settings.NonSpatializedRadiusEnd=Layer==Motor ? 10.f : 95.f;
        Channel.Voice=UGameplayStatics::SpawnSoundAtLocation(World.Get(),Wave,Point,
            FRotator::ZeroRotator,1.f,1.f,0.f,Range,nullptr,true);
    }
};

void Vectra::FEnvironmentalAudio::Suspend()
{
    if(Bank) Bank->Pause(true);
}

void Vectra::FEnvironmentalAudio::FPrinterContact::Stop()
{
    if(auto* Context=World.Get()) Context->GetTimerManager().ClearTimer(Cleanup);
    Cleanup.Invalidate();
    if(auto* Active=Voice.Get()) Active->Stop();
    Voice.Reset();
    World.Reset();
}

void Vectra::FEnvironmentalAudio::SetPrinterPaused(bool Paused,bool Muted)
{
    // Settings freezes company time, but game timers still run. Hold the
    // original audio cursor and the remaining lifetime of each contact together.
    bPrinterPaused=Paused;
    for(auto* Contact:{&PrinterMotor,&PaperPeel})
    {
        auto* World=Contact->World.Get();
        auto* Voice=Contact->Voice.Get();
        if(Muted || !World || World->bIsTearingDown || !World->AllowAudioPlayback() ||
           !Voice || !Voice->IsPlaying() || FxGain(World)<=0.f)
        {
            Contact->Stop();
            continue;
        }
        auto& Timers=World->GetTimerManager();
        if(Paused) Timers.PauseTimer(Contact->Cleanup);
        else
        {
            // Feed gain lives on the component. The peel has its original
            // Effects level baked into its PCM by KitchenFoley::FTake.
            const float Baked=Contact==&PaperPeel && Bank ? Bank->PeelInitialFx : 1.f;
            Voice->SetVolumeMultiplier(FxGain(World)/Baked);
            Timers.UnPauseTimer(Contact->Cleanup);
        }
        Voice->SetPaused(Paused);
    }
}

void Vectra::FEnvironmentalAudio::Stop()
{
    PrinterMotor.Stop();
    PaperPeel.Stop();
    bPrinterPaused=false;
    if(!Bank) return;
    for(auto& Channel:Bank->Channels)
        if(auto* Voice=Channel.Voice.Get()) Voice->Stop();
    Bank.Reset();
}

void Vectra::FEnvironmentalAudio::UpdatePrinter(AActor* Office,const FTransform& Desk,bool Feed,bool Peel,bool Muted,
                                               FVector PrinterSpot)
{
    if(!Feed && !Peel && !PrinterMotor.Cleanup.IsValid() && !PaperPeel.Cleanup.IsValid()) return;
    UWorld* World=IsValid(Office) ? Office->GetWorld() : nullptr;
    if(Bank && Bank->World.Get()!=World) Stop();
    const bool Quiet=Muted || !World || World->bIsTearingDown || !World->AllowAudioPlayback() ||
                     Desk.ContainsNaN() || PrinterSpot.ContainsNaN() || FxGain(World)<=0.f;
    // The printer actor itself follows drafts. These short voices stay at
    // the last committed center and feed slot, including during a room swap.
    const auto Track=[&](FPrinterContact& Current,FVector Point,bool Start,bool Paper)
    {
        auto* Voice=Current.Voice.Get();
        if(Quiet || (Voice && Voice->GetWorld()!=World))
        {
            Current.Stop();
            return;
        }
        if(Current.Cleanup.IsValid() && (!Voice || !Voice->IsPlaying()))
        {
            Current.Stop();
            Voice=nullptr;
        }
        if(bPrinterPaused) return;
        if(!Voice && !Start) return;
        const FVector Local=Desk.TransformPosition(Point);
        const FVector Position=Office->GetActorTransform().TransformPosition(Local);
        if(Voice)
        {
            if(!Voice->GetComponentLocation().Equals(Position,.01)) Voice->SetWorldLocation(Position);
            return;
        }
        Current.Voice=Paper ? PlayPeelAt(World,Office,Local,&Current.Cleanup) :
                              PlayPrint(World,&Position,&Current.Cleanup);
        if(Current.Voice.IsValid())
        {
            Current.World=World;
            if(Paper)
            {
                if(!Bank) Bank=MakeShared<FEnvironmentBank>(World);
                Bank->PeelInitialFx=FxGain(World);
            }
        }
    };
    Track(PrinterMotor,PrinterSpot,Feed,false);
    Track(PaperPeel,PrinterSpot+FVector(-7.74,0.,-1.77),Peel,true);
}

#if !UE_BUILD_SHIPPING
UAudioComponent* Vectra::FEnvironmentalAudio::PrinterVoice(bool Paper) const
{
    auto* Voice=Paper ? PaperPeel.Voice.Get() : PrinterMotor.Voice.Get();
    return Voice && Voice->IsPlaying() ? Voice : nullptr;
}

FTimerHandle Vectra::FEnvironmentalAudio::PrinterCleanup(bool Paper) const
{
    return Paper ? PaperPeel.Cleanup : PrinterMotor.Cleanup;
}
#endif

int32 Vectra::FEnvironmentalAudio::Voices() const
{
    int32 Count=0;
    if(Bank)
        for(const auto& Channel:Bank->Channels)
            if(auto* Voice=Channel.Voice.Get())
                if(Voice->GetPlayState()==EAudioComponentPlayState::Playing) ++Count;
    return Count;
}

void Vectra::FEnvironmentalAudio::Update(UWorld* World,FVector OfficeOrigin,FVector LocalEar,FVector LocalFan,
    const FInWorldTime& Time,float DoorOpen,float WindowOpen,float FanSpeed01,bool bMuted,bool bPaused,bool bRadioPlaying)
{
    using namespace Acoustics;
    static const bool Disabled=FParse::Param(FCommandLine::Get(),TEXT("nosound"));
    if(Disabled || !IsValid(World) || World->bIsTearingDown || !World->AllowAudioPlayback())
    {
        Stop();
        return;
    }
    if(Bank && Bank->World.Get()!=World) Stop();
    const float Master=AmbienceGain(World);
    if(bMuted || bPaused || Master<=0.f || UGameplayStatics::IsGamePaused(World) ||
        LocalEar.ContainsNaN() || OfficeOrigin.ContainsNaN() || LocalFan.ContainsNaN())
    {
        Suspend();
        return;
    }
    if(!Bank) Bank=MakeShared<FEnvironmentBank>(World);
    const float X=float(LocalEar.X), Y=float(LocalEar.Y);
    const float Outside=FMath::SmoothStep(37.f,104.f,X);
    const float Court=FMath::SmoothStep(208.f,500.f,X);
    const float Workshop=FMath::SmoothStep(142.f,343.f,Y);
    const float Door=FMath::Clamp(DoorOpen,0.f,1.f);
    const float Window=FMath::Clamp(WindowOpen,0.f,1.f);
    // Leave space for the radio near the shelf. Let the yard return to its
    // ordinary level as the music falls away beyond the glass.
    const float Level=Master*NoticeDuck(World,false)*(bRadioPlaying ? 1.f-.24f*(1.f-.55f*Workshop)*(1.f-Outside) : 1.f);
    const float MotorSpeed=FMath::Clamp(FanSpeed01,0.f,1.f);
    const float Interior=Level*FMath::Lerp(1.f,.07f+.34f*Door,Outside)*(1.f-.9f*Court);
    // Leave the steady room layer 4 dB below the previous mix so rain
    // on closed glass is audible before the player opens the window.
    Bank->Mix(0,Room,OfficeOrigin+FVector(-210.,103.,145.),(Audible46&RoomTone46) ? Interior*.0164f : 0.f,
        FMath::Lerp(5900.f,950.f,Outside),1.f);
    const float Across=FMath::Abs(Workshop-FMath::SmoothStep(142.f,343.f,float(LocalFan.Y)));
    const float Wall=FMath::Lerp(PartitionShade(LocalFan,LocalEar),
        PartitionShade(LocalFan,FVector(65.,623.,145.)),Outside);
    // Some loss through an open doorway, full transmission loss behind
    // plaster. Keep the actual spinning fan at the committed desk position.
    const float OtherRoom=.18f*Across+.82f*Wall;
    Bank->Mix(1,Motor,OfficeOrigin+LocalFan,(Audible46&DeskMotor46) ? Interior*.076f*MotorSpeed*(1.f-.39f*OtherRoom) : 0.f,
        FMath::Lerp(1100.f,8600.f,(1.f-Outside)*(1.f-.64f*OtherRoom)),.42f+.58f*MotorSpeed);

    // Two localized paths through the apartment shell plus a third at the
    // far end of the court. Follow the moving glass and the same outdoor
    // gust envelope as the foliage. No change to the simulation clock.
    // A slower drift moves us between lulls and stronger gusts across the
    // same tree recording. Follow the quick leaf motion inside that range.
    const float Breeze=.5f+float(.25*FMath::Sin(.29*Time.Seconds)+.15*FMath::Sin(.101*Time.Seconds+.8)
                                +.10*FMath::Sin(.53*Time.Seconds+2.));
    const float RainGain=Level*.167f*FMath::Sqrt(FMath::Clamp(Time.Rain,0.f,1.f));
    auto Weather=[&](int32 Index,FVector Point,FVector RainPoint,float Strength,float Openness,float Pitch,double Lag)
    {
        const double T=Time.Seconds-Lag;
        const float Gust=float(FMath::Sin(.97*T)+.38*FMath::Sin(2.4*T));
        const float WindGain=Level*(.020f+.024f*Breeze+.008f*Gust+.012f*Time.Overcast+.009f*Time.Rain);
        const float Cut=FMath::Lerp(640.f,2350.f,Openness);
        const float WindCut=FMath::Lerp(480.f,1650.f+920.f*Breeze+140.f*Gust,Openness);
        Bank->Mix(Index,Wind,OfficeOrigin+Point,(Audible46&Wind46) ? Strength*WindGain : 0.f,WindCut,Pitch*(.89f+.06f*Breeze+.012f*Gust));
        // Nearby drops also excite the pane. Keep high frequencies softly rolled
        // off so outdoor rain reads as warm patter instead of a frying sizzle.
        const float Glass=1.f-Openness;
        Bank->Mix(Index+1,Rain,OfficeOrigin+RainPoint,
            (Audible46&Rain46) ? Strength*RainGain*(.92f+.55f*Glass) : 0.f,Cut+280.f*Glass,Pitch*.94f);
    };
    const float ThroughRoom=.35f+.65f*Workshop;
    // Closed rain belongs on the moving pane. Reveal the outdoor patter
    // through the gap as the lower sash rises and the slider enters its pocket.
    const FVector SashRain=FMath::Lerp(FVector(-193.,699.,145.+42.*Window),FVector(-193.,721.,90.),
                                       double(FMath::Max(Outside,Window)));
    const FVector DoorRain=FMath::Lerp(FVector(65.,623.-120.*Door,116.),FVector(123.,625.,74.),
                                       double(FMath::Max(Outside,Door)));
    Weather(2,{-193.,721.,172.},SashRain,FMath::Lerp(ThroughRoom*(.22f+.63f*Window),.55f-.27f*Court,Outside),
        FMath::Lerp(ThroughRoom*(.03f+.82f*Window),.89f,Outside),.973f,.45);
    Weather(4,{123.,625.,156.},DoorRain,FMath::Lerp(ThroughRoom*(.23f+.67f*Door),.89f-.27f*Court,Outside),
        FMath::Lerp(ThroughRoom*(.03f+.88f*Door),.93f,Outside),1.017f,0.);
    Weather(6,{1090.,-151.,167.},{1090.,-151.,85.},Outside*(.27f+.77f*Court),1.f,1.f,1.25);
    // Publish all new positions and targets before the mixer resumes.
    Bank->Pause(false);
}
