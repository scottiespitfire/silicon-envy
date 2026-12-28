#include "VectraLab.h"
#if !UE_BUILD_SHIPPING
#include "WorkshopPawn.h"
#include "AfterHoursPhoto.h"
#include "Camera/CameraActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "InputKeyEventArgs.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace Vectra { bool CheckCompanySaveFiles(); }

void AVectraLab::TestCompanySaves()
{
    using namespace Vectra;
    const bool Write=FParse::Param(FCommandLine::Get(),TEXT("VectraSaveWrite"));
    // CompanyFiles routes this flag to SaveGamesQA. Never schedule input
    // against an active company or allow the writer to replace a fixture.
    if (!bAutomated || !FParse::Param(FCommandLine::Get(),TEXT("VectraSaveTest")) ||
        !bTitle || ActiveSlot!=INDEX_NONE || !Walker || !Office || !PlayerOwner || !Mode ||
        (Write && (SlotStatus[0]!=ESaveStatus::Empty || SlotStatus[1]!=ESaveStatus::Empty ||
                   SlotStatus[2]!=ESaveStatus::Empty)))
    {
        UE_LOG(LogTemp,Error,TEXT("Save path failed at isolated company setup"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    // Resolve the offset when scheduling, never inside a timer callback.
    float PhaseOffset=0.f;
    auto At=[this,&PhaseOffset](float Time, TFunction<void()> Fn)
    {
        FTimerHandle Handle;
        GetWorld()->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this,MoveTemp(Fn)),PhaseOffset+Time,false);
    };
    auto Check=[this,&At](float T,const TCHAR* Name,TFunction<bool()> Verify)
    {
        At(T,[this,Name,Verify](){
            if (Verify()) return;
            UE_LOG(LogTemp,Error,TEXT("Save path failed at %s, slot %d title %d menu %d prompt %d, kit %d, cash %d"),
                Name,ActiveSlot,int(bTitle),int(bSettings),int(Confirmation),int(Mode->Simulation.Kit()),Mode->Simulation.Cash());
            FPlatformMisc::RequestExit(false);
        });
    };
    auto Hit=[this,&At](float T,float X,float Y)
    {
        At(T,[this,X,Y](){ bTestPointer=bTestPress=true; TestPointer={X,Y}; });
        At(T+.16f,[this](){ bTestPointer=bTestPress=false; });
    };
    auto Key=[this,&At](float T,FKey K,float Held=.16f)
    {
        At(T,[this,K](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.f));});
        At(T+Held,[this,K](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Released,0.f));});
    };
    auto Escape=[&Key](float T){Key(T,EKeys::Escape,.11f);};
    auto HomeMenu=[this](){
        return bTitle && !bTitleSlots && !bSettings && Mode->bCompanyPaused &&
            ActiveSlot==INDEX_NONE && Confirmation==EPrompt::None;
    };
    auto Picking=[this](bool NewGame,int32 Index){
        return bTitle && bTitleSlots && bTitleNew==NewGame && !bSettings && Mode->bCompanyPaused &&
            ActiveSlot==INDEX_NONE && Confirmation==EPrompt::None && SelectedSlot==Index;
    };
    auto Shot=[&At](float T,FString Name)
    {
        At(T,[Name](){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / Name,false,false); });
    };
#include "ArrivalPlayback.inl"
#include "AlbumPlayback.inl"
    if (FParse::Param(FCommandLine::Get(),TEXT("VectraResumeTest")))
    {
        // Generate a staged first order exclusively in an empty SaveGamesQA
        // profile. Never open or replace a player company for this test.
        if (Write)
        {
            UE_LOG(LogTemp,Error,TEXT("Save path failed at isolated resume setup"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        Check(.20f,TEXT("create staged order in empty test profile"),[this](){
            if (!bTitle || ActiveSlot!=INDEX_NONE || SlotStatus[0]!=ESaveStatus::Empty ||
                SlotStatus[1]!=ESaveStatus::Empty || SlotStatus[2]!=ESaveStatus::Empty) return false;
            FCompanySimulation S;
            if (!S.BuyKit(S.Revision())) return false;
            S.Advance(FCompanySimulation::DeliverySeconds);
            if (!S.Unpack(S.Revision()) || !S.TakeKit(S.Revision()) || !S.SetDown(S.Revision())) return false;
            while (!S.Assembled()) if (!S.FitNext(S.Revision())) return false;
            if (!S.StartBenchmark(S.Revision())) return false;
            S.Advance(FCompanySimulation::BenchmarkSeconds);
            if (!S.MeetsSpec() || !S.LiftCard(S.Revision()) || !S.PackCard(S.Revision()) ||
                !S.PrintLabel(S.Revision()) || !S.TakeLabel(S.Revision()) || !S.ApplyLabel(S.Revision()) ||
                !S.TakeParcel(S.Revision()) || !S.StageBox(S.Revision())) return false;
            FCompanySave Staged;
            Staged.State=S.Snapshot();
            Staged.ReadMail=3;
            Staged.Fasteners=4;
            Staged.bDeskVisited=true;
            Staged.bPatioOpen=true;
            Staged.SavedUtc=FDateTime::UtcNow().ToUnixTimestamp();
            if (!SaveCompany(0,Staged,&Slots[0],ESaveStatus::Empty)) return false;
            OpenTitle();
            return true;
        });
        auto AtDoor=[this](){
            return ActiveSlot==0 && !bTitle && !bSettings && !Mode->bCompanyPaused && !bSaveFailed &&
                View==EView::Walk && Walker && Office && PlayerOwner->GetViewTarget()==Walker.Get() &&
                (Walker->EyeLocation()-Office->GetActorLocation()).Equals(FVector(-295,-32,165),1.) &&
                ShippedPropsMatch(4);
        };
        auto Paid=[](const FCompanySimulation& Sim){
            const auto& Order=Sim.GetOrder();
            const int Last=Sim.ValueCount()-1;
            return Sim.Dispatch()==EDispatch::Collected && Sim.PickupSecondsLeft()==0. &&
                Order.IsShipped() && Order.Quantity==1 && Order.ShippedBoard().MemoryGB==16 &&
                Order.ShippedBoard().Score==18450 && Sim.Cash()==898 && Last>=2 &&
                Sim.CompanyValueAt(Last-2)==824 && Sim.CompanyValueAt(Last-1)==861 &&
                Sim.CompanyValueAt(Last)==898;
        };
        Check(.55f,TEXT("only the staged fixture is present"),[this,HomeMenu](){
            const auto& S=Slots[0].State;
            return HomeMenu() && SelectedSlot==0 && TitleLastSlot==0 &&
                SlotStatus[0]==ESaveStatus::Valid && SlotStatus[1]==ESaveStatus::Empty &&
                SlotStatus[2]==ESaveStatus::Empty && S.Dispatch==EDispatch::Staged &&
                S.PickupRemaining==0. && S.Cash==238 && S.Selection==0 && S.Scores[0]==18450 &&
                Slots[0].Fasteners==4 && Slots[0].bPatioOpen;
        });
        Hit(1.10f,260,547);
        Check(1.72f,TEXT("restore unbooked 16 GB parcel at home"),[this,AtDoor](){
            const auto& Sim=Mode->Simulation;
            return AtDoor() && bPatioOpen && Walker->bBalconyAccess && !Court.GateOpen() &&
                ScrewCount[0]==4 && Sim.Dispatch()==EDispatch::Staged && Sim.PickupSecondsLeft()==0. &&
                Sim.Cash()==238 && !Sim.GetOrder().IsShipped() && Sim.HasResult() &&
                Sim.GetOrder().Lab.Board().MemoryGB==16 && Sim.GetOrder().Lab.LastScore()==18450;
        });
        // Turn toward the front door from the actual spawn, aiming slightly
        // above the parcel. The screenshot records the prompt and E tests it.
        At(1.92f,[this](){Walker->SetLook(-64.f,-36.f);});
        Shot(2.32f,TEXT("Resume.png"));
        Key(3.00f,EKeys::E);
        Check(3.38f,TEXT("book from spawn by looking at the door"),[this,AtDoor](){
            const auto& Sim=Mode->Simulation;
            return AtDoor() && Sim.Dispatch()==EDispatch::Scheduled && Sim.PickupSecondsLeft()>9.4 &&
                Sim.Cash()==238 && !Sim.GetOrder().IsShipped();
        });
        Key(3.70f,EKeys::E);
        Check(8.5f,TEXT("six second pickup no longer settles new orders"),[this](){
            return Mode->Simulation.PickupSecondsLeft()>4. && Mode->Simulation.Cash()==238;
        });
        PhaseOffset+=4.f;
        Check(8.58f,TEXT("repeat interaction cannot collect early or reset pickup"),[this,AtDoor](){
            const auto& Sim=Mode->Simulation;
            return AtDoor() && Sim.Dispatch()==EDispatch::Scheduled && Sim.PickupSecondsLeft()>0. &&
                Sim.PickupSecondsLeft()<.75 && Sim.Cash()==238 && !Sim.GetOrder().IsShipped();
        });
        Check(9.46f,TEXT("one pickup and payment"),[this,AtDoor,Paid](){
            return AtDoor() && Paid(Mode->Simulation) && !Mode->Simulation.AtDestination();
        });
        At(10.f,[this](){Walker->SetLook(0.f,-9.f);});
        Key(10.24f,EKeys::W,.62f);
        Key(11.42f,EKeys::E);
        Key(12.38f,EKeys::Three);
        auto Receipt=[this,Paid](){
            return ActiveSlot==0 && !bTitle && !bSettings && !bSaveFailed && View==EView::Desk &&
                !bDesktop && bOrdersTab && Paid(Mode->Simulation) && ShippedPropsMatch(4);
        };
        Check(13.f,TEXT("paid shipment visible in Orders"),Receipt);
        Key(13.47f,EKeys::S);
        Check(67.35f,TEXT("approach original delivery deadline"),[this,Receipt](){
            return Receipt() && !Mode->Simulation.AtDestination();
        });
        At(67.68f,[this](){Mode->Simulation.Advance(60.f);});
        Check(68.35f,TEXT("still in transit before two minutes"),[this,Receipt](){
            return Receipt() && !Mode->Simulation.AtDestination() && !Mode->Simulation.CanBeginNextOrder();
        });
        Check(69.65f,TEXT("customer receives card without another payment"),[this,Receipt](){
            return Receipt() && Mode->Simulation.AtDestination() && Mode->Simulation.CanBeginNextOrder();
        });
        Shot(70.12f,TEXT("ResumeReceipt.png"));
        Check(71.12f,TEXT("reread and restore paid receipt"),[this,Receipt,Paid](){
            FCompanySave Stored;
            FCompanySimulation Reopened;
            return Receipt() && SaveProgress(true) && LoadCompany(0,Stored)==ESaveStatus::Valid &&
                Stored.State==Mode->Simulation.Snapshot() && Reopened.Restore(Stored.State) &&
                Reopened.AtDestination() && !Reopened.SchedulePickup(Reopened.Revision()) && Paid(Reopened) &&
                Reopened.CanBeginNextOrder() && Reopened.BeginNextOrder(Reopened.Revision()) &&
                Reopened.Tier()==1 && Reopened.Cash()==898 && Reopened.Kit()==EKit::Empty &&
                Reopened.Required(2)==6 && !Reopened.BeginNextOrder(Reopened.Revision());
        });

        // Use the active company for both offers. The separate Restore above
        // exercises the file reader without advancing the player's contract.
        auto Offer=[this,&Check,&Hit](float T,int Tier){
            Hit(T,1200,150);
            Check(T+.39f,TEXT("open Northline follow-up"),[this,Tier](){
                const auto& Sim=Mode->Simulation;
                return View==EView::Desk && bMailOpen && InboxRow==0 && (ReadMail&8) &&
                    Sim.Tier()==Tier-1 && Sim.CanBeginNextOrder();
            });
            Hit(T+.70f,1250,703);
            Check(T+1.10f,TEXT("new contract saved on acceptance"),[this,Tier](){
                const auto& Sim=Mode->Simulation;
                FCompanySave Stored;
                return ActiveSlot==0 && bSupplierTab && !bSaveFailed && ReadMail==1 &&
                    Sim.Tier()==Tier && Sim.GetOrder().Lab.Board().MemoryGB==(Tier==1 ? 24 : 32) &&
                    Sim.Cash()==(Tier==1 ? 898 : 1082) && Sim.PartsCost()==(Tier==1 ? 556 : 600) &&
                    Sim.Required(2)==(Tier==1 ? 6 : 8) && Sim.Kit()==EKit::Empty && Sim.CartTotal()==0 &&
                    !Sim.CanBeginNextOrder() && !Sim.HasResult() && !bRigConnected && !IsSecured() &&
                    LoadCompany(0,Stored)==ESaveStatus::Valid && Stored.State.Tier==Tier &&
                    Stored.State.Selection==Tier && Stored.State.Cash==Sim.Cash() &&
                    Stored.ReadMail==1 && Stored.Fasteners==0 && !Stored.bRigConnected;
            });
        };
        auto ContinueSlot=[this,&Key,&Hit,&Check,HomeMenu](float T,int Tier,int Fasteners){
            Key(T,EKeys::F10);
            Hit(T+.55f,568,737);
            Hit(T+1.05f,922,524);
            Check(T+1.53f,TEXT("title reloads saved fasteners from disk"),[this,Tier,Fasteners,HomeMenu](){
                return HomeMenu() && SelectedSlot==0 && TitleLastSlot==0 &&
                    SlotStatus[0]==ESaveStatus::Valid && Slots[0].State.Tier==Tier &&
                    Slots[0].Fasteners==Fasteners && !Slots[0].bRigConnected &&
                    !ScrewCount[0] && !ScrewCount[1] && !ScrewCount[2];
            });
            Hit(T+1.93f,260,547);
            Check(T+2.51f,TEXT("continue the selected contract on foot"),[this,Tier](){
                return ActiveSlot==0 && !bTitle && !bSettings && !bSaveFailed && View==EView::Walk &&
                    !Mode->bCompanyPaused && Mode->Simulation.Tier()==Tier &&
                    !bRigConnected && DriverStart<0. && ReadMail==1;
            });
        };
        auto ApproachMat=[this,&At,&Key,&Check](float T,bool Tested=false){
            At(T,[this](){Walker->SetLook(90.f,0.f);});
            Key(T+.20f,EKeys::W,2.42f);
            At(T+3.f,[this](){Walker->SetLook(0.f,-25.f);});
            Key(T+3.20f,EKeys::E);
            Check(T+4.10f,TEXT("inspect unsecured 24 GB board instead of lifting it"),[this,Tested](){
                const auto& Sim=Mode->Simulation;
                return View==EView::Lab && GetWorld()->GetTimeSeconds()>=StationReadyAt &&
                    Sim.Tier()==1 && Sim.GetOrder().Lab.Board().MemoryGB==24 && Sim.Cash()==342 &&
                    Sim.ChipsFitted()==6 && Sim.Assembled() && !Sim.IsRunning() && Sim.HasResult()==Tested &&
                    Sim.WasTested(1)==Tested && Sim.Dispatch()==EDispatch::Bench && !bRigConnected && !IsSecured();
            });
        };
        Key(71.58f,EKeys::Home);
        Offer(72.05f,1);
        for (int I=0; I<5; ++I) Key(73.34f+.20f*I,EKeys::A,.09f);
        Key(74.35f,EKeys::B);
        // Walk covers the physical unloading and assembly. Accelerate those
        // commands here, but tighten both screws using actual bench clicks.
        Check(74.87f,TEXT("prepare paid 24 GB kit"),[this](){
            auto& Sim=Mode->Simulation;
            if (!bOrdersTab || Sim.Kit()!=EKit::Ordered || Sim.Cash()!=342) return false;
            Sim.Advance(FCompanySimulation::DeliverySeconds);
            if (!Sim.Unpack(Sim.Revision()) || !Sim.TakeKit(Sim.Revision()) || !Sim.SetDown(Sim.Revision()))
                return false;
            while (!Sim.Assembled()) if (!Sim.FitNext(Sim.Revision())) return false;
            return !ScrewCount[1] && !Sim.Select(2,Sim.Revision());
        });
        Escape(75.22f);
        ApproachMat(75.95f);
        Hit(80.34f,225,496);
        Check(81.00f,TEXT("first 24 GB screw"),[this](){return ScrewCount[1]==1 && DriverStart<0.;});
        Hit(81.19f,904,282);
        auto Partial=[this](){
            const auto& Sim=Mode->Simulation;
            return Sim.Assembled() && Sim.GetOrder().Lab.Selection()==1 && Sim.Cash()==342 &&
                !ScrewCount[0] && ScrewCount[1]==2 && !ScrewCount[2] && DriverStart<0. &&
                !IsSecured() && !bRigConnected && !Sim.IsRunning() && !Sim.HasResult() && !Sim.WasTested(1);
        };
        Check(81.88f,TEXT("stop with two of four screws"),Partial);
        ContinueSlot(82.30f,1,2<<3);
        Check(85.02f,TEXT("restore two screws without auto-tightening"),Partial);
        Key(85.40f,EKeys::W,.62f);
        ApproachMat(86.48f);
        Key(90.87f,EKeys::SpaceBar);
        Check(91.21f,TEXT("partial cooler cannot benchmark"),[this,Partial](){
            return View==EView::Lab && Partial();
        });
        Shot(91.43f,TEXT("ResumeScrews.png"));
        Key(92.20f,EKeys::F);
        Check(92.99f,TEXT("finish the remaining screws before connecting"),[this](){
            return IsSecured() && ScrewCount[1]==4 && DriverStart<0. && !bRigConnected;
        });
        Key(93.13f,EKeys::F);
        Key(93.66f,EKeys::SpaceBar);
        Check(94.53f,TEXT("run restored card after explicit connection"),[this](){
            auto& Sim=Mode->Simulation;
            if (View!=EView::Test || !Sim.IsRunning()) return false;
            Sim.Advance(FCompanySimulation::BenchmarkSeconds);
            return Sim.MeetsSpec() && Sim.GetOrder().Lab.LastScore()==20160;
        });
        // A cached passing score survives reassembly. It cannot imply that
        // the screws for the newly refitted heatsink have been tightened.
        Key(94.90f,EKeys::B);
        const auto Tested24=[this](){
            const auto& Sim=Mode->Simulation;
            return View==EView::Lab && Sim.Fitted()==4 && Sim.MeetsSpec() && !Sim.IsRunning() &&
                Sim.GetOrder().Lab.Selection()==1 && Sim.GetOrder().Lab.LastScore()==20160 &&
                Sim.WasTested(1) && !ScrewCount[0] && !ScrewCount[2];
        };
        Check(95.62f,TEXT("tested card remains connected on bench"),[this,Tested24](){
            return Tested24() && bRigConnected && IsSecured() && DriverStart<0.;
        });
        Key(95.80f,EKeys::U);
        Check(96.11f,TEXT("disconnect before loosening cooler"),[this,Tested24](){
            return Tested24() && !bRigConnected && IsSecured() && DriverStart<0.;
        });
        Key(96.27f,EKeys::U);
        Check(96.80f,TEXT("two screws remain halfway through release"),[this,Tested24](){
            return Tested24() && !bRigConnected && DriverStart>=0. && ScrewCount[1]==2;
        });
        Check(97.31f,TEXT("fully released card still has fans"),[this,Tested24](){
            return Tested24() && !bRigConnected && !ScrewCount[1] && DriverStart<0.;
        });
        Key(97.51f,EKeys::U);
        Check(97.82f,TEXT("only the shroud lifts first"),[this](){
            const auto& Sim=Mode->Simulation;
            return View==EView::Lab && Sim.Fitted()==3 && !ScrewCount[1] && !bRigConnected &&
                !Sim.HasResult() && Sim.WasTested(1);
        });
        Key(98.04f,EKeys::U);
        PhaseOffset+=1.77f;
        Check(96.70f,TEXT("lifting cooler requires fresh thermal material"),[this](){
            const auto& Sim=Mode->Simulation;
            return View==EView::Lab && Sim.Fitted()==2 && !ScrewCount[1] && Prep[1]==1 && PreparingBoard() &&
                !bRigConnected && !Sim.HasResult() && Sim.WasTested(1);
        });
        Key(96.90f,EKeys::F);
        Key(97.32f,EKeys::F);
        PhaseOffset+=.85f;
        Key(96.90f,EKeys::F);
        Key(97.38f,EKeys::F);
        Hit(97.98f,225,496);
        auto Refit=[this](){
            const auto& Sim=Mode->Simulation;
            return Sim.Assembled() && Sim.MeetsSpec() && Sim.GetOrder().Lab.LastScore()==20160 &&
                Sim.Dispatch()==EDispatch::Bench && !ScrewCount[0] && ScrewCount[1]==1 && !ScrewCount[2] &&
                DriverStart<0. && !IsSecured() && !bRigConnected;
        };
        Check(98.66f,TEXT("one screw and cached 24 GB score"),Refit);
        ContinueSlot(98.95f,1,1<<3);
        Check(101.70f,TEXT("cached score must not tighten three missing screws"),Refit);
        Key(102.10f,EKeys::W,.62f);
        ApproachMat(103.20f,true);
        Check(107.48f,TEXT("reopen unfinished cooler with score intact"),Refit);
        Shot(107.68f,TEXT("ResumeCached.png"));
        Key(108.55f,EKeys::F);
        Check(109.53f,TEXT("finish refit without retesting"),[this](){
            return IsSecured() && Mode->Simulation.MeetsSpec() && !bRigConnected;
        });
        Escape(109.90f);
        Key(110.65f,EKeys::E);
        Check(111.13f,TEXT("lift and pay the 24 GB order exactly once"),[this](){
            auto& Sim=Mode->Simulation;
            if (View!=EView::Walk || Sim.Dispatch()!=EDispatch::Carrying || !Sim.PackCard(Sim.Revision()) ||
                !Sim.PrintLabel(Sim.Revision()) || !Sim.TakeLabel(Sim.Revision()) || !Sim.ApplyLabel(Sim.Revision()) ||
                !Sim.TakeParcel(Sim.Revision()) || !Sim.StageBox(Sim.Revision()) || !Sim.SchedulePickup(Sim.Revision()))
                return false;
            Sim.Advance(FCompanySimulation::PickupSeconds);
            return Sim.Cash()==1082 && !Sim.CanBeginNextOrder() && !Sim.SchedulePickup(Sim.Revision());
        });
        ContinueSlot(111.80f,1,4<<3);
        Check(114.60f,TEXT("continue 24 GB in transit before unlocking 32 GB"),[this](){
            auto& Sim=Mode->Simulation;
            if (Sim.Dispatch()!=EDispatch::Collected || Sim.GetOrder().ShippedBoard().MemoryGB!=24 ||
                Sim.Cash()!=1082 || !IsSecured() || Sim.BeginNextOrder(Sim.Revision())) return false;
            Sim.Advance(float(FCompanySimulation::TransitDuration));
            return Sim.Cash()==1082 && Sim.CanBeginNextOrder();
        });
        Key(114.93f,EKeys::W,.62f);
        Key(116.04f,EKeys::E);
        Offer(117.10f,2);
        Shot(118.58f,TEXT("Resume32.png"));
        Key(118.68f,EKeys::A);
        Check(119.12f,TEXT("third job unlocks full list without charging"),[this](){
            const auto& Sim=Mode->Simulation;
            return Sim.CartReady() && Sim.CartTotal()==600 && Sim.Cash()==1082;
        });
        ContinueSlot(119.35f,2,0);
        Check(122.12f,TEXT("continue unlocked 32 GB with no inherited parts or test"),[this](){
            auto& Sim=Mode->Simulation;
            return Sim.Tier()==2 && Sim.GetOrder().Lab.Board().MemoryGB==32 && Sim.Cash()==1082 &&
                Sim.Required(2)==8 && Sim.PartsCost()==600 && Sim.Pieces()==12 && Sim.CartTotal()==600 &&
                Sim.Kit()==EKit::Empty && Sim.Dispatch()==EDispatch::Bench && !Sim.GetOrder().IsShipped() &&
                !Sim.WasTested(0) && !Sim.WasTested(1) && !Sim.WasTested(2) && !Sim.Fitted() &&
                !ScrewCount[0] && !ScrewCount[1] && !ScrewCount[2] && !Sim.BeginNextOrder(Sim.Revision());
        });
        Check(122.55f,TEXT("32 GB reflow starts while off the bench"),[this](){
            auto& Sim=Mode->Simulation;
            if (View!=EView::Walk || !Sim.BuyKit(Sim.Revision())) return false;
            Sim.Advance(FCompanySimulation::DeliverySeconds);
            if (!Sim.Unpack(Sim.Revision()) || !Sim.TakeKit(Sim.Revision()) || !Sim.SetDown(Sim.Revision()))
                return false;
            while(Sim.Fitted()<2) if (!Sim.FitNext(Sim.Revision())) return false;
            ReflowDesign=2;
            ReflowUntil=Sim.ElapsedSeconds()+3.2;
            return Prep[2]==0;
        });
        Check(126.10f,TEXT("completed reflow on foot"),[this](){
            return View==EView::Walk && ReflowDesign==INDEX_NONE && Prep[2]==1;
        });
        ContinueSlot(126.40f,2,1<<13);
        Check(129.15f,TEXT("resume cooled 32 GB board ready for pads"),[this](){
            return Mode->Simulation.Fitted()==2 && Prep[2]==1 && ReflowDesign==INDEX_NONE;
        });
        At(129.60f,[](){UE_LOG(LogTemp,Display,TEXT("VECTRA_RESUME_PASS")); FPlatformMisc::RequestExit(false);});
        return;
    }
    // Cover a live company's patio autosave separately from the timed outdoor
    // route, which deliberately runs without a slot. Both processes use the
    // same bedroom approach. Only the writer ever presses E at either door.
    auto Patio=[this,Write,&At,&Check,&Key](float T)
    {
        const auto OnFoot=[this](double X,double Y,double Z,bool Slider,bool Gate,double Drift=2.)
        {
            if (!Walker || !Office || ActiveSlot!=0 || bTitle || bSettings || bSaveFailed ||
                Mode->bCompanyPaused || View!=EView::Walk || !Walker->IsActorTickEnabled() ||
                PlayerOwner->GetPawn()!=Walker.Get() || PlayerOwner->GetViewTarget()!=Walker.Get()) return false;
            const auto& Sim=Mode->Simulation;
            const FVector Eye=Walker->EyeLocation()-Office->GetActorLocation();
            return FMath::Abs(Eye.X-X)<=Drift && FMath::Abs(Eye.Y-Y)<=18. && FMath::Abs(Eye.Z-Z)<1. &&
                bPatioOpen==Slider && (Slider ? DoorOpen>.96f : DoorOpen<.04f) &&
                Walker->bBalconyAccess==Slider && Court.GateOpen()==Gate && Walker->bCourtAccess==Gate &&
                Sim.Tier()==0 && Sim.Kit()==EKit::Empty && Sim.Cash()==750 && Sim.CartCount(2)==4;
        };
        auto Face=[this,&At,T](float When,float Yaw)
        {
            At(T+When,[this,Yaw](){Walker->SetLook(Yaw,0.f);});
        };
        auto Aim=[this,&At,T](float When,FVector Target)
        {
            At(T+When,[this,Target](){
                const auto Look=(Office->GetActorLocation()+Target-Walker->EyeLocation()).Rotation();
                Walker->SetLook(Look.Yaw,Look.Pitch);
            });
        };
        Check(T+.45f,TEXT("company spawn, rug and slider state"),[this,OnFoot,Write](){
            return OnFoot(-295,-32,165,!Write,false) && Home.RugOffset().Equals(FVector(15,-15,0)) &&
                Home.Layout()==(1|4|16|64) && Walker->DeskX==-15. && bHarborOn &&
                Home.Seats.ConsoleX==-48. && Home.Seats.ConsoleY==-198. && Home.Seats.ConsoleYaw==1. &&
                Home.Seats==Walker->Seats && RadioRig &&
                RadioRig->GetActorTransform().GetRelativeTransform(Office->GetActorTransform()).Equals(Home.ConsoleDelta(Home.Seats),.001) &&
                Kitchen.Snapshot()==0x993 && Kitchen.MugOnTray() && Kitchen.CoffeeReady() && Kitchen.RamenReady();
        });
        Face(.54f,90.f);
        Key(T+.68f,EKeys::W,3.75f);
        Check(T+4.61f,TEXT("reach bedroom in saved company"),[OnFoot,Write](){
            return OnFoot(-295,647,165,!Write,false);
        });
        Face(4.67f,-17.5f);
        Key(T+4.80f,EKeys::W,.56f);
        Face(5.60f,0.f);
        if (!Write)
        {
            // Drive past the slider and keep walking against the closed gate.
            // An open gate would put the player on the lower court instead.
            Key(T+5.73f,EKeys::W,3.12f);
            Check(T+9.15f,TEXT("restored slider admits player but gate blocks movement"),[OnFoot](){
                if (!OnFoot(292,614,165,true,false)) return false;
                UE_LOG(LogTemp,Display,TEXT("VECTRA_PATIO_RESTORED slider=open gate=closed"));
                return true;
            });
            return;
        }
        Key(T+5.73f,EKeys::W,1.27f);
        Check(T+7.20f,TEXT("closed slider stops player"),[OnFoot](){return OnFoot(7,614,165,false,false);});
        Aim(7.30f,{65,623,108});
        Key(T+7.50f,EKeys::E);
        Face(7.76f,0.f);
        Key(T+7.87f,EKeys::W,2.25f);
        // Read the primary before pausing or quitting can force a save.
        Check(T+8.66f,TEXT("slider autosaved during crossing"),[this](){
            FCompanySave Saved;
            return ActiveSlot==0 && !bTitle && !bSettings && !bSaveFailed && bPatioOpen &&
                LoadCompany(0,Saved)==ESaveStatus::Valid && Saved.bPatioOpen &&
                Saved.State.Cart[2]==4 && Saved.State.Cash==750;
        });
        Check(T+10.46f,TEXT("reach gate after autosave"),[OnFoot](){return OnFoot(292,614,165,true,false);});
        Aim(10.61f,{333,616,96});
        Key(T+10.85f,EKeys::E);
        Check(T+11.72f,TEXT("open gate before restarting"),[OnFoot](){return OnFoot(292,614,165,true,true);});
        Face(11.84f,0.f);
        Key(T+12.05f,EKeys::W,1.27f);
        Check(T+13.65f,TEXT("enter lower court before save and exit"),[OnFoot](){
            return OnFoot(548,614,151,true,true,30.);
        });
    };
    // Slot 2 contains a shipped 16 GB retail card. Use the actual slot picker,
    // Studio and Mail in both processes, keeping the patio and delivery slots separate.
    // Stop on the second side at 2.25 s. Keep the patio company's tray and ramen intact.
    constexpr uint8 RestartToast=(9<<3)|2;
    constexpr uint8 RestartDish=1;
    constexpr uint8 RestartCoffee=8;
    auto LoadSlot=[&Key,&Hit,&Check,Picking](float T,int Index)
    {
        Key(T,EKeys::S);
        Hit(T+.45f,302,349+104*Index);
        Check(T+.78f,TEXT("select QA company"),[Picking,Index](){return Picking(false,Index);});
        Hit(T+1.f,215,675);
    };
    // Put the angled desk in the second company only. The first company's
    // original rail, chair and patio checks stay independent.
    const auto Desk54=[](WorkshopMovement::FSeats Seats){
        Seats.CustomDesk=true;
        Seats.DeskX=-62.;
        Seats.DeskY=0.;
        Seats.DeskYaw=37.;
        WorkshopMovement::AlignChair(Seats,0.);
        return Seats;
    };
    auto OpenStudio=[this,&LoadSlot,&Check,&Key,Write,Desk54](float T)
    {
        LoadSlot(T,1);
        Check(T+1.5f,TEXT("resume Studio company"),[this,Write,Desk54](){
            if (ActiveSlot!=1 || bTitle || bSaveFailed || View!=EView::Walk) return false;
            if (Write)
            {
                if(!Home.MoveInReady(3) || !Home.BeginDecor()) return false;
                Home.SetBayOccupant(Walker->EyeLocation()-Office->GetActorLocation());
                const auto Layout54=Desk54(Home.Seating());
                Home.PlaceSeat(Layout54);
                Home.EndDecor(true);
                Walker->Seats=Home.Seats;
                SyncWorkshop();
                FCompanySave Disk54;
                if(Home.Seats!=Layout54 || !Home.ChairTucked() || !SaveProgress(true) ||
                   LoadCompany(1,Disk54)!=ESaveStatus::Valid || Disk54.Work.Seats!=Layout54) return false;
                UE_LOG(LogTemp,Display,TEXT("VECTRA_DESK54_WRITE yaw=37 tucked=1"));
            }
            SetView(EView::Desk);
            return true;
        });
        Key(T+2.45f,EKeys::I);
    };
    const auto DraftSaved=[](const FCompanySave& File){
        return File.State.Dispatch==EDispatch::Collected && File.State.Cash==898 &&
            !FCStringAnsi::Strcmp(File.State.Brand.Company,"Arc") &&
            !FCStringAnsi::Strcmp(File.Work.NextModel,"Neo") && File.Work.NextFinish==2;
    };
    const auto DraftIntact=[this](){
        const auto& S=Mode->Simulation;
        const FProductIdentity Original;
        return ActiveSlot==1 && !bSaveFailed && S.Tier()==0 && S.Cash()==898 &&
            S.GetOrder().IsShipped() && S.GetOrder().HasReference() && S.GetOrder().Reference().Score==18450 &&
            !FCStringAnsi::Strcmp(S.EditionSeller(0),Original.Company) &&
            !FCStringAnsi::Strcmp(S.Brand().Models[0],Original.Models[0]) && S.Brand().Stripe[0]==0 &&
            !FCStringAnsi::Strcmp(S.Brand().Company,"Arc") && !FCStringAnsi::Strcmp(PendingModel,"Neo") && PendingFinish==2;
    };
    if (Write)
    {
        Check(.5f,TEXT("empty slots"),[this,HomeMenu](){
            return HomeMenu() && SlotStatus[0]==ESaveStatus::Empty &&
                SlotStatus[1]==ESaveStatus::Empty && SlotStatus[2]==ESaveStatus::Empty;
        });
        Escape(.71f);
        Check(1.01f,TEXT("Escape on title asks before quitting"),[this](){
            return bTitle && !bTitleSlots && ActiveSlot==INDEX_NONE && Confirmation==EPrompt::Exit;
        });
        Escape(1.17f);
        Check(1.55f,TEXT("cancel title exit"),HomeMenu);
        Shot(1.8f,TEXT("NewGame.png"));
        Hit(2.02f,555,839);
        Check(2.32f,TEXT("version text is not an exit button"),HomeMenu);
        Hit(2.55f,260,547);
        Check(3.f,TEXT("start"),[this](){
            if (ActiveSlot!=0 || bTitle || View!=EView::Walk || Mode->Simulation.Cash()!=750 || !Home.BeginDecor())
                return false;
            Home.PreviewDecor(Home.RugRow,0);
            Home.SetBayOccupant(FVector(-295.,-32.,165.));
            Home.NudgeRug(1,-1);
            Home.RotateDecor();
            Home.PreviewDecor(Home.DeskRow,1);
            Home.PreviewDecor(Home.FloorRow,1);
            Home.PreviewDecor(Home.ChairRow,1);
            auto Moved=Home.Seating();
            Moved.ConsoleX=-48.; Moved.ConsoleY=-198.; Moved.ConsoleYaw=1.;
            Home.PlaceSeat(Moved);
            Kitchen.Restore(0x993);
            bHarborOn=true;
            Home.EndDecor(true);
            Walker->Seats=Home.Seats;
            return Home.Seats==Moved && Home.RugOffset().Equals(FVector(15,-15,0)) &&
                Mode->Simulation.ChangeCart(2,4,Mode->Simulation.Revision());
        });
        Shot(3.56f,TEXT("HomeHUD.png"));
        Check(3.8f,TEXT("automatic save"),[this](){
            FCompanySave S;
            return LoadCompany(0,S)==ESaveStatus::Valid && S.State.Cart[2]==4 && !bSaveFailed;
        });
        Escape(4.f);
        Check(4.3f,TEXT("settings pause"),[this](){ return bSettings && Mode->bCompanyPaused; });
        Shot(4.5f,TEXT("Pause.png"));
        Hit(5.2f,352,738);
        Check(5.5f,TEXT("exit confirmation"),[this](){return Confirmation==EPrompt::Exit;});
        Shot(5.7f,TEXT("Exit.png"));
        Escape(6.35f);
        Check(6.7f,TEXT("cancel exit"),[this](){return Confirmation==EPrompt::None && bSettings;});
        Hit(6.9f,568,737);
        Hit(7.35f,922,524);
        Check(7.7f,TEXT("back to title"),[this,HomeMenu](){
            return HomeMenu() && TitleLastSlot==0 && SlotStatus[0]==ESaveStatus::Valid && Slots[0].State.Cart[2]==4;
        });
        Hit(8.f,260,635);
        Check(8.32f,TEXT("new game prefers the first empty slot"),[Picking](){return Picking(true,1);});
        Hit(8.5f,302,349);
        Check(8.8f,TEXT("selecting an occupied row alone cannot replace it"),[Picking](){return Picking(true,0);});
        Hit(9.f,215,675);
        Check(9.35f,TEXT("replace requires confirmation"),[this](){
            return bTitleSlots && bTitleNew && SelectedSlot==0 && Confirmation==EPrompt::Replace;
        });
        Hit(9.6f,578,518);
        Check(9.91f,TEXT("cancel returns to occupied slot"),[Picking](){return Picking(true,0);});
        Escape(10.12f);
        Check(10.43f,TEXT("Escape from picker preserves original company"),[this,HomeMenu](){
            return HomeMenu() && TitleLastSlot==0 && Slots[0].State.Cart[2]==4;
        });
        Hit(10.65f,260,547);
        PhaseOffset+=1.65f;
        Check(9.4f,TEXT("original cart intact"),[this](){
            return ActiveSlot==0 && Mode->Simulation.CartCount(2)==4 && Vectra::CheckCompanySaveFiles();
        });
        Escape(9.85f);
        Hit(10.3f,568,737);
        Hit(10.8f,922,524);
        OpenStudio(11.35f);
        Check(14.1f,TEXT("shipped card opens a new draft"),[this](){
            return bBrandView && BrandField==1 && !PendingModel[0] && !PendingFinish &&
                Mode->Simulation.Brand()==FProductIdentity{};
        });
        Key(14.35f,EKeys::N);
        Key(14.63f,EKeys::E);
        Key(14.91f,EKeys::O);
        Hit(15.21f,1128,506);
        Key(15.53f,EKeys::Tab);
        Key(15.81f,EKeys::A);
        Key(16.09f,EKeys::R);
        Key(16.37f,EKeys::C);
        Check(16.64f,TEXT("identity unchanged before saving draft"),[this](){
            return bBrandView && BrandField==0 && Mode->Simulation.Brand()==FProductIdentity{} && !PendingModel[0];
        });
        Hit(16.9f,1259,815);
        Check(17.3f,TEXT("Studio saved next model separately from paid card"),[this,DraftIntact,DraftSaved](){
            FCompanySave Saved;
            InstrumentSetup={702,461,2};
            bWindowOpen=true;
            WindowOpen=.5f;
            UpdateInstruments();
            return SaveProgress(true) && !bBrandView && DraftIntact() && LoadCompany(1,Saved)==ESaveStatus::Valid && DraftSaved(Saved);
        });
        Escape(17.5f);
        Escape(18.f);
        Check(18.25f,TEXT("save timed breakfast with paused Studio draft"),[this,DraftSaved](){
            if (ActiveSlot!=1 || !bSettings || !Mode->bCompanyPaused || bSaveFailed) return false;
            Kitchen.Restore(Kitchen.Snapshot(),false,false,RestartToast,RestartCoffee,RestartDish);
            Kitchen.SetPaused(true,bMuted);
            FCompanySave Saved;
            return SaveProgress(true) && LoadCompany(1,Saved)==ESaveStatus::Valid && DraftSaved(Saved) &&
                Saved.Work.Breakfast==RestartToast && Saved.Work.Recipe==RestartDish && Saved.Work.CoffeeProfile==RestartCoffee;
        });
        Hit(18.45f,568,737);
        Hit(18.95f,922,524);
        LoadSlot(19.5f,0);
        PhaseOffset+=11.4f;
        Check(9.45f,TEXT("no draft in patio company"),[this](){
            return ActiveSlot==0 && !PendingModel[0] && !PendingFinish;
        });
        Check(9.47f,TEXT("paid service and furnishings written"),[this](){
            auto& W=Living48;
            return W.Start(4) && W.HandleDoor() && W.Bench(0) && W.Bench(0) &&
                W.Bench(W.Fault()) && W.Bench(0) && W.Bench(0) && W.HandleDoor() &&
                W.Furnish(FLiving48::Lamp) && SaveProgress(true);
        });
        Patio(9.60f);
        PhaseOffset+=14.f;
        Escape(10.f);
        Hit(10.45f,352,738);
        Check(10.85f,TEXT("quit from settings"),[this](){
            if (Confirmation!=EPrompt::Exit || bSaveFailed) return false;
            UE_LOG(LogTemp,Display,TEXT("VECTRA_SAVEWRITE_PASS"));
            return true;
        });
        Hit(11.1f,918,518);
        At(14.f,[](){UE_LOG(LogTemp,Error,TEXT("Save path failed at exit")); FPlatformMisc::RequestExit(false);});
        return;
    }

    Check(.5f,TEXT("fresh process"),[this,HomeMenu,DraftSaved](){
        return HomeMenu() && SlotStatus[0]==ESaveStatus::Valid && SlotStatus[1]==ESaveStatus::Valid &&
            SlotStatus[2]==ESaveStatus::Valid && Slots[0].State.Cart[2]==4 && Slots[1].State.Cash==898 &&
            Slots[1].Work.Breakfast==RestartToast && Slots[1].Work.Recipe==RestartDish && Slots[1].Work.CoffeeProfile==RestartCoffee &&
            DraftSaved(Slots[1]) && !Slots[0].Work.NextModel[0] && !Slots[2].Work.NextModel[0] &&
            Slots[0].bPatioOpen && Slots[2].State.DeliveryElapsed==6. &&
            Slots[0].Work.Living48.Repairs==1 && Slots[0].Work.Living48.Style()==FLiving48::Lamp &&
            Slots[0].Work.Living48.Wallet()==60+Slots[0].Work.Living48.Earnings()-FLiving48::Cost(FLiving48::Lamp);
    });
    Key(.78f,EKeys::S);
    PhaseOffset+=.35f;
    Hit(1.f,302,349);
    Check(1.31f,TEXT("saved games shortcut selects first company"),[Picking](){return Picking(false,0);});
    Hit(1.50f,215,675);
    Patio(1.95f);
    Escape(11.65f);
    Hit(12.17f,568,737);
    Hit(12.69f,922,524);
    Check(13.19f,TEXT("return from restored patio to Continue"),[this,HomeMenu](){
        return HomeMenu() && TitleLastSlot==0 && SlotStatus[0]==ESaveStatus::Valid &&
            Slots[0].bPatioOpen && Slots[0].State.Cart[2]==4;
    });
    Shot(13.72f,TEXT("Continue.png"));
    Hit(14.63f,260,748);
    Check(14.96f,TEXT("settings from saved company menu"),[this](){
        return bTitle && !bTitleSlots && bSettings && !bSettingsKeys && !bSettingsGraphics &&
            Mode->bCompanyPaused && ActiveSlot==INDEX_NONE && SelectedSlot==0;
    });
    Escape(15.15f);
    Check(15.49f,TEXT("settings returns to Continue"),[this,HomeMenu](){
        return HomeMenu() && TitleLastSlot==0 && SelectedSlot==0;
    });
    PhaseOffset+=1.05f;
    Hit(14.63f,260,692);
    PhaseOffset+=14.20f;
    Hit(1.f,302,453);
    Check(1.40f,TEXT("saved games selects paid company before loading"),[Picking](){return Picking(false,1);});
    Shot(1.7f,TEXT("Slots.png"));
    Hit(2.6f,215,675);
    Check(3.f,TEXT("paid company"),[this,DraftIntact](){
        auto& Sim=Mode->Simulation;
        const bool Paid54=DraftIntact() && !bTitle && Sim.Cash()==898 && Sim.GetOrder().HasReference() &&
            Sim.GetOrder().Reference().Score==18450 && ScrewCount[0]==4 && Sim.GetOrder().IsShipped() && Sim.WasTested(0) &&
            !Sim.WasTested(1) && !Sim.WasTested(2) && Sim.Tier()==0 && ReadMail==7 && bWindowOpen && !bPatioOpen &&
            InstrumentSetup==Vectra::FRailSetup{702,461,2} && WindowOpen==.5f && RailParts[0].IsValid() &&
            RailParts[0]->GetRelativeLocation().Y==214. && RailParts[1].IsValid() &&
            RailParts[1]->GetRelativeLocation().Y==461. &&
            !Sim.SchedulePickup(Sim.Revision()) && !Sim.LiftCard(Sim.Revision()) && Sim.Cash()==898;
        if(Paid54) UE_LOG(LogTemp,Display,TEXT("VECTRA_PAYMENT54_RESTART_PASS repeatPickup=blocked balance=%d"),Sim.Cash());
        return Paid54;
    });
    Check(3.10f,TEXT("second side resumes with saved coffee profile"),[this,DraftIntact](){
        // About half a second of actual kitchen time since loading. Allow frame
        // jitter, but reject a reset, a frozen timer or elapsed time on the title.
        const uint8 ToastCode=Kitchen.BreakfastSnapshot();
        if (!DraftIntact() || Kitchen.CoffeeProfile()!=RestartCoffee || Kitchen.Recipe()!=RestartDish || (ToastCode&7)!=(RestartToast&7) ||
            ToastCode<=RestartToast || ToastCode>RestartToast+4*8) return false;
        UE_LOG(LogTemp,Display,TEXT("VECTRA_BREAKFAST_RESTART_PASS"));
        // Clear the test serving before the later Studio and Mail visits.
        Kitchen.Restore(Kitchen.Snapshot());
        return true;
    });
    // From spawn, walk to the restored chair and use the computer via E.
    // Check the seated camera in desk-local coordinates, then walk out via
    // the bedroom doorway without moving the chair or resetting the pawn.
    Check(3.25f,TEXT("angled desk and tucked chair survive process restart"),[this,Desk54](){
        const auto& Saved=Slots[1].Work.Seats;
        return Saved==Desk54(Saved) && Home.Seats==Saved && Walker->Seats==Saved &&
            Home.ChairTucked() && Home.MoveInReady(3) && !Home.SpinChair(bReducedMotion) &&
            (Walker->EyeLocation()-Office->GetActorLocation()).Equals(FVector(-295,-32,165),1.);
    });
    At(3.38f,[this](){Walker->SetLook(0.f,0.f);});
    Key(3.55f,EKeys::W,.53f);
    Check(4.38f,TEXT("reach restored chair on foot"),[this](){
        const FVector Here=Walker->EyeLocation()-Office->GetActorLocation();
        const FRotator To=(Home.DeskPose().TransformPosition({20.,-14.,111.})-Here).Rotation();
        Walker->SetLook(To.Yaw,To.Pitch);
        return View==EView::Walk && WorkshopMovement::ChairInReach(Home.Seats.Swivel(),Here.X,Here.Y) &&
            Here.X> -205. && Here.X< -175. && !Home.Seats.Swivel().Hits(Here.X,Here.Y);
    });
    Key(4.60f,EKeys::E);
    Check(5.54f,TEXT("sit at restored computer"),[this](){
        const FTransform Desk=Home.DeskPose()*Office->GetActorTransform();
        return View==EView::Desk && bDesktop && ViewCamera && PlayerOwner->GetViewTarget()==ViewCamera.Get() &&
            Home.ChairTucked() && ViewCamera->GetActorLocation().Equals(Desk.TransformPosition({-42.,-14.,111.}),.1) &&
            ViewCamera->GetActorQuat().Equals(Desk.GetRotation(),.001);
    });
    Escape(5.74f);
    Check(6.43f,TEXT("stand without displacing restored chair"),[this](){
        Walker->SetLook(0.f,0.f);
        return View==EView::Walk && !bSettings && Walker->IsActorTickEnabled() &&
            PlayerOwner->GetViewTarget()==Walker.Get() && Home.ChairTucked() && Home.Seats==Walker->Seats;
    });
    Key(6.57f,EKeys::S,.53f);
    At(7.39f,[this](){Walker->SetLook(90.f,0.f);});
    Key(7.55f,EKeys::W,3.75f);
    Check(11.60f,TEXT("leave desk through bedroom doorway"),[this,DraftIntact](){
        const FVector Here=Walker->EyeLocation()-Office->GetActorLocation();
        if(View!=EView::Walk || !DraftIntact() || !Home.ChairTucked() || Home.Seats!=Slots[1].Work.Seats ||
            FMath::Abs(Here.X+295.)>14. || FMath::Abs(Here.Y-647.)>2.) return false;
        UE_LOG(LogTemp,Display,TEXT("VECTRA_DESK54_RESTART_PASS yaw=37 tucked=1 seated=1 stood=1 exit=%s"),*Here.ToString());
        return true;
    });
    PhaseOffset+=8.6f;
    Escape(3.25f);
    Hit(3.7f,568,737);
    Hit(4.15f,922,524);
    Key(4.63f,EKeys::S);
    PhaseOffset+=.5f;
    Hit(4.65f,304,555);
    Check(4.95f,TEXT("third company selected"),[Picking](){return Picking(false,2);});
    Hit(5.1f,229,675);
    Check(5.5f,TEXT("resume delivery"),[this](){
        const auto& Sim=Mode->Simulation;
        return ActiveSlot==2 && !PendingModel[0] && !PendingFinish && Sim.DeliverySecondsLeft()>7.8 && Sim.DeliverySecondsLeft()<=9. &&
            Sim.Cash()==238 && ReadMail==3 && bPatioOpen && !bWindowOpen && Parcel->IsHidden();
    });
    Escape(5.8f);
    Check(7.f,TEXT("paused timer"),[this](){
        return bSettings && Mode->Simulation.DeliverySecondsLeft()==FCompanySimulation::DeliverySeconds-Slots[2].State.DeliveryElapsed;
    });
    Escape(7.25f);
    Check(16.4f,TEXT("parcel arrival"),[this](){
        return ActiveSlot==2 && Mode->Simulation.Kit()==EKit::Delivered && !Parcel->IsHidden() && !bSaveFailed;
    });
    Escape(16.55f);
    Hit(17.f,568,737);
    Hit(17.5f,922,524);
    Key(18.f,EKeys::N);
    PhaseOffset+=.5f;
    Hit(18.f,302,349);
    Check(18.30f,TEXT("new game shortcut opens replacement picker"),[Picking](){return Picking(true,0);});
    Hit(18.45f,215,675);
    Check(18.76f,TEXT("full picker cannot silently overwrite"),[this](){
        return Confirmation==EPrompt::Replace && SelectedSlot==0 && ActiveSlot==INDEX_NONE;
    });
    Hit(18.95f,928,513);
    Check(19.45f,TEXT("confirmed replacement isolated"),[this](){
        FCompanySave A,B,C;
        return !bTitle && ActiveSlot==0 && Mode->Simulation.CartTotal()==0 && Mode->Simulation.Cash()==750 &&
            LoadCompany(0,A)==ESaveStatus::Valid && A.State.Cart[2]==0 && !A.bPatioOpen &&
            LoadCompany(1,B)==ESaveStatus::Valid && B.State.Cash==898 && B.State.Dispatch==EDispatch::Collected &&
            LoadCompany(2,C)==ESaveStatus::Valid && C.State.Kit==EKit::Delivered && C.State.Cash==238;
    });
    // Prepare a packed card, return through the title and verify the rebuilt
    // prop. A double-click on View tracking cannot also print a label.
    Check(19.85f,TEXT("packed setup"),[this](){
        auto& S=Mode->Simulation;
        if (!S.BuyKit(S.Revision())) return false;
        S.Advance(FCompanySimulation::DeliverySeconds);
        if (!S.Unpack(S.Revision()) || !S.TakeKit(S.Revision()) || !S.SetDown(S.Revision())) return false;
        while (!S.Assembled()) if (!S.FitNext(S.Revision())) return false;
        if (!S.StartBenchmark(S.Revision())) return false;
        S.Advance(FCompanySimulation::BenchmarkSeconds);
        return S.LiftCard(S.Revision()) && S.PackCard(S.Revision());
    });
    Escape(20.25f);
    Hit(20.70f,568,737);
    Hit(21.15f,922,524);
    Check(21.65f,TEXT("Continue targets the latest of three companies"),[this,HomeMenu](){
        return HomeMenu() && TitleLastSlot==0 && SelectedSlot==0 && Slots[0].State.Dispatch==EDispatch::Packed;
    });
    Hit(22.05f,260,547);
    Check(22.45f,TEXT("resume packed GPU"),[this](){
        if (ActiveSlot!=0 || ScrewCount[0]!=4 || Mode->Simulation.Dispatch()!=EDispatch::Packed || !ShippedPropsMatch(4)) return false;
        SetView(EView::Desk);
        return true;
    });
    Hit(23.40f,193,326);
    Hit(23.89f,1265,691);
    Hit(24.23f,1265,691);
    Check(24.5f,TEXT("tracking double click"),[this](){
        return bOrdersTab && Mode->Simulation.Dispatch()==EDispatch::Packed;
    });
    Hit(24.7f,1265,671);
    Check(25.1f,TEXT("resume and print"),[this](){
        return Mode->Simulation.Dispatch()==EDispatch::Printed && ShippedPropsMatch(4) && SaveProgress(true);
    });
    // Simulate a different session advancing this slot. Do not overwrite it.
    Check(25.45f,TEXT("stale writer"),[this](){
        FCompanySave Other=Slots[0];
        Other.ReadMail=7;
        Other.SavedUtc+=3;
        return SaveCompany(0,Other) && !SaveProgress(true) && bSaveFailed;
    });
    Escape(25.7f);
    Escape(25.95f);
    Escape(26.3f);
    Hit(26.75f,568,738);
    Hit(27.25f,928,518);
    Check(27.55f,TEXT("save conflict notice"),[this](){return Confirmation==EPrompt::FailedMenu;});
    Hit(27.8f,800,574);
    Check(28.1f,TEXT("discard confirmation"),[this](){return Confirmation==EPrompt::DiscardMenu;});
    Hit(28.4f,927,521);
    Check(28.8f,TEXT("preserve external changes"),[this](){
        return bTitle && ActiveSlot==INDEX_NONE && Slots[0].ReadMail==7 &&
            Slots[0].State.Dispatch==EDispatch::Printed && Slots[1].State.Cash==898;
    });
    // Leave the paid fixture untouched until the original isolation checks finish.
    OpenStudio(29.25f);
    Check(32.f,TEXT("draft reopened after process restart"),[this,DraftIntact](){
        return DraftIntact() && bBrandView && BrandField==1 &&
            !FCStringAnsi::Strcmp(BrandDraft.Models[0],"Neo") && BrandDraft.Stripe[0]==2;
    });
    Shot(32.2f,TEXT("StudioResumed.png"));
    Hit(32.84f,1128,361);
    Key(33.15f,EKeys::X);
    Key(33.46f,EKeys::Right);
    Check(33.75f,TEXT("second edit is a preview"),[this,DraftIntact](){
        return DraftIntact() && !FCStringAnsi::Strcmp(BrandDraft.Models[0],"X") && BrandDraft.Stripe[0]==3;
    });
    Escape(34.f);
    Check(34.4f,TEXT("cancel keeps saved draft"),[this,DraftIntact](){
        if (!bDesktop || bBrandView || !DraftIntact()) return false;
        auto& S=Mode->Simulation;
        if (!S.AtDestination()) S.Advance(float(S.EffectiveTransitDuration()));
        return S.CanBeginNextOrder();
    });
    Hit(34.85f,1265,145);
    Check(35.23f,TEXT("next offer in Mail"),[this](){return bMailOpen && InboxRow==0;});
    Hit(35.59f,1265,703);
    const auto Accepted=[this](){
        const auto& S=Mode->Simulation;
        const FProductIdentity Original;
        FCompanySave Saved;
        return ActiveSlot==1 && !bSaveFailed && !PendingModel[0] && !PendingFinish &&
            S.JobIndex()==1 && S.Tier()==1 && S.GetOrder().Lab.Board().MemoryGB==24 &&
            S.Cash()==898 && S.Kit()==EKit::Empty && !S.CartTotal() && !S.CanBeginNextOrder() &&
            !FCStringAnsi::Strcmp(S.EditionSeller(0),Original.Company) &&
            !FCStringAnsi::Strcmp(S.Brand().Models[0],Original.Models[0]) && S.Brand().Stripe[0]==0 &&
            !FCStringAnsi::Strcmp(S.Brand().Company,"Arc") && !FCStringAnsi::Strcmp(S.Brand().Models[1],"Neo") &&
            S.Brand().Stripe[1]==2 && LoadCompany(1,Saved)==ESaveStatus::Valid &&
            Saved.State.Brand==S.Brand() && Saved.State.Tier==1 && !Saved.Work.NextModel[0] && !Saved.Work.NextFinish;
    };
    Check(36.f,TEXT("Mail applies draft once without checkout"),[this,Accepted](){return bSupplierTab && Accepted();});
    Escape(36.35f);
    Escape(36.60f);
    Escape(36.85f);
    Hit(37.3f,568,737);
    Hit(37.8f,922,524);
    OpenStudio(38.35f);
    Check(41.16f,TEXT("accepted identity survives second reload"),[this,Accepted](){
        return Accepted() && bBrandView && BrandField==0 && BrandDraft==Mode->Simulation.Brand();
    });
    Shot(41.4f,TEXT("StudioAccepted.png"));
    At(42.15f,[](){
        UE_LOG(LogTemp,Display,TEXT("VECTRA_STUDIO_RESTART_PASS"));
        UE_LOG(LogTemp,Display,TEXT("VECTRA_SAVEREAD_PASS"));
        FPlatformMisc::RequestExit(false);
    });
}
#endif
