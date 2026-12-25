#include "VectraLab.h"

#if !UE_BUILD_SHIPPING
#include "WorkshopPawn.h"
#include "MayaFixture.h"
#include "LocalNews.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
    // A real Home company can spend the entire balance after the third sale.
    bool SpendMayaProceeds(Vectra::FCompanySimulation& Company)
    {
        constexpr int LastBasket[]={0,1,4,1,1};
        for (int Basket=0; Basket<4; ++Basket)
        {
            for (int I=0; I<Vectra::GoodCount; ++I)
            {
                const int Packs=Basket<3 ? 9 : LastBasket[I];
                if (Packs && !Company.ChangeGrocery(I,Packs,Company.Revision())) return false;
            }
            if (Company.GroceryTotal()!=(Basket<3 ? 387 : 91) || !Company.BuyGroceries(Company.Revision()))
                return false;
            Company.Advance(Vectra::FCompanySimulation::DeliverySeconds);
            if (!Company.CollectGroceries(Company.Revision())) return false;
        }
        return Company.Cash()==0 && Company.GroceryBudget()==0 && Company.PairUnlocked();
    }
}

void AVectraLab::TestFounder()
{
    using namespace Vectra;
    if (!Mode || !Walker || !Office || !PlayerOwner || !bAutomated || ActiveSlot!=INDEX_NONE)
    {
        UE_LOG(LogTemp,Error,TEXT("Founder path failed at isolated setup"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    const auto Passed=MakeShared<bool>(true);
    auto At=[this](float Time,TFunction<void()> Fn){
        FTimerHandle Handle;
        GetWorld()->GetTimerManager().SetTimer(Handle,
            FTimerDelegate::CreateWeakLambda(this,MoveTemp(Fn)),Time,false);
    };
    auto Check=[this,&At,Passed](float Time,const TCHAR* Stage,TFunction<bool(FCompanySimulation&)> Expect){
        At(Time,[this,Time,Passed,Stage,Expect](){
            auto& S=Mode->Simulation;
            if (!bTitle && !bSettings && ActiveSlot==INDEX_NONE && Expect(S)) return;
            *Passed=false;
            UE_LOG(LogTemp,Error,TEXT("Founder path failed at %s (t %.2f, view %d, tier %d, cash %d, quote %d, active %d, paid %d)"),
                Stage,Time,int32(View),S.Tier(),S.Cash(),PairChoice,S.Pairs().Active,S.Pairs().Completed());
        });
    };
    auto Key=[this,&At](float Time,FKey K){
        At(Time,[this,K](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.f));});
        At(Time+.12f,[this,K](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Released,0.f));});
    };
    auto Click=[this,&At](float Time,double X,double Y){
        At(Time,[this,X,Y](){bTestPointer=bTestPress=true; TestPointer=FVector2D(X,Y);});
        At(Time+.16f,[this](){bTestPointer=bTestPress=false;});
    };
    auto Shot=[&At](float Time,FString Name){
        At(Time,[Name](){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);});
    };
    const auto Edited=[](const FProductIdentity& Brand){
        return Brand.Valid() && FCStringAnsi::Strcmp(Brand.Company,"Apex")==0 &&
            FCStringAnsi::Strcmp(Brand.Models[0],"Nova")==0 && Brand.Stripe[0]==1 &&
            Brand.Stripe[1]==0 && Brand.Stripe[2]==0;
    };
    const auto Reopen=[Edited](FCompanySimulation& S,const FCompanySnapshot& Saved){
        return S.Restore(Saved) && S.Snapshot()==Saved && Edited(S.Brand());
    };
    const auto AtOffers=[this,Edited](const FCompanySimulation& S){
        return View==EView::Desk && !bDesktop && !bBrandView && bOrdersTab && bPairView &&
            S.PairUnlocked() && S.Tier()==2 && S.GetOrder().ShippedBoard().MemoryGB==32 && Edited(S.Brand());
    };

    At(.38f,[this](){
        const FVector Origin=Office->GetActorLocation();
        Walker->SetActorLocation(Origin+FVector(-165,-32,90));
        const auto Facing=(Origin+FVector(20,-14,111)-Walker->EyeLocation()).Rotation();
        Walker->SetLook(Facing.Yaw,Facing.Pitch);
    });
    Key(.74f,EKeys::E);
    Check(1.58f,TEXT("new company at home PC"),[this](const FCompanySimulation& S){
        return View==EView::Desk && bDesktop && S.Cash()==750 && S.Brand()==FProductIdentity{} && !S.PairUnlocked();
    });
    Key(1.76f,EKeys::I);
    Check(2.10f,TEXT("edit company first"),[this](const FCompanySimulation& S){
        return bBrandView && BrandField==0 && BrandDraft==S.Brand();
    });
    Key(2.24f,EKeys::A); Key(2.51f,EKeys::P); Key(2.78f,EKeys::E); Key(3.05f,EKeys::X);
    Key(3.38f,EKeys::Tab);
    Key(3.72f,EKeys::N); Key(3.99f,EKeys::O); Key(4.26f,EKeys::V); Key(4.53f,EKeys::A);
    Click(4.90f,1030,505);
    Check(5.21f,TEXT("names and stripe stay in preview"),[this,Edited](const FCompanySimulation& S){
        return bBrandView && Edited(BrandDraft) && S.Brand()==FProductIdentity{} && S.Cash()==750;
    });
    Shot(5.35f,TEXT("Creator.png"));
    Key(6.03f,EKeys::Enter);
    Check(6.40f,TEXT("commit the free identity"),[this,Reopen](FCompanySimulation& S){
        return bDesktop && !bBrandView && S.Cash()==750 && S.Kit()==EKit::Empty && Reopen(S,S.Snapshot());
    });

    // Branch twice from the same accepted Maya company, one funded and one
    // with no cash. A quote and a signature must stay separate actions.
    const auto Referral=MakeShared<FCompanySnapshot>();
    Check(6.71f,TEXT("three approved designs preserve identity"),[Referral,Reopen](FCompanySimulation& S){
        FCompanySimulation Prepared;
        if (!PrepareMayaReferral(Prepared,S.Brand())) return false;
        *Referral=Prepared.Snapshot();
        return Reopen(S,*Referral) && S.Cash()==1252 && S.Pairs()==FPairOrders{};
    });
    Key(7.04f,EKeys::Three);
    Check(7.42f,TEXT("Orders shows both buyers"),[this,AtOffers](const FCompanySimulation& S){
        return AtOffers(S) && PairChoice==INDEX_NONE && S.Pairs().CanStart(PairCedar,S.Cash()) &&
            S.Pairs().CanStart(PairDrift,S.Cash());
    });
    Shot(7.61f,TEXT("Referrals.png"));
    Click(8.33f,344,300);
    Check(8.62f,TEXT("review Cedar for free"),[this,AtOffers](const FCompanySimulation& S){
        return AtOffers(S) && PairChoice==PairCedar && S.Pairs()==FPairOrders{} && S.Cash()==1252;
    });
    Key(8.79f,EKeys::BackSpace);
    Check(9.08f,TEXT("cancel retains the slot"),[this](const FCompanySimulation& S){
        return PairChoice==INDEX_NONE && S.Pairs()==FPairOrders{} && S.Cash()==1252;
    });
    Key(9.25f,EKeys::Two);
    Check(9.55f,TEXT("review film without signing"),[this](const FCompanySimulation& S){
        return PairChoice==PairDrift && S.Cash()==1252 && S.Pairs()==FPairOrders{};
    });
    Click(9.74f,1165,717);
    const auto FilmRunning=[AtOffers](const FCompanySimulation& S){
        return AtOffers(S) && S.Pairs().Active==PairDrift && !S.Pairs().Completed() && S.Cash()==112 &&
            !S.Pairs().Ready(S.ElapsedSeconds()) && !S.Pairs().Available(PairJon);
    };
    Check(10.08f,TEXT("one Drift debit"),FilmRunning);
    Key(10.23f,EKeys::One);
    Key(10.57f,EKeys::P);
    Check(10.90f,TEXT("busy slot rejects another bid and early pickup"),[Reopen,FilmRunning](FCompanySimulation& S){
        S.Advance(28.f);
        return FilmRunning(S) && Reopen(S,S.Snapshot()) && FilmRunning(S);
    });
    Shot(11.27f,TEXT("PairRun.png"));
    Check(12.03f,TEXT("production waits for pickup after a time skip"),[AtOffers,Reopen](FCompanySimulation& S){
        S.Advance(40.f);
        return Reopen(S,S.Snapshot()) && AtOffers(S) && S.Pairs().Ready(S.ElapsedSeconds()) &&
            S.Cash()==112 && S.Pairs().Completed()==0;
    });
    Key(12.44f,EKeys::P);
    Check(12.74f,TEXT("keyboard pickup credits Drift"),[AtOffers](const FCompanySimulation& S){
        return AtOffers(S) && S.Cash()==1512 && S.Pairs().Completed()==1 && S.Pairs().Last==PairDrift;
    });
    Click(12.93f,1165,717);
    Check(13.26f,TEXT("film pays once and closes"),[AtOffers,Reopen](FCompanySimulation& S){
        return AtOffers(S) && S.Cash()==1512 && S.Pairs().Completed()==1 && S.Pairs().Last==PairDrift &&
            !S.Pairs().Available(PairDrift) && S.Pairs().Available(PairCedar) && Reopen(S,S.Snapshot());
    });
    Check(13.36f,TEXT("news follows paid Drift receipt"),[this](const FCompanySimulation& S){
        const double Air=LocalNews::FirstAiring(S.Pairs().LastPaidAt);
        return Home.NewsCaption(WorldTime(Air)).Contains(TEXT("Drift Animation")) &&
            Home.NewsCaption(WorldTime(Air+78.)).Contains(TEXT("2 cards")) &&
            !Home.NewsCaption(WorldTime(Air)).Contains(TEXT("Apex"));
    });
    Shot(13.41f,TEXT("PairPaid.png"));

    Key(14.12f,EKeys::Home);
    Check(14.48f,TEXT("reopen a zero cash company"),[this,Referral,Reopen](FCompanySimulation& S){
        FCompanySimulation Low;
        return bDesktop && Low.Restore(*Referral) && SpendMayaProceeds(Low) && Reopen(S,Low.Snapshot());
    });
    Key(14.73f,EKeys::Three);
    Key(15.11f,EKeys::One);
    Key(15.45f,EKeys::Enter);
    Check(15.75f,TEXT("unfunded Cedar signature blocked"),[this,AtOffers](const FCompanySimulation& S){
        return AtOffers(S) && PairChoice==PairCedar && S.Cash()==0 && S.Pairs()==FPairOrders{};
    });
    Click(15.91f,344,448);
    Click(16.26f,1165,717);
    Check(16.55f,TEXT("unfunded Drift click blocked"),[this,AtOffers](const FCompanySimulation& S){
        return AtOffers(S) && PairChoice==PairDrift && S.Cash()==0 && S.Pairs()==FPairOrders{};
    });
    Key(16.70f,EKeys::Three);
    Check(17.03f,TEXT("Jon offers a zero deposit"),[this,AtOffers](const FCompanySimulation& S){
        return AtOffers(S) && PairChoice==PairJon && S.Pairs().CanStart(PairJon,0) && S.Cash()==0;
    });
    Shot(17.20f,TEXT("PairAdvance.png"));
    Key(17.95f,EKeys::Enter);
    Check(18.35f,TEXT("finance without creating spendable cash"),[AtOffers,Reopen](FCompanySimulation& S){
        if (!AtOffers(S) || S.Pairs().Active!=PairJon || S.Cash()!=0 || !Reopen(S,S.Snapshot())) return false;
        S.Advance(61.f);
        return S.Pairs().Ready(S.ElapsedSeconds()) && S.Cash()==0;
    });
    Click(18.91f,1165,717);
    Check(19.20f,TEXT("pointer pickup credits Cedar after Jon's fee"),[AtOffers](const FCompanySimulation& S){
        return AtOffers(S) && S.Cash()==164 && S.Pairs().Completed()==1 && S.Pairs().Last==PairJon;
    });
    Key(19.40f,EKeys::P);
    Check(19.82f,TEXT("Jon is repaid once and six optional repeats remain"),[AtOffers,Reopen](FCompanySimulation& S){
        const auto& Jobs=S.Pairs();
        return AtOffers(S) && Jobs.Completed()==1 && Jobs.CedarPaid==1 && Jobs.JonPaid==1 &&
            Jobs.Last==PairJon && Jobs.RepeatsLeft()==6 && Jobs.CanStart(PairJon,S.Cash()) &&
            Jobs.Available(PairDrift) && !Jobs.CanStart(PairDrift,S.Cash()) && S.Cash()==164 && S.CompanyValue()==164 && Reopen(S,S.Snapshot());
    });
    Check(19.96f,TEXT("Jon finances Cedar without becoming the buyer"),[this](const FCompanySimulation& S){
        const double Air=LocalNews::FirstAiring(S.Pairs().LastPaidAt);
        return Home.NewsCaption(WorldTime(Air)).Contains(TEXT("Cedar College")) &&
            !Home.NewsCaption(WorldTime(Air)).Contains(TEXT("Jon"));
    });
    // Inspect the same edition in the physical workshop after restoring an
    // independent company, with a production-ready board and no live slot.
    Check(20.22f,TEXT("branded sample on the bench"),[this,Edited](FCompanySimulation& S){
        FCompanySimulation First;
        if (!First.SetBrand(S.Brand(),First.Revision()) || !First.BuyKit(First.Revision())) return false;
        First.Advance(FCompanySimulation::DeliverySeconds);
        if (!First.Unpack(First.Revision()) || !First.TakeKit(First.Revision()) ||
            !First.SetDown(First.Revision())) return false;
        for(int Part=1; Part<First.Pieces(); ++Part) if (!First.FitNext(First.Revision())) return false;
        if (!S.Restore(First.Snapshot()) || !Edited(S.Brand())) return false;
        SetView(EView::Walk);
        ScrewCount[0]=4;
        SetView(EView::Lab);
        return S.Assembled() && IsSecured();
    });
    Shot(21.46f,TEXT("BrandedCard.png"));
    At(22.0f,[this](){ ConnectRig(); });
    At(22.83f,[this](){ StartTest(); });
    Check(23.94f,TEXT("benchmark with branded sample"),[this](const FCompanySimulation& S){
        return View==EView::Test && S.IsRunning();
    });
    Shot(24.12f,TEXT("BrandedTest.png"));
    // Exercise the real Studio controls across the family boundary. Keep the
    // original 8 GB issuer and finish when the 16 GB product goes to market.
    Check(24.95f,TEXT("two accepted gamer orders"),[this](FCompanySimulation& S){
        auto Gamer=FCompanySimulation::NewCompany();
        for (int32 Item=0; Item<EquipmentCount; ++Item)
            if (!Gamer.PurchaseEquipment(Item,Gamer.Revision())) return false;
        for (int32 Job=0; Job<StarterCount; ++Job)
        {
            if (!Gamer.BuyKit(Gamer.Revision())) return false;
            Gamer.Advance(FCompanySimulation::DeliverySeconds);
            if (!Gamer.Unpack(Gamer.Revision()) || !Gamer.TakeKit(Gamer.Revision()) ||
                !Gamer.SetDown(Gamer.Revision())) return false;
            for (int32 Part=1; Part<Gamer.Pieces(); ++Part)
                if (!Gamer.FitNext(Gamer.Revision())) return false;
            if (!Gamer.StartBenchmark(Gamer.Revision())) return false;
            Gamer.Advance(FCompanySimulation::BenchmarkSeconds);
            if (!Gamer.LiftCard(Gamer.Revision()) || !Gamer.ReturnCard(Gamer.Revision()) ||
                !Gamer.LiftCard(Gamer.Revision()) || !Gamer.PackCard(Gamer.Revision()) ||
                !Gamer.PrintLabel(Gamer.Revision()) || !Gamer.TakeLabel(Gamer.Revision()) ||
                !Gamer.ApplyLabel(Gamer.Revision()) || !Gamer.TakeParcel(Gamer.Revision()) ||
                !Gamer.StageBox(Gamer.Revision()) || !Gamer.SchedulePickup(Gamer.Revision())) return false;
            Gamer.Advance(FCompanySimulation::PickupSeconds);
            Gamer.Advance(120.f);
            if (!Gamer.AtDestination() || (!Job && !Gamer.BeginNextOrder(Gamer.Revision()))) return false;
        }
        if (!S.Restore(Gamer.Snapshot()) || S.Tier()!=1 || !S.CanBeginNextOrder()) return false;
        bRigConnected=false;
        SetView(EView::Desk);
        return true;
    });
    Key(25.98f,EKeys::I);
    Key(26.35f,EKeys::X);
    Key(26.66f,EKeys::Right);
    Key(26.99f,EKeys::Escape);
    Check(27.26f,TEXT("discard draft without changing sold model"),[this](const FCompanySimulation& S){
        return bDesktop && !bBrandView && !PendingModel[0] && S.Brand().Stripe[1]==0;
    });
    Key(27.49f,EKeys::I);
    Key(27.85f,EKeys::A);
    Key(28.12f,EKeys::R);
    Key(28.39f,EKeys::C);
    Click(28.75f,1128,506);
    Key(29.01f,EKeys::Right);
    Shot(29.32f,TEXT("StudioNext.png"));
    Key(29.94f,EKeys::Enter);
    Check(30.26f,TEXT("retail draft leaves Nora unchanged"),[this](const FCompanySimulation& S){
        return !bBrandView && !FCStringAnsi::Strcmp(PendingModel,"Arc") && PendingFinish==3 &&
            S.Brand().Stripe[1]==0 && !FCStringAnsi::Strcmp(S.EditionSeller(1),"Cherry Hill Graphics");
    });
    Click(30.52f,1265,145);
    Key(30.94f,EKeys::Enter);
    Check(31.45f,TEXT("apply next draft at 8 to 16 GB handoff"),[this](const FCompanySimulation& S){
        return S.JobIndex()==2 && !S.Starter() && S.GetOrder().Lab.Board().MemoryGB==16 &&
            !PendingModel[0] && !PendingFinish && !FCStringAnsi::Strcmp(S.Brand().Models[0],"Arc") &&
            S.Brand().Stripe[0]==3 && S.FirstEdition().Stripe[1]==0 && S.Cash()==738;
    });
    At(31.83f,[Passed](){
        if (*Passed) { UE_LOG(LogTemp,Display,TEXT("VECTRA_FOUNDER_PASS")); }
        FPlatformMisc::RequestExit(false);
    });
}
#endif
