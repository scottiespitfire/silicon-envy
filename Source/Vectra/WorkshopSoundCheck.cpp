#include "VectraLab.h"

#if !UE_BUILD_SHIPPING
#include "Kitchen.h"
#include "KitchenAudio.h"
#include "StudioCues.h"
#include "StudioRecordings.h"
#include "Cast54.h"
#include "WorldClock.h"
#include "LocalNews.h"
#include "WorkshopAudio.h"
#include "WorkshopShipping.h"
#include "WorkshopPawn.h"
#include "Components/SceneComponent.h"
#include "BenchFanAudio.h"
#include "WorkshopRadioAudio.h"
#include "WorkshopRadioProp.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "UObject/UObjectIterator.h"

// Render only the game mixer with Unreal's non-realtime backend. No microphone,
// system output, or player preferences are involved. Shipping excludes this route.
void AVectraLab::TestWorkshopMix()
{
    using Mixer=UAudioMixerBlueprintLibrary;
    if (!bAutomated || Mixer::GetAudioDeviceRenderMode(this)!=EAudioDeviceRenderMode::NonRealtime)
    {
        UE_LOG(LogTemp,Error,TEXT("Workshop audio check requires a non-realtime audio device"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    auto At=[this](float T,TFunction<void()> Fn)
    {
        FTimerHandle Handle;
        GetWorld()->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(this,MoveTemp(Fn)),T,false);
    };
if(FParse::Param(FCommandLine::Get(),TEXT("VectraFilm51")))
    {
        float FilmStart51=0.f,FilmSeconds51=0.f;
        FParse::Value(FCommandLine::Get(),TEXT("FilmStart="),FilmStart51);
        FParse::Value(FCommandLine::Get(),TEXT("FilmSeconds="),FilmSeconds51);
        if(FilmStart51>0.f && FilmSeconds51>0.f && FilmSeconds51<=25.f)
        {
            At(FilmStart51,[this,FilmSeconds51](){Mixer::StartRecordingOutput(this,FilmSeconds51+.5f);});
            At(FilmStart51+FilmSeconds51,[this](){
                Mixer::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("StudioMix51"),FString());
            });
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("VectraListen49")))
    {
#include "Listening49.inl"
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("VectraCraftMix")))
    {
        At(.7f,[this](){ Mixer::StartRecordingOutput(this,9.f); });
        for(int32 I=0;I<7;++I)
            At(1.f+I,[this,I](){ Vectra::PlayStudioCue(GetWorld(),Vectra::EStudioCue(int32(Vectra::CraftClick)+I)); });
        At(8.f,[this](){
            Vectra::SetNoticeGain(GetWorld(),0.f);
            Vectra::PlayStudioCue(GetWorld(),Vectra::CraftPaid);
        });
        At(8.9f,[this,PriorGain=Vectra::NoticeGain(GetWorld())](){ Vectra::SetNoticeGain(GetWorld(),PriorGain); Mixer::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("CraftMix"),FString()); });
        // Keep the original WAV and its windows intact. Use the same cue routing
        // as play for six A/B takes, a half-volume repeat and a muted event.
        At(10.1f,[this](){
            UE_LOG(LogTemp,Display,TEXT("VECTRA_CRAFT_MIX_CAPTURE"));
            Vectra::SetNoticeGain(GetWorld(),1.f);
            Mixer::StartRecordingOutput(this,9.f);
        });
        for(int32 I=0;I<6;++I)
            At(10.4f+I,[this,I](){
                Vectra::PlayStudioCue(GetWorld(),I<2?Vectra::UiResearch:I<4?Vectra::UiSale:Vectra::UiReview);
            });
        At(16.4f,[this](){
            Vectra::SetNoticeGain(GetWorld(),.5f);
            Vectra::PlayStudioCue(GetWorld(),Vectra::UiResearch);
        });
        At(17.4f,[this](){
            Vectra::SetNoticeGain(GetWorld(),0.f);
            Vectra::PlayStudioCue(GetWorld(),Vectra::UiSale);
        });
        At(18.3f,[this,PriorGain=Vectra::NoticeGain(GetWorld())](){
            Vectra::SetNoticeGain(GetWorld(),PriorGain);
            Mixer::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("RewardMix"),FString());
        });
        At(19.5f,[](){ UE_LOG(LogTemp,Display,TEXT("VECTRA_REWARD_MIX_CAPTURE")); FPlatformMisc::RequestExit(false); });
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("VectraRadioMix")))
    {
        // The receiver resets its melody, noise seed and room taps when
        // selecting station zero. Reuse one component across all seven takes.
        if (bRouteAudio || RadioChannel || BenchVoice || Environment.Voices())
        {
            UE_LOG(LogTemp,Error,TEXT("Radio test requires one isolated receiver"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        RadioChannel=Vectra::StartRadio(GetWorld(),0);
        if (!IsValid(RadioChannel.Get()))
        {
            UE_LOG(LogTemp,Error,TEXT("Radio receiver could not start"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        constexpr float Start=.75f;
        At(Start,[this](){Mixer::StartRecordingOutput(this,33.f);});
        const auto Fired=MakeShared<int32>(0);
        const FVector RoomEar=Vectra::RadioLocation()+FVector(0.,139.,24.);
        const FVector PatioEar(174.,623.,161.);
        auto Listen=[this,&At,Fired](float T,FVector Ear,float Yaw,float Opening,bool Title=false)
        {
            At(Start+T,[this,Ear,Yaw,Opening,Title,Fired](){
                if (!IsValid(RadioChannel.Get()) || !RadioChannel->IsPlaying() ||
                    Environment.Voices() || BenchVoice) return;
                if (Title) Vectra::UpdateRadio(RadioChannel,1,.70f,true);
                else Vectra::UpdateRoomRadio(RadioChannel,1,.70f,Ear,FRotator(0.,Yaw,0.),Opening);
                ++*Fired;
            });
            At(Start+T+3.20f,[this](){Vectra::UpdateRadio(RadioChannel,0,0.f);});
        };
        Listen(.50f,RoomEar,-90.f,0.f,true);
        Listen(5.f,RoomEar,-90.f,0.f);
        // Start with the original yaw challenge. Relocate once while playing,
        // before the WAV validator samples +1.05 to +3.05 s. Both measured
        // takes use the same ear and facing. Only the cabinet pose differs.
        const auto Moves=MakeShared<int32>(0);
        const TWeakObjectPtr<UAudioComponent> Receiver(RadioChannel.Get());
        const TWeakObjectPtr<UWorkshopRadioWave> Score(Cast<UWorkshopRadioWave>(RadioChannel->Sound));
        auto SameVoice=[this,Receiver,Score](){
            return Receiver.IsValid() && Score.IsValid() && RadioChannel.Get()==Receiver.Get() &&
                RadioChannel->IsPlaying() && Cast<UWorkshopRadioWave>(RadioChannel->Sound)==Score.Get();
        };
        auto MoveTake=[this,&At,&Listen,RoomEar,SameVoice,Moves](float T,float OldYaw,double Side,double CabinetYaw){
            Listen(T,RoomEar,OldYaw,0.f);
            const FVector Ear(-245.,20.,111.);
            const FRotator Facing(0.,45.,0.);
            const FVector Target=Ear+Facing.RotateVector({0.,Side*139.,-24.});
            // The panel is 54 cm right and 10 cm forward of the cabinet pivot.
            const FVector Center=Target-FRotator(0.,CabinetYaw,0.).RotateVector({54.,10.,87.});
            Vectra::FHomeControls::FSeats Pose;
            Pose.ConsoleX=Center.X;
            Pose.ConsoleY=Center.Y;
            Pose.ConsoleYaw=CabinetYaw;
            const FTransform Delta=Vectra::FHomeControls::ConsoleDelta(Pose);
            const FVector Before=FRotator(0.,OldYaw,0.).UnrotateVector(Vectra::RadioLocation()-RoomEar);
            const FVector After=Facing.UnrotateVector(Vectra::RadioLocation(Delta)-Ear);
            // Compare the two independent rotation paths to 0.01 mm.
            // The mixer still measures both channels against the original WAV limits.
            const double ErrorCm=FVector::Distance(Before,After);
            UE_LOG(LogTemp,Display,TEXT("VECTRA_RADIO_DELTA at %.2f s = %.10f cm"),T,ErrorCm);
            if(!FMath::IsFinite(ErrorCm) || ErrorCm>.001)
            {
                UE_LOG(LogTemp,Error,TEXT("Radio cabinet changed the reference vector at %.2f s"),T);
                return;
            }
            At(Start+T+.60f,[this,Ear,Facing,Delta,SameVoice,Moves](){
                if(!SameVoice()) return;
                Vectra::UpdateRoomRadio(RadioChannel,1,.70f,Ear,Facing,0.f,0.,Delta);
                if(SameVoice()) ++*Moves;
            });
            At(Start+T+3.10f,[SameVoice,Moves](){if(SameVoice()) ++*Moves;});
        };
        MoveTake(9.50f,0.f,-1.,20.);
        MoveTake(14.f,180.f,1.,-170.);
        Listen(18.50f,{-50.,440.,145.},-90.f,0.f);
        Listen(23.f,PatioEar,-107.f,1.f);
        Listen(27.50f,PatioEar,-107.f,0.f);
        const bool News=Vectra::StudioMaster(TEXT("Report1"))!=nullptr;
        const bool Late=News && Vectra::StudioMaster(TEXT("Report91")) && Vectra::StudioMaster(TEXT("Report75"));
        At(Start+32.f,[this](){
            Mixer::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("RadioMix"),FString());
        });
        if(News)
        {
            // Use the same receiver for TV only, the same story on both
            // devices, Cecil alone, weather and a return to music. Leave
            // enough quiet after each switch to catch stuck voices.
            constexpr float Begin=Start+33.f;
            const bool Sponsor=Vectra::StudioMaster(TEXT("Report75"))!=nullptr;
            At(Begin,[this](){ Mixer::StartRecordingOutput(this,41.f); });
            auto NewsTake=[this,&At,RoomEar](float AtTime,int32 Station,int32 TV,double Seconds,int32 Clip=1,FListenerEvents47 Events={}){
                At(AtTime,[this,RoomEar,Station,TV,Seconds,Clip,Events](){
                    Vectra::UpdateRoomRadio(RadioChannel,Station,.7f,RoomEar,FRotator(0.,-90.,0.),
                        0.f,Seconds,FTransform::Identity,Clip,TV,RoomEar+FVector(0.,-230.,0.),1.f,54,0.,Events);
                });
                At(AtTime+2.7f,[this](){ Vectra::UpdateRadio(RadioChannel,0,0.f); });
            };
            NewsTake(Begin+.25f,0,1,0.);
            NewsTake(Begin+3.75f,4,1,0.);
            NewsTake(Begin+7.25f,4,0,0.);
            NewsTake(Begin+10.75f,0,2,0.);
            NewsTake(Begin+14.25f,2,0,0.);
            NewsTake(Begin+17.75f,0,3,0.);
            NewsTake(Begin+21.25f,0,1,10.); // Tune after the first voice has ended.
            if(Sponsor)
            {
                // Traverse a full rotation via the live schedule. Clips and
                // captions must agree at each beat, including the last one.
                using namespace Vectra::LocalNews;
                for(int32 I=0;I<16;++I)
                {
                    const double LastSlot=(I*StoriesPerEdition+StoriesPerEdition-1)*StorySeconds;
                    for(int32 Beat=0;Beat<4;++Beat)
                    {
                        const auto Time=Vectra::WorldTime(LastSlot+Beat*Vectra::SecondsPerMinute);
                        const auto Item=Current(Time,true);
                        const auto* Take=Vectra::StudioMaster(*FString::Printf(TEXT("Report%d"),Item.Voice));
                        const bool Expected=(I%2) ? Item.Voice==75+I/2 : Item.Voice==Current(Time).Voice;
                        if(!Expected || !Take || Take->Num()>StorySeconds*48000 ||
                            Home.NewsVoice(Time)!=Item.Voice || Home.NewsCaption(Time)!=Item.Lines[Beat])
                        {
                            UE_LOG(LogTemp,Error,TEXT("Broadcast mismatch in edition %d beat %d"),I,Beat);
                            FPlatformMisc::RequestExit(false);
                            return;
                        }
                    }
                }
                UE_LOG(LogTemp,Display,TEXT("VECTRA_SPONSORS_PASS 8 spots, 64 caption beats"));
                const double FirstSpot=(StoriesPerEdition*2-1)*StorySeconds;
                NewsTake(Begin+24.75f,0,1,FirstSpot,Home.NewsVoice(Vectra::WorldTime(FirstSpot)));
            }
            if(Late)
            {
                NewsTake(Begin+28.25f,2,0,0.,0,{0.,false,0,0.,0.f});
                NewsTake(Begin+31.75f,0,0,0.,0,{-1.,false,92,0.,1.f});
                NewsTake(Begin+35.25f,0,1,0.,87);
            }
            At(Begin+(Late ? 39.f : Sponsor ? 28.5f : 25.f),[this](){
                Mixer::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("NewsMix"),FString());
            });
        }
        At(Start+(Late ? 72.5f : News ? 62.f : 32.5f),[this](){
            Vectra::StopRadio(RadioChannel);
            RadioChannel=nullptr;
        });
        At(Start+(Late ? 73.5f : News ? 63.f : 34.f),[Fired,Moves](){
            if (*Fired==7 && *Moves==4)
            {
                UE_LOG(LogTemp,Display,TEXT("VECTRA_RADIO_MOVE_PASS"));
                UE_LOG(LogTemp,Display,TEXT("VECTRA_RADIO_PASS"));
            }
            else { UE_LOG(LogTemp,Error,TEXT("Radio test incomplete (%d takes, %d/4 move checks)"),*Fired,*Moves); }
            FPlatformMisc::RequestExit(false);
        });
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("VectraAcoustics")))
    {
        // Normal automated play suppresses the radio, bench motor and ambient
        // tick. Let only these scheduled calls drive the production voices.
        if (!PlayerOwner || bRouteAudio || RadioChannel || BenchVoice || Environment.Voices())
        {
            UE_LOG(LogTemp,Error,TEXT("Acoustics requires an isolated listener"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        const auto Passed=MakeShared<bool>(true);
        Vectra::PrimeWorkshopAudio(GetWorld());
        for (const TCHAR* Name : {TEXT("Tap"),TEXT("Simmer"),TEXT("Inhale"),TEXT("Inhale2"),
                                  TEXT("Exhale"),TEXT("Exhale2")})
        {
            TArray<float> Take;
            if (!Vectra::CopyRecording(Name,Take) || Take.IsEmpty())
            {
                UE_LOG(LogTemp,Error,TEXT("Acoustics missing recording %s"),Name);
                *Passed=false;
            }
        }
        // All offsets below are relative to Acoustics.wav.
        constexpr float Start=.75f;
        At(Start,[this](){ Mixer::StartRecordingOutput(this,34.f); });
        auto Count=[this,&At,Passed](float T,int32 Expected){
            At(Start+T,[this,T,Expected,Passed](){
                const int32 Actual=Environment.Voices();
                if (Actual==Expected && !RadioChannel && !BenchVoice) return;
                *Passed=false;
                UE_LOG(LogTemp,Error,TEXT("Acoustics %.2fs expected %d voices, got %d"),T,Expected,Actual);
            });
        };
        // Hold the listener, room and weather fixed while moving the same
        // motor. Then move to a virtual seat by the window, with no motor.
        auto Scene=[this,&At](float T,bool WindowSeat,float Side,bool Storm,float Opening){
            At(Start+T,[this,WindowSeat,Side,Storm,Opening](){
                FVector Ear;
                FRotator Facing;
                PlayerOwner->GetPlayerViewPoint(Ear,Facing);
                const FVector LocalEar=WindowSeat ? FVector(-193.,566.,165.) : FVector(-175.,30.,165.);
                const FVector Motor=LocalEar+Facing.RotateVector(FVector(38.,114.*Side,0.));
                Environment.Update(GetWorld(),Ear-LocalEar,LocalEar,Motor,Vectra::WorldTime(Storm ? 906. : 0.),
                                   0.f,Opening,FMath::Abs(Side),false,false,false);
            });
        };
        Scene(.50f,false,0.f,false,0.f);
        Count(1.30f,3);
        Scene(2.10f,false,-1.f,false,0.f);
        Count(3.20f,4);
        Scene(4.10f,false,1.f,false,0.f);
        Count(5.20f,4);
        At(Start+6.10f,[this](){Environment.Stop();});
        Count(6.60f,0);
        Scene(7.f,true,0.f,false,0.f);
        Count(8.f,3);
        Scene(9.f,true,0.f,true,0.f);
        Count(10.f,5);
        Scene(11.f,true,0.f,true,1.f);
        Count(12.f,5);
        Scene(13.f,true,0.f,true,0.f);
        Count(14.f,5);
        At(Start+15.f,[this](){Environment.Suspend();});
        Count(15.5f,0);
        Scene(16.f,true,0.f,true,0.f);
        Count(16.5f,5);
        At(Start+17.f,[this](){Environment.Stop();});
        Count(17.5f,0);
        At(Start+18.f,[this,Passed](){
            if (!Vectra::PlayKitchenCue(GetWorld(),Vectra::EKitchenCue::FillTank,1.f)) *Passed=false;
        });
        // Keep one pot alive through multiple refills, then close it via
        // the same gain-zero operation used by the kitchen.
        const auto Pot=MakeShared<TWeakObjectPtr<UAudioComponent>>();
        const auto Loop=MakeShared<Vectra::FKitchenLoop>();
        for (int32 I=0;I<=50;++I)
        {
            At(Start+21.f+.1f*I,[this,I,Pot,Loop,Passed](){
                auto* Prior=Pot->Get();
                auto* Voice=Vectra::UpdateSimmer(GetWorld(),Prior,I==50 ? 0.f : 1.f,nullptr,*Loop);
                if ((I && !Prior) || (I==50 ? Voice!=nullptr :
                    !IsValid(Voice) || (I && Voice!=Prior) || Loop->Recording.IsEmpty()))
                {
                    if (*Passed) UE_LOG(LogTemp,Error,TEXT("Acoustics pot lost its recording or voice at step %d"),I);
                    *Passed=false;
                }
                *Pot=Voice;
            });
        }
        // A held draw must neither restart on the next HUD tick nor loop
        // past the 1.4 s animation. Interrupt the release, then mute mid-draw.
        if(Vectra::StudioMaster(TEXT("InhaleHD0")))
        {
            UE_LOG(LogTemp,Display,TEXT("VECTRA_BREAK_DRAW_LOADED"));
            At(Start+27.90f,[this](){Vectra::UpdateBreakAudio(GetWorld(),true,true,.64f);});
            At(Start+29.79f,[this](){Vectra::UpdateBreakAudio(GetWorld(),true,true,0.f);});
        }
        At(Start+27.f,[this](){Vectra::UpdateBreakAudio(GetWorld(),true,true,0.f);});
        At(Start+28.60f,[this](){Vectra::UpdateBreakAudio(GetWorld(),true,false,1.f);});
        At(Start+30.20f,[this](){Vectra::UpdateBreakAudio(GetWorld(),false,false,0.f);});
        At(Start+31.f,[this](){Vectra::PlayThermalPrep(GetWorld(),false,4,false);});
        Count(32.60f,0);
        At(Start+33.f,[this](){
            Mixer::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("Acoustics"),FString());
        });
        // Keep the original 33-second recording and its silence windows intact.
        // Exercise shipping separately, in a virtual room around the same ear.
        constexpr float Job=Start+35.f;
        struct FPrinterProbe
        {
            Vectra::FEnvironmentalAudio Audio;
            FTransform Desk[2];
            FVector Center[2];
            TWeakObjectPtr<UAudioComponent> Voice;
            TWeakObjectPtr<USoundWaveProcedural> Wave;
            int32 Checks=0;
            TWeakObjectPtr<UAudioComponent> Held[2];
            FTimerHandle Cleanup[2];
            float Remaining[2]{};
            int32 PauseChecks=0;
        };
        const auto Probe=MakeShared<FPrinterProbe>();
        At(Job,[this,Probe,Passed](){
            if(!IsValid(Office.Get()) || !PlayerOwner) { *Passed=false; return; }
            FVector Ear;
            FRotator Facing;
            PlayerOwner->GetPlayerViewPoint(Ear,Facing);
            for(int32 I=0;I<2;++I)
            {
                const FVector Target=Ear+Facing.RotateVector({48.,I ? 165. : -165.,0.});
                const FRotator Turn(0.,I ? 37. : -19.,0.);
                const FVector Center=Office->GetActorTransform().InverseTransformPosition(Target);
                Probe->Center[I]=Target;
                Probe->Desk[I]=FTransform(Turn,Center-Turn.RotateVector({-20.,53.,83.}));
            }
            Mixer::StartRecordingOutput(this,4.f);
        });
        auto Contact=[this,&At,Probe,Passed](float T,bool Paper,int32 Side,bool Edge,bool First=false){
            At(Job+T,[this,T,Probe,Passed,Paper,Side,Edge,First](){
                if(!IsValid(Office.Get())) { *Passed=false; return; }
                const auto& Desk=Probe->Desk[Side];
                // Reposition the printer alone on the duplicated edge. Carry that
                // offset across the desk swap without restarting either voice.
                const FVector Shift=First ? FVector(2.,7.,0.) : FVector(7.,18.,0.);
                Probe->Audio.UpdatePrinter(Office.Get(),Desk,Edge && !Paper,Edge && Paper,false,
                                           FVector(-20.,53.,83.)+Shift);
                auto* Voice=Probe->Audio.PrinterVoice(Paper);
                auto* Wave=Voice ? Cast<USoundWaveProcedural>(Voice->Sound) : nullptr;
                const FVector Slot=Paper ? FVector(-7.74,0.,-1.77) : FVector::ZeroVector;
                const FVector Target=Probe->Center[Side]+Office->GetActorTransform().TransformVector(
                    Desk.TransformVector(Slot+Shift));
                if(!Wave || Wave->NumChannels!=1 || Probe->Audio.PrinterVoice(!Paper) ||
                   !Voice->GetComponentLocation().Equals(Target,.01) ||
                   (!First && (Voice!=Probe->Voice.Get() || Wave!=Probe->Wave.Get())))
                {
                    *Passed=false;
                    UE_LOG(LogTemp,Error,TEXT("Printer contact lost or restarted at %.2fs"),T);
                    return;
                }
                Probe->Voice=Voice;
                Probe->Wave=Wave;
                ++Probe->Checks;
            });
        };
        // Re-send the request while the original is playing, then move with
        // no new dispatch. A replacement component or a second attack fails.
        Contact(.40f,false,0,true,true);
        Contact(.61f,false,0,true);
        Contact(.96f,false,1,false);
        Contact(1.51f,false,1,false);
        Contact(2.18f,true,1,true,true);
        Contact(2.25f,true,1,true);
        Contact(2.36f,true,0,false);
        Contact(2.51f,true,0,false);
        for(float T:{1.99f,2.94f})
        {
            At(Job+T,[this,Probe,Passed,T](){
                auto& Audio=Probe->Audio;
                const bool Idle=!Audio.PrinterVoice(false) && !Audio.PrinterVoice(true);
                Audio.UpdatePrinter(Office.Get(),Probe->Desk[0],true,true,true);
                Audio.UpdatePrinter(Office.Get(),Probe->Desk[1],false,false,false);
                if(!Idle || Audio.PrinterVoice(false) || Audio.PrinterVoice(true))
                {
                    *Passed=false;
                    UE_LOG(LogTemp,Error,TEXT("Printer unexpectedly active at %.2fs"),T);
                }
                else ++Probe->Checks;
            });
        }
        At(Job+3.25f,[this,Probe](){
            Probe->Audio.Stop();
            Mixer::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("PrinterMix"),FString());
        });
        // Exercise the actual placement voices after both WAV captures close.
        // Each pair starts at opposite sides of the same listener. Count new
        // components only, so an overlapping tail cannot mask a missing hit.
        const auto WorktopChecks=MakeShared<int32>(0);
        for(int32 Item=1;Item<=6;++Item)
        {
            At(Job+3.50f+.20f*(Item-1),[this,Item,WorktopChecks](){
                if(!IsValid(Office.Get()) || !PlayerOwner) return;
                FVector Ear;
                FRotator Facing;
                PlayerOwner->GetPlayerViewPoint(Ear,Facing);
                UWorld* World=GetWorld();
                TSet<UAudioComponent*> Prior;
                for(TObjectIterator<UAudioComponent> It;It;++It)
                    if(It->GetWorld()==World && It->IsPlaying()) Prior.Add(*It);
                const FVector Left=Ear+Facing.RotateVector({50.,-145.,0.});
                const FVector Right=Ear+Facing.RotateVector({50.,145.,0.});
                const auto& Room=Office->GetActorTransform();
                Vectra::PlayWorktop(World,Office.Get(),Room.InverseTransformPosition(Left),Item,false);
                Vectra::PlayWorktop(World,Office.Get(),Room.InverseTransformPosition(Right),Item,true);
                int32 Started=0;
                float Placed=0.f,Moved=0.f;
                for(TObjectIterator<UAudioComponent> It;It;++It)
                {
                    if(It->GetWorld()!=World || !It->IsPlaying() || Prior.Contains(*It)) continue;
                    ++Started;
                    const auto* Wave=Cast<USoundWaveProcedural>(It->Sound);
                    if(!Wave || Wave->NumChannels!=1 || !It->bAllowSpatialization) continue;
                    const FVector Point=It->GetComponentLocation();
                    if(Point.Equals(Left,.01)) Placed=It->VolumeMultiplier;
                    if(Point.Equals(Right,.01)) Moved=It->VolumeMultiplier;
                }
                if(Started==2 && Placed>0.f && FMath::IsNearlyEqual(Moved,.55f*Placed,.0001f))
                    ++*WorktopChecks;
                else UE_LOG(LogTemp,Error,TEXT("Worktop %d started %d voices, place %.4f move %.4f"),
                            Item,Started,Placed,Moved);
            });
        }
        // After the captures, stress both contact lifetimes together. The
        // Settings interval exceeds even the motor's original stop deadline.
        const auto FillVoice=MakeShared<TWeakObjectPtr<UAudioComponent>>();
        At(Job+4.95f,[this,FillVoice](){
            Kitchen.Reset();
            const FVector Eye(-95.,108.,165.), Tap(-38.,189.,102.);
            const FVector Aim=(Tap-Eye).GetSafeNormal();
            FString Prompt,Status;
            Kitchen.Interact(Eye,(Vectra::FKitchen::CanHome()+FVector(0.,0.,5.)-Eye).GetSafeNormal(),
                true,false,Prompt,Status,Mode->Simulation);
            Kitchen.Interact(Eye,Aim,true,false,Prompt,Status,Mode->Simulation);
            for(int I=0;I<16;++I) Kitchen.Tick(.05f,Eye,Aim,false,false);
            *FillVoice=Kitchen.TestVoice();
            Kitchen.SetPaused(true,false);
        });
        At(Job+7.4f,[this,Passed,FillVoice](){
            const bool Held=FillVoice->IsValid() && Kitchen.VoiceCount(true)>0 && Kitchen.TestVoice()==FillVoice->Get();
            Kitchen.SetPaused(false,false);
            const bool Continued=Kitchen.VoiceCount(false)>0 && Kitchen.TestVoice()==FillVoice->Get();
            Kitchen.SetPaused(true,true);
            Kitchen.SetPaused(false,false);
            if(Held && Continued && !Kitchen.TestVoice())
            { UE_LOG(LogTemp,Display,TEXT("VECTRA_FILL_PAUSE_PASS")); }
            else
            {
                *Passed=false;
                UE_LOG(LogTemp,Error,TEXT("Faucet pause failed held %d resumed %d can %d"),Held,Continued,Kitchen.CarryingCan());
            }
            Kitchen.Reset();
        });
        const auto Contacts=MakeShared<Vectra::FContactAudio>();
        const auto HeldVoices=MakeShared<int32>(0);
        At(Job+5.f,[this,Contacts,Probe,Passed](){
            if(!IsValid(Office.Get())) { *Passed=false; return; }
            const auto DeskWorld=Probe->Desk[1]*Office->GetActorTransform();
            const FVector Patch=DeskWorld.TransformPosition(FVector(9.17,57.28,84.94));
            auto* Press=Vectra::PlayLabelPress(GetWorld(),Patch,&Contacts.Get());
            const auto* Wave=Press ? Cast<USoundWaveProcedural>(Press->Sound) : nullptr;
            if(!Wave || Wave->NumChannels!=1 || !Press->bAllowSpatialization ||
               !Press->GetComponentLocation().Equals(Patch,.01) || Contacts->Voices.Num()!=1 ||
               Contacts->Voices[0].Audio.Get()!=Press || !FMath::IsNearlyEqual(Wave->Duration,.35f,.001f))
            {
                *Passed=false;
                UE_LOG(LogTemp,Error,TEXT("Shipping label lost its spatial contact on the moved desk"));
            }
            else { UE_LOG(LogTemp,Display,TEXT("VECTRA_LABEL_PRESS_PASS")); }
            Vectra::PlayWaterPlant(GetWorld(),&Contacts.Get());
            Vectra::PlayRatchet(GetWorld(),2,.42f,false,&Contacts.Get());
        });
        At(Job+5.12f,[Contacts,HeldVoices](){
            Contacts->Pause(true,false);
            *HeldVoices=Contacts->Voices.Num();
        });
        At(Job+7.1f,[this,Passed,Contacts,HeldVoices](){
            auto& Timers=GetWorld()->GetTimerManager();
            bool Valid=*HeldVoices>=3 && Contacts->Voices.Num()==*HeldVoices;
            for(const auto& V:Contacts->Voices)
                Valid&=V.Audio.IsValid() && V.Audio->GetPlayState()==EAudioComponentPlayState::Paused &&
                    Timers.IsTimerPaused(V.Cleanup);
            Contacts->Pause(false,false);
            for(const auto& V:Contacts->Voices)
                Valid&=V.Audio.IsValid() && V.Audio->GetPlayState()==EAudioComponentPlayState::Playing &&
                    Timers.IsTimerActive(V.Cleanup);
            Contacts->Pause(true,true);
            if(!Valid || !Contacts->Voices.IsEmpty())
            {
                *Passed=false;
                UE_LOG(LogTemp,Error,TEXT("Label, water and ratchet pause failed, %d voices"),*HeldVoices);
            }
            else { UE_LOG(LogTemp,Display,TEXT("VECTRA_CONTACT_PAUSE_PASS")); }
        });
        At(Job+5.f,[this,Probe](){
            Probe->Audio.UpdatePrinter(Office.Get(),Probe->Desk[0],true,true,false);
        });
        At(Job+5.15f,[this,Probe](){
            auto& Audio=Probe->Audio;
            Audio.SetPrinterPaused(true);
            auto& Timers=GetWorld()->GetTimerManager();
            for(int I=0;I<2;++I)
            {
                Probe->Held[I]=Audio.PrinterVoice(I!=0);
                Probe->Cleanup[I]=Audio.PrinterCleanup(I!=0);
                Probe->Remaining[I]=Timers.GetTimerRemaining(Probe->Cleanup[I]);
                if(!Probe->Held[I].IsValid() || Probe->Remaining[I]<=0.f ||
                   !Timers.IsTimerPaused(Probe->Cleanup[I])) return;
            }
            ++Probe->PauseChecks;
        });
        At(Job+7.f,[this,Probe](){
            auto& Audio=Probe->Audio;
            auto& Timers=GetWorld()->GetTimerManager();
            Audio.UpdatePrinter(Office.Get(),Probe->Desk[0],true,true,false);
            for(int I=0;I<2;++I)
            {
                auto* Voice=Audio.PrinterVoice(I!=0);
                if(!Voice || Voice!=Probe->Held[I].Get() || Voice->GetPlayState()!=EAudioComponentPlayState::Paused ||
                   !Timers.IsTimerPaused(Probe->Cleanup[I]) ||
                   !FMath::IsNearlyEqual(Timers.GetTimerRemaining(Probe->Cleanup[I]),Probe->Remaining[I],.001f)) return;
            }
            Audio.SetPrinterPaused(false);
            Audio.UpdatePrinter(Office.Get(),Probe->Desk[1],true,true,false);
            for(int I=0;I<2;++I)
            {
                auto* Voice=Audio.PrinterVoice(I!=0);
                if(!Voice || Voice!=Probe->Held[I].Get() || Voice->GetPlayState()!=EAudioComponentPlayState::Playing ||
                   !Timers.IsTimerActive(Probe->Cleanup[I])) return;
            }
            ++Probe->PauseChecks;
        });
        At(Job+7.65f,[Probe](){
            if(Probe->Audio.PrinterVoice(false) && !Probe->Audio.PrinterVoice(true)) ++Probe->PauseChecks;
        });
        At(Job+8.55f,[this,Probe](){
            auto& Audio=Probe->Audio;
            if(Audio.PrinterVoice(false) || Audio.PrinterVoice(true)) return;
            for(bool Mute:{true,false})
            {
                Audio.UpdatePrinter(Office.Get(),Probe->Desk[0],true,true,false);
                const auto Motor=Audio.PrinterCleanup(false);
                const auto Peel=Audio.PrinterCleanup(true);
                if(!Audio.PrinterVoice(false) || !Audio.PrinterVoice(true)) return;
                Audio.SetPrinterPaused(true);
                if(Mute) Audio.UpdatePrinter(Office.Get(),Probe->Desk[0],false,false,true);
                else Audio.Stop();
                Audio.SetPrinterPaused(false);
                auto& Timers=GetWorld()->GetTimerManager();
                if(Audio.PrinterVoice(false) || Audio.PrinterVoice(true) ||
                   Timers.TimerExists(Motor) || Timers.TimerExists(Peel)) return;
            }
            ++Probe->PauseChecks;
        });
        // Use an isolated paid serving. A held bite cannot run down the
        // recording's lifetime, spend another portion or clear the bowl.
        const auto Supper=MakeShared<Vectra::FCompanySimulation>();
        const auto BiteVoice=MakeShared<TWeakObjectPtr<UAudioComponent>>();
        At(Job+8.8f,[this,Supper,BiteVoice](){
            Kitchen.Restore(0x080);
            const FVector Eye(-95.,108.,165.), Sticks(-84.,170.,94.84);
            FString Prompt,Status;
            Kitchen.Interact(Eye,(Sticks-Eye).GetSafeNormal(),true,true,Prompt,Status,Supper.Get());
            for(int I=0;I<13;++I) Kitchen.Tick(.05f,Eye,FVector::ForwardVector,true,false);
            Kitchen.Interact(Eye,FVector::ForwardVector,true,false,Prompt,Status,Supper.Get());
            for(int I=0;I<12;++I) Kitchen.Tick(.05f,Eye,FVector::ForwardVector,false,false);
            *BiteVoice=Kitchen.TestVoice();
            Kitchen.SetPaused(true,false);
        });
        At(Job+12.1f,[this,Supper,BiteVoice,Passed](){
            const FVector Eye(-95.,108.,165.);
            Kitchen.Tick(3.f,Eye,FVector::ForwardVector,false,false);
            const int Remaining=Vectra::Goods[Vectra::GoodRamen].Starter-1;
            bool Valid=Kitchen.VoiceCount(true)==1 && BiteVoice->IsValid() && Kitchen.TestVoice()==BiteVoice->Get() &&
                Kitchen.TakingBite() && Kitchen.BitesTaken()==1 && Supper->Stock(Vectra::GoodRamen)==Remaining;
            Kitchen.SetPaused(false,false);
            Valid&=Kitchen.VoiceCount(false)==1 && Kitchen.TestVoice()==BiteVoice->Get();
            for(int I=0;I<38;++I) Kitchen.Tick(.05f,Eye,FVector::ForwardVector,false,false);
            if(!Valid || Kitchen.TakingBite() || Kitchen.BitesTaken()!=1 || Supper->Stock(Vectra::GoodRamen)!=Remaining)
            {
                *Passed=false;
                UE_LOG(LogTemp,Error,TEXT("Ramen pause failed, held %d bites %d stock %d"),Valid,Kitchen.BitesTaken(),Supper->Stock(Vectra::GoodRamen));
            }
            else { UE_LOG(LogTemp,Display,TEXT("VECTRA_BITE_PAUSE_PASS")); }
            Kitchen.Reset();
        });
        // One fixed listener and weather state. Each isolated layer must stop
        // before the next recording starts. Include a full room-tone splice.
        constexpr float Bed46=Job+14.f;
        At(Bed46,[this](){ Mixer::StartRecordingOutput(this,30.f); });
        auto Solo46=[this,&At,&Count](float Offset,uint8 Layer,float Duration,int Expected){
            At(Bed46+Offset,[this,Layer](){
                FVector Ear; FRotator Facing;
                PlayerOwner->GetPlayerViewPoint(Ear,Facing);
                const FVector Local(-193.,566.,165.);
                Environment.Audible46=Layer;
                Environment.Update(GetWorld(),Ear-Local,Local,Local+Facing.RotateVector(FVector(42.,92.,0.)),
                    Vectra::WorldTime(906.),0.f,1.f,1.f,false,false,false);
            });
            Count(Bed46-Start+Offset+.6f,Expected);
            At(Bed46+Offset+Duration,[this](){Environment.Stop();});
            Count(Bed46-Start+Offset+Duration+.45f,0);
        };
        Solo46(.5f,Environment.RoomTone46,11.f,1);
        Solo46(12.5f,Environment.DeskMotor46,4.f,1);
        Solo46(17.5f,Environment.Wind46,4.f,2);
        Solo46(22.5f,Environment.Rain46,4.f,2);
        At(Bed46+27.6f,[this](){
            Environment.Audible46=Environment.All46;
            Mixer::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("Isolated46"),FString());
        });
        At(Bed46+28.8f,[Passed,Probe,WorktopChecks](){
            Probe->Audio.Stop();
            if(Probe->PauseChecks!=4)
            {
                *Passed=false;
                UE_LOG(LogTemp,Error,TEXT("Printer pause checks %d/4"),Probe->PauseChecks);
            }
            else { UE_LOG(LogTemp,Display,TEXT("VECTRA_PRINTER_PAUSE_PASS")); }
            if(*WorktopChecks!=6)
            {
                *Passed=false;
                UE_LOG(LogTemp,Error,TEXT("Worktop audio checks %d/6"),*WorktopChecks);
            }
            else { UE_LOG(LogTemp,Display,TEXT("VECTRA_WORKTOP_AUDIO_PASS")); }
            if(Probe->Checks!=10)
            {
                *Passed=false;
                UE_LOG(LogTemp,Error,TEXT("Printer move checks %d/10"),Probe->Checks);
            }
            else { UE_LOG(LogTemp,Display,TEXT("VECTRA_PRINTER_MOVE_PASS")); }
            if (*Passed) { UE_LOG(LogTemp,Display,TEXT("VECTRA_ACOUSTICS_PASS")); }
            FPlatformMisc::RequestExit(false);
        });
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("VectraFanAudio")))
    {
        constexpr float Start=.75f;
        const auto TestVoice=MakeShared<TWeakObjectPtr<UAudioComponent>>();
        const auto Passed=MakeShared<bool>(true);
        At(Start,[this](){ Mixer::StartRecordingOutput(this,10.f); });
        const auto RunFan=[this,TestVoice,Passed](float RPM, double Distance,float UsagePercent,Vectra::EBenchCue47 Fault=Vectra::EBenchCue47::None)
        {
            FVector Ear; FRotator Facing;
            PlayerOwner->GetPlayerViewPoint(Ear,Facing);
            auto* Voice=TestVoice->Get();
            auto* Prior=Voice;
            Vectra::UpdateBenchFan(GetWorld(),Voice,Ear+Facing.Vector()*Distance,RPM,UsagePercent,0,Fault);
            if ((RPM>0 && (!IsValid(Voice) || (Prior && Voice!=Prior))) || (RPM==0 && Voice)) *Passed=false;
            *TestVoice=Voice;
        };
        At(Start+.35f,[RunFan](){RunFan(660,55,0);});
        At(Start+2.1f,[RunFan](){RunFan(2180,55,10);});
        At(Start+3.0f,[RunFan](){RunFan(2180,55,100);});
        At(Start+4.25f,[RunFan](){RunFan(2180,470,100);});
        At(Start+6.25f,[RunFan](){RunFan(0,470,0);});
        At(Start+6.85f,[RunFan](){RunFan(0,470,0);});
        At(Start+7.95f,[this](){
            Mixer::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("FanMix"),FString());
        });
        const bool Diagnostics=Vectra::StudioMaster(TEXT("FaultBearing"))!=nullptr;
        if(Diagnostics)
        {
            using EF=Vectra::EBenchCue47;
            // Hold distance, demand and speed constant. Only the symptom changes.
            At(Start+9.f,[this](){ Mixer::StartRecordingOutput(this,13.f); });
            constexpr EF Conditions[]={EF::None,EF::Bearing,EF::Heat,EF::Buzz,EF::Pulse,EF::None};
            for(int32 I=0;I<6;++I)
                At(Start+9.2f+1.8f*I,[RunFan,Fault=Conditions[I]](){RunFan(2180,55,80,Fault);});
            At(Start+20.f,[RunFan](){ RunFan(0,55,0); });
            At(Start+21.f,[this](){
                Mixer::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("FaultMix47"),FString());
            });
        }
        At(Start+(Diagnostics ? 22.f : 9.5f),[Passed](){
            if (*Passed) { UE_LOG(LogTemp,Display,TEXT("VECTRA_FAN_PASS")); }
            FPlatformMisc::RequestExit(false);
        });
        return;
    }
    // -VectraAudio -VectraGardenAudio isolates the short outdoor and tool
    // cues. This marker only verifies scheduling. Inspect GardenMix.wav for
    // actual signal and silence without changing either established mix.
    if (FParse::Param(FCommandLine::Get(),TEXT("VectraGardenAudio")))
    {
        Vectra::PrimeWorkshopAudio(GetWorld());
        constexpr float Start=.75f;
        const auto Fired=MakeShared<int32>(0);
        At(Start,[this](){ Mixer::StartRecordingOutput(this,8.f); });
        At(Start+.50f,[this,Fired](){ Vectra::PlayWaterPlant(GetWorld()); ++*Fired; });
        At(Start+1.90f,[this,Fired](){ Vectra::PlayLeafWind(GetWorld(),1.f); ++*Fired; });
        At(Start+4.17f,[this,Fired](){ Vectra::PlayStudioCue(GetWorld(),false); ++*Fired; });
        At(Start+4.46f,[this,Fired](){ Vectra::PlayStudioCue(GetWorld(),true); ++*Fired; });
        for (int32 I=0;I<4;++I)
            At(Start+5.05f+.21f*I,[this,Fired,I](){ Vectra::PlayRatchet(GetWorld(),I+1); ++*Fired; });
        At(Start+6.10f,[this,Fired](){ Vectra::PlayDelivery(GetWorld()); ++*Fired; });
        At(Start+7.28f,[this](){
            Mixer::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("GardenMix"),FString());
        });
        At(Start+8.88f,[Fired](){
            if (*Fired==9) { UE_LOG(LogTemp,Display,TEXT("VECTRA_GARDEN_AUDIO_PASS")); }
            else { UE_LOG(LogTemp,Error,TEXT("Garden sound check incomplete (%d cues)"),*Fired); }
            FPlatformMisc::RequestExit(false);
        });
        return;
    }
    // Add -VectraLifeAudio to -VectraAudio for a separate, radio-free bounce.
    // Keep all cue offsets relative to the beginning of ApartmentMix.wav.
    // The pass marker checks scheduling and voice creation. The exported PCM
    // must still be checked for missing sounds, clipping and quiet gaps.
    if (FParse::Param(FCommandLine::Get(),TEXT("VectraLifeAudio")))
    {
        constexpr float Start=.75f;
        constexpr float Duration=31.f;
        using E=Vectra::EKitchenCue;
        struct FSlot { float Time; E Cue; };
        constexpr FSlot CueSlots[]={
            {1.50f,E::Grinder},{3.85f,E::Pour},{5.95f,E::Sip},
            {7.20f,E::FillCup},{9.60f,E::FillPan},{12.35f,E::Boil},
            {14.70f,E::Noodles},{16.00f,E::Eat},{17.25f,E::SetDown},
            {25.20f,E::Cupboard},{26.f,E::Bag},{26.8f,E::Beans},{28.10f,E::Tank},{29.10f,E::Tear}
        };
        using ESurface=Vectra::ECourtSound;
        struct FRebound { float Time,Strength; ESurface Hit; };
        constexpr FRebound Rebounds[]={
            {18.f,1.f,ESurface::Ground},{18.80f,.64f,ESurface::Ground},{19.45f,.34f,ESurface::Ground},
            {20.60f,1.f,ESurface::Rim},{21.40f,1.f,ESurface::Board},{22.10f,1.f,ESurface::Fence},
            {22.80f,1.f,ESurface::Net},{23.55f,1.f,ESurface::Gather},{24.30f,1.f,ESurface::Throw}};
        constexpr int32 Expected=1+UE_ARRAY_COUNT(CueSlots)+UE_ARRAY_COUNT(Rebounds);
        const auto Fired=MakeShared<int32>(0);
        At(Start,[this](){ Mixer::StartRecordingOutput(this,Duration+1.f); });
        At(Start+.50f,[this,Fired](){
            Vectra::PlayLabelPeel(GetWorld());
            ++*Fired;
        });
        for (const auto& Slot:CueSlots)
        {
            At(Start+Slot.Time,[this,Fired,Cue=Slot.Cue](){
                if (Vectra::PlayKitchenCue(GetWorld(),Cue,1.f)) ++*Fired;
                else UE_LOG(LogTemp,Error,TEXT("Kitchen cue %d did not create an audio channel"),int32(Cue));
            });
        }
        for (const auto& Hit:Rebounds)
        {
            At(Start+Hit.Time,[this,Fired,Strength=Hit.Strength,Kind=Hit.Hit](){
                Vectra::PlayCourtImpact(GetWorld(),Strength,Kind);
                ++*Fired;
            });
        }
        At(Start+Duration,[this](){
            Mixer::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("ApartmentMix"),FString());
        });
        At(Start+Duration+1.6f,[Fired](){
            if (*Fired==Expected) { UE_LOG(LogTemp,Display,TEXT("VECTRA_LIFE_AUDIO_PASS")); }
            else { UE_LOG(LogTemp,Error,TEXT("Apartment sound check incomplete (%d cues)"),*Fired); }
            FPlatformMisc::RequestExit(false);
        });
        return;
    }
    Vectra::PrimeWorkshopAudio(GetWorld());
    RadioChannel=Vectra::StartRadio(GetWorld(),1);
    if (!RadioChannel)
    {
        UE_LOG(LogTemp,Error,TEXT("Radio channel was not created"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    Vectra::UpdateRadio(RadioChannel,1,.70f);
    At(.75f,[this](){ Mixer::StartRecordingOutput(this,41.f); });
    At(9.f,[this](){Vectra::UpdateRadio(RadioChannel,2,.70f);});
    At(17.f,[this](){Vectra::UpdateRadio(RadioChannel,3,.70f);});
    At(25.f,[this](){Vectra::UpdateRadio(RadioChannel,0,0.f);});
    // Preserve the legacy wood, rug and generic concrete comparison.
    const Vectra::EFooting Floors[]={Vectra::EFooting::Wood,Vectra::EFooting::Carpet,Vectra::EFooting::Outdoor};
    for(int32 I=0;I<12;++I)
    {
        const float Time=I<6 ? 26.42f+.454f*I : 29.36f+.34f*(I-6);
        At(Time,[this,I,Floor=Floors[(I%6)/2]](){Vectra::PlayStep(GetWorld(),Floor,I>=6,I);});
    }
    At(32.12f,[this](){ Vectra::PlayUnpack(GetWorld(),-1,false); });
    At(33.f,[this](){ Vectra::PlayUnpack(GetWorld(),2,false); });
    At(33.5f,[this](){ Vectra::PlayUnpack(GetWorld(),2,true); });
    At(34.f,[this](){ Vectra::UpdateRadio(RadioChannel,1,.43f); });
    for(int32 I=0;I<7;++I)
        At(34.09f+.38f*I,[this,I](){Vectra::PlayAssembly(GetWorld(),I==0 ? 1 : I<4 ? 2 : I-1,false,.10f);});
    At(36.96f,[this](){ Vectra::PlayPack(GetWorld()); });
    At(37.92f,[this](){ Vectra::PlayPrint(GetWorld()); });
    At(39.32f,[this](){ Vectra::PlaySeal(GetWorld()); });
    At(40.25f,[this](){
        Mixer::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("WorkshopMix"),FString());
        Vectra::StopRadio(RadioChannel);
        RadioChannel=nullptr;
    });
    // Walk a reference surface, then the actual two outdoor paths selected
    // by FirstOrderScreen. Isolate all four yard takes and replay in rain.
    // Separate WAV keeps the original radio, contact and silence tests intact.
    At(41.5f,[this](){ Mixer::StartRecordingOutput(this,16.f); });
    constexpr Vectra::EFooting Surfaces40[]={Vectra::EFooting::Wood,Vectra::EFooting::Patio,
        Vectra::EFooting::Yard,Vectra::EFooting::Patio,Vectra::EFooting::Yard};
    for(int32 I=0;I<20;++I)
    {
        At(41.75f+.75f*I,[this,I,Floor=Surfaces40[I/4]](){
            Vectra::PlayStep(GetWorld(),Floor,I>=12,I%4,I>=12 ? 1.f : 0.f);
        });
    }
    At(56.75f,[this](){
        Mixer::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("Footsteps40"),FString());
    });
    At(58.35f,[](){
        UE_LOG(LogTemp,Display,TEXT("VECTRA_FOOTSTEPS40_CAPTURE"));
        UE_LOG(LogTemp,Display,TEXT("VECTRA_AUDIO_PASS"));
        FPlatformMisc::RequestExit(false);
    });
}
#endif
