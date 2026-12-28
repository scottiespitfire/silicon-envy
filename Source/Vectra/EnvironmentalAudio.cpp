#include "EnvironmentalAudio.h"
#include "RoomTone54.h"
#include "RainContact54.h"
#include "WorkshopAudio.h"
#include "BenchHeatAudio.h"
#include "BenchHeatDSP.h"
#include "KitchenAudio.h"
#include "StudioRecordings.h"
#include "WorldClock.h"
#include "StreetClock48.h"
#include "CompanySimulation.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/ReverbEffect.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"
#include <atomic>

void Vectra::PlayReflow(UWorld* World,FVector Mat,FContactAudio& Contacts)
{
    if (!IsValid(World) || World->bIsTearingDown || !World->AllowAudioPlayback() ||
        Mat.ContainsNaN() || MachineGain54(World)<=0.f) return;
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
                                                         MachineGain54(World),1.f,0.f,Range))
    {
        FTimerHandle Timer;
        World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Voice,
            [Voice](){ Voice->Stop(); }),Length+.09f,false);
        Contacts.Track(Voice,Timer,1.f,true);
    }
}

namespace Vectra::Acoustics
{
    constexpr int32 Rate=48000;
    enum ELayer : int32 { Room, Motor, Wind, Rain, Crickets, Factory, Layers };
    constexpr const TCHAR* Names[]={TEXT("Room"),TEXT("DeskFan"),TEXT("Wind"),TEXT("Rain"),
                                    TEXT("Crickets"),TEXT("Factory")};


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

    // Ease between scattered light drops, steady rain and a denser downpour.
    // The three apertures hear the same brief squalls at different times.
    struct FShower
    {
        float Weight,Gain;
        explicit FShower(float Amount)
        {
            const float Intensity=FMath::Clamp(Amount,0.f,1.f);
            Weight=FMath::SmoothStep(.06f,.93f,Intensity);
            Gain=FMath::Sqrt(Intensity)*(.52f+.48f*Weight);
        }
        float Swell(double Seconds) const
        {
            return .97f+float(.055*FMath::Sin(.43*Seconds)+.039*FMath::Sin(.92*Seconds+.71));
        }
    };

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
            // Without the private equipment bed use the older motor recording,
            // then the same band-limited motor as a source-only install.
            if(!CopyRecording(Names[Layer],PCM) && Layer==Factory) CopyRecording(TEXT("DeskFan"),PCM);
            if(PCM.Num()<Rate/2)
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
                const float Scale=(Layer==Motor || Layer==Factory) ? 1.f : FMath::InvSqrt(U*U+(1.f-U)*(1.f-U));
                PCM[I]=FMath::Lerp(PCM[End+I],PCM[I],U)*Scale;
            }
            PCM.SetNum(End,EAllowShrinking::No);
            if(Layer==Wind) ShapeWind();
            if(Layer==Crickets)
            {
                // Isolate the main call from the wide mechanical hiss in the
                // field take. Warm the narrow filter with the loop tail once.
                const float Alpha=FMath::Sin(2.f*UE_PI*10100.f/Rate)/64.f;
                const float Center=2.f*FMath::Cos(2.f*UE_PI*10100.f/Rate);
                float X1=0.f,X2=0.f,Y1=0.f,Y2=0.f;
                for(int32 I=-960;I<End;++I)
                {
                    const float X=PCM[I<0 ? End+I : I];
                    const float Y=(Alpha*(X-X2)+Center*Y1-(1.f-Alpha)*Y2)/(1.f+Alpha);
                    if(I>=0) PCM[I]=Y;
                    X2=X1; X1=X; Y2=Y1; Y1=Y;
                }
            }
            double Energy=0.;
            int32 Count=0;
            for(int32 I=0;I<End;I+=17) { Energy+=PCM[I]*PCM[I]; ++Count; }
            const float RMS=float(FMath::Sqrt(Energy/Count));
            if(!FMath::IsFinite(RMS) || RMS<.0001f) PCM.Reset();
            else Trim=FMath::Clamp(.105f/RMS,.18f,3.f);
        }
    };

    // A queued procedural wave has no natural end notification. Own its
    // lifetime here, so pause, skips and property changes affect every tail.
    struct FPointVoice
    {
        TWeakObjectPtr<UAudioComponent> Voice;
        float Age=0.f,Length=0.f,Level=0.f,Cutoff=0.f;

        void Stop()
        {
            if(auto* Active=Voice.Get()) Active->Stop();
            Voice.Reset();
        }

        void Advance(float Delta)
        {
            if(auto* Active=Voice.Get())
            {
                Age+=Delta;
                if(Age>Length+.10f || Active->GetPlayState()==EAudioComponentPlayState::Stopped) Stop();
            }
        }

        void Place(UWorld* World,const TArray<int16>* Take,FVector Point,
                   float Gain,float Hz,float Pitch,float RangeCm)
        {
            if(auto* Active=Voice.Get())
            {
                if(!Active->GetComponentLocation().Equals(Point,2.)) Active->SetWorldLocation(Point);
                if(FMath::Abs(Level-Gain)>.0001f) { Level=Gain; Active->SetVolumeMultiplier(Level); }
                if(FMath::Abs(Cutoff-Hz)>18.f) { Cutoff=Hz; Active->SetLowPassFilterFrequency(Cutoff); }
                return;
            }
            if(!Take || Gain<=0.f) return;
            auto* Wave=NewObject<USoundWaveProcedural>();
            Wave->SetSampleRate(Rate);
            Wave->NumChannels=1;
            Wave->Duration=Take->Num()/float(Rate);
            Wave->QueueAudio(reinterpret_cast<const uint8*>(Take->GetData()),Take->Num()*sizeof(int16));
            auto* Range=NewObject<USoundAttenuation>(Wave);
            auto& S=Range->Attenuation;
            S.bSpatialize=true;
            S.bAttenuate=true;
            S.DistanceAlgorithm=EAttenuationDistanceModel::Linear;
            S.AttenuationShapeExtents=FVector(125.,0.,0.);
            S.FalloffDistance=RangeCm;
            S.NonSpatializedRadiusStart=180.f;
            S.NonSpatializedRadiusEnd=45.f;
            Level=Gain;
            Cutoff=Hz;
            Age=0.f;
            Length=Wave->Duration/Pitch;
            Voice=UGameplayStatics::SpawnSoundAtLocation(World,Wave,Point,FRotator::ZeroRotator,
                Gain,Pitch,0.f,Range);
            if(auto* NewVoice=Voice.Get())
            {
                NewVoice->SetLowPassFilterEnabled(true);
                NewVoice->SetLowPassFilterFrequency(Hz);
            }
        }
    };

    // A single passing event. The room's glass can respond once to a peal.
    // Timers are local to the visit and never queue missed sounds on a skip.
    struct FNeighborhoodVoice
    {
        enum ECue : int32 { Traffic, Dog, Mower, Above, Truck, Bike, Party, Thunder, Count };
        FRandomStream Random{0x35414};
        FPointVoice Sound,Glass;
        int32 Last=INDEX_NONE,TruckDay=0;
        uint8 Alternate=0;
        double Previous=-1.,Next=0.,NextBike=0.,NextParty=0.,NextPeal=0.;
        float Side=1.f,RattleAt=-1.f;
        // A recording stays with the same passerby for its entire tail.
        Yard::Street::FPass AtStart48{};
        double Started48=0.;

        void Stop()
        {
            Sound.Stop();
            Glass.Stop();
            RattleAt=-1.f;
        }

        // The master can begin with a distant roll. Trigger the frame vibration
        // on the first strong wave front, rather than at the file boundary.
        static float Impact(const TArray<int16>& Take,float Pitch)
        {
            const int32 Limit=FMath::Min(Take.Num(),Rate*4);
            int32 Peak=0;
            for(int32 I=0;I<Limit;++I) Peak=FMath::Max(Peak,FMath::Abs(int32(Take[I])));
            for(int32 I=0;I<Limit;++I)
                if(FMath::Abs(int32(Take[I]))>Peak*.64f) return I/(Rate*Pitch)+.065f;
            return -1.f;
        }

        void Update(UWorld* World,const FInWorldTime& Time,const FVector& Origin,
                    float Outside,float Workshop,float Window,float Door,float Master,
                    bool Garage,bool Street,bool Storm)
        {
            const double Now=Time.Seconds;
            if(Previous<0. || Now<Previous || Now-Previous>2.)
            {
                Stop();
                Random.Initialize(int32(FMath::Fmod(Now*31.,100000000.))+0x35414);
                Next=Now+Random.FRandRange(10.f,24.f);
                NextBike=NextParty=Next;
                // The first visible strike can happen before the first street event.
                NextPeal=Now;
                TruckDay=0;
                Last=INDEX_NONE;
            }
            Previous=Now;
            if(Last==Thunder ? !Storm : !Street) Stop();
            const bool Late=Time.Hour<6.5 || Time.Hour>=23.;
            Sound.Advance(World->GetDeltaSeconds());
            Glass.Advance(World->GetDeltaSeconds());
            const TArray<int16>* Take=nullptr;
            float Pitch=1.f;
            const auto Vehicle48=Yard::Street::Pass(Now,true);
            const auto Foot48=Yard::Street::Pass(Now,false);
            const double Strike48=Yard::StrikeAge(Time);
            const bool Thunder48=Storm && Strike48>=1.7 && Strike48<3.1 && Now>=NextPeal;
            if(Thunder48 && Sound.Voice.IsValid() && Last!=Thunder)
            {
                // Reserve the flash response even during a passing vehicle.
                Sound.Voice->FadeOut(.09f,0.f);
                Sound.Voice.Reset();
            }
            if(!Sound.Voice.IsValid())
            {
                if(Now<Next && !Thunder48) return;
                Next=Now+(Late ? Random.FRandRange(57.f,118.f) : Random.FRandRange(30.f,59.f));
                const bool Dry=Time.Rain<.01f && Time.Snow<.01f;
                const int32 Day=Time.WeekdayIndex();
                int32 Options[Count],N=0;
                if(Street)
                {
                    if(Garage || Vehicle48.Kind!=Yard::Street::FPass::None) Options[N++]=Traffic;
                    if(!Garage && Last!=Above && !Late && Outside<.2f) Options[N++]=Above;
                    if(!Garage && Last!=Dog && Time.Hour>=7. && Time.Hour<21.5 && Time.Rain<.6f) Options[N++]=Dog;
                    if(!Garage && Last!=Mower && Time.Hour>=9. && Time.Hour<18. && Time.Season!=3 &&
                       Time.TemperatureC>=10 && Dry && Time.Damp<.1f) Options[N++]=Mower;
                    if(Last!=Bike && Now>=NextBike && Dry && Time.TemperatureC>=8 &&
                       Time.Hour>=7.5 && Time.Hour<22.) Options[N++]=Bike;
                    if(!Garage && Last!=Party && Now>=NextParty && (Day==4 || Day==5) &&
                       Time.Hour>=19.5 && Time.Hour<23.75 && Dry) Options[N++]=Party;
                    // The collection route reaches this block twice a week.
                    if(TruckDay!=Time.Day && (Day==0 || Day==3) && Time.Hour>=6.5 && Time.Hour<10.5)
                        Options[N++]=Truck;
                    if(!N) Options[N++]=Traffic;
                }
                int32 Pick=N ? Options[Random.RandRange(0,N-1)] : INDEX_NONE;
                if(Thunder48)
                {
                    Pick=Thunder;
                    NextPeal=Now+Random.FRandRange(94.f,164.f);
                }
                if(Pick==INDEX_NONE) return;
                static constexpr const TCHAR* EventNames[Count][2]={
                    {TEXT("Traffic0"),TEXT("Traffic1")},{TEXT("Bark0"),TEXT("Bark1")},
                    {TEXT("Mower0"),TEXT("Mower1")},{TEXT("Upstairs0"),TEXT("Upstairs1")},
                    {TEXT("Truck"),nullptr},{TEXT("Bike"),nullptr},{TEXT("Party"),nullptr},{TEXT("Thunder"),nullptr}};
                const int32 Version=EventNames[Pick][1] ? (Alternate>>Pick)&1 : 0;
                Take=StudioMaster(EventNames[Pick][Version]);
                if(!Take && EventNames[Pick][1]) Take=StudioMaster(EventNames[Pick][1-Version]);
                if(!Take) return;
                Alternate^=uint8(1u<<Pick);
                if(Pick==Truck) TruckDay=Time.Day;
                if(Pick==Bike) NextBike=Now+190.;
                if(Pick==Party) NextParty=Now+240.;
                Last=Pick;
                AtStart48={};
                Started48=Now;
                if(!Garage && Pick==Traffic) AtStart48=Vehicle48;
                else if(!Garage && ((Pick==Dog && Foot48.Kind==Yard::Street::FPass::Dog) ||
                        (Pick==Bike && Foot48.Kind==Yard::Street::FPass::Cycle))) AtStart48=Foot48;
                Side=Random.RandRange(0,1) ? 1.f : -1.f;
                Pitch=Pick==Thunder ? Random.FRandRange(.86f,1.05f) : Random.FRandRange(.953f,1.043f);
                RattleAt=Pick==Thunder ? Impact(*Take,Pitch) : -1.f;
            }

            const double Travel=Side*(Take ? -1. : 2.*FMath::Clamp(Sound.Age/Sound.Length,0.f,1.f)-1.);
            const float Open=FMath::Lerp((.35f+.65f*Workshop)*FMath::Max(Window,Door),1.f,Outside);
            FVector Point;
            float Gain,Hz;
            if(Last==Above)
            {
                Point=FVector(-175.+122.*Travel,Side>0 ? 66. : 405.,338.);
                Gain=Master*.029f*(1.f-.98f*Outside);
                Hz=470.f;
            }
            else if(Last==Thunder)
            {
                Point=Garage ? FVector(390.*Side,-615.,480.) : FVector(630.*Side,920.,610.);
                Gain=Master*.17f*FMath::Lerp(.66f,1.f,Open);
                Hz=FMath::Lerp(950.f,3700.f,Open);
                const bool Strike=!Take && RattleAt>=0.f && Sound.Age>=RattleAt;
                if(Strike) RattleAt=-1.f;
                const FVector Pane=Garage ? FVector(165.*Side,-358.,217.) : FVector(-193.,699.,145.+42.*Window);
                Glass.Place(World,Strike ? StudioMaster(TEXT("Rattle")) : nullptr,Origin+Pane,
                    Master*.054f*(1.f-.88f*Window)*(1.f-Outside),4550.f,1.f+.035f*Side,850.f);
            }
            else
            {
                // Localize through the glass indoors and along the street outside.
                const bool Passing=Last==Traffic || Last==Truck || Last==Bike;
                const double Motion=Passing ? Travel : .67*Side;
                FVector Source=Passing ? FVector(445.+970.*Travel,1310.,81.) :
                    Last==Dog ? FVector(735.+290.*Side,1100.,55.) :
                    Last==Party ? FVector(780.*Side,1350.,344.) : FVector(940.+135.*Travel,1020.,47.);
                FVector Aperture=FMath::Lerp(FVector(-193.,721.,160.),FVector(100.,625.,145.),
                    double(FMath::Clamp(.42f+.38f*(Door-Window)+.19f*float(Motion),0.f,1.f)));
                float Tail48=1.f;
                if(!Garage && AtStart48.Kind!=Yard::Street::FPass::None)
                {
                    const double Advance48=(Now-Started48)*AtStart48.Speed;
                    const double Left48=5160.-AtStart48.Distance;
                    const double X48=AtStart48.X+AtStart48.Direction*FMath::Min(Advance48,Left48);
                    const auto Lane48=Yard::Street::Lane(X48,Last!=Traffic);
                    Source={Lane48.X,Lane48.Y,Lane48.Height+(Last==Traffic ? 56. : 62.)};
                    // The kitchen window faces the road. The north sash faces the garden.
                    Aperture={68.,FMath::Clamp((Lane48.X-770.)*.14,-170.,170.),149.};
                    Tail48=float(1.-Yard::Street::Ramp(Left48,Left48+AtStart48.Speed*.65,Advance48));
                }
                Point=Garage ? FVector(280.*Travel,-389.,198.) : FMath::Lerp(Aperture,Source,double(Outside));
                const float Strength=Last==Dog ? .040f : Last==Mower ? .041f : Last==Party ? .037f :
                                     Last==Truck ? .059f : Late ? .026f : .049f;
                Gain=Master*Strength*Tail48*FMath::Lerp(.33f,1.f,Open)*(1.f-.34f*Time.Rain);
                Hz=FMath::Lerp(760.f,Last==Party ? 2800.f : 6200.f,Open);
            }
            Sound.Place(World,Take,Origin+Point,Gain,Hz,Pitch,Last==Above ? 920.f : 2900.f);
            if(Take && Sound.Voice.IsValid())
                UE_LOG(LogTemp,Display,TEXT("ENV_AUDIO neighborhood=%d seconds=%.2f"),Last,Sound.Length);
        }
    };

    #include "HouseSound54.inl"
}

void Vectra::PrimeHouse54()
{
    (void)Acoustics::HouseLibrary54();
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
    Vectra::Acoustics::FRoof54 Roof;
    using ESurface=Vectra::Rain54::ESurface;
    Vectra::Rain54::FContact Surface;
    const ESurface Material;
    std::atomic<float> Exposure{0.f};

    FEnvironmentStream(TSharedPtr<const FLoop,ESPMode::ThreadSafe> Source,ELayer Type,int32 Index)
        : Loop(MoveTemp(Source)),Layer(Type),Noise(19775u+uint32(Index)*91079u),
          Material(Index==2 ? ESurface::Roof : Index==3 ? ESurface::Sash :
                   Index==5 ? ESurface::Slider : ESurface::Paving)
    {
        Cursor=Loop->PCM.Num()*FMath::Fmod(.13+.381966*Index,1.);
    }

    void Aim(float Level,float Hz,float SpeedTarget,float Open)
    {
        Volume.store(Level,std::memory_order_relaxed);
        Cutoff.store(1.f-FMath::Exp(-2.f*UE_PI*Hz/Vectra::Acoustics::Rate),std::memory_order_relaxed);
        Pitch.store(SpeedTarget,std::memory_order_relaxed);
        if(Layer==ELayer::Rain) Exposure.store(Open,std::memory_order_relaxed);
    }

    float Fallback()
    {
        using namespace Vectra::Acoustics;
        Noise=Noise*1664525u+1013904223u;
        const float White=float(Noise>>8)*(1.f/8388608.f)-1.f;
        const bool Machine=Layer==Motor || Layer==Factory;
        Air+=(Layer==Rain ? .81f : Machine ? .22f : .074f)*(White-Air);
        Body+=.012f*(Air-Body);
        if(Layer==Rain)
        {
            Tick=White>.994f ? .53f : Tick*.991f;
            return .20f*Air+Tick*White;
        }
        if(Layer==Wind) return .71f*(Air-Body)+.34f*Body;
        Hum+=2.f*UE_PI*(Machine ? 74.f*Speed : 60.f)/Rate;
        if(Hum>=2.f*UE_PI) Hum-=2.f*UE_PI;
        return Machine ? .48f*(Air-Body)+.059f*FMath::Sin(Hum)+.021f*FMath::Sin(2.f*Hum)
                            : .62f*Air+.019f*FMath::Sin(Hum);
    }

    void Render(float* Out,int32 Count)
    {
        const bool Restart=Resume.exchange(false,std::memory_order_acquire);
        const float Level=Volume.load(std::memory_order_relaxed);
        const float Frequency=Cutoff.load(std::memory_order_relaxed);
        const float Target=Pitch.load(std::memory_order_relaxed);
        const float Open=Exposure.load(std::memory_order_relaxed);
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
            if(Layer==ELayer::Rain)
            {
                Sample=Surface.Filter(Sample,Material,Open);
                if(Material==ESurface::Roof) Sample=Roof.Filter(Sample);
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
    FChannel Channels[9];
    Vectra::Acoustics::FNeighborhoodVoice Neighborhood;
    Vectra::Acoustics::FPointVoice Technician;
    Vectra::Acoustics::FHouse54 House;
    double NextWorker=-1.;
    bool Delegated=false;
    bool Garage=false;
    using ESpace=Vectra::Acoustics::ESpace;
    ESpace Space=ESpace::Dry;
    TSharedPtr<Vectra::Acoustics::FLoop,ESPMode::ThreadSafe> Clips[Vectra::Acoustics::Layers];
    TWeakObjectPtr<UWorld> World;
    bool Paused=false;
    float PeelInitialFx=1.f;

    explicit FEnvironmentBank(UWorld* Context) : World(Context) {}

    // Change only when the ear crosses a partition. The native reverb send
    // follows spatialized contacts, leaving the 2D broadcast mix dry.
    void Reflect(ESpace Target)
    {
        if(Target==Space) return;
        Space=Target;
        auto* Context=World.Get();
        if(!Context) return;
        static const FName Tag(TEXT("VectraProperty"));
        if(Space==ESpace::Dry)
        {
            UGameplayStatics::DeactivateReverbEffect(Context,Tag);
            return;
        }
        // A furnished living room, the harder bench side of the apartment,
        // and the steel-framed 9.6 by 7.2 metre bay with a 3.65 metre ceiling.
        const auto Shape=Vectra::Acoustics::Response54(Space);
        auto* Response=NewObject<UReverbEffect>();
        Response->bBypassEarlyReflections=false;
        Response->ReflectionsDelay=Shape.EarlyDelay;
        Response->ReflectionsGain=Shape.EarlyGain;
        Response->GainHF=Shape.High;
        Response->LateDelay=Shape.Delay;
        Response->DecayTime=Shape.Seconds;
        Response->DecayHFRatio=Shape.HighDecay;
        Response->LateGain=Shape.Gain;
        UGameplayStatics::ActivateReverbEffect(Context,Response,Tag,1.f,Shape.Send,.35f);
    }

    void Pause(bool Value)
    {
        if(Paused==Value) return;
        Paused=Value;
        if(Value) Reflect(ESpace::Dry);
        for(auto* Cue:{&Neighborhood.Sound,&Neighborhood.Glass,&Technician,&House.Source})
            if(auto* Event=Cue->Voice.Get()) Event->SetPaused(Value);
        for(auto& Channel:Channels)
            if(auto* Voice=Channel.Voice.Get())
            {
                if(!Value && Channel.Stream) Channel.Stream->Resume.store(true,std::memory_order_release);
                Voice->SetPaused(Value);
            }
    }

    void Mix(int32 Index,Vectra::Acoustics::ELayer Layer,FVector Point,float Gain,float Hz,float Pitch,
             float Exposure=0.f)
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
            Channel.Stream->Aim(Gain,Hz,Pitch,Exposure);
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
        Channel.Stream->Aim(Gain,Hz,Pitch,Exposure);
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
        // Keep the moving pane distinct from the opposite side of the
        // room at arm's length, widening only at very close range.
        Settings.NonSpatializedRadiusStart=Layer==Motor ? 48.f : Layer==Room ? 660.f : Layer==Rain ? 138.f : 360.f;
        Settings.NonSpatializedRadiusEnd=Layer==Motor ? 10.f : Layer==Rain ? 34.f : 95.f;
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
    Bank->Reflect(Acoustics::ESpace::Dry);
    Bank->Neighborhood.Stop();
    Bank->House.Source.Stop();
    Bank->Technician.Stop();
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
    {
        for(const auto& Channel:Bank->Channels)
            if(auto* Voice=Channel.Voice.Get())
                if(Voice->GetPlayState()==EAudioComponentPlayState::Playing) ++Count;
        for(auto* Cue:{&Bank->Neighborhood.Sound,&Bank->Neighborhood.Glass,&Bank->Technician,&Bank->House.Source})
            if(auto* Event=Cue->Voice.Get())
                if(Event->GetPlayState()==EAudioComponentPlayState::Playing) ++Count;
    }
    return Count;
}

bool Vectra::FEnvironmentalAudio::BeginMix(UWorld* World,bool bGarage,bool bSilent)
{
    static const bool Disabled=FParse::Param(FCommandLine::Get(),TEXT("nosound"));
    if(Disabled || !IsValid(World) || World->bIsTearingDown || !World->AllowAudioPlayback())
    {
        Stop();
        return false;
    }
    if(Bank && Bank->World.Get()!=World) Stop();
    if(Bank && Bank->Garage!=bGarage)
    {
        // Walkable sill. Let the old weather decay as the new room fades
        // in. Reuse the decoded beds and leave printer timers alone.
        for(auto& Channel:Bank->Channels)
        {
            if(auto* Voice=Channel.Voice.Get())
            {
                if(Bank->Paused || bSilent) Voice->Stop();
                else Voice->FadeOut(.19f,0.f);
            }
            Channel=FEnvironmentBank::FChannel{};
        }
        Bank->Technician.Stop();
        Bank->House.Source.Stop();
        Bank->NextWorker=-1.;
        Bank->Delegated=false;
        // Preserve the street clock, including today's collection and the
        // storm cooldown. Fade passing sources at the threshold.
        auto& Street=Bank->Neighborhood;
        if(Street.Last!=Acoustics::FNeighborhoodVoice::Thunder)
        {
            if(auto* Event=Street.Sound.Voice.Get(); Event && !Bank->Paused && !bSilent)
            {
                Event->FadeOut(.19f,0.f);
                Street.Sound.Voice.Reset();
            }
            Street.Stop();
        }
    }
    if(bSilent || (AmbienceGain(World)<=0.f && MachineGain54(World)<=0.f) || UGameplayStatics::IsGamePaused(World))
    {
        Suspend();
        return false;
    }
    if(!Bank) Bank=MakeShared<FEnvironmentBank>(World);
    Bank->Garage=bGarage;
    return true;
}

void Vectra::FEnvironmentalAudio::Update(UWorld* World,FVector OfficeOrigin,FVector LocalEar,FVector LocalFan,
    const FInWorldTime& Time,float DoorOpen,float WindowOpen,float FanSpeed01,bool bMuted,bool bPaused,bool bRadioPlaying,bool bNeighborhood)
{
    using namespace Acoustics;
    if(!BeginMix(World,false,bMuted || bPaused ||
        LocalEar.ContainsNaN() || OfficeOrigin.ContainsNaN() || LocalFan.ContainsNaN())) return;
    const float Duck=NoticeDuck(World,false);
    const float Master=AmbienceGain(World)*Duck;
    const float X=float(LocalEar.X), Y=float(LocalEar.Y);
    const float Outside=FMath::SmoothStep(37.f,104.f,X);
    const float Court=FMath::SmoothStep(208.f,500.f,X);
    const float Workshop=FMath::SmoothStep(142.f,343.f,Y);
    // Hysteresis at the slider and the partition avoids retriggering a room
    // transition while the camera bobs on either threshold.
    Bank->Reflect(bNeighborhood ? Apartment54(Bank->Space,X,Y,Front54) : ESpace::Dry);
    const float Door=FMath::Clamp(DoorOpen,0.f,1.f);
    const float Window=FMath::Clamp(WindowOpen,0.f,1.f);
    // Leave space for the radio near the shelf. Let the yard return to its
    // ordinary level as the music falls away beyond the glass.
    const float Media=bRadioPlaying ? 1.f-.24f*(1.f-.55f*Workshop)*(1.f-Outside) : 1.f;
    const float Level=Master*Media;
    const float MotorSpeed=FMath::Clamp(FanSpeed01,0.f,1.f);
    const float Transmission=FMath::Lerp(1.f,.07f+.34f*Door,Outside)*(1.f-.9f*Court);
    const float Interior=Level*Transmission;
    const float Machine=MachineGain54(World)*Duck*Media*Transmission;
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
    Bank->Mix(1,Motor,OfficeOrigin+LocalFan,(Audible46&DeskMotor46) ? Machine*.076f*MotorSpeed*(1.f-.39f*OtherRoom) : 0.f,
        FMath::Lerp(1100.f,8600.f,(1.f-Outside)*(1.f-.64f*OtherRoom)),.42f+.58f*MotorSpeed);

    // Two localized paths through the apartment shell plus a third at the
    // far end of the court. Follow the moving glass and the same outdoor
    // gust envelope as the foliage. No change to the simulation clock.
    // A slower drift moves us between lulls and stronger gusts across the
    // same tree recording. Follow the quick leaf motion inside that range.
    const float Breeze=.5f+float(.25*FMath::Sin(.29*Time.Seconds)+.15*FMath::Sin(.101*Time.Seconds+.8)
                                +.10*FMath::Sin(.53*Time.Seconds+2.));
    const FShower Shower(Time.Rain);
    const float RainGain=Level*.167f*Shower.Gain;
    auto Weather=[&](int32 Index,FVector Point,FVector RainPoint,float Strength,float Openness,float Pitch,double Lag)
    {
        const double T=Time.Seconds-Lag;
        const float Gust=float(FMath::Sin(.97*T)+.38*FMath::Sin(2.4*T));
        const float WindGain=Level*(.020f+.024f*Breeze+.008f*Gust+.012f*Time.Overcast+.009f*Time.Rain);
        const float Cut=FMath::Lerp(640.f,2350.f,Openness)*(.78f+.22f*Shower.Weight);
        const float Swell=bNeighborhood ? Shower.Swell(T) : 1.f;
        const float WindCut=FMath::Lerp(480.f,1650.f+920.f*Breeze+140.f*Gust,Openness);
        Bank->Mix(Index,Wind,OfficeOrigin+Point,(Audible46&Wind46) ? Strength*WindGain : 0.f,WindCut,Pitch*(.89f+.06f*Breeze+.012f*Gust));
        // Nearby drops also excite the pane. Keep high frequencies softly rolled
        // off so outdoor rain reads as warm patter instead of a frying sizzle.
        const float Glass=1.f-Openness;
        Bank->Mix(Index+1,Rain,OfficeOrigin+RainPoint,
            (Audible46&Rain46) ? Strength*RainGain*Swell*(.92f+.55f*Glass) : 0.f,
            Cut+280.f*Glass,Pitch*(.81f+.13f*Shower.Weight+.025f*(Swell-1.f)),Openness);
    };
    const float ThroughRoom=.35f+.65f*Workshop;
    // Closed rain belongs on the moving pane. Reveal the outdoor patter
    // through the gap as the lower sash rises and the slider enters its pocket.
    const FVector SashRain=FMath::Lerp(FVector(-193.,699.,145.+42.*Window),FVector(-193.,721.,90.),
                                       double(FMath::Max(Outside,Window)));
    const FVector DoorRain=FMath::Lerp(FVector(65.,623.-108.*Door,116.),FVector(123.,625.,74.),
                                       double(FMath::Max(Outside,Door)));
    Weather(2,{-193.,721.,172.},SashRain,FMath::Lerp(ThroughRoom*(.22f+.63f*Window),.55f-.27f*Court,Outside),
        FMath::Lerp(ThroughRoom*(.03f+.82f*Window),.89f,Outside),.973f,.45);
    Weather(4,{123.,625.,156.},DoorRain,FMath::Lerp(ThroughRoom*(.23f+.67f*Door),.89f-.27f*Court,Outside),
        FMath::Lerp(ThroughRoom*(.03f+.88f*Door),.93f,Outside),1.017f,0.);
    Weather(6,{1090.,-151.,167.},{1090.,-151.,85.},Outside*(.27f+.77f*Court),1.f,1.f,1.25);
    const bool Street=bNeighborhood && Master>0.f && (Audible46&RoomTone46);
    const bool Storm=bNeighborhood && Master>0.f && (Audible46&Rain46);
    // Warm, dry nights. Follow the same openings as the rain and fall away
    // before dawn. The ordinary yard remains intact without a private take.
    if(Street || Bank->Channels[8].Voice.IsValid())
    {
        const float Night=float(FMath::SmoothStep(19.,20.6,Time.Hour)+1.-FMath::SmoothStep(4.7,6.2,Time.Hour));
        const float Warm=FMath::SmoothStep(7.f,17.f,float(Time.TemperatureC));
        const float Open=FMath::Lerp(ThroughRoom*FMath::Max(Window,Door),1.f,Outside);
        // Distinct clusters with quiet gaps. Vary the lead chirp against
        // the longer chorus so the recording seam never sets the rhythm.
        const double Phase=FMath::Fmod(Time.Seconds+.11*FMath::Sin(.49*Time.Seconds),1.38);
        const float Call=float(FMath::SmoothStep(.0,.09,Phase)*(1.-FMath::SmoothStep(.42,.75,Phase)));
        const float Chorus=FMath::SmoothStep(-.66f,.15f,float(FMath::Sin(1.23*Time.Seconds)+.37*FMath::Sin(.57*Time.Seconds)));
        const float Pulse=(.08f+.92f*Call)*(.21f+.79f*Chorus);
        static const bool Insects=StudioMaster(TEXT("Crickets"))!=nullptr;
        const float Chirps=Street && Insects && Time.Season!=3 ? Night*Warm*Pulse*(1.f-Time.Rain) : 0.f;
        const FVector Point=FMath::Lerp(FVector(-152.,723.,131.),FVector(951.,448.,35.),double(Outside));
        Bank->Mix(8,Crickets,OfficeOrigin+Point,Level*.013f*Chirps*(.22f+.78f*Open),
                  FMath::Lerp(1800.f,5800.f,Open),.46f+.035f*Warm+.009f*Pulse);
    }
    if(Street || Storm)
        Bank->Neighborhood.Update(World,Time,OfficeOrigin,Outside,Workshop,Window,Door,Level,false,Street,Storm);
    else Bank->Neighborhood.Stop();
    Bank->House.Update(World,Time,OfficeOrigin,Outside,Workshop,FMath::Max(Window,Door),Front54,Departure54,
                       Street ? Level : 0.f,false,Speech54 || bRadioPlaying,Bank->Neighborhood);
    // Publish all new positions and targets before the mixer resumes.
    Bank->Pause(false);
}

void Vectra::FEnvironmentalAudio::UpdateGarage(UWorld* World,FVector Origin,
    const FCompanySimulation& Company,bool bMuted,bool bPaused,FVector LocalTechnician,float BayOpen)
{
    using namespace Acoustics;
    if(!BeginMix(World,true,bMuted || bPaused || Origin.ContainsNaN())) return;
    const float Duck=NoticeDuck(World,false);
    const float Level=AmbienceGain(World)*Duck;
    const float Gate=FMath::Clamp(BayOpen,0.f,1.f);
    Bank->Reflect(Gate>(Bank->Space==ESpace::OpenBay ? .22f : .72f) ? ESpace::OpenBay : ESpace::Garage);
    const double Now=Company.ElapsedSeconds();
    const FInWorldTime Time=WorldTime(Now);
    const bool Bed=Level>0.f && (Audible46&RoomTone46)!=0,Storm=Level>0.f && (Audible46&Rain46)!=0;
    const bool Leased=Company.InGarage43();
    const float Floor=Bed ? Level : 0.f;
    const float Equipment=MachineGain54(World)*Duck;

    // A walk-through before leasing has only the empty bay and service alley.
    // Wind enters at the north lights. Drops hit the steel deck overhead.
    const FShower Shower(Time.Rain);
    Bank->Mix(0,Room,Origin+FVector(0.,0.,295.),Floor*.020f,4700.f,.91f);
    Bank->Mix(1,Wind,Origin+FVector(-165.,-358.,217.),
              (Audible46&Wind46) ? Level*(.009f+.006f*Time.Overcast) : 0.f,760.f,.91f);
    Bank->Mix(2,Rain,Origin+FVector(15.,-25.,355.),
              Storm ? Level*.071f*Shower.Gain*Shower.Swell(Now) : 0.f,
              790.f+490.f*Shower.Weight,.72f+.14f*Shower.Weight);

    // The west bay opens directly onto the service alley. Dry and wet
    // paths both follow rail travel instead of switching at a threshold.
    Bank->Mix(6,Wind,Origin+FVector(-499.,0.,130.),
              (Audible46&Wind46) ? Level*.026f*Gate : 0.f,1750.f,.95f);
    Bank->Mix(7,Rain,Origin+FVector(-496.,0.,12.),
              Storm ? Level*.094f*Gate*Shower.Gain : 0.f,2340.f,.9f);

    // The rack, oven and pick-and-place gantry follow GarageFittings44. Keep
    // the existing test fan and contact transients on their own effects bus.
    const auto& Line=Company.Line45();
    const int32 Stage=Line.Stage(Now);
    const bool Assembly=Leased && Stage==FLine45::Assembling;
    const bool Testing=Leased && Stage==FLine45::Testing;
    const bool Rack=Leased && Company.Expansion43().Has(1);
    const bool Oven=Assembly && (Line.Tools&1);
    const bool Gantry=Assembly && (Line.Tools&4);
    const float Demand=Testing ? float(FMath::Sin(UE_DOUBLE_PI*Line.Left(Now)/Line.TestSeconds())) : 0.f;
    Bank->Mix(3,Factory,Origin+FVector(405.,165.,127.),Rack ? Equipment*(.009f+.021f*Demand) : 0.f,
              900.f+1450.f*Demand,.76f+.19f*Demand);
    Bank->Mix(4,Factory,Origin+FVector(420.,-208.,103.),Oven ? Equipment*.030f : 0.f,1370.f,.92f);
    // Follow the active jig's 860 ms cycle without adding any impact sounds.
    const double Age=Gantry ? Line.AssemblySeconds()-Line.Left(Now) : 0.;
    const float Travel=Gantry ? float(FMath::Sin(2.*UE_DOUBLE_PI*Age/.86)) : 0.f;
    Bank->Mix(5,Factory,Origin+FVector(412.,-102.+14.*Travel,115.),
              Gantry ? Equipment*(.039f+.008f*Travel) : 0.f,3100.f,1.08f+.045f*Travel);

    // Follow the live pose including aisle detours and reduced motion.
    // An occasional clothing/tool movement becomes more frequent on a job.
    const bool Hired=Bed && Leased && Company.Team44().Hired!=0;
    const bool Working=Hired && Line.Auto && (Assembly || Testing);
    auto& Staff=Bank->Technician;
    const double Previous=Bank->Neighborhood.Previous;
    if(!Hired || Previous<0. || Now<Previous || Now-Previous>2.)
    {
        Staff.Stop();
        Bank->NextWorker=-1.;
    }
    if(Hired)
    {
        auto& Random=Bank->Neighborhood.Random;
        Staff.Advance(World->GetDeltaSeconds());
        if(Bank->NextWorker<0.) Bank->NextWorker=Now+Random.FRandRange(6.f,15.f);
        if(Working && !Bank->Delegated && !Staff.Voice.IsValid()) Bank->NextWorker=Now+.55;
        const bool Start=Now>=Bank->NextWorker && !Staff.Voice.IsValid();
        if(Start) Bank->NextWorker=Now+(Working ? Random.FRandRange(27.f,48.f) : Random.FRandRange(58.f,102.f));
        Staff.Place(World,Start ? StudioMaster(TEXT("Workers")) : nullptr,Origin+LocalTechnician,
                    Floor*(Working ? .051f : .028f),Working ? 5900.f : 3400.f,
                    Start ? Random.FRandRange(.95f,1.04f) : 1.f,910.f);
    }
    Bank->Delegated=Working;
    if(Bed || Storm)
        Bank->Neighborhood.Update(World,Time,Origin,0.f,0.f,0.f,0.f,Level,true,Bed,Storm);
    else Bank->Neighborhood.Stop();
    Bank->House.Update(World,Time,Origin,0.f,0.f,Gate,0.f,-20.,Floor,true,false,Bank->Neighborhood);
    Bank->Pause(false);
}
