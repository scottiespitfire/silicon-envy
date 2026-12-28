#include "VectraLab.h"

#if !UE_BUILD_SHIPPING
#include "WorkshopPawn.h"
#include "Camera/CameraActor.h"
#include "WorldClock.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "UnrealClient.h"

// Optional activities have their own route. Direct setup positions the pawn,
// skips seasonal waits and places one grocery order during the bowl route.
void AVectraLab::TestLife()
{
    const bool BowlRoute=FParse::Param(FCommandLine::Get(),TEXT("VectraBowl"));
    const bool Chili=FParse::Param(FCommandLine::Get(),TEXT("VectraChili"));
    if (!Mode || !Walker || !Office || !PlayerOwner || !bAutomated || ActiveSlot!=INDEX_NONE)
    {
        UE_LOG(LogTemp,Error,TEXT("Life path failed at isolated setup"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    float SeatTime=0.f;
    auto At=[this,&SeatTime](float Time,TFunction<void()> Fn){
        Time+=SeatTime;
        FTimerHandle Handle;
        GetWorld()->GetTimerManager().SetTimer(Handle,
            FTimerDelegate::CreateWeakLambda(this,MoveTemp(Fn)),Time,false);
    };
    const auto Passed=MakeShared<bool>(true);
    // Capture the ledger at registration, before later actions change it.
    int ExpectedCash=750;
    int ExpectedFood=Vectra::Goods[Vectra::GoodCatFood].Starter;
    auto Check=[this,&At,Passed,&ExpectedCash,&ExpectedFood](float Time,const TCHAR* Stage,TFunction<bool()> Expect){
        At(Time,[this,Time,Passed,Stage,Expect,ExpectedCash,ExpectedFood](){
            const auto& Sim=Mode->Simulation;
            if (Expect() && !bTitle && !bSettings && ActiveSlot==INDEX_NONE &&
                Sim.Kit()==Vectra::EKit::Empty && Sim.Cash()==ExpectedCash && Sim.CartTotal()==0 &&
                Sim.Stock(Vectra::GoodCatFood)==ExpectedFood) return;
            *Passed=false;
            const FVector Eye=Walker->EyeLocation()-Office->GetActorLocation();
            UE_LOG(LogTemp,Error,TEXT("Life path failed at %s (t %.2f, view %d, eye %s, clock %.2f, score %d, ball %s, coffee %d, ramen %d, cash %d/%d, cat food %d/%d)"),
                Stage,Time,int32(View),*Eye.ToString(),Sim.ElapsedSeconds(),Court.Score(),*Court.BallLocation().ToString(),
                Sim.Stock(Vectra::GoodCoffee),Sim.Stock(Vectra::GoodRamen),Sim.Cash(),ExpectedCash,
                Sim.Stock(Vectra::GoodCatFood),ExpectedFood);
        });
    };
    auto Key=[this,&At](float Time,FKey K,float Held=.16f){
        At(Time,[this,K](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.f));});
        At(Time+Held,[this,K](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Released,0.f));});
    };
    auto Click=[this,&At](float Time,double X,double Y){
        At(Time,[this,X,Y](){bTestPointer=bTestPress=true; TestPointer=FVector2D(X,Y);});
        At(Time+.18f,[this](){bTestPointer=bTestPress=false;});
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
    auto Face=[this,&At](float Time,float Yaw,float Pitch){
        At(Time,[this,Yaw,Pitch](){Walker->SetLook(Yaw,Pitch);});
    };
    auto Shot=[&At](float Time,FString Name){
        if(!FParse::Param(FCommandLine::Get(),TEXT("StudioWindow51"))) At(Time,[Name](){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);});
    };
    auto Walking=[this](){
        return View==EView::Walk && PlayerOwner->GetViewTarget()==Walker.Get() && BreakStarted<0.;
    };

#include "CourtPlayback.inl"
#include "BrunchPlayback.inl"
#include "BreakfastPlayback.inl"
    if (FParse::Param(FCommandLine::Get(),TEXT("VectraCourt")))
    {
        Stand(.6f,-100,614);
        Aim(.82f,{65,623,108});
        Key(1.06f,EKeys::E);
        Stand(2.f,230,614);
        Aim(2.22f,{333,616,96});
        Key(2.48f,EKeys::E);
        Check(3.56f,TEXT("free throws start in free play"),[this](){
            return Court.GateOpen() && !Court.FreeThrows() && Court.BestStreak()==0;
        });
        Stand(3.7f,466,614);
        Aim(3.92f,{510,615,-1});
        Key(4.17f,EKeys::E);
        Key(4.54f,EKeys::R);
        Key(4.88f,EKeys::LeftMouseButton);
        Check(5.18f,TEXT("outside the stripe keeps the ball and the attempt"),[this](){
            return Court.FreeThrows() && Court.Held() && Court.Attempts()==0;
        });
        Key(5.32f,EKeys::R);
        Check(5.57f,TEXT("back to free shoot without a throw"),[this](){
            return !Court.FreeThrows() && Court.Held() && Court.Attempts()==0;
        });
        Key(5.74f,EKeys::R);
        Stand(6.03f,657,580);
        Aim(6.3f,{702,580,-10});
        Shot(6.59f,TEXT("FreeThrows.png"));
        for(int32 I=0;I<5;++I)
        {
            const float T=7.6f+5.1f*I;
            Aim(T-.74f,{1030,580,291});
            if(I) Key(T-.51f,EKeys::E);
            Check(T-.23f,TEXT("gather the ball for a legal throw"),[this,I](){
                return Court.Held() && Court.FreeThrows() && Court.Attempts()==I;
            });
            if(I==2) Face(T-.21f,46.f,-15.f);
            Key(T,I%2 ? EKeys::SpaceBar : EKeys::LeftMouseButton);
            Check(T+.35f,TEXT("exactly one legal release"),[this,I](){
                return !Court.Held() && Court.Attempts()==I+1;
            });
            Check(T+4.04f,TEXT("miss breaks run but keeps personal best"),[this,I](){
                return Court.Score()==I+1-(I>=2 ? 1 : 0) && Court.Streak()==(I<2 ? I+1 : I-2) &&
                    Court.BestStreak()==FMath::Min(I+1,2);
            });
        }
        Shot(32.26f,TEXT("FreeResult.png"));
        Check(32.44f,TEXT("results stay available"),[this](){
            return Court.ChallengeHint().Contains(TEXT("4 of 5")) && Court.Attempts()==5 && Court.Score()==4;
        });
        At(32.95f,[Passed](){
            if(*Passed)
            {
                UE_LOG(LogTemp,Display,TEXT("VECTRA_COURT_PASS"));
                UE_LOG(LogTemp,Display,TEXT("VECTRA_LIFE_PASS"));
            }
            FPlatformMisc::RequestExit(false);
        });
        return;
    }

    // The machine needs beans and a tank filled separately at the tap.
    const FVector Cupboard(-2,181,170), Packet(-92,181,170), Machine(6,170,116), Tank(-11,178,101);
    const FVector Tap(-38,189,102), Mug(5,169,99), Pot(-90,186,102);
    auto Use=[&Aim,&Key](float T,FVector Target){
        Aim(T-.24f,Target);
        Key(T,EKeys::E);
    };
    // Stopping before the first sip or bite must leave the pantry intact.
    const auto Used=[this](int Coffee,int Ramen){
        const auto& Sim=Mode->Simulation;
        return Sim.Stock(Vectra::GoodCoffee)==Vectra::Goods[Vectra::GoodCoffee].Starter-Coffee &&
            Sim.Stock(Vectra::GoodRamen)==Vectra::Goods[Vectra::GoodRamen].Starter-Ramen;
    };
    const auto Serve=[this,&Key,&Check,Used](float T,const TCHAR* Stage,int Coffee,int Ramen){
        Key(T,EKeys::E);
        Check(T+.35f,Stage,[this,Used,Coffee,Ramen](){
            return Kitchen.Carrying() && !Kitchen.CoffeeReady() && !Kitchen.WaterReady() &&
                !Kitchen.RamenReady() && Used(Coffee,Ramen);
        });
        Key(T+.78f,EKeys::E); // A second tap during the animation cannot use another portion.
    };
    Stand(.60f,-95,108);
    Check(.84f,TEXT("empty kitchen"),[this,Walking,Used](){
        return Walking() && Kitchen.Idle() && !Kitchen.Carrying() && !Kitchen.BeansLoaded() && Used(0,0);
    });
    Use(1.20f,Machine);
    Check(1.64f,TEXT("machine needs beans"),[this](){
        return Kitchen.Idle() && !Kitchen.Carrying() && !Kitchen.CoffeeReady();
    });
    Use(2.10f,Cupboard);
    Shot(2.98f,TEXT("Beans.png"));
    Key(3.56f,EKeys::E);
    Check(4.43f,TEXT("take beans from cupboard"),[this,Used](){
        return Kitchen.Carrying() && !Kitchen.BeansLoaded() && Used(0,0);
    });
    const FVector CoffeePull(-2,177,193), NoodlePull(-92,177,193);
    Use(4.46f,CoffeePull);
    Use(4.85f,Machine);
    Shot(5.54f,TEXT("BeanPour.png"));
    Check(6.44f,TEXT("load hopper"),[this,Used](){
        return Kitchen.BeansLoaded() && !Kitchen.Carrying() && !Kitchen.TankFull() && Used(0,0);
    });
    Use(6.94f,Tank);
    Check(7.77f,TEXT("separate empty tank"),[this](){
        return Kitchen.Carrying() && !Kitchen.TankFull() && Kitchen.BeansLoaded();
    });
    Use(8.35f,Tap);
    Shot(9.95f,TEXT("Tank.png"));
    Check(12.08f,TEXT("fill tank instead of mug"),[this](){
        return Kitchen.TankFull() && Kitchen.Carrying() && !Kitchen.WaterReady();
    });
    Use(12.52f,Machine);
    Check(13.51f,TEXT("refit full tank"),[this](){
        return !Kitchen.Carrying() && Kitchen.BeansLoaded() && Kitchen.TankFull() && !Kitchen.CoffeeReady();
    });
    Shot(13.52f,TEXT("Docked.png"));
    Key(13.92f,EKeys::E);
    Shot(16.22f,TEXT("Espresso.png"));
    Check(17.96f,TEXT("brew espresso"),[this,Used](){
        return Kitchen.CoffeeReady() && !Kitchen.WaterReady() && !Kitchen.Carrying() && Used(0,0);
    });
    Aim(18.04f,Mug);
    Shot(18.30f,TEXT("Coffee.png"));
    Key(18.95f,EKeys::E);
    Check(19.44f,TEXT("carry espresso before charging"),[this,Used](){
        return Kitchen.HoldingMug() && Kitchen.CoffeeReady() && Used(0,0);
    });
    Stand(19.63f,-288.,-30.);
    Use(20.06f,{-381.5,-29.8,44.});
    Check(20.86f,TEXT("coffee with the TV"),[this,Used](){
        return bOnSofa && Kitchen.HoldingMug() && Kitchen.CoffeeReady() && Used(0,0);
    });
    Shot(20.99f,TEXT("SofaEspresso.png"));
    SeatTime=2.6f;
    if(BowlRoute)
    {
        Check(18.57f,TEXT("fridge sweep protects new furniture and preserves older layouts"),[](){
            // This seat stops short of the countertop. Its front corner
            // catches the fully open door at (-122,116).
            Vectra::FHomeControls Room;
            auto Chair=Room.Seats;
            Chair.CustomChair=true;
            Chair.ChairX=-154.;
            Chair.ChairY=91.;
            const FVector BayCenter(0.,460.,0.);
            const auto SweepOnly=[&](const Vectra::FHomeControls::FSeats& Plan){
                if(Vectra::FHomeControls::RoomIssue(Plan,0,BayCenter,false)) return false;
                const TCHAR* Why=Room.LiveRoomIssue(Plan,0,BayCenter,false);
                return Why && FString(Why).Contains(TEXT("fridge door"));
            };
            auto StandPlan=Room.Seats;
            StandPlan.ConsoleX=-181.;
            StandPlan.ConsoleY=129.;
            auto SofaPlan=Room.Seats;
            SofaPlan.X=-180.;
            SofaPlan.Y=111.;
            SofaPlan.Yaw=-90.;
            if(!SweepOnly(Chair) || !SweepOnly(StandPlan) || !SweepOnly(SofaPlan)) return false;
            Room.Seats=Chair;
            if(Room.LiveRoomIssue(Chair,0,BayCenter,false)) return false;
            Chair.ChairY=78.;
            return !Room.LiveRoomIssue(Chair,0,BayCenter,false);
        });
        const FVector Tray=Vectra::FKitchen::Tray()+FVector(0.,0.,5.);
        auto FaceTray=[this,&At,Tray](float T){
            At(T,[this,Tray](){
                ViewCamera->SetActorRotation((Office->GetActorLocation()+Tray-ViewCamera->GetActorLocation()).Rotation());
            });
        };
        FaceTray(18.72f);
        // Ask for the action before clicking. A boxed lamp table cannot
        // accept espresso. Restore the furniture before the real seat input.
        Check(18.88f,TEXT("boxed side tray has no seated placement target"),[this,Tray,Used](){
            const FVector Eye=ViewCamera->GetActorLocation()-Office->GetActorLocation();
            const uint8 Mask=Home.MoveInMask();
            Home.SetMoveIn(uint8(Mask & ~16));
            FString Action,Detail;
            const bool Handled=Kitchen.Interact(Eye,(Tray-Eye).GetSafeNormal(),false,true,
                Action,Detail,Mode->Simulation,Home.MoveInReady(4));
            Home.SetMoveIn(Mask);
            return Handled && bOnSofa && Action==TEXT("Drink espresso") && Kitchen.HoldingMug() && Used(0,0);
        });
        Key(19.03f,EKeys::LeftMouseButton);
        Check(19.68f,TEXT("espresso beside sofa before first sip"),[this,Used](){
            return bOnSofa && Kitchen.MugOnTray() && !Kitchen.Carrying() && Kitchen.CoffeeReady() && Used(0,0);
        });
        Shot(19.90f,TEXT("TrayEspresso.png"));
        Check(20.04f,TEXT("restore espresso without charge or duplicate"),[this,Used](){
            const uint16 Packed=Kitchen.Snapshot();
            Kitchen.Restore(Packed,false,false,0,0,0,false);
            const bool AtMachine=!Kitchen.MugOnTray() && Kitchen.CoffeeReady() &&
                Kitchen.Snapshot()==(Packed & ~0x0800) && Used(0,0);
            Kitchen.Restore(Packed,false,false,0,0,0,Home.MoveInReady(4));
            return AtMachine && Kitchen.MugOnTray() && Kitchen.CoffeeReady() && Kitchen.Snapshot()==Packed && Used(0,0);
        });
        Key(20.21f,EKeys::Escape);
        Stand(20.85f,-95.,108.);
        Use(21.33f,Mug);
        Check(21.79f,TEXT("no second mug at machine"),[this,Used](){
            return !bOnSofa && Kitchen.MugOnTray() && Kitchen.CoffeeReady() && !Kitchen.Carrying() && Used(0,0);
        });
        Stand(22.05f,-288.,112.);
        Use(22.51f,Tray);
        Check(23.16f,TEXT("lift full espresso from tray"),[this,Used](){
            return Kitchen.HoldingMug() && !Kitchen.MugOnTray() && Kitchen.CoffeeReady() && Used(0,0);
        });
        Key(23.39f,EKeys::E);
        Check(24.02f,TEXT("put full espresso back while standing"),[this,Used](){
            return Kitchen.MugOnTray() && Kitchen.CoffeeReady() && !Kitchen.Carrying() && Used(0,0);
        });
        Stand(24.19f,-288.,30.);
        Use(24.56f,{-381.5,29.8,44.});
        FaceTray(25.35f);
        Key(25.72f,EKeys::SpaceBar);
        Check(26.30f,TEXT("lift espresso seated"),[this,Used](){
            return bOnSofa && Kitchen.HoldingMug() && Kitchen.CoffeeReady() && Used(0,0);
        });
        At(26.43f,[this](){ViewCamera->SetActorRotation(FRotator(-5.,0.,0.));});
        SeatTime+=8.1f;
    }
    Key(18.95f,EKeys::SpaceBar);
    Key(19.65f,EKeys::SpaceBar);
    Check(20.45f,TEXT("seated sip charges once"),[this,Used](){
        return bOnSofa && Kitchen.HoldingMug() && !Kitchen.CoffeeReady() && Used(1,0);
    });
    Check(21.14f,TEXT("pause between coffee sips"),[this,Used](){
        return Kitchen.HoldingMug() && Kitchen.Carrying() && Used(1,0);
    });
    Check(23.68f,TEXT("empty espresso mug stays in hand"),[this,Used](){
        return Kitchen.HoldingMug() && Kitchen.Carrying() && Used(1,0);
    });
    Key(23.79f,EKeys::Escape);
    Stand(24.36f,-95.,108.);
    SeatTime+=.91f;
    Use(24.02f,Mug);
    Check(24.69f,TEXT("E returns cup to tray"),[this,Used](){return Kitchen.Idle() && Used(1,0);});

    // The tap returns the mug to the hand without a second key. A pot
    // cannot interrupt the stream. Setting down a full mug retains water.
    Use(25.61f,Tap);
    Shot(27.31f,TEXT("Water.png"));
    Use(28.04f,Pot);
    Check(29.05f,TEXT("fill places mug in hand"),[this,Used](){
        return Kitchen.WaterReady() && Kitchen.HoldingMug() && !Kitchen.CarryingCan() &&
            !Kitchen.PotBoiling() && Used(1,0);
    });
    Use(29.38f,Mug);
    Use(30.04f,Cupboard);
    Check(30.57f,TEXT("full mug does not block cupboard"),[this](){
        return Kitchen.CupboardOpen(0) && !Kitchen.Carrying() && Kitchen.WaterReady();
    });
    Use(30.68f,CoffeePull);
    Aim(31.03f,Mug);
    Serve(31.22f,TEXT("tap water uses no pantry stock"),1,0);
    Check(33.28f,TEXT("water finished, mug retained"),[this,Used](){
        return Kitchen.HoldingMug() && !Kitchen.WaterReady() && Used(1,0);
    });
    Key(33.43f,EKeys::E);
    Check(34.03f,TEXT("empty mug returned"),[this,Used](){return Kitchen.Idle() && Used(1,0);});

    Use(34.22f,Pot);
    Use(35.54f,Tap);
    Aim(35.96f,Pot);
    Shot(40.17f,TEXT("Boil.png"));
    Check(40.94f,TEXT("pot boils without filling mug"),[this](){
        return Kitchen.PotBoiling() && !Kitchen.WaterReady() && !Kitchen.RamenReady();
    });
    Key(41.15f,EKeys::E);
    Check(41.57f,TEXT("boiling water needs a packet"),[this](){
        return Kitchen.PotBoiling() && !Kitchen.Carrying() && !Kitchen.PacketOpen();
    });
    Use(42.00f,Packet);
    Key(42.94f,EKeys::E);
    if(BowlRoute && !Chili)
    {
        // The real 15-second delivery runs while cooking and eating. The
        // scheduled TV pause puts the bag at the door during tray set-down.
        ExpectedCash-=Vectra::Goods[Vectra::GoodCatFood].Price;
        Check(43.18f,TEXT("one grocery purchase during meal prep"),[this,Used](){
            auto& Sim=Mode->Simulation;
            return Used(1,0) && !Sim.GroceriesOrdered() && !Sim.GroceryTotal() &&
                Sim.ChangeGrocery(Vectra::GoodCatFood,1,Sim.Revision()) &&
                Sim.BuyGroceries(Sim.Revision()) && !Sim.BuyGroceries(Sim.Revision()) &&
                !Sim.GroceryTotal() && Sim.GroceryPending(Vectra::GoodCatFood)==1 &&
                Sim.GrocerySecondsLeft()>14. && !Home.BagVisible();
        });
    }
    Check(43.80f,TEXT("take unopened noodles"),[this,Used](){
        return Kitchen.Carrying() && !Kitchen.PacketOpen() && !Kitchen.RamenReady() && Used(1,0);
    });
    Use(43.86f,NoodlePull);
    Use(44.31f,Pot);
    Check(45.18f,TEXT("tear packet before adding noodles"),[this,Used](){
        return Kitchen.PacketOpen() && Kitchen.Carrying() && !Kitchen.RamenReady() && Used(1,0);
    });
    Shot(45.35f,TEXT("Packet.png"));
    Key(46.01f,EKeys::E);
    Shot(46.56f,TEXT("Noodles.png"));
    Shot(49.81f,TEXT("Ramen.png"));
    Check(50.47f,TEXT("cook ramen"),[this,Used](){return Kitchen.RamenReady() && !Kitchen.Carrying() && Used(1,0);});
    if(BowlRoute && Chili)
    {
        // The real 15-second delivery runs while cooking and eating. The
        // scheduled TV pause puts the bag at the door during tray set-down.
        ExpectedCash-=Vectra::Goods[Vectra::GoodCatFood].Price;
        Check(51.14f,TEXT("one grocery purchase during meal prep"),[this,Used](){
            auto& Sim=Mode->Simulation;
            return Used(1,0) && !Sim.GroceriesOrdered() && !Sim.GroceryTotal() &&
                Sim.ChangeGrocery(Vectra::GoodCatFood,1,Sim.Revision()) &&
                Sim.BuyGroceries(Sim.Revision()) && !Sim.BuyGroceries(Sim.Revision()) &&
                !Sim.GroceryTotal() && Sim.GroceryPending(Vectra::GoodCatFood)==1 &&
                Sim.GrocerySecondsLeft()>14. && !Home.BagVisible();
        });
    }
    if(Chili)
    {
        const FVector Oil(-112.25,170.,91.32);
        Use(50.79f,Oil);
        Check(51.24f,TEXT("season before taking a bite"),[this,Used](){
            return Kitchen.AddingChili() && Kitchen.ChiliRamen() && Kitchen.Carrying() && Kitchen.RamenReady() && Used(1,0);
        });
        Shot(51.37f,TEXT("ChiliPour.png"));
        Key(51.48f,EKeys::E);
        Check(52.02f,TEXT("flavor persists without a second packet"),[this,Used](){
            return !Kitchen.AddingChili() && !Kitchen.Carrying() && Kitchen.RamenReady() && Kitchen.ChiliRamen() &&
                (Kitchen.Snapshot()&0x8080)==0x8080 && Used(1,0);
        });
        if(BowlRoute) Shot(52.20f,TEXT("ChiliBowl.png"));
        else Aim(52.12f,Pot);
        SeatTime+=BowlRoute ? 1.51f : 1.61f;
    }
    if (BowlRoute)
    {
        if(Chili)
        {
            Use(51.04f,Vectra::FKitchen::EggSpot());
            Check(51.36f,TEXT("lift soft egg from plate beside sachet"),[this,Used](){
                return Kitchen.AddingEgg() && Kitchen.EggRamen() && Kitchen.ChiliRamen() &&
                    Kitchen.RamenReady() && Kitchen.Carrying() && Used(1,0);
            });
            Shot(51.47f,TEXT("EggLift.png"));
            Key(51.54f,EKeys::E);
            Check(51.99f,TEXT("one topping and original portion"),[this,Used](){
                return !Kitchen.AddingEgg() && Kitchen.EggRamen() && Kitchen.ChiliRamen() &&
                    Kitchen.RamenReady() && !Kitchen.Carrying() && Used(1,0);
            });
            Aim(52.04f,Pot);
            Shot(52.26f,TEXT("EggBowl.png"));
            SeatTime+=1.86f;
        }
        const FVector Chopsticks(-84.,170.,94.84);
        // The save still contains a cooked portion up to the first bite.
        // Returning a paid bowl must never recreate that portion.
        const auto HeldBowl=[this,Used,Chili](int32 Count,bool Lifting){
            return Kitchen.HoldingBowl() && Kitchen.Carrying() && !Kitchen.HoldingMug() &&
                Kitchen.EggRamen()==Chili && Kitchen.ChiliRamen()==Chili && Kitchen.BitesTaken()==Count && Kitchen.TakingBite()==Lifting &&
                ((Kitchen.Snapshot()&0x080)!=0)==(Count==0) && Used(1,Count ? 1 : 0);
        };
        Use(50.89f,Chopsticks);
        Check(51.50f,TEXT("lift cooked bowl before charging"),[Walking,HeldBowl](){
            return Walking() && HeldBowl(0,false);
        });
        Stand(51.68f,-288.,-30.);
        Use(52.09f,{-381.5,-29.8,44.});
        Check(52.95f,TEXT("sit with untouched ramen"),[this,HeldBowl](){
            return bOnSofa && !Home.TVChannel() && HeldBowl(0,false);
        });
        Shot(53.09f,TEXT("SofaRamen.png"));
        // Use the real remote. Allow the seat camera and news capture to
        // settle before the first lift crosses the caption band.
        Key(53.27f,EKeys::R);
        Check(54.43f,TEXT("seated news leaves ramen untouched"),[this,HeldBowl](){
            if(!bOnSofa || Home.TVChannel()!=1 || !Kitchen.RamenReady() || !HeldBowl(0,false)) return false;
            if(bReducedMotion) return true; // No automatic turn in this mode.
            int32 Width=0,Height=0;
            PlayerOwner->GetViewportSize(Width,Height);
            FVector2D Screen;
            return Width>0 && Height>0 && PlayerOwner->ProjectWorldLocationToScreen(
                Office->GetActorLocation()+Home.TVLocation(),Screen) &&
                FMath::Abs(Screen.X-Width*.5)<Width*.15 && FMath::Abs(Screen.Y-Height*.5)<Height*.15;
        });
        Shot(54.52f,TEXT("SofaNews.png"));
        SeatTime+=1.45f;
        const auto QuizPoints=MakeShared<int32>(-1);
        if(Chili)
        {
            Key(53.36f,EKeys::R);
            Key(53.80f,EKeys::R);
            Key(54.24f,EKeys::R);
            Check(55.31f,TEXT("tabletop quiz and supper"),[this,HeldBowl](){
                return bOnSofa && Home.TVChannel()==4 && Home.OnStand() && Home.QuizRound()==1 && HeldBowl(0,false);
            });
            Shot(55.46f,TEXT("QuizDinner.png"));
            Key(55.71f,EKeys::One);
            Key(56.13f,EKeys::Enter);
            Key(56.59f,EKeys::Three);
            Key(57.02f,EKeys::Enter);
            Check(57.54f,TEXT("two answers do not consume dinner"),[this,HeldBowl](){
                return Home.QuizRound()==3 && !Home.QuizRevealed() && HeldBowl(0,false);
            });
            SeatTime+=4.59f;
            Key(54.42f,EKeys::Two,.91f);
            At(54.78f,[this,QuizPoints](){*QuizPoints=Home.QuizRevealed() ? Home.QuizScore() : -1;});
        }
        Key(53.53f,EKeys::LeftMouseButton);
        Check(53.83f,TEXT("click takes one bite without retuning TV"),[this,HeldBowl,Chili](){
            return bOnSofa && Home.TVChannel()==(Chili ? 4 : 1) && HeldBowl(1,true);
        });
        Key(54.02f,EKeys::SpaceBar);
        Check(54.29f,TEXT("duplicate bite ignored"),[this,HeldBowl,Chili](){
            return bOnSofa && Home.TVChannel()==(Chili ? 4 : 1) && HeldBowl(1,true);
        });
        Shot(54.64f,TEXT("SofaBite.png"));
        Key(54.85f,EKeys::Escape);
        Check(55.18f,TEXT("stand mid-bite without restarting"),[this,HeldBowl](){
            return !bOnSofa && HeldBowl(1,true);
        });
        const FVector SideTray=Vectra::FKitchen::Tray()+FVector(0.,0.,5.);
        Stand(55.80f,-288.,112.);
        Check(56.04f,TEXT("first bite finishes once before delivery"),[this,Walking,HeldBowl](){
            const auto& Sim=Mode->Simulation;
            return Walking() && HeldBowl(1,false) && Sim.GrocerySecondsLeft()>0. &&
                Sim.GrocerySecondsLeft()<2. && !Home.BagVisible();
        });
        Check(56.28f,TEXT("boxed side tray has no standing placement target"),[this,SideTray,HeldBowl](){
            const FVector Eye=Walker->EyeLocation()-Office->GetActorLocation();
            const uint8 Mask=Home.MoveInMask();
            Home.SetMoveIn(uint8(Mask & ~16));
            FString Action,Detail;
            const bool Handled=Kitchen.Interact(Eye,(SideTray-Eye).GetSafeNormal(),false,true,
                Action,Detail,Mode->Simulation,Home.MoveInReady(4));
            Home.SetMoveIn(Mask);
            return Handled && !bOnSofa && Action.StartsWith(TEXT("Take a bite")) && HeldBowl(1,false);
        });
        Use(56.40f,SideTray);
        const auto PausedBowl=[this,Walking,Used,Chili,QuizPoints](){
            if(Kitchen.EggRamen()!=Chili || Kitchen.ChiliRamen()!=Chili || (Chili &&
               (Home.QuizScore()!=*QuizPoints || !(Kitchen.Snapshot()&0x8000)))) return false;
            return Walking() && !Kitchen.Carrying() && !Kitchen.HoldingBowl() && !Kitchen.Idle() &&
                Kitchen.BowlOnTray() && Kitchen.BitesTaken()==1 && !Kitchen.TakingBite() && !(Kitchen.Snapshot()&0x080) && Used(1,1);
        };
        Check(57.03f,TEXT("leave partial ramen and free both hands"),PausedBowl);
        Shot(57.19f,TEXT("RamenPaused.png"));
        Check(57.39f,TEXT("reload a paid partial serving without replaying the bite"),[this,PausedBowl](){
            const uint16 Packed=Kitchen.Snapshot();
            const bool WithEgg=Kitchen.EggRamen();
            Kitchen.Restore(Packed,WithEgg,false,0,0,0,false);
            const bool AtStove=!Kitchen.BowlOnTray() && Kitchen.BitesTaken()==1 &&
                Kitchen.EggRamen()==WithEgg && Kitchen.Snapshot()==(Packed & ~0x1000);
            Kitchen.Restore(Packed,WithEgg,false,0,0,0,Home.MoveInReady(4));
            return AtStove && PausedBowl() && Kitchen.Snapshot()==Packed;
        });
        Stand(57.66f,-271.,-110.);
        Aim(57.81f,Home.BagCenter());
        Check(58.06f,TEXT("delivery at door with supper still on tray"),[this,PausedBowl](){
            const auto& Sim=Mode->Simulation;
            return PausedBowl() && Home.BagVisible() && Sim.GroceriesAtDoor() &&
                Sim.GroceryPending(Vectra::GoodCatFood)==1;
        });
        Shot(58.20f,TEXT("MealDelivery.png"));
        Check(58.45f,TEXT("no automatic bite during interruption"),PausedBowl);
        Key(58.88f,EKeys::E);
        ExpectedFood+=Vectra::Goods[Vectra::GoodCatFood].Portions;
        const auto Collected=[this,PausedBowl](){
            const auto& Sim=Mode->Simulation;
            return PausedBowl() && !Home.BagVisible() && !Sim.GroceriesOrdered() &&
                !Sim.GroceryPending(Vectra::GoodCatFood) && !Sim.GroceryTotal();
        };
        Check(59.39f,TEXT("unpack a single pack without losing the paid bowl"),Collected);
        Key(59.74f,EKeys::E);
        Check(60.11f,TEXT("no duplicate delivery or bite on a second interaction"),Collected);
        if(Chili)
        {
            Stand(60.31f,-288.,-30.);
            Use(60.74f,{-381.5,-29.8,44.});
            Check(61.82f,TEXT("return to the exact reveal after collection"),[this,QuizPoints](){
                return bOnSofa && Kitchen.BowlOnTray() && Home.QuizRevealed() &&
                    Home.QuizRound()==3 && Home.QuizScore()==*QuizPoints;
            });
            Shot(62.02f,TEXT("QuizReturn.png"));
            Key(62.31f,EKeys::Enter);
            Check(62.68f,TEXT("only a new press advances"),[this](){
                return Home.QuizRound()==4 && !Home.QuizRevealed() && Kitchen.BitesTaken()==1;
            });
            Key(62.87f,EKeys::Escape);
            SeatTime+=3.49f;
        }
        Stand(60.26f,-95.,108.);
        Use(60.66f,Tap);
        Check(64.21f,TEXT("fill water while bowl waits"),[this,Used](){
            return Kitchen.WaterReady() && Kitchen.HoldingMug() && Kitchen.BowlOnTray() && Used(1,1);
        });
        Stand(64.37f,-288.,112.);
        Use(64.83f,SideTray);
        Check(65.47f,TEXT("occupied tray keeps water in hand and bowl intact"),[this,Used](){
            return Kitchen.HoldingMug() && Kitchen.WaterReady() && Kitchen.BowlOnTray() &&
                Kitchen.BitesTaken()==1 && !Kitchen.MugOnTray() && Used(1,1);
        });
        Face(65.59f,0.f,-4.f);
        Key(65.92f,EKeys::E);
        Stand(68.16f,-95.,108.);
        Use(68.67f,Mug);
        Check(69.35f,TEXT("cup returned without disturbing bowl"),[this,Chili,Collected](){
            return Collected() && !Kitchen.HoldingMug() && (!Chili || (Home.QuizRound()==4 && !Home.QuizRevealed()));
        });
        Stand(69.46f,-288.,112.);
        SeatTime+=11.14f;
        Use(58.84f,SideTray);
        Check(59.52f,TEXT("resume the same paid bowl"),[HeldBowl](){return HeldBowl(1,false);});
        Face(59.65f,-5.f,-6.f);
        Key(59.95f,EKeys::E);
        Check(60.32f,TEXT("standing second bite"),[HeldBowl](){return HeldBowl(2,true);});
        Check(62.48f,TEXT("pause between standing bites"),[HeldBowl](){return HeldBowl(2,false);});
        Key(62.86f,EKeys::E);
        Check(63.30f,TEXT("standing last bite"),[HeldBowl](){return HeldBowl(3,true);});
        Check(65.52f,TEXT("empty bowl retained"),[HeldBowl](){return HeldBowl(3,false);});
        Shot(65.64f,TEXT("EmptyBowl.png"));
        Key(65.90f,EKeys::E);
        Check(66.16f,TEXT("no fourth bite"),[HeldBowl](){return HeldBowl(3,false);});
        Stand(66.17f,-95.,108.);
        Use(66.50f,Pot);
        SeatTime+=8.4f;
    }
    else
    {
        Serve(50.79f,TEXT("first bite uses one ramen"),1,1);
        Check(51.24f,TEXT("seasoning follows aimed target"),[this,Chili](){return Kitchen.ChiliRamen()==Chili;});
        if(Chili) Shot(51.84f,TEXT("ChiliBowl.png"));
        Check(54.68f,TEXT("three bites use one portion"),[this,Used](){
            return Kitchen.Carrying() && !Kitchen.Idle() && Used(1,1);
        });
    }
    Check(59.04f,TEXT("finish one meal and free hands"),[this,Walking,Used](){
        return Walking() && Kitchen.Idle() && !Kitchen.Carrying() && !Kitchen.HoldingBowl() &&
            Kitchen.BitesTaken()==0 && !Kitchen.TakingBite() && Used(1,1);
    });

    // A fresh apartment has the second plant above the bed. Drive the
    // shelf through the same E targets as the right sill in HomePlayback.
    const FVector Can=Vectra::FKitchen::CanHome()+FVector(0.,0.,5.);
    Use(59.50f,Can);
    Use(60.15f,Tap);
    Check(63.43f,TEXT("water carried in the can only"),[this](){
        return Kitchen.CarryingWater() && Kitchen.CarryingCan() && !Kitchen.HoldingMug();
    });
    Stand(63.52f,-266.,493.);
    Use(63.91f,FVector(-417.,493.,165.6));
    Check(64.54f,TEXT("pour onto the bookshelf"),[this](){
        return Kitchen.Watering() && Kitchen.CarryingCan();
    });
    Shot(64.76f,TEXT("ShelfWater.png"));
    Check(65.93f,TEXT("independent shelf watering"),[this](){
        const auto& Sim=Mode->Simulation;
        return Kitchen.CarryingCan() && !Kitchen.Watering() && !Kitchen.CarryingWater() &&
            Sim.PlantAgeDays()<.001 && Sim.PlantAgeDays(true)>.01;
    });
    Stand(66.02f,-95.,108.);
    Use(66.38f,Can);
    Check(67.03f,TEXT("return can by the sink"),[this](){return Kitchen.Idle();});

    // Observe the daylight balcony visitor before testing the gate.
    Stand(67.64f,217,428);
    Aim(67.93f,FVector(322,355,105));
    Shot(68.50f,TEXT("Bird.png"));

    // Walk through the slider and stop against the closed gate. The same
    // forward input must then get us down the step into the yard.
    Stand(72.30f,-100,614);
    Aim(72.58f,FVector(65,623,108));
    Key(72.92f,EKeys::E);
    Check(73.78f,TEXT("open slider"),[this](){return bPatioOpen && DoorOpen>.95f && !Court.GateOpen();});
    Face(73.94f,0.f,-8.f);
    Key(74.15f,EKeys::W,2.18f);
    Check(76.68f,TEXT("closed gate blocks walker"),[this,Walking](){
        const FVector Eye=Walker->EyeLocation()-Office->GetActorLocation();
        return Walking() && Eye.Equals(FVector(292,614,165),2.) && !Court.GateOpen();
    });
    Aim(76.77f,FVector(333,616,96));
    Shot(77.00f,TEXT("Gate.png"));
    Key(77.60f,EKeys::E);
    Check(78.53f,TEXT("open gate"),[this](){return Court.GateOpen();});
    Face(78.67f,0.f,-10.f);
    Key(78.86f,EKeys::W,.87f);
    Check(80.12f,TEXT("reach ball on lower court"),[this,Walking](){
        const FVector Eye=Walker->EyeLocation()-Office->GetActorLocation();
        return Walking() && FMath::Abs(Eye.X-466.)<22. && FMath::Abs(Eye.Y-614.)<3. &&
            FMath::Abs(Eye.Z-151.)<2. && Court.GateOpen() && !Court.Held() && Court.Score()==0 &&
            Court.BallLocation().Equals(FVector(510,615,-1),2.);
    });
    Aim(80.26f,FVector(510,615,-1));
    Key(80.51f,EKeys::E);
    Check(80.95f,TEXT("pick up basketball"),[this](){return Court.Held() && Court.Score()==0;});
    Face(81.03f,0.f,-12.f);
    Key(81.27f,EKeys::RightMouseButton,1.46f);
    Key(81.31f,EKeys::W,1.32f);
    Check(82.46f,TEXT("moving dribble has ground contact, no shot"),[this](){
        return Court.Held() && !Court.Attempts() && (bReducedMotion ? !Court.Dribbling() : (Court.Dribbling() && Court.Dribbles()>=1));
    });
    Check(83.05f,TEXT("gather without releasing the shot"),[this](){
        return Court.Held() && !Court.Dribbling() && !Court.Attempts();
    });
    Stand(83.19f,466.,614.);
    SeatTime+=2.44f;
    Aim(81.12f,FVector(1030,580,291));
    Shot(81.39f,TEXT("Court.png"));
    Key(82.05f,EKeys::LeftMouseButton);
    Check(82.33f,TEXT("release ball before score"),[this](){return !Court.Held() && Court.Score()==0;});
    Check(82.70f,TEXT("arc above rim"),[this](){return !Court.Held() && Court.BallLocation().Z>300.;});
    Shot(82.75f,TEXT("Shot.png"));
    Check(84.02f,TEXT("one basket"),[this](){return !Court.Held() && Court.Score()==1 && Court.Attempts()==1 && Court.Streak()==1 && Court.BestStreak()==1;});
    Shot(84.25f,TEXT("Basket.png"));
    Check(85.52f,TEXT("no second score on rebound"),[this](){return Court.Score()==1;});

    // Advance only the isolated company clock. Every sky sample also needs
    // visual review. A correct clock cannot establish correct scene lighting.
    auto SkipTo=[this,&At](float Time,double Elapsed){
        At(Time,[this,Elapsed](){
            auto& Sim=Mode->Simulation;
            if (Sim.ElapsedSeconds()<Elapsed) Sim.Advance(float(Elapsed-Sim.ElapsedSeconds()));
        });
    };
    // Look through the open bedroom window while the garden is in daylight.
    SkipTo(85.65f,89.);
    Stand(85.75f,-192,551);
    Aim(85.95f,FVector(-192,688,166));
    Key(86.17f,EKeys::E);
    Check(87.08f,TEXT("open window for garden view"),[this](){
        return bWindowOpen && WindowOpen>.95f && Kitchen.Idle();
    });
    Aim(87.22f,FVector(-238,1086,41));
    Shot(88.50f,TEXT("Garden.png"));

    auto Clock=[this](){return Vectra::WorldTime(Mode->Simulation.ElapsedSeconds());};
    Stand(89.05f,270,614);
    Face(89.17f,-78.f,-6.f);
    static_assert(Vectra::SecondsPerMinute==3.);
    constexpr double Hour=180.;
    SkipTo(89.31f,5.*Hour);
    Check(90.53f,TEXT("spring shower without snow"),[this,Clock,Walking](){
        const auto T=Clock();
        const auto* Flakes=Office->FindComponentByTag<UInstancedStaticMeshComponent>(TEXT("YardSnow"));
        return Walking() && T.Day==1 && T.Season==0 && T.Hour>14.5 && T.Hour<15. && T.Rain>.9f &&
            T.Snow==0.f && Flakes && !Flakes->IsVisible();
    });
    Shot(91.00f,TEXT("Rain.png"));
    SkipTo(91.75f,12.*Hour);
    Face(91.90f,0.f,25.f);
    Check(93.09f,TEXT("clear spring night"),[Clock](){
        const auto T=Clock();
        return T.Day==1 && T.Hour>21.5 && T.Hour<22. && T.Rain==0.f;
    });
    Shot(93.55f,TEXT("Night.png"));

    // Exercise both clock controls via the home PC. The elapsed-time check
    // distinguishes an actual one-hour skip from a change to the readout.
    Stand(94.10f,-165,-32);
    Aim(94.25f,FVector(20,-14,111));
    Key(94.43f,EKeys::E);
    Check(95.24f,TEXT("home PC before date change"),[this](){
        return View==EView::Desk && bDesktop && !bCalendar;
    });
    Click(95.45f,1420,824);
    Check(95.83f,TEXT("open calendar"),[this](){return View==EView::Desk && bCalendar;});
    Shot(96.05f,TEXT("Calendar.png"));
    const auto Before=MakeShared<double>(0.);
    At(96.85f,[this,Before](){*Before=Mode->Simulation.ElapsedSeconds();});
    Click(97.00f,1157,711);
    Check(97.63f,TEXT("advance one game hour"),[this,Clock,Before](){
        const auto T=Clock();
        return bCalendar && T.Day==1 && T.Hour>22.5 && T.Hour<23. &&
            T.Seconds-*Before>=180. && T.Seconds-*Before<181.5;
    });
    Click(98.00f,1375,711);
    Check(98.60f,TEXT("next morning begins at eight"),[this,Clock](){
        const auto T=Clock();
        return bCalendar && T.Day==2 && T.Hour>=8. && T.Hour<8.05;
    });
    Check(98.71f,TEXT("four weeks per season and calendar rollover"),[](){
        constexpr double DayLength=1440.*Vectra::SecondsPerMinute;
        const auto SecondWeek=Vectra::WorldTime(7.*DayLength);
        const auto LastSpring=Vectra::WorldTime(27.*DayLength);
        const auto NextSpring=Vectra::WorldTime(112.*DayLength);
        return SecondWeek.CalendarDate()==TEXT("Spring 8") && SecondWeek.SeasonWeek()==2 &&
            SecondWeek.WeekdayIndex()==0 && LastSpring.CalendarDate()==TEXT("Spring 28") &&
            LastSpring.SeasonWeek()==4 && LastSpring.WeekdayIndex()==6 &&
            NextSpring.CalendarDate()==TEXT("Spring 1") && NextSpring.Day==113 && NextSpring.SeasonWeek()==1;
    });
    Shot(98.80f,TEXT("Morning.png"));
    Click(99.42f,1420,824);
    Check(99.75f,TEXT("return to desktop"),[this](){return bDesktop && !bCalendar;});
    Key(99.98f,EKeys::Escape);
    Check(100.71f,TEXT("stand after date change"),Walking);

    // Reuse the same viewpoint so seasonal changes are easy to compare.
    Stand(100.95f,270,614);
    Face(101.05f,-78.f,-6.f);
    SkipTo(101.15f,(29.*24.+5.)*Hour);
    Check(102.25f,TEXT("summer heat"),[Clock](){
        const auto T=Clock();
        return T.Day==30 && T.CalendarDate()==TEXT("Summer 2") &&
            T.TemperatureC>=30 && T.Heat>.8f && T.Rain==0.f && T.Snow==0.f;
    });
    Shot(102.64f,TEXT("Heat.png"));
    SkipTo(104.00f,84.*24.*Hour+(10.*60.-Vectra::StartMinute)*Vectra::SecondsPerMinute);
    Check(105.16f,TEXT("winter morning with visible snowfall"),[this,Clock,Walking](){
        const auto T=Clock();
        const auto* Flakes=Office->FindComponentByTag<UInstancedStaticMeshComponent>(TEXT("YardSnow"));
        return Walking() && T.Day==85 && T.CalendarDate()==TEXT("Winter 1") && T.Hour>=10. && T.Hour<10.05 &&
            T.TemperatureC<0 && T.Heat==0.f && T.Snow>.9f && T.Rain==0.f &&
            Flakes && Flakes->IsVisible() && Flakes->GetInstanceCount()>0;
    });
    Shot(105.60f,TEXT("Winter.png"));
    At(106.50f,[Passed,BowlRoute](){
        if (*Passed)
        {
            if (BowlRoute) { UE_LOG(LogTemp,Display,TEXT("VECTRA_BOWL_PASS")); }
            UE_LOG(LogTemp,Display,TEXT("VECTRA_LIFE_PASS"));
        }
        FPlatformMisc::RequestExit(false);
    });
}
#endif
