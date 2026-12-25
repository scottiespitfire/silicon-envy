#include "VectraLab.h"

#if !UE_BUILD_SHIPPING
#include "WorkshopPawn.h"
#include "WorldClock.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

// The fridge and paid meal use player input. The visit checks at the end
// drive the same neighborhood directly at selected times on the game clock.
void AVectraLab::TestNeighborhood()
{
    if (!Mode || !Walker || !Office || !PlayerOwner || !bAutomated || ActiveSlot!=INDEX_NONE)
    {
        UE_LOG(LogTemp,Error,TEXT("Neighborhood path failed at isolated setup"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    auto At=[this](float Time,TFunction<void()> Fn){
        FTimerHandle Handle;
        GetWorld()->GetTimerManager().SetTimer(Handle,
            FTimerDelegate::CreateWeakLambda(this,MoveTemp(Fn)),Time,false);
    };
    const auto Passed=MakeShared<bool>(true);
    auto Check=[this,&At,Passed](float Time,const TCHAR* Stage,TFunction<bool()> Expect){
        At(Time,[this,Time,Passed,Stage,Expect](){
            const auto& Sim=Mode->Simulation;
            if (Expect() && !bTitle && !bSettings && ActiveSlot==INDEX_NONE &&
                Sim.Kit()==Vectra::EKit::Empty && Sim.Cash()==750 && Sim.Tier()==0 && Sim.CartTotal()==0) return;
            *Passed=false;
            const FVector Eye=Walker->EyeLocation()-Office->GetActorLocation();
            UE_LOG(LogTemp,Error,TEXT("Neighborhood path failed at %s (t %.2f, view %d, eye %s, clock %.2f, score %d, ball %s)"),
                Stage,Time,int32(View),*Eye.ToString(),Sim.ElapsedSeconds(),Court.Score(),*Court.BallLocation().ToString());
        });
    };
    auto Key=[this,&At](float Time,FKey K,float Held=.16f){
        At(Time,[this,K](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.f));});
        At(Time+Held,[this,K](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Released,0.f));});
    };
    auto Stand=[this,&At](float Time,double X,double Y){
        At(Time,[this,X,Y](){Walker->SetActorLocation(Office->GetActorLocation()+FVector(X,Y,90.));});
    };
    auto Aim=[this,&At](float Time,FVector Target){
        At(Time,[this,Target](){
            const auto Look=(Office->GetActorLocation()+Target-Walker->EyeLocation()).Rotation();
            Walker->SetLook(Look.Yaw,Look.Pitch);
        });
    };
    auto Shot=[&At](float Time,FString Name){
        At(Time,[Name](){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);});
    };

    const int32 InitialTins=Mode->Simulation.Stock(Vectra::GoodCatFood);
    Stand(.40f,-93.,38.);
    Aim(.60f,{-92,159,59});
    Key(.85f,EKeys::E);
    Check(1.52f,TEXT("open fridge"),[this](){return Neighborhood.Open() && !Neighborhood.Carrying();});
    Shot(1.70f,TEXT("Fridge.png"));
    Aim(2.f,{-84.,168.,67.});
    Key(2.40f,EKeys::E);
    Check(2.7f,TEXT("take tin"),[this](){return !Neighborhood.Open() && Neighborhood.Carrying();});
    Aim(2.95f,{-90,185,108});
    Shot(3.43f,TEXT("Tin.png"));
    Key(3.85f,EKeys::E);
    Check(4.13f,TEXT("hands full"),[this](){return Kitchen.Idle() && Neighborhood.Carrying();});
    Stand(4.42f,-100,614);
    Aim(4.60f,{65,623,108});
    Key(4.80f,EKeys::E);
    Check(5.65f,TEXT("open slider holding food"),[this](){return bPatioOpen && Neighborhood.Carrying();});
    Stand(5.80f,230,614);
    Aim(6.f,{333,616,96});
    Key(6.25f,EKeys::E);
    Check(7.4f,TEXT("open gate holding food"),[this](){return Court.GateOpen() && Neighborhood.Carrying();});
    Stand(7.6f,559,314);
    Aim(7.89f,{462,242,-8});
    Key(8.20f,EKeys::E);
    Check(8.60f,TEXT("empty tin once"),[this,InitialTins](){
        return !Neighborhood.Carrying() && Neighborhood.Food() && !Neighborhood.Visiting() &&
            Mode->Simulation.Stock(Vectra::GoodCatFood)==InitialTins-1 &&
            Neighborhood.Bond().Trust==Vectra::Tabby::ETrust::Shy;
    });
    Shot(8.9f,TEXT("Bowl.png"));
    // Visit the fridge while the stray is still on its way. Both selections
    // use the actual view ray, including the gap left by the consumed bottle.
    Stand(9.30f,-93.,38.);
    Aim(9.46f,{-92.,167.,45.});
    Key(9.72f,EKeys::E);
    Check(10.30f,TEXT("remaining groceries"),[this](){return Neighborhood.Open() &&
        Neighborhood.SnacksLeft(false)==3 && Neighborhood.SnacksLeft(true)==3;});
    Key(10.48f,EKeys::E);
    Check(10.90f,TEXT("middle apple debited on pickup"),[this](){return Neighborhood.SnacksUsed()==0x02;});
    Shot(11.30f,TEXT("Apple.png"));
    Check(12.48f,TEXT("ate one apple"),[this](){return Neighborhood.Open() && !Neighborhood.Carrying() &&
        Neighborhood.SnacksLeft(false)==2 && Neighborhood.SnacksLeft(true)==3 && Neighborhood.Food();});
    Aim(12.65f,{-104.,167.,25.});
    Key(12.90f,EKeys::E);
    Check(13.32f,TEXT("left bottle debited on pickup"),[this](){return Neighborhood.SnacksUsed()==0x0a;});
    Shot(13.96f,TEXT("OrangeJuice.png"));
    Check(15.36f,TEXT("drank one juice"),[this](){return Neighborhood.Open() && !Neighborhood.Carrying() &&
        Neighborhood.SnacksLeft(false)==2 && Neighborhood.SnacksLeft(true)==2 && Neighborhood.Food();});
    Key(15.51f,EKeys::E);
    Check(15.82f,TEXT("empty bottle slot ignores E"),[this](){
        return Neighborhood.Open() && !Neighborhood.Carrying() && Neighborhood.SnacksUsed()==0x0a;
    });
    Aim(15.91f,{-111.,167.,55.});
    Key(16.08f,EKeys::E);
    Check(16.30f,TEXT("fridge closes at frame"),[this](){return !Neighborhood.Open();});
    Key(16.41f,EKeys::E);
    Check(16.67f,TEXT("snacks stay gone"),[this](){return Neighborhood.Open() &&
        Neighborhood.SnacksLeft(false)==2 && Neighborhood.SnacksLeft(true)==2;});
    Shot(16.78f,TEXT("FridgeAfter.png"));
    Key(17.02f,EKeys::E);
    Stand(17.35f,576,150);
    Aim(17.54f,{490,94,8});
    Check(18.1f,TEXT("walking to food"),[this](){return Neighborhood.Visiting() && !Neighborhood.Eating();});
    Aim(19.69f,{502,135,13});
    Shot(20.55f,TEXT("Visitor.png"));
    Stand(21.60f,516.,285.);
    Aim(21.85f,{462,218,8});
    Key(25.02f,EKeys::E);
    Check(25.40f,TEXT("use cannot interrupt or reward a meal"),[this,InitialTins](){
        return Neighborhood.Eating() && Neighborhood.Food() &&
            Neighborhood.Bond().Trust==Vectra::Tabby::ETrust::Shy &&
            Mode->Simulation.Stock(Vectra::GoodCatFood)==InitialTins-1;
    });
    Shot(25.68f,TEXT("Supper.png"));
    At(27.10f,[this](){Mode->Simulation.Advance(14.f);});
    Check(27.66f,TEXT("bowl empty"),[this,InitialTins](){
        return !Neighborhood.Eating() && !Neighborhood.Food() &&
            Mode->Simulation.Stock(Vectra::GoodCatFood)==InitialTins-1;
    });
    At(28.20f,[this](){Mode->Simulation.Advance(65.f);});
    Check(28.80f,TEXT("visitor left"),[this](){return !Neighborhood.Visiting() && !Neighborhood.Carrying();});
    Check(29.00f,TEXT("restore exact shelf slots, replenish one of each per bag"),[this](){
        const uint8 Missing=Neighborhood.SnacksUsed();
        if(Missing!=0x0a) return false;
        Neighborhood.Reset();
        if(Neighborhood.SnacksUsed()!=0 || Neighborhood.SnacksLeft(false)!=3 || Neighborhood.SnacksLeft(true)!=3)
            return false;
        Neighborhood.Reset(Missing);
        if(Neighborhood.SnacksUsed()!=Missing || Neighborhood.Open() || Neighborhood.Carrying() ||
            Neighborhood.SnacksLeft(false)!=2 || Neighborhood.SnacksLeft(true)!=2) return false;
        // A bag refills the first empty position in each row, leaving
        // further gaps exactly where they were.
        const auto& Company=Mode->Simulation;
        const auto Tins=Company.Stock(Vectra::GoodCatFood);
        const double Late=24.*60.*Vectra::SecondsPerMinute*12.;
        Neighborhood.Reset(Missing,true,Late);
        const auto TickVisit=[this,Late](double Time){
            Neighborhood.Tick(.1f,Vectra::WorldTime(Late+Time),FVector::ZeroVector,FRotator::ZeroRotator,true);
        };
        TickVisit(0.);
        if (!Neighborhood.Food() || Neighborhood.Visiting()) return false;
        TickVisit(19.);
        if (!Neighborhood.Food() || !Neighborhood.Eating() ||
            Neighborhood.Bond().Trust!=Vectra::Tabby::ETrust::Shy) return false;
        TickVisit(29.4);
        if(!Neighborhood.Eating() || Neighborhood.ConsumeBondChange()) return false;
        TickVisit(29.6);
        if (Neighborhood.Food() || Company.Stock(Vectra::GoodCatFood)!=Tins ||
            Neighborhood.Bond().Trust!=Vectra::Tabby::ETrust::Familiar ||
            !Neighborhood.ConsumeBondChange() || Neighborhood.ConsumeBondChange()) return false;
        TickVisit(32.);
        if (Neighborhood.Food() || Company.Stock(Vectra::GoodCatFood)!=Tins ||
            Neighborhood.ConsumeBondChange()) return false;
        // Sleeping through the whole visit clears a paid meal without
        // inventing an encounter or charging another tin.
        Neighborhood.Reset(Missing,true,Late);
        TickVisit(100.);
        if (Neighborhood.Food() || Company.Stock(Vectra::GoodCatFood)!=Tins ||
            Neighborhood.Bond().Trust!=Vectra::Tabby::ETrust::Shy) return false;
        Neighborhood.Reset(0x2e);
        Neighborhood.RestockSnacks();
        if(Neighborhood.SnacksUsed()!=0x24) return false;
        Neighborhood.RestockSnacks();
        Neighborhood.RestockSnacks();
        return Neighborhood.SnacksUsed()==0 && Neighborhood.SnacksLeft(false)==3 && Neighborhood.SnacksLeft(true)==3;
    });
    Check(29.10f,TEXT("three dry visits, cancelled contacts and restored trust"),[this,InitialTins](){
        using Vectra::Tabby::ETrust;
        const FVector Eye(516.,285.,150.);
        const FRotator Look=(FVector(462.,223.,11.)-Eye).Rotation();
        auto& Company=Mode->Simulation;
        const auto Observe=[&](double Seconds,bool Facing=true,bool Free=true){
            Neighborhood.Tick(.1f,Vectra::WorldTime(Seconds),Eye,
                Facing ? Look : FRotator::ZeroRotator,true,true,Free);
        };
        const auto Use=[&](const TCHAR* Expected){
            FString Prompt,Status;
            if(!Neighborhood.Interact(Eye,Look.Vector(),true,Prompt,Status,Company)) return false;
            return Expected ? Prompt==Expected : Prompt.IsEmpty() && !Status.IsEmpty();
        };
        const auto Advanced=[&](ETrust Expected,double AtSeconds){
            return Neighborhood.Bond().Trust==Expected && Neighborhood.Bond().LastAdvance==AtSeconds &&
                Neighborhood.ConsumeBondChange() && !Neighborhood.ConsumeBondChange();
        };
        // Morning. Looking away cancels the greeting. A reload in this
        // same visit must not turn a second press into another advance.
        Neighborhood.Reset();
        Observe(168.);
        if(!Use(TEXT("Greet the tabby quietly"))) return false;
        Observe(168.2,false);
        Observe(168.7);
        if(Neighborhood.Bond().Trust!=ETrust::Shy || !Use(TEXT("Greet the tabby quietly"))) return false;
        Observe(169.0);
        if(Neighborhood.Bond().Trust!=ETrust::Shy) return false;
        Observe(169.2);
        if(!Advanced(ETrust::Familiar,169.2)) return false;
        const auto Morning=Neighborhood.Bond();
        Neighborhood.Reset(0,false,170.,Morning);
        Observe(170.);
        if(!Use(nullptr)) return false;
        Observe(171.);
        if(Neighborhood.Bond()!=Morning || Neighborhood.ConsumeBondChange()) return false;

        // Evening. Occupying the hands midway through a sniff breaks it.
        Observe(1545.);
        if(!Use(TEXT("Offer an empty hand"))) return false;
        Observe(1545.4,true,false);
        Observe(1546.1);
        if(Neighborhood.Bond()!=Morning || !Use(TEXT("Offer an empty hand"))) return false;
        Observe(1546.9);
        if(Neighborhood.Bond()!=Morning) return false;
        Observe(1547.1);
        if(!Advanced(ETrust::Friendly,1547.1)) return false;

        // Next morning. Wait for the lean. A time jump cannot finish a
        // stroke, and the cat needs time to approach again afterwards.
        Observe(4428.);
        if(!Use(nullptr)) return false;
        Observe(4428.8);
        if(!Use(TEXT("Pet the tabby"))) return false;
        Observe(4431.);
        if(Neighborhood.Bond().Trust!=ETrust::Friendly || !Use(nullptr)) return false;
        Observe(4431.8);
        if(!Use(TEXT("Pet the tabby"))) return false;
        Observe(4432.6);
        if(Neighborhood.Bond().Trust!=ETrust::Friendly) return false;
        Observe(4432.8);
        if(!Advanced(ETrust::Guest,4432.8)) return false;
        const auto Guest=Neighborhood.Bond();
        Neighborhood.Reset(0,false,4432.8+7.*Vectra::HouseholdDay,Guest);
        const bool Retained=Neighborhood.Bond()==Guest && !Neighborhood.Food() && !Neighborhood.Carrying() &&
            !Neighborhood.ConsumeBondChange() && Company.Stock(Vectra::GoodCatFood)==InitialTins-1;
        Neighborhood.Reset();
        return Retained && Neighborhood.Bond()==Vectra::Tabby::FBond{};
    });
    Check(29.16f,TEXT("greet and feed share one visit across two reloads"),[this](){
        using Vectra::Tabby::ETrust;
        Vectra::FCompanySimulation Pantry;
        const auto Tins=Pantry.Stock(Vectra::GoodCatFood);
        const FVector Watch(516.,285.,150.), Fridge(-93.,38.,165.), CourtSide(559.,314.,165.);
        const auto Look=(FVector(462.,223.,11.)-Watch).Rotation();
        const auto TickAt=[&](double T){
            Neighborhood.Tick(.1f,Vectra::WorldTime(T),Watch,Look,true,true,true);
        };
        const auto Act=[&](FVector From,FVector AtPoint,const TCHAR* Name){
            FString Prompt,Status;
            return Neighborhood.Interact(From,(AtPoint-From).GetSafeNormal(),true,Prompt,Status,Pantry) && Prompt==Name;
        };
        Neighborhood.Reset();
        Neighborhood.FoodAvailable(true);
        TickAt(168.);
        if(!Act(Watch,{462.,223.,11.},TEXT("Greet the tabby quietly"))) return false;
        TickAt(168.6);
        const auto Morning=Neighborhood.Bond();
        if(Morning.Trust!=ETrust::Familiar || !Act(Fridge,{-92.,159.,59.},TEXT("Open fridge"))) return false;
        TickAt(170.);
        if(!Act(Fridge,{-84.,168.,67.},TEXT("Take cat food"))) return false;
        TickAt(178.);
        if(!Act(CourtSide,{462.,242.,-8.},TEXT("Fill the cat bowl")) || !Neighborhood.MealAlreadyCounted()) return false;
        Neighborhood.Reset(0,true,178.,Morning,Neighborhood.MealAlreadyCounted());
        TickAt(198.);
        if(!Neighborhood.Eating() || !Neighborhood.MealAlreadyCounted()) return false;
        Neighborhood.Reset(0,true,198.,Morning,Neighborhood.MealAlreadyCounted());
        TickAt(227.4);
        if(!Neighborhood.Eating()) return false;
        TickAt(227.6);
        const bool Same=Neighborhood.Bond()==Morning && !Neighborhood.Food() &&
            !Neighborhood.MealAlreadyCounted() && Pantry.Stock(Vectra::GoodCatFood)==Tins-1;
        Neighborhood.Reset();
        return Same;
    });
    // An already paid guest visit. Drive the same actor through each
    // threshold, shutting doors ahead of it, then continue with live input.
    Stand(29.31f,-90.,615.);
    Aim(29.51f,{-20.,615.,25.});
    Check(29.85f,TEXT("safe passage through gate and slider"),[this](){
        using namespace Vectra;
        const double End=Mode->Simulation.ElapsedSeconds();
        const FVector Eye(-90.,615.,165.);
        const auto Look=(FVector(-20.,615.,25.)-Eye).Rotation();
        Tabby::FBond Guest;
        Guest.Trust=Tabby::ETrust::Guest;
        Guest.LastAdvance=1.;
        const auto Prepare=[&](bool Gate,bool Slider,bool Free){
            Neighborhood.Reset(0x0a,true,End-46.,Guest);
            Neighborhood.SetCatAccess(Gate,Slider,Free);
            for(double Off:{27.,16.4})
                Neighborhood.Tick(.1f,WorldTime(End-Off),Eye,Look,true,true,true);
        };
        if(!Court.GateOpen() || !bPatioOpen || DoorOpen<.96f)
        {
            UE_LOG(LogTemp,Error,TEXT("Tabby route unavailable: gate %d slider %d travel %.3f"),int(Court.GateOpen()),int(bPatioOpen),double(DoorOpen));
            return false;
        }
        for(int32 Block=0;Block<3;++Block)
        {
            Prepare(Block!=0,Block!=1,Block!=2);
            Neighborhood.Tick(.1f,WorldTime(End-1.),Eye,Look,true,true,true);
            if(Neighborhood.CatInside() || Neighborhood.CatAtGate() || Neighborhood.CatAtSlider()) return false;
        }
        Prepare(true,true,true);
        if(!Neighborhood.Visiting() || Neighborhood.Food())
        {
            UE_LOG(LogTemp,Error,TEXT("Tabby visit absent or meal not finished at %.2f"),End);
            return false;
        }
        bool Gate=false,Slider=false;
        FVector Prev=Neighborhood.CatFoot();
        for(int32 I=1;I<=162;++I)
        {
            Neighborhood.SetCatAccess(I>80,I>134,true);
            Neighborhood.Tick(.1f,WorldTime(End-16.4+.1*I),Eye,Look,true,true,true);
            const FVector AtCat=Neighborhood.CatFoot();
            if(FVector::Dist(AtCat,Prev)>10. || (I<=80 && AtCat.X<370.) || (I<=134 && AtCat.X<110.))
            {
                UE_LOG(LogTemp,Error,TEXT("Tabby stride %d from %s to %s"),I,*Prev.ToString(),*AtCat.ToString());
                return false;
            }
            Gate|=Neighborhood.CatAtGate();
            Slider|=Neighborhood.CatAtSlider();
            Prev=AtCat;
        }
        return Gate && Slider && Neighborhood.CatInside() && Prev.Equals(FVector(-5.,615.,0.),1.);
    });
    Check(30.67f,TEXT("single tabby stays on landing"),[this,InitialTins](){
        return Neighborhood.CatInside() && Neighborhood.Bond().Trust==Vectra::Tabby::ETrust::Guest &&
            Mode->Simulation.Stock(Vectra::GoodCatFood)==InitialTins-1;
    });
    Shot(30.83f,TEXT("TabbyGuest.png"));
    Key(31.14f,EKeys::E);
    Aim(31.57f,{-200.,610.,125.});
    Aim(31.99f,{-20.,615.,25.});
    Key(33.12f,EKeys::E);
    Check(33.51f,TEXT("look away cancels first invitation"),[this](){
        return Neighborhood.CatInside() && Neighborhood.Bond().Trust==Vectra::Tabby::ETrust::Guest;
    });
    Shot(33.60f,TEXT("TabbyOffer.png"));
    Check(33.80f,TEXT("one unpaid tin pack before adoption"),[this](){
        auto& Sim=Mode->Simulation;
        return Sim.ChangeGrocery(Vectra::GoodCatFood,1,Sim.Revision());
    });
    Key(33.93f,EKeys::E);
    Check(34.35f,TEXT("two distinct presses adopt the guest"),[this](){
        const auto& B=Neighborhood.Bond();
        return B.Trust==Vectra::Tabby::ETrust::Adopted && !FCStringAnsi::Strcmp(B.Name.data(),"Tabby") &&
            !Neighborhood.RenameCat("123") && Neighborhood.CatInside();
    });
    Stand(34.67f,-165.,-32.);
    Aim(34.88f,{20.,-14.,111.});
    Key(35.14f,EKeys::E);
    Key(36.26f,EKeys::I);
    Key(36.68f,EKeys::Tab);
    Key(37.07f,EKeys::Tab);
    Check(37.36f,TEXT("reach pet field by keyboard"),[this](){return bBrandView && BrandField==2;});
    Key(37.53f,EKeys::M); Key(37.81f,EKeys::I); Key(38.09f,EKeys::S); Key(38.37f,EKeys::O);
    Shot(38.86f,TEXT("TabbyName.png"));
    Key(39.12f,EKeys::Enter);
    Check(39.52f,TEXT("keep identity and rename only the cat"),[this](){
        const auto& Sim=Mode->Simulation;
        const auto Bond=Neighborhood.Bond();
        if(bBrandView || Sim.Brand()!=Vectra::FProductIdentity{} ||
            FCStringAnsi::Strcmp(Bond.Name.data(),"Miso")) return false;
        Neighborhood.Reset(0x0a,false,Sim.ElapsedSeconds(),Bond);
        return true;
    });
    Key(39.89f,EKeys::Escape);
    Stand(40.73f,-90.,615.);
    Aim(40.95f,{-20.,615.,25.});
    Check(41.97f,TEXT("one named pet after reset"),[this,InitialTins](){
        return Neighborhood.CatInside() && Neighborhood.Visiting() && !Neighborhood.Food() &&
            Neighborhood.SnacksUsed()==0x0a && Mode->Simulation.Stock(Vectra::GoodCatFood)==InitialTins-1 &&
            !FCStringAnsi::Strcmp(Neighborhood.Bond().Name.data(),"Miso");
    });
    Shot(42.12f,TEXT("TabbyHome.png"));
    Key(42.41f,EKeys::E);
    Stand(43.82f,-93.,38.);
    Aim(44.02f,{-92,159,59});
    Key(44.27f,EKeys::E);
    Aim(45.07f,{-80.,167.,25.});
    Key(45.33f,EKeys::E);
    Check(45.73f,TEXT("sparkling bottle occupies one cold slot"),[this](){
        return Neighborhood.Open() && Neighborhood.SnacksUsed()==0x2a && Neighborhood.Carrying();
    });
    Shot(46.62f,TEXT("Sparkling.png"));
    Shot(47.44f,TEXT("Condensation.png"));
    Key(49.26f,EKeys::E);
    Check(49.62f,TEXT("empty slot cannot open a second drink"),[this](){
        return !Neighborhood.Carrying() && Neighborhood.SnacksUsed()==0x2a &&
            Neighborhood.SnacksLeft(true)==1 && Neighborhood.CatInside();
    });
    // The carried drink is finished. An unpaid tin from before adoption
    // must be removable, while paid inventory survives both checkout attempts.
    Stand(50.f,-165.,-32.);
    Aim(50.25f,{20.,-14.,111.});
    Key(50.48f,EKeys::E);
    Key(51.62f,EKeys::Two);
    Key(52.05f,EKeys::Tab);
    Key(52.42f,EKeys::Four);
    Key(52.79f,EKeys::B);
    Check(53.18f,TEXT("cannot pay for unneeded tins after adoption"),[this,InitialTins](){
        const auto& Sim=Mode->Simulation;
        return View==EView::Desk && bHouseholdShop && !Sim.GroceriesOrdered() &&
            Sim.GroceryCount(Vectra::GoodCatFood)==1 && Sim.Stock(Vectra::GoodCatFood)==InitialTins-1;
    });
    Shot(53.34f,TEXT("TabbyPantry.png"));
    Key(53.96f,EKeys::BackSpace);
    Key(54.37f,EKeys::Four);
    Key(54.84f,EKeys::Two);
    Check(55.15f,TEXT("remove old tins, keep ramen available"),[this,InitialTins](){
        const auto& Sim=Mode->Simulation;
        return bHouseholdShop && Sim.GroceryCount(Vectra::GoodCatFood)==0 &&
            Sim.Stock(Vectra::GoodCatFood)==InitialTins-1 && Sim.GroceryTotal()==Vectra::Goods[Vectra::GoodRamen].Price &&
            Sim.GroceryReady() && Neighborhood.SnacksUsed()==0x2a;
    });
    Key(55.60f,EKeys::Escape);
    Check(56.50f,TEXT("leave pantry before visiting the cat"),[this](){return View==EView::Walk;});
    Stand(57.60f,-290.,440.);
    const auto LookAtCat=[this](){
        const auto Look=(Office->GetActorLocation()+Neighborhood.CatPetPoint()-Walker->EyeLocation()).Rotation();
        Walker->SetLook(Look.Yaw,Look.Pitch);
    };
    At(58.15f,LookAtCat);
    Check(59.30f,TEXT("adopted cat settles indoors"),[this](){
        return View==EView::Walk && Neighborhood.CatInside() && Neighborhood.CatResting();
    });
    Shot(59.61f,TEXT("TabbyRest.png"));
    Key(60.68f,EKeys::E);
    Check(61.56f,TEXT("wake the adopted cat"),[this](){
        return Neighborhood.CatInside() && !Neighborhood.CatResting();
    });
    At(61.80f,LookAtCat);
    Key(63.40f,EKeys::E);
    Shot(64.70f,TEXT("TabbyPet.png"));
    At(65.10f,LookAtCat);
    Key(66.55f,EKeys::LeftShift,.45f);
    Key(66.70f,EKeys::E);
    Check(68.30f,TEXT("felt ball chase"),[this](){return Neighborhood.CatPlaying();});
    Shot(68.38f,TEXT("TabbyChase.png"));
    Check(71.80f,TEXT("cat returns after play"),[this](){
        return Neighborhood.CatInside() && !Neighborhood.CatPlaying() && Neighborhood.CatFoot().Z>50.;
    });
    At(72.35f,[Passed](){
        if(*Passed) { UE_LOG(LogTemp,Display,TEXT("VECTRA_NEIGHBORHOOD_PASS")); }
        FPlatformMisc::RequestExit(false);
    });
}
#endif
