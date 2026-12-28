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
    const bool Pilot=FParse::Param(FCommandLine::Get(),TEXT("VectraWidgetPilot"));
    auto At=[this](float Time,TFunction<void()> Fn)
    {
        FTimerHandle Handle;
        GetWorld()->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(this,MoveTemp(Fn)),Time,false);
    };
    auto Verify=[this,&At](float Time,const TCHAR* Label,TFunction<bool()> Fn)
    {
        At(Time,[Label,Fn](){
            if (Fn()) return;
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
    Key(6.05f,EKeys::E);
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
    Key(14.f,EKeys::E);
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
    At(17.35f,[](){
        UE_LOG(LogTemp,Display,TEXT("VECTRA_MONITOR_PASS"));
        FPlatformMisc::RequestExit(false);
    });
}
#endif
