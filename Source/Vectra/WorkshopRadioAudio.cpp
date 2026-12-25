#include "WorkshopRadioAudio.h"

#include "WorkshopRadioDSP.h"
#include "WorkshopRadioProp.h"
#include "LocalNews.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include <atomic>

struct FWorkshopSynth
{
    Vectra::Radio::FReceiver Music;
    std::atomic<int32> Station{0};
    std::atomic<float> Gain{0.f};
    std::atomic<bool> Intro{false};
    std::atomic<float> Pan{0.f},LowPassHz{0.f};
    std::atomic<int32> Bulletin{0}; // slot and two weather bits in one coherent read

    Vectra::Radio::FNewsChime News;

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
            const float Direct=.41f*(Pair[0]+Pair[1]);
            for(int32 C=0;C<2;++C)
            {
                const float Speaker=Direct*(C==0 ? LeftGain : RightGain)+.18f*Pair[C];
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

void UWorkshopRadioWave::Tune(int32 Station,float Gain,bool bIntro,float Pan,float LowPassHz,double Seconds)
{
    if (!Synth) return;
    if(Station==4)
    {
        const auto Clock=Vectra::WorldTime(Seconds);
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
    Synth->Music.Render(Output,Frames,Preset,Level,Title);
    Synth->Broadcast(Output,Frames,Preset==4,Level);
    Synth->Project(Output,Frames,Title);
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
    return UGameplayStatics::SpawnSound2D(World,Wave);
}

void Vectra::UpdateRadio(UAudioComponent* Channel,int32 Station,float Gain,bool bIntro,float Pan,float LowPassHz,double Seconds)
{
    if (!IsValid(Channel)) return;
    if (auto* Wave=Cast<UWorkshopRadioWave>(Channel->Sound.Get())) Wave->Tune(Station,Gain,bIntro,Pan,LowPassHz,Seconds);
}

void Vectra::UpdateRoomRadio(UAudioComponent* Channel,int32 Station,float Gain,FVector Ear,FRotator Facing,
                             float DoorOpen,double Seconds,const FTransform& RigToOffice)
{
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
    UpdateRadio(Channel,Station,Gain*FMath::Lerp(Indoor,Exterior,Outside),false,Side,
        FMath::Lerp(IndoorHz,ExteriorHz,Outside),Seconds);
}

void Vectra::StopRadio(UAudioComponent* Channel)
{
    if (IsValid(Channel)) Channel->FadeOut(.055f,0.f);
}
