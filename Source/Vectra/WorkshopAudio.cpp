#include "WorkshopAudio.h"
#include "StudioMic53.h"
#include "RainContact54.h"
#include "EnvironmentalAudio.h"
#include "WorkshopEquipment.h"
#include "WorkshopShipping.h"
#include "StudioRecordings.h"

#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RandomStream.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"

namespace
{
    constexpr int32 WorkshopSampleRate = 48000;
    constexpr int32 TakesPerFloor = 16;
    constexpr int32 TakesPerAction = 3;
    constexpr int32 AssemblyStart = 3 * TakesPerFloor;
    constexpr int32 UnpackStart = AssemblyStart + 10 * TakesPerAction;
    constexpr int32 CartonStart = UnpackStart + 10 * TakesPerAction;
    constexpr int32 PackTake = CartonStart + TakesPerAction;
    constexpr int32 PrintTake = PackTake + 1;
    constexpr int32 SealTake = PrintTake + 1;
    constexpr int32 TakeCount = SealTake + 1;
    // Hardware.pcm follows Tools/PrepareHardwareAudio.py, three takes per gesture.
    enum class EHardware : int32
    {
        Package, Chip, Cooler, Fan, Harness, LiftCooler, LiftFan, TakeTray,
        OpenCarton, Pack, Driver, Pads, Paste, Count
    };
    constexpr int32 HardwareCount=int32(EHardware::Count)*TakesPerAction;
    static_assert(HardwareCount<=TakeCount);

    // Win64 little-endian VXF1. Each take is a mono 48 kHz 16-bit recording
    // with its transient, material layers and fade already baked. The short
    // stereo room response is rendered separately for each playback.
    struct FWorkshopBank
    {
        TArray<int16> PCM;
        int32 First[TakeCount+1]{};

        bool Load(const FString& Path, const char* Magic, int32 Expected)
        {
            TArray<uint8> Bytes;
            const int32 HeaderBytes = 12 + 4 * Expected;
            if (Expected<=0 || Expected>TakeCount || !FFileHelper::LoadFileToArray(Bytes,*Path) ||
                Bytes.Num() <= HeaderBytes || FMemory::Memcmp(Bytes.GetData(), Magic, 4) != 0) return false;
            const auto Read = [&](int32 Offset)
            {
                int32 Value;
                FMemory::Memcpy(&Value, Bytes.GetData()+Offset, 4);
                return Value;
            };
            if (Read(4) != WorkshopSampleRate || Read(8) != Expected) return false;
            for (int32 I=0; I<Expected; ++I)
            {
                const int32 Length = Read(12+4*I);
                if (Length < 2 || Length > WorkshopSampleRate) return false;
                First[I+1] = First[I] + Length;
            }
            if (HeaderBytes + 2 * First[Expected] != Bytes.Num()) return false;
            PCM.SetNumUninitialized(First[Expected]);
            FMemory::Memcpy(PCM.GetData(), Bytes.GetData() + HeaderBytes, Bytes.Num() - HeaderBytes);
            return true;
        }
    };

    const FWorkshopBank& GetWorkshopBank()
    {
        static const FWorkshopBank Bank = [](){
            FWorkshopBank Result;
            if (!Result.Load(FPaths::ProjectContentDir()/TEXT("WorkshopAudio/Foley.pcm"),"VXF1",TakeCount))
                UE_LOG(LogTemp, Warning, TEXT("Workshop audio bank missing or invalid. Check Content/WorkshopAudio/Foley.pcm."));
            // Bring the sole to the animation contact instead of waiting for
            // 40-75 ms of pre-roll. Retain a 9 ms lead and a 3 ms fade-in.
            for(int32 N=0;N<AssemblyStart && Result.PCM.Num();++N)
            {
                const int32 First=Result.First[N], Count=Result.First[N+1]-First;
                int16* PCM=Result.PCM.GetData()+First;
                double Energy=0.;
                for(int32 I=0;I<Count;++I) Energy+=double(PCM[I])*PCM[I];
                double Lead=0.;
                int32 Start=0;
                while(Start<Count && Lead<Energy*.002)
                {
                    Lead+=double(PCM[Start])*PCM[Start];
                    ++Start;
                }
                Start=FMath::Clamp(Start-432,0,3600);
                if(!Start) continue;
                FMemory::Memmove(PCM,PCM+Start,(Count-Start)*sizeof(int16));
                FMemory::Memzero(PCM+Count-Start,Start*sizeof(int16));
                for(int32 I=0;I<FMath::Min(144,Count-Start);++I) PCM[I]=int16(PCM[I]*I/144);
            }
            return Result;
        }();
        return Bank;
    }

    const FWorkshopBank& GetHardwareBank()
    {
#if PLATFORM_ANDROID
        // The licensed bank is a Win64-only dependency. Use the packaged workshop effects.
        static const FWorkshopBank Bank;
#else
        static const FWorkshopBank Bank=[](){
            FWorkshopBank Result;
#if WITH_EDITOR
            if (FParse::Param(FCommandLine::Get(),TEXT("NoHardwareAudio"))) return Result;
            const FString Path=FPaths::ProjectDir()/TEXT("Saved/AudioSource/Hardware.pcm");
#else
            // StageHardware and the Game target validate the private, edited bank before UFS staging.
            const FString Path=FPaths::ProjectDir()/TEXT("Binaries/Win64/WorkshopAudio/Hardware.pcm");
#endif
            {
                const int64 Bytes=IFileManager::Get().FileSize(*Path);
                if (Bytes>0 && Bytes<=1024*1024 && Result.Load(Path,"VXH1",HardwareCount))
                {
                    UE_LOG(LogTemp,Display,TEXT("Private hardware bank ready (%d takes, 48000 Hz)"),HardwareCount);
                }
                else
                {
                    UE_LOG(LogTemp,Warning,TEXT("Missing or invalid private hardware bank. Using workshop sounds."));
                }
            }
            return Result;
        }();
#endif
        return Bank;
    }

    bool CanPlayWorkshopAudio(UWorld* World)
    {
        static const bool bSilent=FParse::Param(FCommandLine::Get(),TEXT("nosound"));
        return !bSilent && IsValid(World) && !World->bIsTearingDown && World->AllowAudioPlayback();
    }

    // Studio masters are immutable and owned by the game module. Resolve names
    // once per group on the game thread, outside the sample and mixer loops.
    template<uint32 Count>
    struct TWorkshopTakes
    {
        const TArray<int16>* Clips[Count]{};
        explicit TWorkshopTakes(const TCHAR* Prefix)
        {
            for(uint32 I=0;I<Count;++I)
                Clips[I]=Vectra::StudioMaster(*FString::Printf(TEXT("%s%u"),Prefix,I));
        }
        const TArray<int16>* operator[](uint32 Index) const { return Clips[Index%Count]; }
    };

    enum class EWorkshopBus { Effects, Environment, Notice };

    UAudioComponent* PlayWorkshopSamples(UWorld* World, const TArray<int16>& Samples, int32 Channels,
        float Speed,float Gain=1.f,EWorkshopBus Bus=EWorkshopBus::Effects,
        const FVector* Location=nullptr,USceneComponent* Follow=nullptr,FTimerHandle* Cleanup=nullptr,
        Vectra::FContactAudio* Contacts=nullptr)
    {
        const float DryGain=Gain;
        Gain*=Bus==EWorkshopBus::Notice ? Vectra::NoticeGain(World) :
            Bus==EWorkshopBus::Environment ? Vectra::AmbienceGain(World) : Vectra::FxGain(World);
        if (Gain<=0.f || Samples.IsEmpty()) return nullptr;
        const float Length = float(Samples.Num()) / (WorkshopSampleRate * Speed * Channels);
        auto* Sound = NewObject<USoundWaveProcedural>();
        Sound->SetSampleRate(WorkshopSampleRate);
        Sound->NumChannels = Channels;
        Sound->Duration = Length * Speed;
        Sound->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
        UAudioComponent* Channel=nullptr;
        if (Location && Channels==1)
        {
            auto* Attenuation=NewObject<USoundAttenuation>(Sound);
            auto& S=Attenuation->Attenuation;
            S.bSpatialize=true;
            S.bAttenuate=true;
            S.DistanceAlgorithm=EAttenuationDistanceModel::Linear;
            S.AttenuationShapeExtents=FVector(Bus==EWorkshopBus::Notice ? 310. : 90.,0.,0.);
            S.FalloffDistance=Bus==EWorkshopBus::Notice ? 2200.f : 650.f;
            S.NonSpatializedRadiusStart=105.f;
            S.NonSpatializedRadiusEnd=25.f;
            Channel=UGameplayStatics::SpawnSoundAtLocation(World,Sound,*Location,FRotator::ZeroRotator,
                Gain,Speed,0.f,Attenuation);
            if (Channel && Follow) Channel->AttachToComponent(Follow,FAttachmentTransformRules::KeepWorldTransform);
        }
        else Channel=UGameplayStatics::SpawnSound2D(World,Sound,Gain,Speed);
        if (Channel)
        {
            FTimerHandle Handle;
            World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(Channel,
                [Channel]() { Channel->Stop(); }), Length + 0.09f, false);
            if(Cleanup) *Cleanup=Handle;
            if(Contacts) Contacts->Track(Channel,Handle,DryGain);
            return Channel;
        }
        return nullptr;
    }

    // Preserve a strong center on headphones. Only the first reflections
    // spread out across the room. Carpet absorbs more than the hard floors.
    TArray<int16> WorkshopStereo(const int16* Mono, int32 Count, float Pan, float Room, float Gain, float Delay)
    {
        const int32 Lead = FMath::RoundToInt(Delay * WorkshopSampleRate);
        constexpr int32 Tail = 2064;
        TArray<int16> Stereo;
        Stereo.SetNumZeroed((Lead + Count + Tail) * 2);
        float EarlyL = 0.f, EarlyR = 0.f;
        const auto Read = [&](int32 I) -> float { return I>=0 && I<Count ? Mono[I] : 0.f; };
        for (int32 I = 0; I < Count+Tail; ++I)
        {
            const float Dry = Read(I);
            const float L = .105f*Read(I-339) - .072f*Read(I-843) + .046f*Read(I-1514);
            const float R = .098f*Read(I-438) - .070f*Read(I-724) + .042f*Read(I-1752);
            EarlyL += .42f*(L-EarlyL);
            EarlyR += .42f*(R-EarlyR);
            const int32 Index = (I + Lead) * 2;
            Stereo[Index]   = static_cast<int16>(FMath::Clamp((Dry*(1.f-Pan)+EarlyL*Room)*Gain,-32767.f,32767.f));
            Stereo[Index+1] = static_cast<int16>(FMath::Clamp((Dry*(1.f+Pan)+EarlyR*Room)*Gain,-32767.f,32767.f));
        }
        return Stereo;
    }

    // The room mixer positions one dry voice at the soil. Keep the original
    // stereo reference for listening checks that don't supply a room.
    const TArray<int16>& PlantPour(bool InRoom=false,bool Alternate=false)
    {
        const auto Render=[](bool Spatial,bool Second){
            // The last water leaves the can at 1.18 s. Its landing at 1.34 s
            // stays at the committed soil point even as the can returns.
            const int32 Count=WorkshopSampleRate*(Spatial ? 134 : 117)/100;
            const auto Finish=[Spatial](TArray<int16>&& Dry,float Pan,float Room,float Gain){
                if(!Spatial) return WorkshopStereo(Dry.GetData(),Dry.Num(),Pan,Room,Gain,0.f);
                for(int16& Sample:Dry) Sample=int16(float(Sample)*Gain);
                return MoveTemp(Dry);
            };
            // Water leaves the brass spout at .44 s. With a 21 cm drop and
            // 55 cm/s launch speed it reaches soil 158 ms later.
            constexpr float JetAt=.44f, SoilAt=.598f;
            TArray<float> SoilTake,Nozzle;
            const bool Garden=Spatial && Vectra::CopyRecording(Second ? TEXT("GardenB") : TEXT("GardenA"),SoilTake);
            if (Garden || Vectra::CopyRecording(TEXT("WaterPlant"),SoilTake))
            {
                const bool Fresh=Garden && Vectra::CopyRecording(Second ? TEXT("SpoutB") : TEXT("SpoutA"),Nozzle);
                if(!Fresh) Vectra::CopyRecording(TEXT("Pour"),Nozzle);
                TArray<int16> Recorded;
                Recorded.SetNumZeroed(Count);
                const int32 Start=FMath::RoundToInt(JetAt*WorkshopSampleRate);
                const int32 Hit=FMath::RoundToInt(SoilAt*WorkshopSampleRate);
                float Body=0.f,Soil=0.f;
                for(int32 I=Start;I<Count;++I)
                {
                    const float T=float(I)/WorkshopSampleRate;
                    const int32 J=I-Start+(Fresh ? 0 : WorkshopSampleRate/4);
                    Body+=.16f*((Nozzle.IsValidIndex(J) ? Nozzle[J] : 0.f)-Body);
                    const float Splash=SoilTake.IsValidIndex(I-Hit) ? SoilTake[I-Hit] : 0.f;
                    Soil+=.36f*(Splash-Soil);
                    const float Jet=Body*1240.f*FMath::SmoothStep(JetAt,JetAt+.052f,T);
                    const float Wet=(.68f*Soil+.32f*Splash)*(Garden ? 3200.f : 8950.f)*FMath::SmoothStep(SoilAt,SoilAt+.024f,T);
                    const float Out=Spatial ?
                        Jet*(1.f-FMath::SmoothStep(1.14f,1.18f,T))+Wet*(1.f-FMath::SmoothStep(1.29f,1.34f,T)) :
                        (Jet+Wet)*(1.f-FMath::SmoothStep(1.04f,1.17f,T));
                    Recorded[I]=int16(Out);
                }
                return Finish(MoveTemp(Recorded),.02f,.49f,.94f);
            }
            FRandomStream Water(39011);
            TArray<float> Flow;
            Flow.SetNumUninitialized(Count);
            float Stream=0.f,Low=0.f;
            for (int32 I=0;I<Count;++I)
            {
                const float T=float(I)/WorkshopSampleRate;
                Stream+=.23f*(2.f*Water.FRand()-1.f-Stream);
                Low+=.039f*(Stream-Low);
                const float Jet=FMath::SmoothStep(JetAt,.51f,T)*(1.f-FMath::SmoothStep(1.02f,Spatial ? 1.18f : 1.15f,T));
                const float Soil=FMath::SmoothStep(SoilAt,.64f,T)*(1.f-FMath::SmoothStep(
                    Spatial ? 1.23f : 1.03f,Spatial ? 1.34f : 1.119f,T));
                Flow[I]=(Stream-Low)*(.043f*Jet+.102f*Soil);
            }
            // Droplet resonance rises as each little air pocket collapses.
            // Finish with two isolated drips after the stream breaks up.
            const auto Drop=[&](float At,float Freq,float Length,float Level)
            {
                const int32 Start=int32(At*WorkshopSampleRate);
                const int32 N=FMath::Min(int32(Length*WorkshopSampleRate),Count-Start);
                float Phase=0.f;
                for (int32 J=0;J<N;++J)
                {
                    const float T=float(J)/N;
                    Phase+=2.f*UE_PI*Freq*(.71f+.54f*T)/WorkshopSampleRate;
                    Flow[Start+J]+=FMath::Sin(Phase)*Level*(1.f-T)*(1.f-T)*FMath::Min(1.f,T*26.f);
                }
            };
            for (float At=SoilAt;At<1.098f;At+=Water.FRandRange(.005f,.023f))
            {
                const float Pitch=Water.FRandRange(204.f,810.f);
                const float Duration=Water.FRandRange(.009f,.027f);
                Drop(At,Pitch,Duration,Water.FRandRange(.01f,.035f));
            }
            Drop(Spatial ? 1.293f : 1.118f,394.f,.027f,.024f);
            Drop(Spatial ? 1.319f : 1.143f,509.f,.018f,.014f);
            TArray<int16> Mono;
            Mono.SetNumUninitialized(Count);
            for (int32 I=0;I<Count;++I) Mono[I]=int16(32767.f*FMath::Clamp(Flow[I],-.34f,.34f));
            return Finish(MoveTemp(Mono),.025f,.56f,.82f);
        };
        static const TArray<int16> Mono=Render(true,false);
        static const TArray<int16> Other=Render(true,true);
        static const TArray<int16> Stereo=Render(false,false);
        return InRoom ? (Alternate ? Other : Mono) : Stereo;
    }

    const TArray<int16>& LeafGust(int32 Variant=0)
    {
        static TArray<int16> Takes[4];
        auto& Samples=Takes[Variant];
        if (Samples.Num()) return Samples;
        Samples=[Variant](){
            constexpr int32 Count=WorkshopSampleRate*26/10;
            TArray<float> Tree;
            if(Vectra::CopyRecording(Variant>=2 ? TEXT("Rain") : TEXT("Wind"),Tree) && Tree.Num()>2*Count)
            {
                TArray<int16> Recorded;
                Recorded.SetNumUninitialized(Count);
                float Air=0.f,Leaves=0.f;
                for(int32 I=0;I<Count;++I)
                {
                    const float T=float(I)/WorkshopSampleRate;
                    const float Gust=FMath::SmoothStep(0.f,.55f,T)*(1.f-FMath::SmoothStep(1.25f,2.59f,T));
                    const float X=Tree[I+(Variant%2)*Count];
                    Air+=.27f*(X-Air);
                    Leaves+=.27f*(Air-Leaves);
                    Recorded[I]=int16((Variant>=2 ? X : Leaves)*Gust*5300.f);
                }
                return WorkshopStereo(Recorded.GetData(),Count,-.055f,.9f,.98f,0.f);
            }
            FRandomStream Wind(87023+Variant*739);
            const bool Wet=Variant>=2;
            TArray<int16> Stereo;
            Stereo.SetNumUninitialized(2*Count);
            float Branch=0.f,Bass=0.f,Leaf[2]{},Mids[2]{},Flutter[2]{},Patter[2]{};
            for (int32 I=0;I<Count;++I)
            {
                const float T=float(I)/WorkshopSampleRate;
                const float Gust=FMath::SmoothStep(0.f,(Variant&1) ? .51f : .78f,T)*(1.f-FMath::SmoothStep(1.21f,2.59f,T));
                Branch+=.072f*(2.f*Wind.FRand()-1.f-Branch);
                Bass+=.017f*(Branch-Bass);
                for (int32 Side=0;Side<2;++Side)
                {
                    // Shared canopy motion, separate flutters of nearby leaves.
                    const float White=2.f*Wind.FRand()-1.f;
                    Leaf[Side]+=.385f*(White-Leaf[Side]);
                    Mids[Side]+=.136f*(Leaf[Side]-Mids[Side]);
                    Flutter[Side]*=.99946f;
                    if (Wind.FRand()<.00037f) Flutter[Side]=Wind.FRandRange(.15f,.95f);
                    Patter[Side]*=.9965f;
                    if (Wet && Wind.FRand()<.00092f) Patter[Side]=Wind.FRandRange(.004f,.029f);
                    const float Detail=(Leaf[Side]-Mids[Side])*(.008f+.023f*Flutter[Side])+(White-Leaf[Side])*Patter[Side];
                    const float Pan=1.f+((Side^(Variant&1)) ? 1.f : -1.f)*(T-1.3f)*.21f;
                    Stereo[2*I+Side]=int16(32767.f*Gust*Pan*((Branch-Bass)*.053f+Detail));
                }
            }
            return Stereo;
        }();
        return Samples;
    }

    bool PlayHardware(UWorld* World,EHardware Gesture,float Room,float Delay=0.f,float Pan=0.f,
                      Vectra::FContactAudio* Contacts=nullptr,bool FastTurn=false)
    {
        if (!CanPlayWorkshopAudio(World)) return false;
        const auto& Bank=GetHardwareBank();
        if (Bank.PCM.IsEmpty()) return false;
        // Keep successive memory placements and opposing screw turns distinct.
        static uint32 Next[int32(EHardware::Count)]{};
        const int32 Group=int32(Gesture);
        const uint32 Serial=Next[Group]++;
        const int32 Take=Group*TakesPerAction+int32(Serial%TakesPerAction);
        FRandomStream Hand(int32(Serial*173u+uint32(Take)*4027u));
        const float Speed=Hand.FRandRange(.975f,1.029f);
        const int32 First=Bank.First[Take];
        const float Position=Pan+Hand.FRandRange(-.028f,.028f);
        const int16* Source=Bank.PCM.GetData()+First;
        int32 Frames=Bank.First[Take+1]-First;
        TArray<int16> Bite;
        if(FastTurn)
        {
            // A 95 ms stroke has only 63 ms between bit contact and seating.
            // Keep the real tooth transient and taper the cut at both ends.
            int32 Peak=0;
            for(int32 I=1;I<Frames;++I)
                if(FMath::Abs(int32(Source[I]))>FMath::Abs(int32(Source[Peak]))) Peak=I;
            const int32 N=FMath::Min(Frames,WorkshopSampleRate*48/1000);
            Bite.Append(Source+FMath::Clamp(Peak-N/3,0,Frames-N),N);
            for(int32 I=0;I<N;++I)
                Bite[I]=int16(Bite[I]*FMath::Min(1.f,float(FMath::Min(I,N-1-I))/240.f));
            Source=Bite.GetData();
            Frames=N;
        }
        const auto Clip=WorkshopStereo(Source,Frames,Position,Room,
            Hand.FRandRange(.938f,1.052f),FMath::Clamp(Delay,0.f,.25f)*Speed);
        PlayWorkshopSamples(World,Clip,2,Speed,1.f,EWorkshopBus::Effects,nullptr,nullptr,nullptr,Contacts);
        return true;
    }

    // The four field recordings have very different lengths of audible
    // contact. Match energy per footfall, keeping the impact below the wood
    // reference even in rain. Prepare the mono takes once, outside the walk loop.
    const TArray<int16>& YardFootfall40(uint32 Index)
    {
        struct FFootfalls
        {
            TArray<int16> Clips[4];
            FFootfalls()
            {
                TArray<float> Raw[4];
                for (int32 N=0;N<4;++N)
                {
                    if(!Vectra::CopyRecording(*FString::Printf(TEXT("YardStep%d"),N),Raw[N]) ||
                        Raw[N].Num()<WorkshopSampleRate/10) Raw[N].Reset();
                }
                for (int32 N=0;N<4;++N)
                {
                    auto& Take=Raw[N];
                    if(Take.IsEmpty()) continue;
                    float Smooth=0.f,Heel=0.f,Peak=0.f;
                    double Energy=0.;
                    for (int32 I=0;I<Take.Num();++I)
                    {
                        // The second strike is mostly an isolated 15 ms click.
                        // Blend it with the scuff from take 3 before the filter.
                        const float X=N==1 && Raw[2].IsValidIndex(I) ?
                            .32f*Take[I]+.58f*Raw[2][I] : Take[I];
                        Smooth+=.18f*(X-Smooth);
                        Heel+=.035f*(Smooth-Heel);
                        const float Body=(Smooth+.42f*Heel)*1.13f;
                        Take[I]=Body/FMath::Sqrt(1.f+FMath::Square(Body/.24f));
                        Peak=FMath::Max(Peak,FMath::Abs(Take[I]));
                        Energy+=double(Take[I])*Take[I];
                    }
                    if(Energy<.0001 || Peak<.0001f) continue;
                    const float Level=FMath::Min(.19f,FMath::Min(.027f/Peak,
                        float(.0031*FMath::Sqrt(double(WorkshopSampleRate)/Energy))));
                    Clips[N].Reserve(Take.Num());
                    for(float Sample:Take) Clips[N].Add(int16(Sample*Level*32767.f));
                }
            }
        };
        static const FFootfalls Prepared;
        return Prepared.Clips[Index&3u];
    }

    // Short water-on-ground masters already licensed for the planter.
    // Keep the two variants resident so a wet stride never loads a bank.
    const TArray<float>& GroundWater54(uint32 Step)
    {
        struct FWater
        {
            TArray<float> Takes[2];
            FWater()
            {
                Vectra::CopyRecording(TEXT("GardenA"),Takes[0]);
                Vectra::CopyRecording(TEXT("GardenB"),Takes[1]);
            }
        };
        static const FWater Water;
        return Water.Takes[(Step^(Step>>2u))&1u];
    }

    // The first contact and smoothing stroke fit the paper press. Keep the
    // later tape pull and second impact for a full parcel seal only.
    const TArray<int16>& LabelPressTake(uint32 Index)
    {
        struct FPresses
        {
            TArray<int16> Clips[2];
            FPresses()
            {
                constexpr int32 Ms=WorkshopSampleRate/1000;
                constexpr int32 Length=350*Ms;
                const TWorkshopTakes<2> Seals(TEXT("SealHD"));
                for(int32 I=0;I<2;++I)
                {
                    // The recorded attacks are at 48 and 14 ms respectively.
                    int32 Start=(I ? 6 : 38)*Ms;
                    const auto* Take=Seals[I];
                    if(Take && Take->Num()>=Start+Length)
                        Clips[I].Append(Take->GetData()+Start,Length);
                    else
                    {
                        const auto& Bank=GetWorkshopBank();
                        Start=Bank.First[SealTake]+18*Ms;
                        if(Bank.PCM.IsEmpty() || Start+Length>Bank.First[SealTake+1]) continue;
                        Clips[I].Append(Bank.PCM.GetData()+Start,Length);
                    }
                    for(int32 J=0;J<3*Ms;++J) Clips[I][J]=int16(Clips[I][J]*J/(3*Ms));
                    for(int32 J=0;J<42*Ms;++J)
                    {
                        auto& Sample=Clips[I][Length-1-J];
                        Sample=int16(Sample*J/(42*Ms));
                    }
                }
            }
        };
        static const FPresses Presses;
        return Presses.Clips[Index%2];
    }

    void PlayWorkshopTake(UWorld* World, int32 Take, float Pan, float Room, float Gain, float Speed, float Delay=0.f)
    {
        const auto& Bank = GetWorkshopBank();
        if (Bank.PCM.IsEmpty() || Take < 0 || Take >= TakeCount) return;
        const int32 First = Bank.First[Take];
        const auto Clip = WorkshopStereo(Bank.PCM.GetData()+First, Bank.First[Take+1]-First,
            Pan, Room, Gain, FMath::Clamp(Delay,0.f,.25f)*Speed);
        PlayWorkshopSamples(World, Clip, 2, Speed);
    }

    // A single dry contact at the committed position. Spatialization and the
    // effects slider both belong to the mixer, never to a preview actor.
    enum class EContactDetail { Dry, Mat, Basil };

    void PlayPlacedTake(UWorld* World,AActor* Office,FVector Local,int32 Take,float Speed,float Gain,
                        EContactDetail Detail=EContactDetail::Dry)
    {
        if(!CanPlayWorkshopAudio(World) || !IsValid(Office) || Office->GetWorld()!=World ||
           Local.ContainsNaN() || Vectra::FxGain(World)<=0.f) return;
        const auto& Bank=GetWorkshopBank();
        if(Bank.PCM.IsEmpty() || Take<0 || Take>=TakeCount) return;
        const int32 First=Bank.First[Take];
        TArray<int16> Clip;
        Clip.Append(Bank.PCM.GetData()+First,Bank.First[Take+1]-First);
        if(Detail==EContactDetail::Mat)
        {
            // Rubber absorbs the hard leading edge of the tabletop contact.
            float Soft=0.f;
            for(int16& Sample:Clip)
            {
                Soft+=.092f*(float(Sample)-Soft);
                Sample=int16(Soft);
            }
        }
        else if(Detail==EContactDetail::Basil)
        {
            // The leaves brush first. Fold the short break into that same
            // mono clip so one harvest never creates a second emitter.
            constexpr int32 Snap=52,Offset=WorkshopSampleRate*21/1000;
            const int32 Frames=FMath::Min(Clip.Num()-Offset,Bank.First[Snap+1]-Bank.First[Snap]);
            for(int32 I=0;I<Frames;++I)
            {
                int16& Sample=Clip[I+Offset];
                const float Mixed=float(Sample)+.54f*Bank.PCM[Bank.First[Snap]+I];
                Sample=int16(FMath::Clamp(Mixed,-32767.f,32767.f));
            }
        }
        const FVector Position=Office->GetActorTransform().TransformPosition(Local);
        PlayWorkshopSamples(World,Clip,1,Speed,Gain,EWorkshopBus::Effects,&Position);
    }

    void PlayWorkshopAction(UWorld* World, int32 Start, float Gain, float Delay=0.f, float Rate=1.f, float Room=.82f)
    {
        if (!CanPlayWorkshopAudio(World)) return;
        // Rotate the three different takes for each interaction independently.
        // This also keeps repeated chip placements from playing the same take.
        static uint32 Next[TakeCount/TakesPerAction]{};
        const uint32 Serial = Next[Start/TakesPerAction]++;
        const int32 Index = Start + int32(Serial % TakesPerAction);
        FRandomStream Variation(static_cast<int32>(Serial * 997u + uint32(Index)));
        const float Pan = Variation.FRandRange(-.042f,.042f);
        const float Speed = Rate*Variation.FRandRange(.968f,1.037f);
        PlayWorkshopTake(World,Index,Pan,Room,Gain*Variation.FRandRange(.938f,1.075f),Speed,Delay);
    }
}

void Vectra::PrimeWorkshopAudio(UWorld* World)
{
    if (!CanPlayWorkshopAudio(World)) return;
    (void)GetWorkshopBank();
    (void)GetHardwareBank();
    (void)LabelPressTake(0);
    (void)PlantPour();
    (void)YardFootfall40(0);
    (void)GroundWater54(0);
    PrimeHouse54();
    for (int32 I=0;I<4;++I) (void)LeafGust(I);
}

void Vectra::FContactAudio::Track(UAudioComponent* Voice,FTimerHandle Timer,float DryGain,bool bMachine)
{
    Voices.RemoveAllSwap([](const FVoice& V){ return !V.Audio.IsValid(); });
    Voices.Add(FVoice{Voice,Timer,DryGain,bMachine});
}

void Vectra::FContactAudio::Pause(bool Paused,bool Muted)
{
    for(auto& V:Voices)
        if(auto* Voice=V.Audio.Get())
        {
            auto* World=Voice->GetWorld();
            if(!World) continue;
            auto& Timers=World->GetTimerManager();
            const float Level=V.DryGain*(V.bMachine ? MachineGain54(World) : FxGain(World));
            if(Muted || (!Paused && Level<=0.f))
            {
                Timers.ClearTimer(V.Cleanup);
                Voice->Stop();
                V.Audio.Reset();
            }
            else if(Timers.TimerExists(V.Cleanup))
            {
                if(Paused) Timers.PauseTimer(V.Cleanup);
                else
                {
                    // Settings can change Effects while the cursor is held.
                    // Start from the source gain even after multiple pauses.
                    Voice->SetVolumeMultiplier(Level);
                    Timers.UnPauseTimer(V.Cleanup);
                }
                Voice->SetPaused(Paused);
            }
        }
    if(Muted) Voices.Reset();
    else if(!Paused) Voices.RemoveAllSwap([](const FVoice& V){ return !V.Audio.IsValid(); });
}

void Vectra::PlayWaterPlant(UWorld* World,FContactAudio* Contacts,AActor* Office,FVector Local)
{
    if(!CanPlayWorkshopAudio(World) || FxGain(World)<=0.f) return;
    if(Office && (!IsValid(Office) || Office->GetWorld()!=World || Local.ContainsNaN())) return;
    FRandomStream Gesture(int32(FMath::Fmod(double(World->GetTimeSeconds()),7.)*173.));
    const FVector Soil=Office ? Office->GetActorTransform().TransformPosition(Local) : FVector::ZeroVector;
    static bool NextPour=false;
    const bool Alternate=NextPour;
    if(Office) NextPour=!NextPour;
    PlayWorkshopSamples(World,PlantPour(Office!=nullptr,Alternate),Office ? 1 : 2,1.f,Gesture.FRandRange(.94f,1.f),
                        EWorkshopBus::Effects,Office ? &Soil : nullptr,nullptr,nullptr,Contacts);
}

void Vectra::PlayPlanter(UWorld* World,AActor* Office,FVector Local,bool Picking)
{
    if(Picking) PlayPlacedTake(World,Office,Local,85,.93f,.80f,EContactDetail::Basil);
    else PlayPlacedTake(World,Office,Local,96,1.10f,.91f);
}

void Vectra::PlayDeskSettle(UWorld* World,AActor* Office,FVector Local)
{
    PlayPlacedTake(World,Office,Local,104,.76f,.94f);
}

void Vectra::UpdateBreakAudio(UWorld* World,bool bActive,bool bDrawing,float Breath)
{
    struct FBreath
    {
        TWeakObjectPtr<UAudioComponent> Voice;
        bool Drawing=false;
        bool Alternate=false;
        uint32 Pair=0;
    };
    static TMap<TWeakObjectPtr<UWorld>,FBreath> Voices;
    if (!bActive && Voices.IsEmpty()) return;
    const TWeakObjectPtr<UWorld> Key(World);
    FBreath* State=Voices.Find(Key);
    if (!bActive || !CanPlayWorkshopAudio(World) || FxGain(World)<=0.f)
    {
        if (State && State->Voice.IsValid()) State->Voice->FadeOut(.032f,0.f);
        if (State) Voices.Remove(Key);
        return;
    }
    if (!State)
    {
        if (!bDrawing) return;
        for (auto It=Voices.CreateIterator();It;++It)
            if (!It.Key().IsValid()) It.RemoveCurrent();
        State=&Voices.Add(Key,FBreath{});
    }
    if (State->Drawing==bDrawing) return;
    State->Drawing=bDrawing;
    if (State->Voice.IsValid()) State->Voice->FadeOut(.032f,0.f);
    State->Voice.Reset();

    // The hand animation fills in 1.4 s. A renewed draw partway through
    // a release only has the remaining capacity. Holding never loops it.
    const float Amount=FMath::Clamp(Breath,0.f,1.f);
    if(bDrawing)
    {
        static const TWorkshopTakes<3> Draws(TEXT("InhaleHD"));
        static uint32 NextPair=0;
        State->Pair=NextPair++;
        const auto* Draw=Draws[State->Pair];
        if(!Draw || Amount>=.96f) return;
        const int32 Frames=FMath::Min(Draw->Num(),FMath::RoundToInt((1.f-Amount)*1.4f*WorkshopSampleRate));
        if(Frames==Draw->Num()) State->Voice=PlayWorkshopSamples(World,*Draw,1,1.f,.052f);
        else
        {
            TArray<int16> Part;
            Part.Append(Draw->GetData(),Frames);
            const int32 Fade=FMath::Min(Frames/2,2400);
            for(int32 I=0;I<Fade;++I)
                Part[Frames-1-I]=int16(Part[Frames-1-I]*FMath::SmoothStep(0.f,float(Fade),float(I)));
            State->Voice=PlayWorkshopSamples(World,Part,1,1.f,.052f);
        }
        return;
    }
    if (Amount<.04f) return;
    FRandomStream Random(int32(FMath::Fmod(double(World->GetTimeSeconds()),7.)*4307.));
    const float Duration=.24f+1.08f*Amount;
    State->Alternate=!State->Alternate;
    TArray<float> Performance;
    const TCHAR* Name=State->Alternate ? TEXT("Exhale") : TEXT("Exhale2");
    static const TWorkshopTakes<3> Releases(TEXT("ExhaleHD"));
    const auto* Release=Releases[State->Pair];
    if(Release || CopyRecording(Name,Performance))
    {
        const int32 Count=FMath::Min(Release ? Release->Num() : Performance.Num(),int32(Duration*WorkshopSampleRate));
        TArray<int16> Take;
        Take.SetNumUninitialized(Count);
        for(int32 I=0;I<Count;++I)
        {
            const float T=float(I)/Count;
            const float Envelope=FMath::SmoothStep(0.f,.044f,T)*(1.f-FMath::SmoothStep(.74f,1.f,T));
            const float Sample=Release ? (*Release)[I]/32768.f : Performance[I];
            Take[I]=int16(Sample*Envelope*3610.f*(.56f+.44f*Amount));
        }
        State->Voice=PlayWorkshopSamples(World,Take,1,Random.FRandRange(.975f,1.022f));
        return;
    }
    const float Band=.129f*Random.FRandRange(.87f,1.09f);
    const float Peak=1900.f*(.47f+.53f*Amount);
    TArray<int16> Samples;
    Samples.SetNumUninitialized(int32(Duration*WorkshopSampleRate));
    float Air=0.f,Low=0.f,Flutter=0.f;
    for (int32 I=0;I<Samples.Num();++I)
    {
        const float U=float(I)/Samples.Num();
        const float Rise=FMath::SmoothStep(0.f,.086f,U);
        const float Fall=1.f-FMath::SmoothStep(.18f,1.f,U);
        const float Noise=2.f*Random.FRand()-1.f;
        Flutter+=.00054f*(Noise-Flutter);
        Air+=Band*(.7f+.3f*Fall)*(Noise-Air);
        Low+=.025f*(Air-Low);
        Samples[I]=int16((Air-Low)*Peak*Rise*Fall*FMath::Clamp(1.f+9.f*Flutter,.68f,1.32f));
    }
    State->Voice=PlayWorkshopSamples(World,Samples,1,1.f);
}

UAudioComponent* Vectra::PlayLeafWind(UWorld* World,float Strength,float Rain)
{
    if (!CanPlayWorkshopAudio(World) || !FMath::IsFinite(Strength) || Strength<=.01f) return nullptr;
    FRandomStream Gesture(int32(FMath::Fmod(double(World->GetTimeSeconds()),11.)*139.));
    static uint32 Gust=0;
    const int32 Variant=int32(Gust++&1u)+(Rain>.16f ? 2 : 0);
    return PlayWorkshopSamples(World,LeafGust(Variant),2,Gesture.FRandRange(.95f,1.05f),FMath::Min(Strength,1.f),EWorkshopBus::Environment);
}

void Vectra::PlayRatchet(UWorld* World,int32 Corner,float TurnSeconds,bool bReverse,FContactAudio* Contacts)
{
    if (!CanPlayWorkshopAudio(World)) return;
    // One-based physical corners 2 and 3 share the right edge of the board.
    const float Pan=Corner==2 || Corner==3 ? .18f : -.18f;
    const bool Fast=TurnSeconds>0.f && TurnSeconds<.14f;
    const bool Recorded=PlayHardware(World,EHardware::Driver,Fast ? .05f : .17f,.31f*TurnSeconds,Pan,Contacts,Fast);
    FRandomStream Noise(3707+Corner*41);
    // Four teeth slow into a damped stop. Leave room before the next
    // automatic screw at 210 ms, even with the short stereo reflections.
    constexpr float Starts[]={.002f,.017f,.035f,.058f,.086f};
    constexpr float Force[]={.76f,.87f,.68f,.53f,1.f};
    const int32 Count=int32(WorkshopSampleRate*(TurnSeconds>0.f ? TurnSeconds+.065f : .15f));
    float Body=0.f;
    TArray<int16> PCM;
    PCM.SetNumZeroed(Count);
    for (int32 K=0;K<5;++K)
    {
        const bool Seated=K==(bReverse ? 0 : 4);
        if (Recorded && !Seated) continue;
        const float Moment=TurnSeconds>0.f ? TurnSeconds*(.31f+.66f*(Starts[K]-.002f)/.084f) : Starts[K];
        const int32 At=int32((Moment+Noise.FRandRange(-.001f,.001f))*WorkshopSampleRate);
        const float Hz=(Seated ? (bReverse ? 441.f : 298.f) : 1314.f-51.f*K)+Corner*9.f;
        const float Amplitude=Force[K]*Noise.FRandRange(.91f,1.06f);
        const int32 N=FMath::Min(Count-At,int32(WorkshopSampleRate*(Fast?.019f:Seated?.062f:.027f)));
        float Phase=0.f;
        for (int32 J=0;J<N;++J)
        {
            const float Tail=1.f-float(J)/N;
            const float Strike=Noise.FRandRange(-1.f,1.f);
            Body+=.45f*(Strike-Body);
            Phase+=2.f*UE_PI*Hz*(1.f+.065f*Tail)/WorkshopSampleRate;
            const float Shell=.38f*FMath::Sin(Phase)+.18f*FMath::Sin(2.42f*Phase);
            const float Tooth=(Seated ? Body : Strike-Body)*Tail*Tail;
            const float Window=Tail*Tail*Tail*FMath::Min(1.f,J/14.f);
            PCM[At+J]=int16(float(PCM[At+J])+4940.f*Amplitude*Window*(Shell+Tooth));
        }
    }
    PlayWorkshopSamples(World,WorkshopStereo(PCM.GetData(),PCM.Num(),
        Pan,.17f,Recorded ? .33f : .76f,0.f),2,1.f,1.f,EWorkshopBus::Effects,nullptr,nullptr,nullptr,Contacts);
}

void Vectra::PlayStep(UWorld* World, EFooting Footing, bool bQuick, int32 StepIndex, float Rain01)
{
    if (!CanPlayWorkshopAudio(World)) return;
    const uint32 Step = static_cast<uint32>(StepIndex);
    // An odd stride visits all sixteen contacts before rotating the next set.
    // Even offsets preserve each shoe's side across room and set boundaries.
    const uint32 RawFloor = static_cast<uint32>(Footing);
    if (RawFloor > 4) return;
    const bool IsYard = Footing == EFooting::Yard;
    const bool IsPatio = Footing == EFooting::Patio;
    // Patio uses hard-surface foley. The yard uses this bank only as a fallback.
    const uint32 BankFloor = (IsYard || IsPatio) ? 2u : RawFloor;
    const int32 Variation = int32((Step*11u + 6u*(Step/TakesPerFloor) + 4u*BankFloor) % TakesPerFloor);
    FRandomStream Gesture(static_cast<int32>((Step ^ (Step >> 7)) * 2654435761u + RawFloor*179u));
    const float Pan = (Step & 1u ? 1.f : -1.f) * Gesture.FRandRange(.032f,.067f);
    const float Wet = (IsYard || IsPatio || Footing==EFooting::Concrete) ? FMath::Clamp(Rain01, 0.f, 1.f) : 0.f;
    const float Gain = (IsYard || IsPatio || Footing==EFooting::Concrete ? .49f : .62f) * (bQuick ? 1.16f : 1.f) * Gesture.FRandRange(.89f,1.06f);
    const float Pitch = (bQuick ? 1.07f : 1.f) * Gesture.FRandRange(.977f,1.025f);
    const float Room = IsYard ? .025f : IsPatio ? .06f : Footing == EFooting::Wood ? .32f : Footing == EFooting::Carpet ? .10f : .07f;
    const float Material=Footing==EFooting::Concrete ? 1.09f : Footing==EFooting::Carpet ? .92f : 1.f;
    auto Contact=[&](const int16* Samples,int32 Frames,float Level)
    {
        auto Stereo=WorkshopStereo(Samples,Frames,Pan,Room,Level,0.f);
        if(Footing==EFooting::Wood || Footing==EFooting::Carpet)
            Foley53::RollStep(Stereo.GetData(),Stereo.Num()/2,Footing==EFooting::Carpet,bQuick,Step);
        if(Wet>.025f)
        {
            const auto& Water=GroundWater54(Step);
            using EGround=Rain54::EGround;
            const auto Ground=IsYard ? EGround::Grass : IsPatio ? EGround::Paver : EGround::Concrete;
            Rain54::WetSole(Stereo.GetData(),Stereo.Num()/2,Water.GetData(),Water.Num(),
                            Ground,Step,Wet,Pan,Gain,bQuick);
        }
        return Stereo;
    };
    // Same order as EFooting. A missing master falls through to the
    // original rotation, with the same ground contact as the HD bank.
    static const TWorkshopTakes<8> Floors[]={
        TWorkshopTakes<8>(TEXT("WoodHD")),TWorkshopTakes<8>(TEXT("CarpetHD")),
        TWorkshopTakes<8>(TEXT("HardHD")),TWorkshopTakes<8>(TEXT("Paver")),TWorkshopTakes<8>(TEXT("Grass"))};
    if(const auto* Take=Floors[RawFloor][Rain54::ContactIndex(Step,RawFloor)])
    {
        auto Stereo=Contact(Take->GetData(),Take->Num(),Gain*Material);
        // A quiet sleeve moves on an occasional stride. Fold it into the
        // footstep so pitch, interruption and effects gain stay together.
        if(Step && Gesture.FRand()<(bQuick ? .48f : .29f))
        {
            static const TWorkshopTakes<3> Cloth(TEXT("ClothHD"));
            if(const auto* Rub=Cloth[Step])
            {
                const int32 Offset=Gesture.RandRange(720,2400);
                const int32 Frames=FMath::Min(Rub->Num(),WorkshopSampleRate/2);
                const int32 End=2*(Offset+Frames);
                if(End>Stereo.Num()) Stereo.AddZeroed(End-Stereo.Num());
                const float Weight=Gain*(bQuick ? .014f : .009f);
                for(int32 I=0;I<Frames;++I)
                {
                    const float X=(*Rub)[I]*Weight;
                    const int32 L=(Offset+I)*2;
                    Stereo[L]=int16(FMath::Clamp(Stereo[L]+X,-32767.f,32767.f));
                    Stereo[L+1]=int16(FMath::Clamp(Stereo[L+1]+X,-32767.f,32767.f));
                }
            }
        }
        PlayWorkshopSamples(World,Stereo,2,Pitch);
        return;
    }
    if (IsYard)
    {
        const auto& Samples=YardFootfall40(Step);
        if(!Samples.IsEmpty())
        {
            const auto Stereo=Contact(Samples.GetData(),Samples.Num(),Gain);
            PlayWorkshopSamples(World,Stereo,2,Pitch*.88f);
            return;
        }
    }
    const float Surface = IsYard ? .43f : IsPatio ? .50f : Material;
    const auto& Bank=GetWorkshopBank();
    if(Bank.PCM.IsEmpty()) return;
    const int32 Take=int32(BankFloor)*TakesPerFloor+Variation;
    const int32 First=Bank.First[Take];
    const auto Stereo=Contact(Bank.PCM.GetData()+First,Bank.First[Take+1]-First,Gain*Surface);
    PlayWorkshopSamples(World,Stereo,2,Pitch*(IsYard ? .78f : IsPatio ? .86f : 1.f));
}

void Vectra::PlayAssembly(UWorld* World, int32 Stage, bool bUndo, float SeatDelay,const FVector* WorldPoint)
{
    if (Stage < 1 || Stage > 5) return;
    const int32 Start = AssemblyStart + ((Stage-1) + (bUndo ? 5 : 0))*TakesPerAction;
    // Give the loose modules a dry tick, the fin stack a lower, heavier
    // contact and the wiring latch a distinct close-up snap.
    struct FContact { float Level,Speed,Room; };
    constexpr FContact Contacts[]={
        {.90f,.99f,.54f},{.72f,1.08f,.28f},{.94f,.915f,.71f},{.87f,.962f,.49f},{.84f,1.045f,.36f}
    };
    const auto& Contact=Contacts[Stage-1];
    if(Stage==5 && WorldPoint)
    {
        if(!CanPlayWorkshopAudio(World) || WorldPoint->ContainsNaN() || FxGain(World)<=0.f) return;
        // A single delayed mono latch at the actual connector. Unplugging
        // and installs without the private hardware pack use the Foley bank.
        const bool Recorded=!bUndo && !GetHardwareBank().PCM.IsEmpty();
        const auto& Bank=Recorded ? GetHardwareBank() : GetWorkshopBank();
        if(Bank.PCM.IsEmpty()) return;
        static uint32 NextLatch[2]{};
        const int32 Base=Recorded ? int32(EHardware::Harness)*TakesPerAction : Start;
        const int32 Take=Base+int32(NextLatch[int32(bUndo)]++%TakesPerAction);
        const float Rate=Recorded ? 1.f : Contact.Speed;
        TArray<int16> Mono;
        if(!bUndo) Mono.AddZeroed(FMath::RoundToInt(FMath::Clamp(SeatDelay,0.f,.25f)*Rate*WorkshopSampleRate));
        Mono.Append(Bank.PCM.GetData()+Bank.First[Take],Bank.First[Take+1]-Bank.First[Take]);
        PlayWorkshopSamples(World,Mono,1,Rate,Recorded ? 1.f : Contact.Level*(bUndo?.84f:1.f),
                            EWorkshopBus::Effects,WorldPoint);
        return;
    }
    if (!bUndo && PlayHardware(World,EHardware(Stage-1),Contact.Room,SeatDelay)) return;
    if (bUndo && Stage==3 && PlayHardware(World,EHardware::LiftCooler,.43f)) return;
    if (bUndo && Stage==4 && PlayHardware(World,EHardware::LiftFan,.32f)) return;
    PlayWorkshopAction(World,Start,Contact.Level*(bUndo?.84f:1.f),bUndo?0.f:SeatDelay,Contact.Speed,Contact.Room);
}

void Vectra::PlayThermalPrep(UWorld* World,bool bPaste,int32 Pads,bool bReduced)
{
    if (!CanPlayWorkshopAudio(World) || FxGain(World)<=0.f) return;
    // Manual gestures pass one contact. Assisted jobs pass the number of
    // populated packages (2 to 8). Keep that distinction in reduced motion.
    const bool Manual=Pads==1;
    static uint32 Landing=0;
    const uint32 Serial=Manual && !bPaste ? Landing++ : 0u;
    // The recording is the hand picking up a syringe or peeling a liner.
    // For manual paste dabs, synthesize a soft, subtle viscous paste-dispensing / gentle applicator sound
    // rather than triggering a harsh burst on every dab.
    const bool Recorded = (!bPaste || !Manual) && PlayHardware(World,bPaste ? EHardware::Paste : EHardware::Pads,.25f);
    const int32 Count=bReduced ? 1 : FMath::Clamp(Pads,1,8);
    TArray<int16> PCM;
    PCM.SetNumZeroed(Manual ? WorkshopSampleRate/4 : WorkshopSampleRate);
    FRandomStream Hand(11735+Count+int32(Serial%127u)*71);
    const auto Contact=[&](float At,float Length,float Level,float Filter)
    {
        const int32 Start=int32(WorkshopSampleRate*At);
        const int32 N=FMath::Min(int32(Length*WorkshopSampleRate),PCM.Num()-Start);
        float Skin=0.f,Low=0.f;
        for (int32 I=0;I<N;++I)
        {
            const float U=float(I)/N;
            Skin+=Filter*(Hand.FRandRange(-1.f,1.f)-Skin);
            Low+=.019f*(Skin-Low);
            const float Envelope=FMath::Min(1.f,I/44.f)*(1.f-U)*(1.f-U);
            PCM[Start+I]+=int16((Skin-Low)*Envelope*Level);
        }
    };
    if (!Recorded && !bReduced && !bPaste) Contact(.003f,.15f,2780.f,.38f);
    if (bPaste)
    {
        // Soft, subtle viscous thermal paste dispensing & gentle foam-applicator glide:
        // 3-pole low-pass filtered warm micro-texture + soft sub-200 Hz viscous bead tone.
        const float StartAt = (bReduced || Manual) ? .004f : .14f;
        const float Dur = bReduced ? .11f : Manual ? .145f : .52f;
        const int32 Start = int32(WorkshopSampleRate * StartAt);
        const int32 N = FMath::Min(int32(Dur * WorkshopSampleRate), PCM.Num() - Start);
        float Lp1 = 0.f, Lp2 = 0.f, Lp3 = 0.f;
        float Phase = 0.f;
        const float BaseHz = Hand.FRandRange(148.f, 178.f);
        for (int32 I = 0; I < N; ++I)
        {
            const float U = float(I) / float(FMath::Max(1, N));
            const float Attack = FMath::SmoothStep(0.f, 0.18f, U);
            const float Release = 1.f - FMath::SmoothStep(0.32f, 1.f, U);
            const float Env = Attack * Release;
            const float Raw = Hand.FRandRange(-1.f, 1.f);
            // Smooth 3-pole low-pass (~380 Hz) for creamy viscous glide without any static hiss
            Lp1 += 0.055f * (Raw - Lp1);
            Lp2 += 0.048f * (Lp1 - Lp2);
            Lp3 += 0.042f * (Lp2 - Lp3);
            const float Freq = BaseHz * (1.f - 0.24f * U);
            Phase += 2.f * PI * Freq / float(WorkshopSampleRate);
            const float BeadTone = FMath::Sin(Phase) * 0.28f;
            const float Sample = (Lp3 * 2.4f + BeadTone) * Env * 1450.f;
            PCM[Start + I] = int16(FMath::Clamp(int32(PCM[Start + I]) + FMath::RoundToInt(Sample), -32767, 32767));
        }
    }
    else
    {
        TArray<float> Taps[2];
        CopyRecording(TEXT("Pad"),Taps[0]);
        CopyRecording(TEXT("Pad2"),Taps[1]);
        for (int32 I=0;I<Count;++I)
        {
            const float Time=bReduced ? .003f : Manual ? .19f : .37f+.048f*I;
            const auto& Tap=Taps[(uint32(I)+Serial)&1u];
            if (Tap.IsEmpty())
            {
                Contact(Time,.044f,Hand.FRandRange(4980.f,5980.f),.17f);
                continue;
            }
            // Align the measured contact peak with the animated landing.
            int32 Peak=0;
            for(int32 J=1;J<Tap.Num();++J)
                if(FMath::Abs(Tap[J])>FMath::Abs(Tap[Peak])) Peak=J;
            const int32 Start=FMath::Max(0,FMath::RoundToInt(Time*WorkshopSampleRate)-Peak);
            const float Level=Hand.FRandRange(4850.f,5580.f);
            for(int32 J=0;J<Tap.Num() && J<Peak+1430 && J+Start<PCM.Num();++J)
            {
                const float Fade=1.f-FMath::SmoothStep(670.f,1410.f,float(J-Peak));
                PCM[Start+J]=int16(Tap[J]*Level*Fade);
            }
        }
    }
    PlayWorkshopSamples(World,PCM,1,1.f);
}

void Vectra::PlayPlasticPeel(UWorld* World)
{
    if (!CanPlayWorkshopAudio(World) || FxGain(World)<=0.f) return;
    // Crisp 0.40s protective plastic-film peel sound: initial corner lift + static-cling sheet zip + clean release.
    const int32 Frames = int32(WorkshopSampleRate * 0.42f);
    TArray<int16> PCM;
    PCM.SetNumZeroed(Frames);
    static uint32 PeelSeed = 0u;
    FRandomStream Rng(49211 + int32((PeelSeed++) % 97u) * 53);
    float Prev = 0.f, Bp = 0.f, Lp = 0.f;
    float RipPhase = 0.f;
    for (int32 I = 0; I < Frames; ++I)
    {
        const float T = float(I) / float(WorkshopSampleRate);
        const float U = FMath::Clamp(T / 0.40f, 0.f, 1.f);
        // Smooth peel envelope peaking through the diagonal pull and ending with a crisp release snap at 0.36s
        const float BodyEnv = FMath::SmoothStep(0.f, 0.06f, U) * (1.f - FMath::SmoothStep(0.78f, 1.f, U));
        const float ZipMod = 0.65f + 0.35f * FMath::Sin(RipPhase);
        RipPhase += 2.f * PI * (48.f + 95.f * U) / float(WorkshopSampleRate);
        const float White = Rng.FRandRange(-1.f, 1.f);
        // Crisp band-passed plastic film sheen (high-pass minus gentle roll-off)
        const float Hp = White - Prev * 0.86f;
        Prev = White;
        Bp += (0.28f + 0.22f * U) * (Hp - Bp);
        Lp += 0.14f * (Bp - Lp);
        const float Crinkle = (Bp - Lp) * BodyEnv * ZipMod;
        // Subtle final release flick at the corner edge (~0.35s)
        const float FlickT = T - 0.345f;
        const float Flick = (FlickT > 0.f && FlickT < 0.045f)
            ? FMath::Sin(FlickT * 2.f * PI * 1850.f) * FMath::Exp(-FlickT * 95.f) * 0.42f : 0.f;
        const float Sample = (Crinkle * 3400.f + Flick * 2600.f);
        PCM[I] = int16(FMath::Clamp(FMath::RoundToInt(Sample), -32767, 32767));
    }
    PlayWorkshopSamples(World, PCM, 1, 0.92f);
}

void Vectra::PlayUnpack(UWorld* World, int32 Item, bool bStowing)
{
    if (Item < -1 || Item > 4) return;
    if (Item==-1 && PlayHardware(World,EHardware::OpenCarton,.52f)) return;
    if (Item==2 && !bStowing && PlayHardware(World,EHardware::TakeTray,.36f)) return;
    if (Item == -1) { PlayWorkshopAction(World, CartonStart, .83f); return; }
    PlayWorkshopAction(World, UnpackStart + (Item + (bStowing ? 5 : 0))*TakesPerAction, .91f);
}

void Vectra::PlayInstall(UWorld* World,AActor* Office,FVector Local,bool Printer)
{
    // A short latch for the printer, a heavier, lower metal contact for the bench.
    const int32 Take=Printer ? AssemblyStart : AssemblyStart+2*TakesPerAction+2;
    PlayPlacedTake(World,Office,Local,Take,Printer ? 1.05f : .84f,Printer ? .75f : .90f);
}

void Vectra::PlayWorktop(UWorld* World,AActor* Office,FVector Local,int32 Item,bool Moved)
{
    if(Item<EquipComputer || Item>EquipHeatGun) return;
    // VXF1 Foley.pcm indices in equipment order. A smaller adjustment gets
    // another performance of the same contact, a little quicker and quieter.
    struct FContact { int32 First,Move; float Speed,Gain; };
    static constexpr FContact Contacts[]={
        { 54, 55,.96f,.84f}, // Tower feet
        { 95, 94,.94f,.98f}, // ESD mat
        { 57, 59,.80f,.60f}, // Driver bits settling together
        { 99,100,1.17f,1.f}, // Paste tube
        { 50, 49,.79f,.66f}, // Iron stand
        {103,102,.89f,.94f}  // Heat gun casing
    };
    static_assert(UE_ARRAY_COUNT(Contacts)==EquipHeatGun-EquipComputer+1);
    const auto& Cue=Contacts[Item-EquipComputer];
    PlayPlacedTake(World,Office,Local,Moved ? Cue.Move : Cue.First,Cue.Speed*(Moved ? 1.04f : 1.f),
                   Cue.Gain*(Moved ? .55f : 1.f),Item==EquipMat ? EContactDetail::Mat : EContactDetail::Dry);
}

void Vectra::PlayPack(UWorld* World)
{
    if (PlayHardware(World,EHardware::Pack,.53f)) return;
    if (CanPlayWorkshopAudio(World)) PlayWorkshopTake(World, PackTake, 0.f, .53f, 1.f, 1.f);
}

UAudioComponent* Vectra::PlayPrint(UWorld* World,const FVector* WorldPoint,FTimerHandle* Cleanup)
{
    if (!CanPlayWorkshopAudio(World) || FxGain(World)<=0.f) return nullptr;
    const int32 Target=FMath::RoundToInt(LabelFeedSeconds*WorkshopSampleRate);
    const auto PlayFeed=[&](const TArray<int16>& Samples)
    {
        if(WorldPoint) return PlayWorkshopSamples(World,Samples,1,1.f,1.f,EWorkshopBus::Effects,WorldPoint,nullptr,Cleanup);
        return PlayWorkshopSamples(World,WorkshopStereo(Samples.GetData(),Samples.Num(),0.f,.61f,1.f,0.f),2,1.f);
    };
    static const TWorkshopTakes<3> Feeds(TEXT("PrintHD"));
    static uint32 NextFeed=0;
    const auto* Recorded=Feeds[NextFeed++];
    if(Recorded && Recorded->Num()==Target) return PlayFeed(*Recorded);

    const auto& Bank=GetWorkshopBank();
    if (Bank.PCM.IsEmpty()) return nullptr;
    const int32 First=Bank.First[PrintTake];
    const int32 Frames=Bank.First[PrintTake+1]-First;
    // The original 820 ms take has a steady motor from 100 to 300 ms.
    // Extend only those rollers, keeping the pickup and final click at pitch.
    constexpr int32 Start=WorkshopSampleRate*120/1000;
    constexpr int32 Fade=WorkshopSampleRate*20/1000;
    const int32 Span=(Target-Frames)/3;
    if (Span<=Fade || Start+Span>Frames || Start+Span>WorkshopSampleRate*300/1000)
    {
        if(WorldPoint)
        {
            TArray<int16> Original;
            Original.Append(Bank.PCM.GetData()+First,Frames);
            return PlayWorkshopSamples(World,Original,1,1.f,1.f,EWorkshopBus::Effects,WorldPoint,nullptr,Cleanup);
        }
        PlayWorkshopTake(World,PrintTake,0.f,.61f,1.f,1.f);
        return nullptr;
    }
    const int16* Take=Bank.PCM.GetData()+First;
    TArray<int16> Feed;
    Feed.Reserve(Target);
    Feed.Append(Take,Start);
    for (int32 Pass=0;Pass<3;++Pass)
    {
        Feed.Append(Take+Start,Span-Fade);
        for (int32 I=0;I<Fade;++I)
        {
            const float Mix=FMath::SmoothStep(0.f,float(Fade-1),float(I));
            Feed.Add(int16(FMath::Lerp(float(Take[Start+Span-Fade+I]),float(Take[Start-Fade+I]),Mix)));
        }
    }
    Feed.Append(Take+Start,Frames-Start);
    return PlayFeed(Feed);
}

UAudioComponent* Vectra::PlayLabelPress(UWorld* World,const FVector& WorldPoint,FContactAudio* Contacts)
{
    if(!CanPlayWorkshopAudio(World) || WorldPoint.ContainsNaN() || FxGain(World)<=0.f) return nullptr;
    static uint32 NextPress=0;
    const uint32 Index=NextPress++;
    // Use one mono emitter on the carton. Vary the stroke even on the classic bank.
    constexpr float Speeds[]={1.f,.983f,1.018f,1.006f};
    return PlayWorkshopSamples(World,LabelPressTake(Index),1,Speeds[Index%UE_ARRAY_COUNT(Speeds)],
                               1.2f,EWorkshopBus::Effects,&WorldPoint,nullptr,nullptr,Contacts);
}

void Vectra::PlaySeal(UWorld* World)
{
    if (!CanPlayWorkshopAudio(World) || FxGain(World)<=0.f) return;
    static const TWorkshopTakes<2> Seals(TEXT("SealHD"));
    static uint32 NextSeal=0;
    if(const auto* Take=Seals[NextSeal++])
        PlayWorkshopSamples(World,WorkshopStereo(Take->GetData(),Take->Num(),0.f,.46f,1.f,0.f),2,1.f);
    else PlayWorkshopTake(World,SealTake,0.f,.46f,1.f,1.f);
}

void Vectra::PlayGate(UWorld* World,USceneComponent* Gate,bool bOpening,float TravelSeconds)
{
    if (!CanPlayWorkshopAudio(World) || !IsValid(Gate) || !FMath::IsFinite(TravelSeconds)) return;
    // Reverse immediately, without leaving a previous closing latch scheduled.
    static TMap<TWeakObjectPtr<USceneComponent>,TWeakObjectPtr<UAudioComponent>> Moving;
    for (auto It=Moving.CreateIterator();It;++It)
        if (!It.Key().IsValid() || !It.Value().IsValid()) It.RemoveCurrent();
    const TWeakObjectPtr<USceneComponent> Key(Gate);
    if (auto* Previous=Moving.Find(Key)) Previous->Get()->FadeOut(.022f,0.f);
    Moving.Remove(Key);
    if (FxGain(World)<=0.f) return;

    const float Travel=FMath::Clamp(TravelSeconds,0.f,.54f);
    const int32 Count=FMath::CeilToInt((Travel+.12f)*WorkshopSampleRate);
    TArray<float> Mix;
    Mix.SetNumZeroed(Count);
    FRandomStream Hand(int32(FMath::Fmod(World->GetTimeSeconds(),13.)*1603.));
    const auto Add=[&](const TCHAR* Name,float Skip,float At,float Length,float Speed,float Level)
    {
        TArray<float> Recording;
        if (Length<=0.f || !CopyRecording(Name,Recording)) return;
        const int32 First=FMath::RoundToInt(At*WorkshopSampleRate);
        const int32 N=FMath::Min(Count-First,FMath::RoundToInt(Length*WorkshopSampleRate));
        float T=Skip*WorkshopSampleRate;
        float Low=0.f;
        for (int32 I=0;I<N;++I,T+=Speed)
        {
            const int32 J=int32(T);
            if (J+1>=Recording.Num()) break;
            Low+=.47f*(FMath::Lerp(Recording[J],Recording[J+1],T-J)-Low);
            const float Fade=FMath::Min(1.f,FMath::Min(I/160.f,(N-1-I)/620.f));
            Mix[First+I]+=Level*Low*Fade;
        }
    };
    if (Travel>.04f)
    {
        // The gate rides a rail. A short metal release, rolling timber and
        // a separate stop keep it distinct from the apartment's glass door.
        if(StudioMaster(TEXT("GateLift")))
            Add(TEXT("GateLift"),0.f,0.f,FMath::Min(.191f,Travel),1.f,.16f);
        else Add(TEXT("Window"),.232f,0.f,.058f,1.08f,.105f);
        if(StudioMaster(TEXT("GateRail")))
            Add(TEXT("GateRail"),bOpening ? 0.f : .16f,.012f,Travel-.012f,Hand.FRandRange(.95f,1.04f),.17f);
        else Add(bOpening ? TEXT("Slide") : TEXT("SlideClose"),bOpening ? .113f : .051f,
                 .012f,Travel-.012f,Hand.FRandRange(.72f,.80f),.134f);
    }
    // With reduced motion only the stop is heard.
    const TCHAR* StopName=bOpening ? TEXT("GateStop0") : TEXT("GateStop1");
    const bool RecordedStop=StudioMaster(StopName)!=nullptr;
    if(RecordedStop) Add(StopName,0.f,Travel,.116f,1.f,.22f);
    else Add(TEXT("Latch"),bOpening ? .069f : .355f,Travel,.114f,bOpening ? .89f : 1.04f,.192f);
    TArray<int16> Samples;
    Samples.SetNumUninitialized(Count);
    for (int32 I=0;I<Count;++I)
    {
        const float T=float(I)/WorkshopSampleRate-Travel;
        if (!RecordedStop && T>=0.f && T<.075f)
        {
            const float U=T/.075f;
            Mix[I]+=.044f*FMath::Sin((bOpening ? 1540.f : 2070.f)*T)*(1.f-U)*(1.f-U);
        }
        Samples[I]=int16(32767.f*FMath::Clamp(Mix[I],-.22f,.22f));
    }
    const FVector At=Gate->GetComponentTransform().TransformPosition(FVector(0.,41.,108.));
    if (auto* Voice=PlayWorkshopSamples(World,Samples,1,1.f,1.f,EWorkshopBus::Effects,&At,Gate))
        Moving.Add(Key,TWeakObjectPtr<UAudioComponent>(Voice));
}

namespace
{
    struct FDuckState { double StartedAt = -10.; float Hold = .9f; };
    TMap<TWeakObjectPtr<UWorld>, FDuckState>& NoticeDucks()
    {
        static TMap<TWeakObjectPtr<UWorld>, FDuckState> Map;
        return Map;
    }
}

void Vectra::TriggerNoticeDuck(UWorld* World, float HoldSeconds)
{
    if (!IsValid(World)) return;
    auto& Map = NoticeDucks();
    for (auto It = Map.CreateIterator(); It; ++It)
        if (!It.Key().IsValid()) It.RemoveCurrent();
    Map.Add(World, FDuckState{World->GetRealTimeSeconds(), FMath::Max(0.f, HoldSeconds)});
}

float Vectra::NoticeDuck(UWorld* World, bool bRadio)
{
    if (!IsValid(World)) return 1.f;
    const FDuckState* State = NoticeDucks().Find(World);
    if (!State) return 1.f;
    const double Age = World->GetRealTimeSeconds() - State->StartedAt;
    constexpr double Attack = 0.12, Release = 0.60;
    const double HoldEnd = Attack + State->Hold;
    const double End = HoldEnd + Release;
    if (Age < 0. || Age >= End) return 1.f;
    const float Depth = bRadio ? 0.60f : 0.37f; // -8 dB on radio, -4 dB on ambience/fan/rain
    float Weight = 1.f;
    if (Age < Attack) Weight = float(Age / Attack);
    else if (Age > HoldEnd) Weight = float(1. - (Age - HoldEnd) / Release);
    Weight = Weight * Weight * (3.f - 2.f * Weight);
    return 1.f - Depth * Weight;
}

void Vectra::PlayScanner48(UWorld* World,const FVector& At)
{
    if(!CanPlayWorkshopAudio(World)) return;
    static const TArray<int16> Confirm=[](){
        TArray<int16> Data;
        Data.SetNumUninitialized(WorkshopSampleRate*115/1000);
        for(int I=0;I<Data.Num();++I)
        {
            const float T=float(I)/WorkshopSampleRate;
            const float Env=FMath::Min(1.f,T*285.f)*FMath::Exp(-23.f*T)*FMath::Min(1.f,(.115f-T)*90.f);
            Data[I]=int16(2680.f*Env*FMath::Sin(2.f*UE_PI*(1690.f+490.f*T)*T));
        }
        return Data;
    }();
    PlayWorkshopSamples(World,Confirm,1,1.f,1.f,EWorkshopBus::Notice,&At);
}

void Vectra::PlayPatioSlider(UWorld* World,FVector Point,bool Opening)
{
    if(!CanPlayWorkshopAudio(World)) return;
    // One moving pane. Retire the old recording before its final latch.
    static TMap<TWeakObjectPtr<UWorld>,TWeakObjectPtr<UAudioComponent>> Active;
    for(auto It=Active.CreateIterator();It;++It)
        if(!It.Key().IsValid() || !It.Value().IsValid()) It.RemoveCurrent();
    if(auto* Prior=Active.FindRef(World).Get()) Prior->FadeOut(.024f,0.f);
    static uint32 NextOpen=0,NextShut=0;
    const TCHAR* Take=Opening
        ? (NextOpen++%2 ? TEXT("PatioOpen1") : TEXT("PatioOpen0"))
        : (NextShut++%2 ? TEXT("PatioShut1") : TEXT("PatioShut0"));
    if(!StudioMaster(Take)) Take=Opening ? TEXT("Slide") : TEXT("SlideClose");
    Active.Add(World,PlayFixture(World,Take,Point,.31f));
}

void Vectra::PlayDelivery(UWorld* World,AActor* Office)
{
    if(!CanPlayWorkshopAudio(World) || NoticeGain(World)<=0.f) return;
    // Gear, groceries and pizza can arrive on separate ticks of the same visit.
    // Coalesce the chime alone, leaving each delivery and receipt independent.
    static TMap<TWeakObjectPtr<UWorld>,double> LastRing;
    for(auto It=LastRing.CreateIterator();It;++It)
        if(!It.Key().IsValid()) It.RemoveCurrent();
    const double Now=World->GetTimeSeconds();
    if(const double* Previous=LastRing.Find(World); Previous && Now>=*Previous && Now-*Previous<.9) return;
    LastRing.Add(World,Now);
    TriggerNoticeDuck(World, 0.9f);
    const FVector Bell=IsValid(Office) ? Office->GetActorLocation()+FVector(-220.,-210.,168.) : FVector::ZeroVector;
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("VectraListen49")))
        UE_LOG(LogTemp,Display,TEXT("LISTEN49 chime %.2f"),Now);
#endif

    static int32 BellIdx=0;
    const TCHAR* BellName=(BellIdx++ & 1) ? TEXT("Doorbell1") : TEXT("Doorbell0");
    TArray<float> RawBell;
    if (CopyRecording(BellName, RawBell) && RawBell.Num() > 64)
    {
        TArray<int16> BellPcm;
        BellPcm.SetNumUninitialized(RawBell.Num());
        for (int32 I=0; I<RawBell.Num(); ++I)
            BellPcm[I]=int16(FMath::Clamp(RawBell[I]*.070f,-0.92f,0.92f)*32767.f);
        if (IsValid(Office))
        {
            PlayWorkshopSamples(World,BellPcm,1,1.f,1.f,EWorkshopBus::Notice,&Bell);
            return;
        }
        const auto Stereo=WorkshopStereo(BellPcm.GetData(),BellPcm.Num(),.055f,1.2f,1.f,0.f);
        PlayWorkshopSamples(World,Stereo,2,1.f,1.f,EWorkshopBus::Notice);
        return;
    }

    // Fallback: warm mechanical apartment chime.
    // a wooden hall enclosure with soft striker attack and gentle room decay.
    static const TArray<int16> Hall=[](){
        FRandomStream Hammer(2516);
        const auto Strike=[&](float Age,float Hz)
        {
            if (Age<=0.f) return 0.f;
            const float Phase=2.f*UE_PI*Hz*Age;
            const float Envelope=FMath::Min(1.f,Age*260.f)*FMath::Exp(-5.2f*Age);
            const float Warm2=.22f*FMath::Sin(2.002f*Phase)*FMath::Exp(-8.4f*Age);
            const float Brass3=.13f*FMath::Sin(2.756f*Phase)*FMath::Exp(-14.5f*Age);
            const float Body=.08f*FMath::Sin(0.5f*Phase)*FMath::Exp(-6.8f*Age);
            const float Clack=Age<.020f ? Hammer.FRandRange(-.12f,.12f)*(1.f-Age/.020f) : 0.f;
            return Envelope*(.76f*FMath::Sin(Phase)+.14f*FMath::Sin(1.003f*Phase)+Warm2+Brass3+Body)+Clack;
        };
        constexpr int32 Count=WorkshopSampleRate*1180/1000;
        TArray<int16> Mono;
        Mono.SetNumUninitialized(Count);
        for (int32 I=0;I<Count;++I)
        {
            const float T=float(I)/WorkshopSampleRate;
            const float First=Strike(T,659.26f);
            const float Chime=First+.94f*Strike(T-.315f,523.25f);
            const float Fade=FMath::Min(1.f,float(Count-1-I)/(WorkshopSampleRate*.06f));
            Mono[I]=int16(3100.f*FMath::Clamp(Chime,-1.15f,1.15f)*Fade);
        }
        return Mono;
    }();
    if (IsValid(Office))
    {
        PlayWorkshopSamples(World,Hall,1,1.f,1.f,EWorkshopBus::Notice,&Bell);
        return;
    }
    static const auto Stereo=WorkshopStereo(Hall.GetData(),Hall.Num(),.055f,1.25f,1.f,0.f);
    PlayWorkshopSamples(World,Stereo,2,1.f,1.f,EWorkshopBus::Notice);
}
