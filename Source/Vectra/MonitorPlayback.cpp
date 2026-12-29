#include "VectraLab.h"

#if !UE_BUILD_SHIPPING
#include "WorkshopPawn.h"
#include "Components/WidgetComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void AVectraLab::TestMonitorPilot()
{
    const bool Remapped54=FParse::Param(FCommandLine::Get(),TEXT("VectraControls54Relay"));
    const bool Pilot=FParse::Param(FCommandLine::Get(),TEXT("VectraWidgetPilot"));
    auto At=[this](float Time,TFunction<void()> Fn)
    {
        FTimerHandle Handle;
        GetWorld()->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(this,MoveTemp(Fn)),Time,false);
    };
    auto Verify=[this,&At](float Time,const TCHAR* Label,TFunction<bool()> Fn)
    {
        At(Time,[Label,Fn](){
            if (Fn())
            {
                UE_LOG(LogTemp,Display,TEXT("Monitor54 OK %s"),Label);
                return;
            }
            UE_LOG(LogTemp,Error,TEXT("Monitor path failed at %s"),Label);
            FPlatformMisc::RequestExit(false);
        });
    };
    auto Key=[this,&At](float Time,FKey K)
    {
        At(Time,[this,K](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.f));});
        At(Time+.15f,[this,K](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Released,0.f));});
    };
    const bool Measure=FParse::Param(FCommandLine::Get(),TEXT("VectraGlassProfile"));
    if (Measure)
    {
        At(1.25f,[this](){PlayerOwner->ConsoleCommand(TEXT("csvprofile start"));});
        At(13.60f,[this](){PlayerOwner->ConsoleCommand(TEXT("csvprofile stop"));});
    }
    auto Shot=[&At,Measure](float Time,FString Name){
        if (Measure) return;
        At(Time,[Name](){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);});
    };
    auto Aim=[this](double X,double Y){
        Walker->SetActorLocation(Office->GetActorLocation()+FVector(X,Y,90.));
        const auto Look=(Office->GetActorLocation()+FVector(17.5,391,109)-Walker->EyeLocation()).Rotation();
        Walker->SetLook(Look.Yaw,Look.Pitch);
    };
    Verify(.45f,TEXT("simulation setup"),[this,Aim](){
        if (!bAutomated || bTitle || ActiveSlot!=INDEX_NONE) return false;
        auto& S=Mode->Simulation;
        if (S.Tier()!=0 || S.Cash()!=750 || !S.BuyKit(S.Revision()) || S.Cash()!=238) return false;
        S.Advance(Vectra::FCompanySimulation::DeliverySeconds);
        if (!S.Unpack(S.Revision()) || !S.TakeKit(S.Revision()) || !S.SetDown(S.Revision())) return false;
        while (!S.Assembled()) if (!S.FitNext(S.Revision())) return false;
        RefreshParts(false);
        ScrewCount[0]=4;
        bRigConnected=true;
        Aim(-93.,391.);
        if(!S.StartBenchmark(S.Revision())) return false;
        ArmRelay37();
        return S.IsRunning() && Runs37.Active.Id!=0;
    });
    Verify(2.f,TEXT("live glass"),[this,Pilot](){
        if (!Mode->Simulation.IsRunning() || View!=EView::Walk) return false;
        if (!Pilot) return !BenchWidget;
        if (!BenchWidget || !BenchWidget->IsVisible() || !BenchWidget->GetRenderTarget()) return false;
        auto* Target=BenchWidget->GetRenderTarget();
        UE_LOG(LogTemp,Display,TEXT("VECTRA_GLASS %dx%d"),Target->SizeX,Target->SizeY);
        return Target->SizeX>0 && Target->SizeY>0;
    });
    Shot(3.30f,TEXT("LivePanel.png"));
    At(4.1f,[Aim](){Aim(-81.,461.);});
    Shot(5.15f,TEXT("SidePanel.png"));
    At(5.6f,[Aim](){Aim(-75.,391.);});
    Key(6.05f,Remapped54 ? EKeys::ThumbMouseButton : EKeys::E);
    Verify(7.f,TEXT("enter focused screen"),[this,Pilot](){
        return View==EView::Test && Mode->Simulation.IsRunning() &&
            (!Pilot || (BenchWidget && BenchWidget->IsVisible() && BenchWidget->GetRenderTarget()));
    });
    Shot(7.45f,TEXT("FocusPanel.png"));
    Key(8.20f,EKeys::Escape);
    Shot(8.40f,TEXT("RetreatPanel.png"));
    Verify(9.f,TEXT("leave once"),[this](){return !bSettings && View==EView::Walk && Mode->Simulation.IsRunning();});
    Verify(13.10f,TEXT("unchanged sample"),[this](){
        return Mode->Simulation.MeetsSpec() && Mode->Simulation.ChipsFitted()==4 &&
            Mode->Simulation.GetOrder().Lab.LastScore()==18450;
    });
    Shot(13.70f,TEXT("FinalPanel.png"));
    Key(14.f,Remapped54 ? EKeys::ThumbMouseButton : EKeys::E);
    At(15.05f,[this](){
        TestPointer=FVector2D(1224,79); // Centre of the Relay history tab.
        bTestPointer=bTestPress=true;
    });
    Verify(15.42f,TEXT("completed test in Relay history"),[this](){
        return View==EView::Test && bTestLog && LogLayout==0 && Mode->Simulation.HasResult();
    });
    At(15.48f,[this](){ LogPosition=.11f; });
    At(15.60f,[this](){
        TestPointer=FVector2D(700,798);
        bTestPointer=bTestPress=true;
    });
    Verify(16.f,TEXT("locate memory-limited second turn"),[this](){
        const auto& Run=Runs37.Latest;
        return bTestLog && Run.Id && Run.Score==18450 &&
            LogPosition*Vectra::BenchRunTicks>=Vectra::HairpinFirstTick-.001f &&
            LogPosition*Vectra::BenchRunTicks<=Vectra::HairpinLastTick+.001f &&
            FMath::IsNearlyEqual(Run.Sample(LogPosition).Reading.FPS,Run.Hairpin,.001f);
    });
    Shot(16.24f,TEXT("LowPoint.png"));
    At(16.40f,[this](){ bTestPointer=false; });
    Key(16.61f,EKeys::Enter);
    Verify(17.f,TEXT("return to test result"),[this](){
        return View==EView::Test && !bTestLog && Mode->Simulation.HasResult();
    });
    if(Remapped54)
    {
        Verify(17.20f,TEXT("load saved run and pin bindings"),[this](){
            return Walker->Bindings.Relay(EKeys::SpaceBar)==EKeys::K && Walker->Bindings.Relay(EKeys::M)==EKeys::O;
        });
        Key(17.35f,EKeys::M);
        Key(17.64f,EKeys::SpaceBar);
        Verify(17.93f,TEXT("old keys are inactive"),[this](){
            return Runs37.Pin.Id!=Runs37.Latest.Id && !Mode->Simulation.IsRunning();
        });
        Key(18.06f,EKeys::O);
        Verify(18.38f,TEXT("pin saved run"),[this](){return Runs37.Pin.Id==Runs37.Latest.Id && Runs37.Pin.Id;});
        Key(18.55f,EKeys::D);
        Key(18.87f,EKeys::Two);
        Key(19.20f,EKeys::K);
        Verify(19.55f,TEXT("probe gets K exclusively"),[this](){
            return RelayPanel39.Page==2 && RelayPanel39.Running && !Mode->Simulation.IsRunning();
        });
        Key(19.72f,EKeys::K);
        Key(20.01f,EKeys::Escape);
        Verify(20.27f,TEXT("leave probe and stay seated"),[this](){
            return View==EView::Test && !RelayPanel39.Page && !Mode->Simulation.IsRunning();
        });
        Shot(20.35f,TEXT("Controls54Relay.png"));
        Key(20.62f,EKeys::K);
        Key(20.98f,EKeys::K);
        Verify(21.30f,TEXT("repeat Run stays on same test"),[this](){
            return View==EView::Test && Mode->Simulation.IsRunning() && Mode->Simulation.Progress()>0.f;
        });
    }
    At(Remapped54 ? 21.55f : 17.35f,[](){
        UE_LOG(LogTemp,Display,TEXT("VECTRA_MONITOR_PASS"));
        FPlatformMisc::RequestExit(false);
    });
}
#endif
