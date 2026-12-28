#include "WorkshopRadioAudio.h"

#include "WorkshopRadioDSP.h"
#include "WorkshopRadioProp.h"
#include "LocalNews.h"
#include "NewsVoices54.h"
#include "StudioRecordings.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include <atomic>

struct FWorkshopSynth
{
    Vectra::Radio::FReceiver Music;
    std::atomic<int32> Station{0}, DJ{-1}, Day{1};
    std::atomic<bool> Dialogue{false};
    std::atomic<float> Gain{0.f};
    std::atomic<bool> Intro{false};
    std::atomic<float> Pan{0.f},LowPassHz{0.f};
    std::atomic<int32> Bulletin{0}; // slot and two weather bits in one coherent read

    Vectra::Radio::FNewsChime News;
    const TArray<int16>* Reports[128]{};
    // Game-thread writes precede Schedule's release store. Never replace a
    // published buffer or touch shared-reference counts from the mixer.
    TArray<int16> OnDemand[Vectra::Newsroom54::End-Vectra::Newsroom54::First];
    uint64 Interrupted=0;
    void LoadStory(int32 Id)
    {
        using namespace Vectra::Newsroom54;
        if(!IsCast(Id) || Reports[Id] || !Installed(Id)) return;
        const auto Take=Vectra::Cast54::Samples(Key(Id));
        if(!Take) return;
        auto& PCM=OnDemand[Id-Vectra::Newsroom54::First];
        PCM=*Take;
        if(Id==Interview)
        {
            const auto Sam=Vectra::Cast54::Samples(TEXT("AirSam"));
            if(!Sam) { PCM.Reset(); return; }
            PCM.AddZeroed(Pause);
            PCM.Append(*Sam);
        }
        Reports[Id]=&PCM;
    }
    std::atomic<uint64> Schedule{0};
    std::atomic<float> Speech{0.f},Steering{0.f},Cutoff{16000.f};
    Vectra::Radio::FNewsVoice Anchor;
    TConstArrayView<int16> Theme;
    int32 ThemeIndex=0;
    float ThemeVolume=0.f,ThemePan=0.f,ThemeLow=0.f;

    FWorkshopSynth()
    {
        if(!FParse::Param(FCommandLine::Get(),TEXT("ClassicRadio")))
        {
            for(int32 I=1;I<=3;++I)
            {
                const auto Data=Vectra::StudioProgram(*FString::Printf(TEXT("Song%d"),I));
                if(!Data.IsEmpty()) Music.Attach(I,Data.GetData(),Data.Num()/2);
                for(int32 Part=1;!Data.IsEmpty() && Part<64;++Part)
                {
                    const auto Next=Vectra::StudioProgram(*FString::Printf(TEXT("Song%dP%02d"),I,Part));
                    if(Next.IsEmpty()) break;
                    Music.Append(I,Next.GetData(),Next.Num()/2);
                }
                for(int32 J=0;J<5;++J)
                    if(const auto* Spot=Vectra::StudioMaster(*FString::Printf(TEXT("DayDJ%d"),(I-1)*5+J)))
                        Music.AttachBreak(I,J,Spot->GetData(),Spot->Num());
                for(int32 J=0;J<3;++J)
                    if(const auto* Id=Vectra::StudioMaster(*FString::Printf(TEXT("Host%d"),(I-1)*3+J)))
                        Music.AttachHost(I,J,Id->GetData(),Id->Num());
            }
        }
        Theme=Vectra::StudioProgram(TEXT("Song4"));
        for(int32 I=1;I<Vectra::Newsroom54::First;++I)
            Reports[I]=Vectra::StudioMaster(*FString::Printf(TEXT("Report%d"),I));
    }

    // Keep the broadcast audible between stories. Share one source
    // between TV and radio, and leave the music presets to play alone.
    void PlayTheme(float* Output,int32 Frames,float Level,float Side,float Hz)
    {
        if(Theme.IsEmpty() || (ThemeVolume==0.f && Level==0.f)) return;
        const float Pole=1.f-FMath::Exp(-2.f*UE_PI*Hz/Vectra::Radio::SampleRate);
        for(int32 I=0;I<Frames;++I)
        {
            ThemeVolume+=(Level-ThemeVolume)*(Level>ThemeVolume ? .00042f : .003f);
            if(Level==0.f && ThemeVolume<.00001f)
            {
                ThemeVolume=ThemeLow=0.f;
                return;
            }
            ThemePan+=.001f*(Side-ThemePan);
            const float Pair=(Theme[ThemeIndex]+Theme[ThemeIndex+1])*(.016f/32768.f);
            ThemeIndex+=2;
            if(ThemeIndex>=Theme.Num()) ThemeIndex=0;
            ThemeLow+=Pole*(Pair-ThemeLow);
            Output[2*I]+=ThemeLow*ThemeVolume*FMath::Sqrt(1.f-ThemePan);
            Output[2*I+1]+=ThemeLow*ThemeVolume*FMath::Sqrt(1.f+ThemePan);
        }
    }

    void Announce(float* Output,int32 Frames,bool FreeForTheme)
    {
        // One atomic snapshot pairs story, slot and seek position. Don't
        // replay missed stories after a time skip or pile up delayed cues.
        const uint64 Packet=Schedule.load(std::memory_order_acquire);
        const uint64 Key=Packet>>20;
        const int32 Seek=int32(Packet&0xfffffu);
        const int32 Clip=int32(Key&127u);
        const auto* Take=Reports[Clip];
        const float Level=Speech.load(std::memory_order_relaxed);
        const float Side=Steering.load(std::memory_order_relaxed);
        const float Hz=Cutoff.load(std::memory_order_relaxed);
        PlayTheme(Output,Frames,FreeForTheme && (Clip<54 || (Clip>=75 && Clip<=90) || Vectra::Newsroom54::IsCast(Clip)) ? Level : 0.f,Side,Hz);
        Anchor.Add(Output,Frames,Key,Seek,Take ? Take->GetData() : nullptr,Take ? Take->Num() : 0,
            Level,Side,Hz);
    }

    void Broadcast(float* Output,int32 Frames,bool Tuned,float Level)
    {
        using namespace Vectra::LocalNews;
        const int32 Packet=Bulletin.load(std::memory_order_relaxed);
        const int32 SlotNow=Packet>>2;
        News.Add(Output,Frames,Tuned,Level,SlotNow,Packet&3,SlotNow%StoriesPerEdition==ForecastSlot);
    }

    // Mixer-owned state. Keep a little of the reflected stereo field around
    // the mono loudspeaker. Equal-power steering preserves centre loudness.
    float Spatial=0.f,LeftGain=1.f,RightGain=1.f,Filter=1.f;
    float First[2]{},Second[2]{};

    void Project(float* Output,int32 Frames,bool bTitle)
    {
        const float Hz=bTitle ? 0.f : LowPassHz.load(std::memory_order_relaxed);
        const float Target=Hz>0.f ? 1.f : 0.f;
        if(Target==0.f && Spatial==0.f) return;
        const float Side=.93f*Pan.load(std::memory_order_relaxed);
        const float Left=FMath::Sqrt(1.f-Side),Right=FMath::Sqrt(1.f+Side);
        const float Pole=Hz>0.f ? 1.f-FMath::Exp(-2.f*UE_PI*Hz/Vectra::Radio::SampleRate) : 1.f;
        for(int32 I=0;I<Frames;++I)
        {
            Spatial+=.00032f*(Target-Spatial);
            LeftGain+=.001f*(Left-LeftGain);
            RightGain+=.001f*(Right-RightGain);
            Filter+=.00052f*(Pole-Filter);
            float* Pair=Output+I*2;
            // Preserve more stereo detail at the sofa without weakening the
            // direct path used to locate the receiver across the room.
            const float Direct=.35f*(Pair[0]+Pair[1]);
            for(int32 C=0;C<2;++C)
            {
                const float Speaker=Direct*(C==0 ? LeftGain : RightGain)+.30f*Pair[C];
                First[C]+=Filter*(Speaker-First[C]);
                Second[C]+=Filter*(First[C]-Second[C]);
                // Avoid a denormal tail when muted, off, or between bulletins.
                if (Speaker==0.f && FMath::Abs(First[C])+FMath::Abs(Second[C])<1.e-12f)
                    First[C]=Second[C]=0.f;
                Pair[C]+=Spatial*(Second[C]-Pair[C]);
            }
        }
        if(Spatial<.00001f && Target==0.f) Spatial=0.f;
    }
};

void UWorkshopRadioWave::InitializeRadio(int32 Station)
{
    SetSampleRate(Vectra::Radio::SampleRate);
    NumChannels=2;
    bLooping=true;
    bCanProcessAsync=true;
    VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
    Synth=MakeShared<FWorkshopSynth, ESPMode::ThreadSafe>();
    Tune(Station,0.f);
}

void UWorkshopRadioWave::SetBulletin(const FLocalBroadcast& Program)
{
    if(!Synth) return;
    const double Time=FMath::Max(0.,Program.Seconds);
    const uint64 Slot=uint64(Time/Vectra::LocalNews::StorySeconds);
    const uint64 Seek=uint64(FMath::Fmod(Time,Vectra::LocalNews::StorySeconds)*48000.);
    Synth->LoadStory(Program.Clip);
    const bool Valid=Program.Clip>0 && Program.Clip<int32(UE_ARRAY_COUNT(Synth->Reports)) && Synth->Reports[Program.Clip];
    uint64 Packet=Valid ? (Slot<<27)|(uint64(Program.Clip)<<20)|Seek : 0;
    // Never resume the back half of an interrupted report. The next story
    // rejoins live. Direct phone playback keeps priority over dialogue.
    const bool Call=Program.Clip>=91 && Program.Clip<=106;
    const uint64 Key=Packet>>20;
    if(Program.Dialogue54 && !Call && Key) Synth->Interrupted=Key;
    if(!Call && Key && Key==Synth->Interrupted) Packet=0;
    else if(!Program.Dialogue54 && !Call) Synth->Interrupted=0;
    Synth->Dialogue.store(Program.Dialogue54,std::memory_order_relaxed);
    Synth->Speech.store(FMath::Clamp((!Call && Program.Dialogue54) ? 0.f : Program.Level,0.f,1.f),std::memory_order_relaxed);
    Synth->Steering.store(FMath::Clamp(Program.Pan,-.87f,.87f),std::memory_order_relaxed);
    Synth->Cutoff.store(FMath::Clamp(Program.Cutoff,500.f,18000.f),std::memory_order_relaxed);
    Synth->Schedule.store(Packet,std::memory_order_release);
}

void UWorkshopRadioWave::Tune(int32 Station,float Gain,bool bIntro,float Pan,float LowPassHz,double Seconds,bool RecentSale)
{
    if (!Synth) return;
    const auto Clock=Vectra::WorldTime(Seconds);
    const int32 Context=RecentSale ? 4 : Clock.Snow>.05f ? 3 : Clock.Rain>.05f ? 2 :
        Clock.Hour<5. || Clock.Hour>=18. ? 1 : Clock.Hour<11. ? 0 : -1;
    Synth->DJ.store(Context,std::memory_order_relaxed);
    Synth->Day.store(Clock.Day,std::memory_order_relaxed);
    if(Station==4)
    {
        const int32 Weather=Clock.Snow>.05f ? 3 : Clock.Rain>.05f ? 2 : Clock.Overcast>.4f ? 1 : 0;
        const int32 SlotId=Vectra::LocalNews::Slot(Seconds);
        Synth->Bulletin.store(SlotId*4+Weather,std::memory_order_relaxed);
    }
    Synth->Gain.store(FMath::Clamp(Gain,0.f,1.f),std::memory_order_relaxed);
    Synth->Pan.store(FMath::Clamp(Pan,-1.f,1.f),std::memory_order_relaxed);
    Synth->LowPassHz.store(FMath::Clamp(LowPassHz,0.f,20000.f),std::memory_order_relaxed);
    Synth->Intro.store(bIntro,std::memory_order_relaxed);
    Synth->Station.store(Station,std::memory_order_release);
}

// The mixer requests a count of interleaved samples, not a count of frames.
// Render directly to its float buffer, with no game-thread queues or file reads.
int32 UWorkshopRadioWave::GeneratePCMData(uint8* PCMData, const int32 SamplesNeeded)
{
    if (!Synth || !PCMData || SamplesNeeded<2) return 0;
    const int32 Frames=SamplesNeeded/2;
    const int32 Preset=Synth->Station.load(std::memory_order_acquire);
    const float Level=Synth->Gain.load(std::memory_order_relaxed);
    const bool Title=Synth->Intro.load(std::memory_order_relaxed);
    float* Output=reinterpret_cast<float*>(PCMData);
    const bool AllowHosts=Synth->Schedule.load(std::memory_order_acquire)==0 &&
        !Synth->Dialogue.load(std::memory_order_relaxed) &&
        Synth->Speech.load(std::memory_order_relaxed)<=0.f;
    Synth->Music.Render(Output,Frames,Preset,Level,Title,AllowHosts,Synth->DJ.load(std::memory_order_relaxed),
                        Synth->Day.load(std::memory_order_relaxed));
    Synth->Broadcast(Output,Frames,Preset==4,Level);
    Synth->Project(Output,Frames,Title);
    Synth->Announce(Output,Frames,Preset==0 || Preset==4 || Level==0.f);
    return Frames*2*int32(sizeof(float));
}

const TCHAR* Vectra::RadioStationName(int32 Station)
{
    switch (Station)
    {
        case 1: return TEXT("Slow Current");
        case 2: return TEXT("Night Drive");
        case 3: return TEXT("Cloud Garden");
        case 4: return TEXT("Cecil News");
        default: return TEXT("Off");
    }
}

UAudioComponent* Vectra::StartRadio(UWorld* World, int32 Station)
{
    // The HUD may request recovery every frame. A silent launch or a world
    // already shutting down can never accept another receiver.
    static const bool bNoSound=FParse::Param(FCommandLine::Get(),TEXT("nosound"));
    if (bNoSound || !IsValid(World) || World->bIsTearingDown) return nullptr;
    // BeginPlay and the HUD can both request a receiver on the same frame.
    // Bound failed starts per world on the game thread, including device loss.
    static TMap<TWeakObjectPtr<UWorld>,double> NextStart;
    const TWeakObjectPtr<UWorld> Key(World);
    const double Now=FPlatformTime::Seconds();
    if (const double* Deadline=NextStart.Find(Key); Deadline && Now<*Deadline) return nullptr;
    for (auto It=NextStart.CreateIterator();It;++It)
        if (!It.Key().IsValid() || It.Value()<=Now) It.RemoveCurrent();
    NextStart.Add(Key,Now+2.);
    if (!World->AllowAudioPlayback()) return nullptr;
    auto* Wave=NewObject<UWorkshopRadioWave>();
    Wave->InitializeRadio(Station);
    auto* Started=UGameplayStatics::SpawnSound2D(World,Wave);
    // A deliberate hang-up can be followed by a new call immediately.
    // Only keep the two-second backoff when opening the device failed.
    if(IsValid(Started) && Started->IsPlaying()) NextStart.Remove(Key);
    return Started;
}

void Vectra::UpdateRadio(UAudioComponent* Channel,int32 Station,float Gain,bool bIntro,float Pan,float LowPassHz,double Seconds)
{
    if (!IsValid(Channel)) return;
    if (auto* Wave=Cast<UWorkshopRadioWave>(Channel->Sound.Get()))
    {
        Wave->SetBulletin({});
        Wave->Tune(Station,Gain,bIntro,Pan,LowPassHz,Seconds);
    }
}

void Vectra::UpdateRoomRadio(UAudioComponent* Channel,int32 Station,float Gain,FVector Ear,FRotator Facing,
                             float DoorOpen,double Seconds,const FTransform& RigToOffice,
                             int32 Report,int32 TV,FVector Screen,float TVLevel,int32 Feature,double ShotAge,FListenerEvents47 Events)
{
    if(!IsValid(Channel)) return;
    auto* Wave=Cast<UWorkshopRadioWave>(Channel->Sound.Get());
    if(!Wave) return;
    const FVector Speaker=RadioLocation(RigToOffice),Direction=Speaker-Ear;
    const float Falloff=FMath::Clamp(float(Direction.Size()-95.)/550.f,0.f,1.f);
    const float Room=FMath::SmoothStep(170.f,290.f,float(Ear.Y));
    const float Outside=FMath::SmoothStep(33.f,101.f,float(Ear.X));
    const float Door=FMath::Clamp(DoorOpen,0.f,1.f);
    // Intersect the line to the receiver with the Y=220 partition. Soften
    // the doorway edges to avoid abrupt filtering at either jamb.
    float Wall=0.f;
    FVector IndoorArrival=Direction.GetSafeNormal();
    if(Ear.Y>220. && Speaker.Y<220.)
    {
        const double Along=(220.-Speaker.Y)/(Ear.Y-Speaker.Y);
        const double X=Speaker.X+(Ear.X-Speaker.X)*Along;
        const double Through=FMath::SmoothStep(-374.,-326.,X)*(1.-FMath::SmoothStep(-149.,-101.,X));
        Wall=float((1.-Through)*FMath::SmoothStep(220.,260.,Ear.Y));
        if(Wall>0.f)
        {
            // The open doorway carries most of the sound behind the wall.
            // Keep some direct transmission through the partition.
            const FVector Opening(FMath::Clamp(X,-350.,-125.),220.,FMath::Lerp(Speaker.Z,Ear.Z,Along));
            IndoorArrival=FMath::Lerp(IndoorArrival,(Opening-Ear).GetSafeNormal(),.72*Wall);
        }
    }
    const FVector Slider=FVector(65.,623.,145.)-Ear;
    const float Remote=FMath::SmoothStep(180.f,1050.f,float(Slider.Size()));
    const float Indoor=(1.f-.40f*Falloff-.15f*Room)*(1.f-.28f*Wall);
    const float Exterior=.45f*(.11f+.37f*Door)*(1.f-.72f*Remote);
    const float IndoorHz=FMath::Lerp(16500.f,1250.f,Wall);
    const float ExteriorHz=FMath::Lerp(720.f,4200.f,Door);
    // The pane and the open passage share a source position. Closing the
    // glass muffles the music without swinging it back toward the console.
    // Soften the pan within arm's reach as the listener crosses the sill.
    const FVector Arrival=FMath::Lerp(IndoorArrival,
        Slider/FMath::Max(90.,Slider.Size()),double(Outside));
    const float Side=float(Facing.UnrotateVector(Arrival).Y);
    const float RadioLevel=Gain*FMath::Lerp(Indoor,Exterior,Outside);
    const float Hz=FMath::Lerp(IndoorHz,ExteriorHz,Outside);
    Wave->Tune(Station,Events.Dialogue54 ? RadioLevel*.25f : RadioLevel,false,Side,Hz,Seconds,Events.RecentSale);
    FLocalBroadcast Program;
    if(TV>=1 && TV<=3)
    {
        const FVector Delta=Screen-Ear;
        const float Range=FMath::SmoothStep(360.f,1200.f,float(Delta.Size()));
        const float Through=FMath::SmoothStep(220.f,365.f,float(Ear.Y));
        const float Level=TVLevel*FMath::Lerp((1.f-.69f*Range)*(1.f-.54f*Through),Exterior,Outside);
        const float Aim=float(Facing.UnrotateVector(Delta.GetSafeNormal()).Y);
        // Weather radar has its own introductions, once per edition.
        const int32 Slot=LocalNews::Slot(Seconds);
        const int32 Clip=TV==1 ? Report : TV==3 ? Feature : (Slot%6==0 ? 51+(Slot/6)%3 : 0);
        Program={Clip,Level,Aim,FMath::Lerp(FMath::Lerp(16000.f,1900.f,Through),ExteriorHz,Outside),TV==3 ? ShotAge : Seconds};
    }
    if(Station==4 && RadioLevel>0.f && (!Program.Clip || (TV==1 && RadioLevel>Program.Level)))
        Program={Report,RadioLevel,Side,Hz,Seconds};
    if(Station==2 && RadioLevel>0.f && Events.JulesAge>=0. && !(Program.Clip && Program.Level>0.f))
        Program={91,RadioLevel*.78f,Side,Hz,Events.JulesAge};
    if(Events.Call>=91 && Events.Call<=106 && Events.CallLevel>0.f)
        Program={Events.Call,Events.CallLevel,0.f,8500.f,Events.CallAge};
    Program.Dialogue54=Events.Dialogue54;
    Wave->SetBulletin(Program);
}

void Vectra::StopRadio(UAudioComponent* Channel)
{
    if (IsValid(Channel)) Channel->FadeOut(.055f,0.f);
}
