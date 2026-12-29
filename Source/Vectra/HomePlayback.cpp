#include "VectraLab.h"

#if !UE_BUILD_SHIPPING
#include "WorkshopPawn.h"
#include "AfterHoursPhoto.h"
#include "WorkshopRadioProp.h"
#include "WorldClock.h"
#include "LocalNews.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#include "TimerManager.h"
#include "UnrealClient.h"

// A new, unsaved company. Move directly between fixtures, then exercise the
// normal room and desktop input paths, including both arcade games.
void AVectraLab::TestHome()
{
    if (!Mode || !Walker || !Office || !PlayerOwner || !bAutomated || ActiveSlot!=INDEX_NONE)
    {
        UE_LOG(LogTemp,Error,TEXT("Home path failed at isolated setup"));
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
                Sim.Kit()==Vectra::EKit::Empty && Sim.Cash()==750 && Sim.CartTotal()==0 &&
                Vectra::FHomeControls::Valid(Home.Pack())) return;
            *Passed=false;
            UE_LOG(LogTemp,Error,TEXT("Home path failed at %s (t %.2f, view %d, home %d, clock %.2f, site %d, cart %d)"),
                Stage,Time,int32(View),int32(Home.Pack()),Sim.ElapsedSeconds(),Entertainment.Site,Sim.CartTotal());
        });
    };
    auto Key=[this,&At](float Time,FKey K,float Duration=.15f){
        At(Time,[this,K](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.f));});
        At(Time+Duration,[this,K](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Released,0.f));});
    };
    auto Click=[this,&At](float Time,double X,double Y){
        At(Time,[this,X,Y](){bTestPointer=bTestPress=true; TestPointer=FVector2D(X,Y);});
        At(Time+.18f,[this](){bTestPointer=bTestPress=false;});
    };
    auto Look=[this,&At](float Time,double X,double Y,FVector Target){
        At(Time,[this,X,Y,Target](){
            const FVector Origin=Office->GetActorLocation();
            Walker->SetActorLocation(Origin+FVector(X,Y,90.));
            const auto Facing=(Origin+Target-Walker->EyeLocation()).Rotation();
            Walker->SetLook(Facing.Yaw,Facing.Pitch);
        });
    };
    auto Shot=[&At](float Time,FString Name){
        if(!FParse::Param(FCommandLine::Get(),TEXT("StudioWindow51"))) At(Time,[Name](){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);});
    };
    auto Walking=[this](){return View==EView::Walk && PlayerOwner->GetViewTarget()==Walker.Get();};
    auto Clock=[this](){return Vectra::WorldTime(Mode->Simulation.ElapsedSeconds());};

#include "ControlsPlayback54.inl"
    if(FParse::Param(FCommandLine::Get(),TEXT("VectraSecondSpin")))
    {
        const int32 Visits=DeliveryVisits;
        const auto Guard=[this,Passed,&At](float T,const TCHAR* Stage,TFunction<bool()> Expect){
            At(T,[this,Stage,Passed,Expect](){
                if(Expect() && !bSettings && !bTitle && ActiveSlot==INDEX_NONE) return;
                *Passed=false;
                UE_LOG(LogTemp,Error,TEXT("SecondSpin path failed at %s page=%d quote=%d place=%d light=%d cash=%d"),
                    Stage,int(bSpinApp),SpinQuote,int(SpinPlace),int(SpinLit),Mode->Simulation.Cash());
            });
        };
        Look(.60f,-165.,-32.,FVector(20.,-14.,111.));
        Key(1.05f,EKeys::E);
        Key(2.55f,EKeys::S);
        Guard(3.00f,TEXT("launch"),[this](){return bSpinApp && Mode->Simulation.SecondSpinPrice()==9;});
        Shot(3.10f,TEXT("SpinListing.png"));
        Click(3.45f,1062,693);
        Click(3.76f,1062,693);
        Guard(4.12f,TEXT("double click guard"),[this](){return SpinQuote==9 && Mode->Simulation.Cash()==750;});
        Key(4.27f,EKeys::BackSpace);
        Guard(4.70f,TEXT("cancel quote"),[this](){return !SpinQuote && Mode->Simulation.Cash()==750;});
        Key(5.15f,EKeys::Enter);
        Key(5.96f,EKeys::Enter);
        Guard(6.38f,TEXT("buy once"),[this](){
            const auto& S=Mode->Simulation;
            return S.Cash()==741 && S.SecondSpinSpent()==9 && bSpinPending && !BuySpinLamp(9);
        });
        Shot(6.56f,TEXT("SpinReceipt.png"));
        Key(6.94f,EKeys::Escape);
        Key(7.54f,EKeys::Escape);
        Guard(8.25f,TEXT("separate hardware order"),[this,Walking](){
            auto& S=Mode->Simulation;
            return Walking() && S.BuyKit(S.Revision());
        });
        At(8.52f,[this](){
            SyncWorkshop();
            Mode->Simulation.Advance(16.);
            SyncWorkshop();
            SyncWorkshop();
        });
        Look(8.80f,-251.,-50.,FVector(-239.,-170.,17.));
        Guard(9.15f,TEXT("one visit, two cartons"),[this,Visits](){
            return DeliveryVisits==Visits+1 && Mode->Simulation.Kit()==Vectra::EKit::Delivered &&
                !bSpinPending && !SpinPlace && !bCartonOpen;
        });
        Shot(9.32f,TEXT("SpinDelivery.png"));
        Look(9.58f,-251.,-50.,FVector(-259.,-151.,17.));
        Key(10.03f,EKeys::E);
        Guard(10.47f,TEXT("unbox lamp first"),[this](){return SpinPlace==1 && !bCartonOpen;});
        Look(10.79f,-28.,-69.,FVector(-25.,-201.,78.));
        Shot(11.33f,TEXT("SpinPreview.png"));
        Key(11.57f,EKeys::E);
        Guard(12.03f,TEXT("place on cabinet"),[this](){return SpinPlace>=2 && !SpinLit;});
        Look(12.20f,-28.,-69.,FVector(-25.,-196.,95.));
        Key(12.56f,EKeys::E);
        Guard(13.00f,TEXT("light"),[this](){return SpinLit==1;});
        Look(13.06f,-54.,-87.,FVector(-25.,-196.,95.));
        Shot(13.40f,TEXT("SpinLit.png"));
        Key(13.54f,EKeys::LeftShift,.64f);
        Key(13.76f,EKeys::E);
        Guard(14.28f,TEXT("move"),[this](){return SpinPlace==1 && !SpinLit;});
        Look(14.45f,-28.,-69.,FVector(-32.,-201.,78.));
        Key(14.95f,EKeys::E);
        Guard(15.34f,TEXT("reposition"),[this](){return SpinPlace>=2 && SpinPlace<=6;});
        Look(15.56f,-251.,-50.,FVector(-220.,-190.,16.));
        Key(16.00f,EKeys::E);
        Guard(16.54f,TEXT("hardware still usable"),[this,Visits](){
            return bCartonOpen && DeliveryVisits==Visits+1 && Mode->Simulation.SecondSpinSpent()==9;
        });
        const auto LampOnStand=[this](){
            const auto* Prop=Office->FindComponentByTag<USceneComponent>(TEXT("SecondSpinProp"));
            const auto* Stand=Office->FindComponentByTag<USceneComponent>(TEXT("HomeConsole"));
            if(!Prop || !Stand) return false;
            const auto Offset=Prop->GetRelativeTransform().GetRelativeTransform(Stand->GetRelativeTransform());
            return Offset.GetLocation().Equals({-31.+.60*(SpinPlace-2),-194.,78.04},.05) &&
                Offset.Rotator().Equals(FRotator(0.,-90.,0.),.05);
        };
        At(16.91f,[this](){
            Home.Seats.ConsoleX=-45.;
            Home.Seats.ConsoleY=-180.;
            Home.Seats.ConsoleYaw=15.;
            Home.ShowSeats(Home.Seats);
            SyncWorkshop();
        });
        Guard(17.38f,TEXT("rigid cabinet attachment"),[this,LampOnStand](){
            const auto* Stand=Office->FindComponentByTag<USceneComponent>(TEXT("HomeConsole"));
            return Stand && FMath::Abs(Stand->GetRelativeRotation().Yaw-15.)<.01 && LampOnStand();
        });
        // Verify both later listings using isolated days in the same disposable profile.
        // Neither the offer rendering nor hardware regression is allowed to write a slot.
        const auto LaterListing=[this,&At,&Guard,&Look,&Shot](float T,int32 Day,const TCHAR* Capture){
            At(T,[this,Day](){
                auto& S=Mode->Simulation;
                S=Vectra::FCompanySimulation{};
                S.Advance(float(4320*Day));
                bCartonOpen=false;
                const int Price=S.SecondSpinPrice();
                if(!S.BuySecondSpin(Price,S.Revision())) return;
                SpinDue=S.ElapsedSeconds()+Vectra::FCompanySimulation::DeliverySeconds;
                S.Advance(16.f);
                SpinPlace=26;
                SpinLit=1;
                SyncWorkshop();
            });
            Look(T+.13f,-12.,-57.,{-22.,-169.,95.});
            Guard(T+.48f,TEXT("next daily lamp on the rotated stand"),[this,Day](){
                return Mode->Simulation.SecondSpinSpent()==9+Day*3 &&
                    Office->FindComponentByTag<USceneComponent>(TEXT("SecondSpinProp"))!=nullptr;
            });
            Shot(T+.76f,Capture);
        };
        LaterListing(17.80f,1,TEXT("SpinBanker.png"));
        LaterListing(19.25f,2,TEXT("SpinAmber.png"));
        At(20.74f,[Passed](){
            if(*Passed)
            {
                UE_LOG(LogTemp,Display,TEXT("VECTRA_SECONDSPIN_PASS"));
                UE_LOG(LogTemp,Display,TEXT("VECTRA_HOME_PASS"));
            }
            FPlatformMisc::RequestExit(false);
        });
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("VectraRail")))
    {
        const auto Outside=[Look](float When,double Y){Look(When,185.,390.,{317.,Y,130.});};
        const auto Mounted=[this](int32 Scope,int32 Sensor){
            return RailParts[0].IsValid() && RailParts[1].IsValid() &&
                FMath::Abs(RailParts[0]->GetRelativeLocation().Y+488.-Scope)<2. &&
                FMath::Abs(RailParts[1]->GetRelativeLocation().Y-Sensor)<2.;
        };
        const auto SashAt=[this](int32 Quarter){
            if(!Office || !InstrumentSetup.Valid(bWindowOpen)) return false;
            const auto* Pane=Office->FindComponentByTag<USceneComponent>(TEXT("ApartmentWindowSash"));
            return Pane && FMath::IsNearlyEqual(WindowOpen,Quarter*.25f) &&
                FMath::Abs(Pane->GetRelativeLocation().Z-10.5*Quarter)<.2;
        };
        At(.48f,[this](){bPatioOpen=true; DoorOpen=1.f;});
        Outside(.77f,335.);
        const auto FirstAngle=MakeShared<double>(0.);
        At(1.1f,[this,FirstAngle](){*FirstAngle=CupAngle;});
        Shot(1.57f,TEXT("RailSensor.png"));
        Key(2.10f,EKeys::E);
        Check(2.53f,TEXT("mast display and spinning rotor"),[this,FirstAngle,Mounted](){
            return bInspectWeather && RailReadout!=INDEX_NONE && CupAngle!=*FirstAngle && Mounted(488,335);
        });
        Shot(2.82f,TEXT("RailLive.png"));
        Key(3.27f,EKeys::Escape);
        Key(3.72f,EKeys::R);
        Outside(4.12f,405.);
        Key(4.55f,EKeys::LeftMouseButton);
        Check(4.9f,TEXT("blocked by shelf"),[this,Mounted](){return SlidingRail==2 && Mounted(488,335);});
        Shot(5.08f,TEXT("RailBlocked.png"));
        Outside(5.54f,488.);
        Key(5.90f,EKeys::E);
        Check(6.13f,TEXT("occupied clamp"),[this,Mounted](){return SlidingRail==2 && Mounted(488,335);});
        Outside(6.32f,616.);
        Key(6.65f,EKeys::LeftMouseButton);
        Check(6.94f,TEXT("gate clearance"),[this,Mounted](){return SlidingRail==2 && Mounted(488,335);});
        Outside(7.14f,706.);
        Check(7.50f,TEXT("preview only"),[this,Mounted](){return SlidingRail==2 && InstrumentSetup.Station==335 && Mounted(488,706);});
        Key(7.77f,EKeys::Escape);
        Check(8.13f,TEXT("cancel restores clamp"),[this,Mounted](){return !SlidingRail && Mounted(488,335);});
        Outside(8.33f,335.);
        Key(8.67f,EKeys::R);
        Outside(9.01f,705.);
        Key(9.36f,EKeys::LeftMouseButton);
        Check(9.69f,TEXT("move sensor"),[this,Mounted](){return !SlidingRail && Mounted(488,705) && bRailUndo;});
        Key(9.89f,EKeys::Z);
        Check(10.15f,TEXT("undo sensor"),[this,Mounted](){return !SlidingRail && !bRailUndo && Mounted(488,335);});
        Outside(10.36f,488.);
        Key(10.72f,EKeys::R);
        Outside(11.12f,705.);
        Key(11.53f,EKeys::Right);
        Key(11.97f,EKeys::E);
        Check(12.28f,TEXT("commit scope to far rail"),[this,Mounted](){return !SlidingRail && Mounted(710,335);});
        Outside(12.51f,335.);
        Key(12.85f,EKeys::R);
        Outside(13.20f,482.);
        Key(13.56f,EKeys::LeftMouseButton);
        Check(13.90f,TEXT("station takes vacated span"),[Mounted](){return Mounted(710,482);});
        Shot(14.20f,TEXT("RailMoved.png"));
        Look(14.69f,-192.,551.,{-192.,688.,166.});
        Key(15.11f,EKeys::MouseScrollUp);
        Check(15.5f,TEXT("quarter sash"),[SashAt](){return SashAt(1);});
        Key(15.76f,EKeys::PageUp);
        Check(16.13f,TEXT("half sash"),[SashAt](){return SashAt(2);});
        At(16.33f,[this](){Mode->Simulation.Advance(5.f*60.f*Vectra::SecondsPerMinute);});
        Look(16.64f,-244.,572.,{-267.,686.,130.});
        Shot(17.18f,TEXT("RailSill.png"));
        Key(17.61f,EKeys::E);
        Check(17.88f,TEXT("storm through receiver"),[this,Clock,SashAt](){
            return bInspectWeather && Clock().Rain>.9f && SashAt(2) && RailReadout%10==2;
        });
        Shot(18.20f,TEXT("RailRain.png"));
        At(18.64f,[this,FirstAngle](){
            bReducedMotion=true;
            *FirstAngle=CupAngle;
            auto& Sim=Mode->Simulation;
            Sim.Advance(float((3.*Vectra::DaysPerSeason*1440.+600.-Vectra::StartMinute)*Vectra::SecondsPerMinute-Sim.ElapsedSeconds()));
        });
        Check(19.15f,TEXT("winter and still motion"),[this,Clock,FirstAngle](){
            return bInspectWeather && Clock().Snow>.9f && RailReadout%10==3 && CupAngle==*FirstAngle;
        });
        Shot(19.39f,TEXT("RailWinter.png"));
        Key(19.83f,EKeys::E);
        Look(20.06f,-192.,551.,{-192.,688.,166.});
        Key(20.39f,EKeys::MouseScrollDown);
        Check(20.65f,TEXT("lower window"),[SashAt](){return SashAt(1);});
        Key(20.87f,EKeys::E);
        Check(21.12f,TEXT("close sash"),[SashAt](){return SashAt(0);});
        Key(21.36f,EKeys::E);
        Check(21.64f,TEXT("full travel unchanged"),[SashAt](){return SashAt(4);});
        At(21.9f,[this](){bWaitForDusk=true;});
        Look(22.16f,185.,651.,{308.,710.,134.});
        Shot(22.67f,TEXT("RailOptics.png"));
        Key(23.06f,EKeys::E);
        Check(23.57f,TEXT("moved instrument still works"),[this,Mounted](){
            return Mounted(710,482) && Entertainment.CameraActive && Entertainment.CameraRoll && Entertainment.CameraRoll->Scope.Active;
        });
        Key(23.88f,EKeys::Escape);
        Check(24.21f,TEXT("release after optics"),[this,Walking](){return Walking() && !Entertainment.CameraActive && !Walker->bInAlbum;});
        At(24.62f,[Passed](){
            if(*Passed)
            {
                UE_LOG(LogTemp,Display,TEXT("VECTRA_RAIL_PASS"));
                UE_LOG(LogTemp,Display,TEXT("VECTRA_HOME_PASS"));
            }
            FPlatformMisc::RequestExit(false);
        });
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("VectraSky")))
    {
        const auto Sky=[this](){return Entertainment.CameraActive && Entertainment.CameraRoll &&
            Entertainment.CameraRoll->Scope.Active && Walker->bInAlbum;};
        const auto SetHour=[this](int Minutes){
            auto& S=Mode->Simulation;
            S.Advance(float((Minutes-Vectra::StartMinute)*Vectra::SecondsPerMinute-S.ElapsedSeconds()));
        };
        At(.52f,[this](){bPatioOpen=true; DoorOpen=1.f;});
        Look(.76f,174.,532.,{309.,488.,135.});
        Shot(1.92f,TEXT("SkyScope.png"));
        Key(2.39f,EKeys::E);
        Check(2.81f,TEXT("daylight and recurring sky guide"),[this,Walking,Clock](){
            const auto At=[](int Minutes){return Vectra::WorldTime((Minutes-Vectra::StartMinute)*Vectra::SecondsPerMinute);};
            const auto Dawn=At(1440+300);
            bool Report=false;
            for(int I=0;I<24;++I)
            {
                const auto T=At(18*60+I);
                if(Vectra::LocalNews::Caption(T).Contains(TEXT("Meteor"))) Report=true;
            }
            return Walking() && !Entertainment.CameraActive && Report &&
                Vectra::LocalNews::SkyGuide(Clock()).Contains(TEXT("Tonight")) &&
                Vectra::LocalNews::Meteors(At(1260)) && !Vectra::LocalNews::Meteors(At(1380)) &&
                !Vectra::AfterHours::FObservatory::Dark(Dawn) &&
                Vectra::LocalNews::Meteors(At(4*1440+1260)) && !Vectra::LocalNews::Meteors(At(1440+1260));
        });
        Look(3.12f,-165.,-32.,FVector(20.,-14.,111.));
        Key(3.64f,EKeys::E);
        Click(4.94f,1425,821);
        Shot(5.56f,TEXT("SkyClock.png"));
        Click(6.10f,813,743);
        Check(6.68f,TEXT("PC waits for night without skipping day"),[this,Clock](){
            return bCalendar && Clock().Day==1 && Clock().Hour>=21. && Clock().Hour<21.02 && !bWaitForDusk;
        });
        Click(6.91f,1425,821);
        Key(7.48f,EKeys::Escape);
        Look(8.27f,174.,532.,{309.,488.,135.});
        Shot(8.68f,TEXT("SkyDusk.png"));
        Key(9.06f,EKeys::E);
        Check(9.70f,TEXT("balcony optics"),[this,Sky](){
            return Sky() && Entertainment.CameraRoll->Scope.Target==3 && Entertainment.CameraRoll->Scope.Trail;
        });
        Shot(9.97f,TEXT("SkyShower.png"));
        Key(10.64f,EKeys::LeftMouseButton);
        Key(11.34f,EKeys::F7);
        Check(11.92f,TEXT("meteor negative in album"),[this,Sky](){
            if(!Sky() || Entertainment.PhotoCount!=1 || !Entertainment.CameraRoll->Lens.Reviewing) return false;
            TArray<FColor> Pixels;
            const auto& Roll=*Entertainment.CameraRoll;
            if(!Roll.ReadExposure(Cast<UTextureRenderTarget2D>(Roll.Shots[0].Get()),Pixels)) return false;
            int Bright=0,Dark=0;
            for(const auto& Pixel:Pixels) { Bright+=int(Pixel.B>175); Dark+=int(Pixel.R<68); }
            return Bright>100 && Dark>Pixels.Num()/2;
        });
        Shot(12.10f,TEXT("SkyAlbum.png"));
        Key(12.81f,EKeys::P);
        Key(13.30f,EKeys::F);
        Check(13.66f,TEXT("fridge and wall prints"),[this,Sky](){
            return Sky() && Entertainment.PinnedPhoto==0 && Entertainment.CameraRoll->Lens.Framed==0;
        });
        Key(13.97f,EKeys::F7);
        Key(14.43f,EKeys::Two);
        Key(14.98f,EKeys::MouseScrollUp);
        Check(15.45f,TEXT("optical zoom"),[this,Sky](){
            return Sky() && Entertainment.CameraRoll->Scope.Zoom==2 && Entertainment.CameraRoll->Scope.Target==1;
        });
        Shot(15.65f,TEXT("SkyPlanet.png"));
        Key(16.28f,EKeys::Three);
        Key(16.74f,EKeys::Right,.35f);
        Check(17.24f,TEXT("aim at blue planet"),[this,Sky](){
            return Sky() && Entertainment.CameraRoll->Scope.Offset.X<0. && Entertainment.CameraRoll->Scope.Target==2;
        });
        Key(17.50f,EKeys::One);
        Shot(18.04f,TEXT("SkyMoon.png"));
        Key(18.64f,EKeys::Escape);
        At(19.09f,[this](){bReducedMotion=true;});
        Look(19.33f,174.,532.,{580.,346.,455.});
        Shot(19.89f,TEXT("SkyOutside.png"));
        Look(20.23f,174.,532.,{309.,488.,135.});
        Key(20.64f,EKeys::E);
        Key(21.06f,EKeys::Five);
        Key(21.39f,EKeys::G);
        Check(21.66f,TEXT("still eyepiece"),[this,Sky](){
            return Sky() && Entertainment.CameraRoll->Scope.Target==4 && !Entertainment.CameraRoll->Scope.Guides;
        });
        Shot(21.79f,TEXT("SkyStill.png"));
        At(22.02f,[SetHour](){SetHour(1380);});
        Check(22.56f,TEXT("end shower"),[this,Sky](){return Sky() && !Entertainment.CameraRoll->Scope.Trail;});
        At(22.90f,[SetHour](){SetHour(1740);});
        Check(23.49f,TEXT("dawn releases movement"),[this,Walking](){
            return Walking() && !Entertainment.CameraActive && !Walker->bInAlbum && !Walker->bUsingCamera;
        });
        Shot(23.78f,TEXT("SkyReturn.png"));
        Key(24.45f,EKeys::F8);
        Key(25.12f,EKeys::Enter);
        Check(25.70f,TEXT("ordinary camera after telescope"),[this](){
            return Entertainment.PhotoCount==2 && Entertainment.CameraActive && !Entertainment.CameraRoll->Scope.Active;
        });
        Key(26.00f,EKeys::Escape);
        At(26.78f,[Passed](){
            if(*Passed)
            {
                UE_LOG(LogTemp,Display,TEXT("VECTRA_SKY_PASS"));
                UE_LOG(LogTemp,Display,TEXT("VECTRA_HOME_PASS"));
            }
            FPlatformMisc::RequestExit(false);
        });
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("VectraRadar")))
    {
        const bool Wall=FParse::Param(FCommandLine::Get(),TEXT("VectraRadarWall"));
        if(Wall) At(.48f,[this](){Home.Restore(Home.Pack()|Home.WallTV);});
        Look(.60f,-288.,30.,FVector(-381.5,29.8,44.));
        Key(1.02f,EKeys::E);
        Key(2.08f,EKeys::R);
        Key(2.51f,EKeys::R);
        const auto Radar=[this,Wall](int32 Offset)
        {
            return bOnSofa && Home.OnStand()!=Wall && Home.TVChannel()==2 && Home.RadarHour()==Offset;
        };
        const auto ForecastAt=MakeShared<double>(0.);
        Check(3.80f,TEXT("live radar at home"),[Radar,Clock](){
            const auto Now=Clock();
            const auto Wet=Vectra::LocalNews::Outlook(Now,5);
            const auto Late=Vectra::WorldTime((1430.-Vectra::StartMinute)*Vectra::SecondsPerMinute);
            const auto Tomorrow=Vectra::LocalNews::Outlook(Late,1);
            return Radar(0) && Now.Rain<.05f &&
                Vectra::LocalNews::NextChange(Now)==TEXT("Rain from 13:11") &&
                Vectra::LocalNews::NextChange(Wet)==TEXT("Rain ends 16:20") &&
                Tomorrow.Day==Late.Day+1 && Tomorrow.ClockText()==TEXT("00:50") &&
                Vectra::LocalNews::NextChange(Tomorrow)==TEXT("Dry for 6 hours");
        });
        Shot(4.04f,TEXT("RadarLive.png"));
        Key(4.82f,Wall ? EKeys::MouseScrollDown : EKeys::PageDown);
        Check(5.11f,TEXT("weather wraps six hours"),[Radar](){return Radar(6);});
        Key(5.36f,EKeys::PageDown);
        Check(5.70f,TEXT("showers predicted without advancing time"),[Radar,Clock,ForecastAt](){
            const auto Live=Clock(), Future=Vectra::LocalNews::Outlook(Live,5);
            *ForecastAt=Future.Seconds;
            return Radar(5) && Live.Seconds<30. && Live.Rain<.05f && Future.Rain>.95f;
        });
        Shot(5.96f,TEXT("RadarOutlook.png"));
        Key(6.73f,Wall ? EKeys::MouseScrollUp : EKeys::PageUp);
        Key(7.17f,EKeys::PageUp);
        Check(7.48f,TEXT("forecast wraps to live"),[Radar](){return Radar(0);});
        Key(7.69f,EKeys::R);
        Check(8.10f,TEXT("weather clears for Chip Lab"),[this](){
            return Home.TVChannel()==3 && Home.RadarHour()==INDEX_NONE;
        });
        Key(8.31f,EKeys::R);
        Key(8.72f,EKeys::R);
        Key(9.14f,EKeys::R);
        Check(9.44f,TEXT("news returns after cycling"),[this](){
            return Home.TVChannel()==1 && Home.RadarHour()==INDEX_NONE && !Home.BroadcastingSale();
        });
        Key(9.69f,EKeys::R);
        Key(10.35f,EKeys::Escape);
        Look(11.18f,-165.,-32.,FVector(20.,-14.,111.));
        Key(11.55f,EKeys::E);
        Click(12.82f,1425,821);
        Check(13.11f,TEXT("forecast beside calendar"),[this,Clock](){
            return View==EView::Desk && bDesktop && bCalendar && Clock().Seconds<35. &&
                Vectra::LocalNews::Outlook(Clock(),5).Rain>.95f;
        });
        Shot(13.44f,TEXT("RadarCalendar.png"));
        Click(14.16f,800,530);
        Check(14.49f,TEXT("forecast leaves date unchanged"),[this,Clock](){
            return bCalendar && Clock().Seconds<35.;
        });
        for(int32 I=0;I<5;++I) Click(14.80f+.72f*I,1143,710);
        Check(18.32f,TEXT("five calendar hours match preview"),[this,Clock,ForecastAt](){
            return bCalendar && FMath::Abs(Clock().Seconds-*ForecastAt)<35. && Clock().Rain>.95f;
        });
        Click(18.56f,1425,821);
        Key(19.1f,EKeys::Escape);
        Check(19.85f,TEXT("walk after forecast"),[this,Walking](){return Walking() && !bCalendar;});
        Look(20.06f,-288.,30.,FVector(-381.5,29.8,44.));
        Key(20.4f,EKeys::E);
        Check(22.15f,TEXT("live rain on return"),[Radar,Clock](){return Radar(0) && Clock().Rain>.95f;});
        Shot(22.32f,TEXT("RadarRain.png"));
        At(23.16f,[this](){
            auto& S=Mode->Simulation;
            const double WinterMorning=(3.*Vectra::DaysPerSeason*1440.+600.-Vectra::StartMinute)*Vectra::SecondsPerMinute;
            S.Advance(float(WinterMorning-S.ElapsedSeconds()));
        });
        Check(24.08f,TEXT("winter radar and snow agree"),[Radar,Clock](){
            return Radar(0) && Clock().Season==3 && Clock().Snow>.95f && Clock().Rain==0.f;
        });
        Shot(24.38f,TEXT("RadarSnow.png"));
        At(25.10f,[this](){bReducedMotion=true;});
        Key(25.41f,EKeys::PageUp);
        Check(25.89f,TEXT("reduced motion forecast"),[this,Radar](){return Radar(1) && !bTVFocus;});
        Key(26.17f,EKeys::R);
        Key(26.64f,EKeys::Escape);
        Check(27.52f,TEXT("radar clean exit"),[this,Walking](){
            return Walking() && !bOnSofa && Home.RadarHour()==INDEX_NONE;
        });
        At(27.81f,[Passed](){
            if(*Passed)
            {
                UE_LOG(LogTemp,Display,TEXT("VECTRA_RADAR_PASS"));
                UE_LOG(LogTemp,Display,TEXT("VECTRA_HOME_PASS"));
            }
            FPlatformMisc::RequestExit(false);
        });
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("VectraChipLab")))
    {
        const bool Wall=FParse::Param(FCommandLine::Get(),TEXT("VectraChipWall"));
        if(Wall) At(.48f,[this](){Home.Restore(Home.Pack()|Home.WallTV);});
        Look(.60f,-288.,30.,FVector(-381.5,29.8,44.));
        Key(1.02f,EKeys::E);
        const auto Watching=[this,Wall](const TCHAR* Title)
        {
            return bOnSofa && (Home.OnStand()!=Wall) && Home.TVChannel()==3 && FString(Home.TVTitle()).Contains(Title);
        };
        Key(2.05f,EKeys::R);
        Key(2.42f,EKeys::R);
        Key(2.8f,EKeys::R);
        Check(3.96f,TEXT("original Chip Lab opening"),[Watching](){return Watching(TEXT("Inside"));});
        Key(4.15f,Wall ? EKeys::MouseScrollDown : EKeys::PageDown);
        Check(4.59f,TEXT("previous wraps to frame pacing"),[Watching](){return Watching(TEXT("Frame pacing"));});
        Shot(4.92f,TEXT("ChipPacing.png"));
        Key(5.24f,EKeys::PageDown);
        Check(5.77f,TEXT("cooling program"),[Watching](){return Watching(TEXT("Cooling"));});
        Shot(8.3f,TEXT("ChipLayers.png"));
        Shot(15.25f,TEXT("ChipContact.png"));
        Shot(18.77f,TEXT("ChipFins.png"));
        Check(23.92f,TEXT("automatic program change"),[Watching](){return Watching(TEXT("Frame pacing"));});
        Key(24.11f,Wall ? EKeys::MouseScrollUp : EKeys::PageUp);
        Check(24.48f,TEXT("forward wraps to opening"),[Watching](){return Watching(TEXT("Inside"));});
        Key(24.72f,EKeys::Right);
        Check(25.04f,TEXT("look away releases the lens"),[this](){return !bTVFocus;});
        At(25.22f,[this](){bReducedMotion=true;});
        Key(25.44f,EKeys::PageDown);
        Key(25.86f,EKeys::PageDown);
        Check(26.23f,TEXT("reduced motion selection"),[this,Watching](){
            return Watching(TEXT("Cooling")) && bReducedMotion && !bTVFocus;
        });
        Shot(26.52f,TEXT("ChipStill.png"));
        Key(26.87f,EKeys::R);
        Check(27.2f,TEXT("remote exits to quiz"),[this](){return Home.TVChannel()==4 && Home.QuizRound()==1;});
        Key(27.48f,EKeys::Escape);
        Check(28.34f,TEXT("leave sofa after program"),[this,Walking](){return Walking() && !bOnSofa;});
        At(28.65f,[Passed](){
            if(*Passed)
            {
                UE_LOG(LogTemp,Display,TEXT("VECTRA_CHIP_LAB_PASS"));
                UE_LOG(LogTemp,Display,TEXT("VECTRA_HOME_PASS"));
            }
            FPlatformMisc::RequestExit(false);
        });
        return;
    }
#include "AfterHoursPlayback.inl"
#include "PlantPlayback.inl"
    if(FParse::Param(FCommandLine::Get(),TEXT("VectraDesk")))
    {
        // Park the chair independently so its old slide track is free.
        auto RotateFixture=[this,&At,&Key](float T,FVector Pose){
            At(T,[this,Pose](){bTestPointer=true; TestPointer={187.,86.}; RugPreview=Pose;});
            Key(T+.28f,EKeys::E);
        };
        Look(.60f,-184.,-120.,FVector(-78.,-130.,50.));
        Key(1.f,EKeys::B);
        At(1.65f,[this](){bTestPointer=true; TestPointer={187.,86.};});
        RotateFixture(1.98f,{-24.,-137.,-10.});
        Key(2.84f,EKeys::Enter);
        Key(3.32f,EKeys::Enter);
        Check(4.f,TEXT("park independent chair"),[this,Walking](){
            return Walking() && Home.Seats.CustomChair && Home.Seats.ChairYaw==5.;
        });
        At(4.14f,[this](){bTestPointer=false;});
        Look(4.32f,-205.,-14.,FVector(-19.,-14.,74.));
        Key(4.70f,EKeys::B);
        Check(5.32f,TEXT("select physical desktop"),[this](){return bMoveDesk && bRugMove;});
        At(5.4f,[this](){bTestPointer=true; TestPointer={187.,86.};});
        RotateFixture(5.72f,{-291.,-32.,-15.});
        Key(6.44f,EKeys::Enter);
        Check(6.79f,TEXT("protect spawn"),[this](){return bMoveDesk && SeatBlock && !Home.SeatsChanged();});
        const FTransform Frame(FRotator(0.,-10.,0.),FVector(-88.,0.,0.));
        const auto Attached=[this,Frame](){
            const FVector O=Office->GetActorLocation();
            auto* Notice=Office->FindComponentByTag<USceneComponent>(TEXT("CustomerMailNotice"));
            auto* Lead=Office->FindComponentByTag<UPrimitiveComponent>(TEXT("OfficeLeadCustom"));
            auto* Old=Office->FindComponentByTag<UPrimitiveComponent>(TEXT("OfficeLead0"));
            return Home.DeskPose().Equals(Frame,.01) && Lead && Lead->IsVisible() && !Lead->bHiddenInGame &&
                Old && Old->bHiddenInGame && Notice && Notice->GetRelativeLocation().Equals(Frame.GetLocation(),.1) &&
                Shipping.Printer.IsValid() && Shipping.Carton.IsValid() &&
                Shipping.Printer->GetActorLocation().Equals(O+Frame.TransformPosition({-20.,53.,83.}),.1) &&
                Shipping.Carton->GetActorLocation().Equals(O+Frame.TransformPosition({9.,53.,80.}),.1);
        };
        RotateFixture(7.f,{-88.,0.,-25.});
        Shot(7.81f,TEXT("DeskPreview.png"));
        Check(8.f,TEXT("rotated attachments"),[this,Attached](){
            if(SeatBlock) UE_LOG(LogTemp,Error,TEXT("Desk obstacle %s"),SeatBlock);
            return !SeatBlock && Attached();
        });
        Key(8.22f,EKeys::Enter);
        Check(8.62f,TEXT("staged desk"),[this,Attached](){
            return !bRugMove && Home.Seating().CustomDesk && !Home.Seats.CustomDesk && Attached();
        });
        Key(8.85f,EKeys::Z);
        Check(9.24f,TEXT("undo desk"),[this](){return !Home.SeatsChanged() && Home.DeskPose().Equals(FTransform::Identity);});
        Key(9.54f,EKeys::M);
        RotateFixture(10.12f,{-88.,0.,-25.});
        Key(11.f,EKeys::Escape);
        Check(11.48f,TEXT("cancel desk"),[this](){return !bRugMove && !Home.SeatsChanged() && Home.DeskPose().Equals(FTransform::Identity);});
        Key(11.80f,EKeys::M);
        RotateFixture(12.43f,{-88.,0.,-25.});
        Key(13.25f,EKeys::Enter);
        Key(13.80f,EKeys::Enter);
        At(14.10f,[this](){bTestPointer=false;});
        Check(14.58f,TEXT("apply office and collision"),[this,Walking,Attached](){
            return Walking() && Home.Seats.CustomDesk && Home.Seats==Walker->Seats && Attached() &&
                Home.Seats.ChairX==-24. && Home.Seats.ChairY==-137.;
        });
        Look(14.81f,-207.,20.,Frame.TransformPosition({20.,-71.,94.}));
        Shot(15.4f,TEXT("DeskAfter.png"));
        Key(15.82f,EKeys::E);
        Check(16.46f,TEXT("moved fan"),[this](){return bHarborOn;});
        Look(16.72f,-205.,22.,Frame.TransformPosition({20.,-14.,111.}));
        Key(17.12f,EKeys::E);
        Check(18.20f,TEXT("rotated PC camera"),[this,Frame](){
            return View==EView::Desk && bDesktop && ViewCamera &&
                (ViewCamera->GetActorLocation()-Office->GetActorLocation()).Equals(Frame.TransformPosition({-42.,-14.,111.}),.1) &&
                ViewCamera->GetActorRotation().Equals(Frame.Rotator(),.1);
        });
        Shot(18.55f,TEXT("DeskMonitor.png"));
        Key(19.05f,EKeys::Escape);
        Check(20.08f,TEXT("leave PC"),[Walking,Attached](){return Walking() && Attached();});
        // A moved chair turns at its own pivot. Changing motion settings
        // during the spin should settle it without shifting its casters.
        Look(20.32f,-138.,-121.,{-24.,-137.,51.});
        Key(20.69f,EKeys::R);
        const auto ChairPivot=[this](bool InMotion){
            auto* Base=Office->FindComponentByTag<USceneComponent>(TEXT("HomeDeskChair"));
            auto* Top=Office->FindComponentByTag<USceneComponent>(TEXT("HomeChairSwivel"));
            return Base && Top && Home.ChairSpinning()==InMotion &&
                FMath::Abs(Base->GetRelativeRotation().Yaw-5.)<.05 &&
                (InMotion ? FMath::Abs(Top->GetRelativeRotation().Yaw)>2. : Top->GetRelativeRotation().IsNearlyZero());
        };
        Check(21.05f,TEXT("moved chair free swivel"),[ChairPivot](){return ChairPivot(true);});
        At(21.18f,[this](){bReducedMotion=true;});
        Check(23.02f,TEXT("settle modified motion"),[ChairPivot](){return ChairPivot(false);});
        At(23.24f,[this](){bReducedMotion=false;});
        // The legacy desk test starts fully furnished. Exercise the room
        // selector without committing a change to the independent chair.
        Look(23.43f,-226.,-30.,FVector(-46.,20.,181.));
        Key(23.74f,EKeys::B);
        Check(24.59f,TEXT("open room selector with custom desk"),[this,Attached](){
            return Home.Decorating() && !bRugMove && Attached();
        });
        // A released mouse stays on the button. Do not hand control back
        // to a real system cursor between the click and the Tab key.
        At(24.75f,[this](){bTestPointer=bTestPress=true; TestPointer={271.,593.};});
        At(24.93f,[this](){bTestPress=false;});
        Check(25.15f,TEXT("desk move starts under the same cursor"),[this](){
            if(!bMoveDesk || !bRugMove || !FMath::IsNearlyZero(RugPreview.Y,.1))
            {
                UE_LOG(LogTemp,Error,TEXT("Desk selection move %d printer %d paint %d tv %d row %d cursor %s pose %s"),
                    int(bMoveDesk),int(bMovePrinter),int(Home.Painting()),int(bTVDecor),Home.DecorRow(),
                    *RugMouse.ToString(),*RugPreview.ToString());
                return false;
            }
            return true;
        });
        Key(25.37f,EKeys::Tab);
        Check(25.81f,TEXT("desk crosses divider without moving chair"),[this](){
            if(!bMoveDesk || !bRugNorth || !FMath::IsNearlyEqual(RugPreview.Y,460.,.1))
                UE_LOG(LogTemp,Error,TEXT("Desk transfer move %d north %d pose %s"),int(bMoveDesk),int(bRugNorth),*RugPreview.ToString());
            return bMoveDesk && bRugNorth && FMath::IsNearlyEqual(RugPreview.Y,460.,.1) &&
                Home.DeskPose().GetLocation().Y>400. && Home.Seats.DeskY==0. && Home.Seats.ChairY==-137.;
        });
        Key(26.04f,EKeys::Tab);
        Check(26.49f,TEXT("stationary pointer keeps desk position on return"),[this,Attached](){
            return bMoveDesk && !bRugNorth && !SeatBlock && Attached();
        });
        Key(26.69f,EKeys::Escape);
        Key(27.17f,EKeys::Escape);
        Check(27.81f,TEXT("cancel both previews with the fan running"),[this,Walking,Attached](){
            return Walking() && bHarborOn && Attached() && !Home.Decorating();
        });
        // The home test has a dedicated UserDir. Keep remapping temporary.
        const auto SavedBindings=MakeShared<Vectra::FWorkshopBindings>();
        const auto Rebind=[this,&At](float T,const TCHAR* Name){
            At(T,[this,Name](){
                GConfig->SetString(TEXT("Workshop.Bindings"),TEXT("Build"),Name,GGameUserSettingsIni);
                Walker->Bindings.Load();
            });
        };
        At(27.94f,[this,SavedBindings](){*SavedBindings=Walker->Bindings;});
        Rebind(28.15f,TEXT("G"));
        Key(28.45f,EKeys::G);
        At(29.04f,[this](){bTestPress=true; TestPointer={271.,593.};});
        const auto GridBefore=MakeShared<bool>(false);
        At(29.33f,[this,GridBefore](){*GridBefore=bRugGrid;});
        Key(29.62f,EKeys::G);
        Check(29.98f,TEXT("shared build key toggles snap and retains the desk"),[this,GridBefore](){
            return Home.Decorating() && bMoveDesk && bRugGrid!=*GridBefore;
        });
        Key(30.21f,EKeys::Escape);
        Key(30.65f,EKeys::Escape);
        Look(31.09f,-205.,22.,Frame.TransformPosition({-20.,53.,83.}));
        Rebind(31.38f,TEXT("RightShift"));
        Key(31.65f,EKeys::RightShift);
        Check(32.34f,TEXT("select printer directly on angled desk"),[this,Attached](){
            return bMovePrinter && !bMoveDesk && Attached();
        });
        Key(32.56f,EKeys::RightShift,.65f);
        Key(32.79f,EKeys::Right);
        Check(33.13f,TEXT("shared shift nudges one cm without exiting"),[this](){
            return bMovePrinter && PrinterPreview.Y==54. && Home.Seats.PrinterY==53.;
        });
        Key(33.43f,EKeys::Escape);
        Check(33.84f,TEXT("escape restores printer and chair"),[this,Attached](){
            return Home.Decorating() && !bMovePrinter && Attached() && Home.Seats.ChairY==-137.;
        });
        Key(34.05f,EKeys::Escape);
        At(34.38f,[this,SavedBindings](){
            bTestPointer=false;
            Walker->Bindings=*SavedBindings;
            GConfig->RemoveKey(TEXT("Workshop.Bindings"),TEXT("Build"),GGameUserSettingsIni);
        });
        At(34.77f,[Passed](){
            if(*Passed){UE_LOG(LogTemp,Display,TEXT("VECTRA_DESK_PASS")); UE_LOG(LogTemp,Display,TEXT("VECTRA_HOME_PASS"));}
            FPlatformMisc::RequestExit(false);
        });
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("VectraSeats")))
    {
        // Direct selection and a blocked turn, followed by a diagonal move.
        Look(.65f,-225.,0.,FVector(-377.,0.,44.));
        Key(1.f,EKeys::B);
        Check(1.64f,TEXT("B on sofa"),[this](){return bMoveSofa && bRugMove;});
        At(1.78f,[this](){bTestPointer=true; TestPointer=FVector2D(199,90);});
        Key(2.1f,EKeys::E);
        Key(2.50f,EKeys::Enter);
        Check(2.84f,TEXT("reject wall overlap"),[this](){return bMoveSofa && SeatBlock && !Home.SeatsChanged();});
        auto Position=[this,&At,&Key](float T,FVector Pose){
            At(T,[this,Pose](){RugPreview=Pose;});
            Key(T+.22f,EKeys::E);
        };
        Position(3.05f,{-300.,105.,22.});
        Shot(3.88f,TEXT("SeatMove.png"));
        Key(4.40f,EKeys::Enter);
        Check(4.81f,TEXT("stage sofa"),[this](){
            return !bRugMove && Home.SeatsChanged() && Home.Seating().Yaw==37. && Home.Seats.Yaw==0.;
        });
        Key(5.f,EKeys::Z);
        Check(5.37f,TEXT("undo sofa"),[this](){return !Home.SeatsChanged() && Home.Seating().X==-391.;});
        Key(5.62f,EKeys::C);
        Position(6.10f,{-300.,105.,22.});
        Key(6.88f,EKeys::Enter);
        Key(7.42f,EKeys::Enter);
        Check(8.20f,TEXT("apply sofa"),[this,Walking](){
            return Walking() && !Home.Decorating() && Home.Seats.Yaw==37. && Home.Seats==Walker->Seats;
        });
        Check(8.31f,TEXT("chair under desk and facing out"),[](){
            WorkshopMovement::FSeats P;
            P.CustomChair=true; P.ChairX=-60.; P.ChairY=0.; P.ChairYaw=-35.;
            if(Vectra::FHomeControls::RoomIssue(P,0,{0.,460.,0.},true)) return false;
            P.ChairYaw=145.;
            return Vectra::FHomeControls::RoomIssue(P,0,{0.,460.,0.},true)!=nullptr;
        });
        Check(8.37f,TEXT("bedroom chair respects occupant and doorway"),[](){
            WorkshopMovement::FSeats P;
            P.CustomChair=true; P.ChairX=-168.; P.ChairY=388.;
            const FVector Person(P.ChairX,P.ChairY,0.);
            if(Vectra::FHomeControls::RoomIssue(P,0,{0.,460.,0.},true) ||
                !Vectra::FHomeControls::RoomIssue(P,0,{0.,460.,0.},true,&Person)) return false;
            P.ChairY=260.;
            return Vectra::FHomeControls::RoomIssue(P,0,{0.,460.,0.},true)!=nullptr;
        });
        Look(8.52f,-184.,-120.,FVector(-78.,-130.,50.));
        Key(8.9f,EKeys::B);
        Check(9.45f,TEXT("B on desk chair"),[this](){return bMoveChair && bRugMove;});
        Key(9.48f,EKeys::Tab,.07f);
        Check(9.59f,TEXT("chair crosses rooms in preview only"),[this](){
            return bMoveChair && bRugNorth && RugPreview.Y>220. && !Home.Seats.CustomChair;
        });
        Key(9.61f,EKeys::Tab,.07f);
        // Exercise the real mouse path, starting at a projected floor point.
        At(9.82f,[this](){
            FVector2D Screen;
            int32 Width=0,Height=0;
            PlayerOwner->GetViewportSize(Width,Height);
            const double Ratio=FMath::Min(Width/1600.,Height/900.);
            if(Ratio>0. && PlayerOwner->ProjectWorldLocationToScreen(
                Office->GetActorLocation()+FVector(-120.,-60.,1.),Screen))
                TestPointer=(Screen-FVector2D(Width*.5,Height*.5))/Ratio+FVector2D(800.,450.);
        });
        Key(10.02f,EKeys::E);
        Key(10.25f,EKeys::LeftShift);
        Key(10.27f,EKeys::E);
        Shot(10.48f,TEXT("SeatChair.png"));
        Key(10.95f,EKeys::Enter);
        Key(11.49f,EKeys::Enter);
        Check(12.17f,TEXT("apply chair"),[this,Walking](){
            return Walking() && Home.Seats.CustomChair && Home.Seats.ChairYaw==16. &&
                Home.Seats.ChairX==-120. && Home.Seats.ChairY==-60. && Home.Seats==Walker->Seats;
        });
        At(12.34f,[this](){bTestPointer=false;});
        Look(12.48f,-199.,144.,FVector(-274.5,87.85,44.));
        Key(12.85f,EKeys::E);
        Check(13.75f,TEXT("rotated seat camera"),[this](){
            return bOnSofa && (ViewCamera->GetActorLocation()-Office->GetActorLocation()).Equals(Home.SeatLocation(-29.8,119.),1.);
        });
        Key(14.06f,EKeys::R);
        Check(14.50f,TEXT("sofa remote"),[this](){return bOnSofa && Home.TVChannel()==1;});
        Shot(14.83f,TEXT("SeatRest.png"));
        Key(15.21f,EKeys::Escape);
        Check(15.99f,TEXT("stand in original aisle"),[this,Walking](){
            return Walking() && !bOnSofa && (Walker->EyeLocation()-Office->GetActorLocation()).Equals(FVector(-199.,144.,165.),1.);
        });
        Look(16.19f,-157.,-52.,Home.TVLocation());
        const TCHAR* Titles[]={TEXT("Inside"),TEXT("Power"),TEXT("Replay"),TEXT("Made Here")};
        const TCHAR* Frames[]={TEXT("TVCutaway.png"),TEXT("TVPower.png"),TEXT("TVFrames.png"),TEXT("TVLocal.png")};
        for(int32 I=0;I<4;++I)
        {
            const float T=16.62f+2.7f*I;
            if(I) Key(T-.5f,EKeys::E);
            Key(T,EKeys::E);
            Key(T+.50f,EKeys::E);
            Check(T+.96f,Titles[I],[this,Title=Titles[I]](){return Home.TVChannel()==3 && FString(Home.TVTitle()).Contains(Title);});
            Shot(T+1.18f,Frames[I]);
            Key(T+1.52f,EKeys::E);
            Check(T+1.76f,TEXT("on foot station 18"),[this](){return Home.TVChannel()==4 && Home.QuizRound()==1;});
            Key(T+1.97f,EKeys::E);
        }
        Check(27.04f,TEXT("TV standby"),[this](){return !Home.TVChannel();});
        At(27.25f,[this](){Kitchen.Restore(0x153); bAdvanceHour=true;});
        Check(27.82f,TEXT("skip turns burner off"),[this](){
            return !Kitchen.PotBoiling() && Kitchen.Snapshot()==0x113;
        });
        At(28.07f,[this](){Kitchen.Restore(0x193); bAdvanceDay=true;});
        Check(28.82f,TEXT("ready bowl preserved"),[this](){return Kitchen.Snapshot()==0x193;});
        Check(29.02f,TEXT("quick roll keeps aisle clear"),[this](){
            const auto SavedSeats=Home.Seats;
            const uint8 Layout=Home.Layout();
            Home.Seats={};
            Home.Seats.X=-185.;
            Home.RestoreLayout(0);
            const FVector Here(-155.,-115.,165.);
            FString Action,Reason;
            const bool Hit=Home.ChairInteract(Here,(FVector(-78.,-130.,50.)-Here).GetSafeNormal(),true,Action,Reason);
            const bool Blocked=Hit && Home.Layout()==0 && !Reason.IsEmpty() &&
                Home.SeatIssue(Home.Seats,0)==nullptr && Home.SeatIssue(Home.Seats,Home.ChairOut)!=nullptr;
            Home.Seats=SavedSeats;
            Home.RestoreLayout(Layout);
            return Blocked;
        });
        // Keep a live channel during previews. Neither the station nor other
        // furnishings are part of the placement transaction.
        Look(29.32f,-163.,-66.,Home.TVLocation());
        Key(29.66f,EKeys::E);
        Key(30.12f,EKeys::B);
        Check(30.69f,TEXT("direct TV placement"),[this](){
            return bTVDecor && Home.OnStand() && Home.TVChannel()==1 && Home.Decorating();
        });
        Shot(30.92f,TEXT("TVStand.png"));
        Key(31.39f,EKeys::Tab);
        Check(31.78f,TEXT("wall preview only"),[this](){
            return bTVDecor && !Home.OnStand() && Home.CanUndoDecor() && Home.Pack()==0 && Home.TVChannel()==1;
        });
        Shot(32.02f,TEXT("TVWall.png"));
        Key(32.45f,EKeys::Z);
        Check(32.84f,TEXT("undo TV placement"),[this](){return Home.OnStand() && !Home.CanUndoDecor();});
        Click(33.11f,726.,822.);
        Key(33.56f,EKeys::Escape);
        Check(34.04f,TEXT("cancel TV preview"),[this,Walking](){
            return Walking() && !bTVDecor && Home.OnStand() && Home.TVChannel()==1;
        });
        Key(34.32f,EKeys::B);
        Key(34.93f,EKeys::Tab);
        Click(35.38f,1243.,822.);
        Check(35.92f,TEXT("wall mount committed"),[this,Walking](){
            return Walking() && !Home.OnStand() && Home.Pack()==Home.WallTV && Home.TVChannel()==1;
        });
        At(36.11f,[this](){
            const auto ToTV=(Home.TVLocation()-(Walker->EyeLocation()-Office->GetActorLocation())).Rotation();
            Walker->SetLook(ToTV.Yaw,ToTV.Pitch);
        });
        Key(36.4f,EKeys::B);
        Click(37.04f,537.,822.);
        Key(37.48f,EKeys::Enter);
        Check(38.02f,TEXT("return TV to stand"),[this,Walking](){
            return Walking() && Home.OnStand() && Home.Pack()==0 && Home.TVChannel()==1;
        });
        const auto BeforeRadio=MakeShared<int32>(0);
        At(38.14f,[this,BeforeRadio](){*BeforeRadio=RadioStation;});
        Look(38.20f,-159.,-99.,Vectra::RadioLocation());
        Key(38.58f,EKeys::E);
        Check(38.95f,TEXT("radio and TV independent"),[this,BeforeRadio](){
            return RadioStation==(*BeforeRadio+1)%5 && Home.TVChannel()==1;
        });
        Shot(39.04f,TEXT("ConsoleRadio.png"));
        Look(39.53f,-170.,-56.,FVector(-45.,-192.,80.));
        Shot(39.96f,TEXT("LivingConsole.png"));
        At(40.21f,[this](){
            // Return the two seats to their original poses to check the
            // factory layout at seated height, not just an ideal arrangement.
            Home.Seats={}; Walker->Seats=Home.Seats; Home.RestoreLayout(0);
        });
        Look(40.40f,-288.,30.,FVector(-381.5,29.8,44.));
        Key(40.75f,EKeys::E);
        Check(41.50f,TEXT("sit down without changing the live news"),[this](){
            return bOnSofa && Home.TVChannel()==1 && bTVFocus==!bReducedMotion;
        });
        Key(41.63f,EKeys::R);
        Check(42.39f,TEXT("right cushion weather"),[this](){
            return bOnSofa && Home.TVChannel()==2 && (bReducedMotion || bTVFocus);
        });
        Shot(42.75f,TEXT("SofaRight.png"));
        Key(43.06f,EKeys::Left);
        Check(43.50f,TEXT("turn away from TV"),[this](){return bOnSofa && !bTVFocus;});
        Key(43.78f,EKeys::E);
        Check(44.47f,TEXT("leave TV and stand"),[this,Walking](){return Walking() && !bOnSofa && Home.TVChannel()==2;});
        // Apply the same rigid pose to every cabinet batch. The stereo
        // source uses the committed pose only, even while dragging.
        auto Attached=[this](double X,double Y,double Yaw,bool Stand){
            WorkshopMovement::FSeats Target;
            Target.ConsoleX=X; Target.ConsoleY=Y; Target.ConsoleYaw=Yaw;
            const auto Pose=Home.ConsoleDelta(Target);
            const auto Pieces=Office->GetComponentsByTag(USceneComponent::StaticClass(),TEXT("HomeConsole"));
            if(Pieces.Num()<10 || !RadioRig || Home.OnStand()!=Stand ||
                !RadioRig->GetActorTransform().GetRelativeTransform(Office->GetActorTransform()).Equals(Pose,.001)) return false;
            for(auto* Piece:Pieces)
                if(!CastChecked<USceneComponent>(Piece)->GetRelativeTransform().Equals(Pose,.001)) return false;
            const auto* Panel=Office->FindComponentByTag<USceneComponent>(TEXT("HomeTVPanel"));
            const FVector Center=Stand ? Pose.TransformPosition({-65.,-192.,137.}) : FVector(-74.,-179.,183.);
            return Panel && Panel->GetRelativeLocation().Equals(Center,.1) &&
                Panel->GetRelativeRotation().Equals(FRotator(0.,Stand?20.+Yaw:35.,0.),.1);
        };
        Look(44.77f,-190.,-95.,{-92.,-190.,54.});
        Key(45.12f,EKeys::B);
        Check(45.66f,TEXT("cabinet body selects furniture"),[this](){
            return bMoveConsole && bRugMove && !bTVDecor;
        });
        At(45.73f,[this](){bTestPointer=true; TestPointer=FVector2D(150.,135.);});
        Position(46.06f,{-295.,-32.,22.});
        Key(46.66f,EKeys::Enter);
        Check(47.00f,TEXT("reject cabinet on starting spot"),[this](){
            return bMoveConsole && SeatBlock && !Home.SeatsChanged();
        });
        Position(47.14f,{-45.,-180.,0.});
        Check(47.74f,TEXT("preview loaded cabinet"),[this,Attached](){
            // A correct transform can still be completely obscured by the
            // pendant. Check the active lens and the cabinet top in the actual viewport.
            const auto& Lens=PlayerOwner->PlayerCameraManager->GetCameraLocation();
            const auto Origin=Office->GetActorLocation();
            FVector2D Screen;
            int32 W=0,H=0;
            PlayerOwner->GetViewportSize(W,H);
            return bMoveConsole && !SeatBlock && Attached(-45.,-180.,15.,true) && Home.Seats.ConsoleYaw==0. &&
                Lens.Z-Origin.Z<239.55 && Lens.Z-Origin.Z>190. &&
                PlayerOwner->ProjectWorldLocationToScreen(Origin+FVector(-45.,-180.,78.),Screen) &&
                Screen.X>W*.245 && Screen.X<W*.98 && Screen.Y>H*.03 && Screen.Y<H*.86;
        });
        Shot(47.90f,TEXT("CabinetMove.png"));
        Key(48.24f,EKeys::Enter);
        Check(48.62f,TEXT("stage without committing radio pose"),[this,Attached](){
            return !bRugMove && Home.Seats.ConsoleYaw==0. && Home.Seating().ConsoleYaw==15. &&
                Attached(-45.,-180.,15.,true);
        });
        Key(48.83f,EKeys::Z);
        Check(49.21f,TEXT("undo complete cabinet group"),[this,Attached](){
            return !Home.SeatsChanged() && Attached(-43.,-200.,0.,true);
        });
        Key(49.37f,EKeys::V);
        Position(49.85f,{-45.,-180.,0.});
        Key(50.54f,EKeys::Enter);
        Key(51.05f,EKeys::Enter);
        At(51.35f,[this](){bTestPointer=false;});
        Check(51.74f,TEXT("apply cabinet with active program"),[this,Walking,Attached](){
            return Walking() && Home.Seats.ConsoleYaw==15. && Walker->Seats==Home.Seats &&
                Attached(-45.,-180.,15.,true) && Home.TVChannel()==2;
        });
        Shot(51.92f,TEXT("CabinetApplied.png"));
        At(52.16f,[this,BeforeRadio](){
            *BeforeRadio=RadioStation;
            const auto LookAt=(Vectra::RadioLocation(RadioRig->GetActorTransform())-Walker->EyeLocation()).Rotation();
            Walker->SetLook(LookAt.Yaw,LookAt.Pitch);
        });
        Key(52.56f,EKeys::E);
        Check(52.96f,TEXT("tune moved receiver"),[this,BeforeRadio](){
            return RadioStation==(*BeforeRadio+1)%5 && Home.TVChannel()==2;
        });
        At(53.18f,[this](){
            const auto LookAt=(Office->GetActorLocation()+Home.TVLocation()-Walker->EyeLocation()).Rotation();
            Walker->SetLook(LookAt.Yaw,LookAt.Pitch);
        });
        Key(53.54f,EKeys::B);
        Key(54.12f,EKeys::Tab);
        Key(54.59f,EKeys::Enter);
        Check(55.23f,TEXT("wall TV stays put after relocation"),[this,Attached](){
            return !bTVDecor && Attached(-45.,-180.,15.,false) && Home.TVChannel()==2;
        });
        Look(55.42f,-190.,-95.,{-95.,-186.,52.});
        Key(55.81f,EKeys::B);
        At(56.10f,[this](){bTestPointer=true; TestPointer=FVector2D(150.,135.);});
        Position(56.56f,{-159.,-83.,22.});
        Check(57.08f,TEXT("wall TV independent at 37 degrees"),[this,Attached](){
            return bMoveConsole && Attached(-159.,-83.,37.,false);
        });
        Key(57.28f,EKeys::Escape);
        Key(57.80f,EKeys::Escape);
        Check(58.42f,TEXT("cancel and restore attachments"),[this,Walking,Attached](){
            return Walking() && !Home.Decorating() && Attached(-45.,-180.,15.,false);
        });
        // Answer through the remote from the opposite cushion, leave the
        // reveal to switch channels, then play to the end and start over.
        Look(58.60f,-288.,30.,FVector(-381.5,29.8,44.));
        Key(58.94f,EKeys::E);
        Key(59.73f,EKeys::R);
        Key(60.15f,EKeys::R);
        Check(61.18f,TEXT("quiz on wall"),[this](){
            return bOnSofa && Home.TVChannel()==4 && !Home.OnStand() && !Home.QuizRevealed() && Home.QuizRound()==1;
        });
        Shot(61.26f,TEXT("QuizWall.png"));
        Key(61.50f,EKeys::One);
        const auto FirstScore=MakeShared<int32>(-1);
        At(61.82f,[this,FirstScore](){ *FirstScore=Home.QuizScore(); });
        Key(61.98f,EKeys::Two);
        Check(62.28f,TEXT("second guess has no effect"),[this,FirstScore](){
            return Home.QuizRevealed() && Home.QuizRound()==1 && Home.QuizScore()==*FirstScore;
        });
        Shot(62.40f,TEXT("QuizReveal.png"));
        for(int32 I=0;I<5;++I) Key(62.67f+I*.39f,EKeys::R);
        Check(64.68f,TEXT("return from other stations"),[this,FirstScore](){
            return Home.TVChannel()==4 && Home.QuizRevealed() && Home.QuizScore()==*FirstScore && Home.QuizRound()==1;
        });
        for(int32 I=0;I<4;++I)
        {
            const float When=64.95f+I*.99f;
            Key(When,EKeys::Enter);
            Key(When+.43f,I%2 ? EKeys::NumPadTwo : EKeys::Three);
            Check(When+.80f,TEXT("play each round from sofa"),[this,I](){
                return bOnSofa && Home.QuizRevealed() && Home.QuizRound()==I+2 && !Home.QuizFinished();
            });
        }
        Key(69.02f,EKeys::Enter);
        Check(69.42f,TEXT("quiz results"),[this](){return Home.QuizFinished() && Home.QuizScore()<=5;});
        Shot(69.65f,TEXT("QuizScore.png"));
        Key(70.04f,EKeys::Enter);
        Check(70.39f,TEXT("fresh replay"),[this](){
            return Home.QuizRound()==1 && !Home.QuizRevealed() && !Home.QuizFinished() && !Home.QuizScore();
        });
        Key(70.61f,EKeys::Escape);
        Check(71.28f,TEXT("leave quiz on TV"),[this,Walking](){return Walking() && !bOnSofa && Home.TVChannel()==4;});
        // After a second visit, a shared top-row key must not also
        // stand up, retune the TV or eat. Use the isolated game profile.
        const auto OriginalKeys=MakeShared<Vectra::FWorkshopBindings>();
        At(71.51f,[this,OriginalKeys](){
            *OriginalKeys=Walker->Bindings;
            GConfig->SetString(TEXT("Workshop.Bindings"),TEXT("Interact"),TEXT("One"),GGameUserSettingsIni);
            GConfig->SetString(TEXT("Workshop.Bindings"),TEXT("Revisit"),TEXT("Two"),GGameUserSettingsIni);
            GConfig->SetString(TEXT("Workshop.Bindings"),TEXT("Secondary"),TEXT("Enter"),GGameUserSettingsIni);
            Walker->Bindings.Load();
        });
        Key(71.82f,EKeys::One);
        Check(72.55f,TEXT("remapped controls while sitting down"),[this](){
            return bOnSofa && Walker->Bindings.Key(EKeys::E)==EKeys::One &&
                Walker->Bindings.Key(EKeys::R)==EKeys::Two && Walker->Bindings.Key(EKeys::SpaceBar)==EKeys::Enter;
        });
        Key(72.76f,EKeys::LeftControl,1.69f);
        Key(73.01f,EKeys::One);
        Key(73.49f,EKeys::Enter);
        Key(73.95f,EKeys::Two);
        Check(74.27f,TEXT("two answers without leaving or changing channels"),[this](){
            return bOnSofa && Home.TVChannel()==4 && Home.QuizRound()==2 && Home.QuizRevealed();
        });
        Key(74.72f,EKeys::One);
        At(75.42f,[this,OriginalKeys](){
            Walker->Bindings=*OriginalKeys;
            for(auto Name:{TEXT("Interact"),TEXT("Revisit"),TEXT("Secondary")})
                GConfig->RemoveKey(TEXT("Workshop.Bindings"),Name,GGameUserSettingsIni);
        });
        Look(75.60f,-184.,-120.,FVector(-78.,-130.,50.));
        Key(76.08f,EKeys::R);
        const auto Swivel=[this](bool Moving){
            auto* Base=Office->FindComponentByTag<USceneComponent>(TEXT("HomeDeskChair"));
            auto* Top=Office->FindComponentByTag<USceneComponent>(TEXT("HomeChairSwivel"));
            return Base && Top && Top->GetAttachParent()==Base && Home.ChairSpinning()==Moving &&
                (Moving ? FMath::Abs(Top->GetRelativeRotation().Yaw)>2. : Top->GetRelativeRotation().IsNearlyZero()) &&
                Base->GetRelativeRotation().IsNearlyZero() && Walker->ChairState==WorkshopMovement::EChair::Home;
        };
        Check(76.48f,TEXT("push seat without spinning casters"),[Walking,Swivel](){return Walking() && Swivel(true);});
        Shot(76.64f,TEXT("Swivel.png"));
        Check(77.99f,TEXT("seat settles at original angle"),[Swivel](){return Swivel(false);});
        // Reattach the set with the second answer still up. The receiver,
        // screen and books must hold the very same pose until cancel.
        Look(78.24f,-190.,-95.,{-74.,-179.,183.});
        Key(78.67f,EKeys::B);
        Key(79.27f,EKeys::Tab);
        Key(79.81f,EKeys::Enter);
        Check(80.45f,TEXT("quiz back on the stand"),[this,Attached](){
            return !bTVDecor && Attached(-45.,-180.,15.,true) &&
                Home.TVChannel()==4 && Home.QuizRound()==2 && Home.QuizRevealed();
        });
        Look(80.62f,-190.,-95.,{-95.,-186.,52.});
        Key(81.03f,EKeys::B);
        At(81.41f,[this](){bTestPointer=true; TestPointer=FVector2D(150.,135.);});
        Position(81.95f,{-159.,-83.,22.});
        Check(82.52f,TEXT("loaded quiz screen turns 37 degrees"),[this,Attached](){
            return bMoveConsole && Attached(-159.,-83.,37.,true) && Home.TVChannel()==4 &&
                Home.QuizRound()==2 && Home.QuizRevealed() && Home.Seats.ConsoleYaw==15.;
        });
        Shot(82.75f,TEXT("QuizTurn.png"));
        Key(83.12f,EKeys::Escape);
        Key(83.66f,EKeys::Escape);
        Check(84.29f,TEXT("quiz survives preview rollback"),[this,Walking,Attached](){
            return Walking() && Attached(-45.,-180.,15.,true) && Home.TVChannel()==4 &&
                Home.QuizRound()==2 && Home.QuizRevealed();
        });
        // An occupied preview above is reversible. In an open aisle the
        // same orientation must also survive a real placement.
        Look(84.49f,-190.,-95.,{-95.,-186.,52.});
        Key(84.83f,EKeys::B);
        Position(85.55f,{-220.,65.,22.});
        Check(86.13f,TEXT("valid loaded cabinet at 37"),[this,Attached](){
            if(SeatBlock) UE_LOG(LogTemp,Error,TEXT("Media aisle %s"),SeatBlock);
            return bMoveConsole && !SeatBlock && Attached(-220.,65.,37.,true);
        });
        Key(86.38f,EKeys::Enter);
        Key(86.88f,EKeys::Enter);
        Check(87.58f,TEXT("commit rotating quiz set"),[this,Walking,Attached](){
            return Walking() && Attached(-220.,65.,37.,true) && Home.TVChannel()==4 &&
                Home.QuizRound()==2 && Home.QuizRevealed() && Home.Seats.ConsoleYaw==37. &&
                Walker->Seats==Home.Seats;
        });
        At(87.94f,[Passed](){
            if (*Passed)
            {
                UE_LOG(LogTemp,Display,TEXT("VECTRA_SEATING_PASS"));
                UE_LOG(LogTemp,Display,TEXT("VECTRA_HOME_PASS"));
            }
            FPlatformMisc::RequestExit(false);
        });
        return;
    }

    // Test the physical clock and calendar independently of the taskbar.
    Look(.65f,-284,119,FVector(-426,102,165));
    Check(1.04f,TEXT("start with original apartment"),[this,Walking,Clock](){
        return Walking() && Home.Pack()==0 && Clock().Day==1 && Clock().Hour>9.7 && Clock().Hour<9.8;
    });
    Shot(1.20f,TEXT("Clock.png"));
    Key(1.94f,EKeys::E);
    Check(2.48f,TEXT("wall clock advances one hour"),[Walking,Clock](){
        return Walking() && Clock().Day==1 && Clock().Hour>10.7 && Clock().Hour<10.8;
    });
    Look(2.72f,-284,119,FVector(-429,159,155));
    Shot(3.13f,TEXT("WallCalendar.png"));
    Key(3.86f,EKeys::E);
    Check(4.42f,TEXT("wall calendar advances to next morning"),[Walking,Clock](){
        return Walking() && Clock().Day==2 && Clock().Hour>=8. && Clock().Hour<8.05;
    });

    // Every light must switch independently. Inspect the exact five bits
    // after each press, then turn them all back on before checking finishes.
    struct FSwitchTarget { double X,Y; FVector Point; uint32 Bit; };
    const FSwitchTarget Switches[]={
        {-192,-74,FVector(-135,-217,117),1}, {-110,314,FVector(-100,229,118),2},
        {-284,119,FVector(-414,91,94),4}, {-248,556,FVector(-390,558,82),8},
        {-106,520,FVector(8,520,125),16}
    };
    // Inspect actual registered components, including restoration while
    // switches are off. Reading the saved choices alone misses a glowing shade.
    auto Powered51=[this](bool On){
        int32 Bounce=0,Shade=0,Sky=0;
        TInlineComponentArray<UPointLightComponent*> Lamps(Office);
        for(auto* L:Lamps)
        {
            if(L->ComponentHasTag(TEXT("ApartmentBounceLight")))
            {
                ++Bounce;
                if(L->IsVisible()!=On) return false;
            }
            if(L->ComponentHasTag(TEXT("LoungeSkylight51")) || L->ComponentHasTag(TEXT("BedroomSkylight51")))
            {
                ++Sky;
                if(!L->IsVisible() || L->Intensity<=0.f) return false;
            }
        }
        TInlineComponentArray<UInstancedStaticMeshComponent*> Meshes(Office);
        for(auto* B:Meshes)
        {
            if(!B->ComponentHasTag(TEXT("LivingShade"))) continue;
            ++Shade;
            auto* M=Cast<UMaterialInstanceDynamic>(B->GetMaterial(0));
            if(!M || !FMath::IsNearlyEqual(M->K2_GetScalarParameterValue(TEXT("Emission")),On ? .30f : 0.f)) return false;
        }
        return Bounce==2 && Sky==2 && Shade>0;
    };
    const auto Bench54=[this](bool Powered){
        if(BayLights.Num()!=5 || BayLights[4]!=BenchSparkLight) return false;
        for(const auto Tag:{TEXT("WorkshopTaskLight"),TEXT("WorkshopTaskFill")})
        {
            const auto* Fill=Office->FindComponentByTag<UPointLightComponent>(FName(Tag));
            if(!Fill || Fill->IsVisible()!=(Powered && Fill->ComponentHasTag(TEXT("WorkshopTaskFill")))) return false;
        }
        for(int32 I=0;I<4;++I)
        {
            const auto* Head=BayLights[I]->FindComponentByClass<UPointLightComponent>();
            if(!Head || !Head->IsVisible() || Head->Intensity<=0 ||
               Head->GetRelativeLocation().IsNearlyZero()==(Powered && I==1)) return false;
        }
        return true;
    };
    Check(4.71f,TEXT("power dip and actual room illumination"),[this,Powered51,Bench54](){
        const uint32 Before=Home.Pack();
        auto* Fill=Office->FindComponentByTag<UPointLightComponent>(TEXT("BedroomSkylight51"));
        if(!Fill) return false;
        const float Original=Fill->Intensity;
        const bool Lit=Powered51(true) && Bench54(true);
        Home.Power48(true);
        const bool Dark=Powered51(false) && Bench54(false) && FMath::IsNearlyEqual(Original-Fill->Intensity,1.96f,.01f);
        Home.Power48(false);
        return Lit && Dark && Powered51(true) && Bench54(true) && Home.Pack()==Before && FMath::IsNearlyEqual(Original,Fill->Intensity,.01f);
    });
    auto Toggle=[this,&Look,&Key,&Check,Walking,Powered51,Bench54](float Time,const FSwitchTarget& Target,uint32 Bits){
        Look(Time-.25f,Target.X,Target.Y,Target.Point);
        Key(Time,EKeys::E);
        Check(Time+.34f,TEXT("one light changes"),[this,Walking,Bits,Powered51,Bench54](){
            if(Bits==1) { Home.Power48(true); Home.Power48(false); }
            return Walking() && Home.Pack()==Bits && Powered51((Bits&1)==0) && Bench54((Bits&16)==0);
        });
    };
    uint32 Bits=0;
    for (int32 I=0; I<5; ++I)
    {
        Bits^=Switches[I].Bit;
        Toggle(5.10f+.82f*I,Switches[I],Bits);
    }
    Look(8.96f,-170,428,FVector(-38,473,123));
    Shot(9.41f,TEXT("Switches.png"));
    for (int32 I=0; I<5; ++I)
    {
        Bits^=Switches[I].Bit;
        Toggle(10.36f+.81f*I,Switches[I],Bits);
    }
    Look(14.16f,-170,428,FVector(-38,473,123));
    Shot(14.49f,TEXT("Lamps.png"));

    Look(15.02f,-157.,-52.,Home.TVLocation());
    auto Channel=[this,&Key,&Check,Walking](float Time,int32 Expected){
        Key(Time,EKeys::E);
        Check(Time+.29f,TEXT("TV channel independent of saved finishes"),[this,Expected,Walking](){
            return Walking() && Home.TVChannel()==Expected && Home.Pack()==0;
        });
    };
    Channel(15.25f,1);
    Shot(15.59f,TEXT("TVNews.png"));
    Channel(15.86f,2);
    Shot(16.20f,TEXT("TVWeather.png"));
    Channel(16.45f,3);
    Shot(16.80f,TEXT("TVChipLab.png"));
    Channel(16.89f,4);
    Channel(17.27f,0);

    constexpr uint32 Paint=32, Paper=128, Rug=512, Picture=2048;
    constexpr uint32 Decor=Paint|Paper|Rug|Picture;
    // Open room finishes on bare wall. Pointing through the worktop enters
    // desk placement directly, covered separately by -VectraDesk.
    Look(17.61f,-157.,-52.,FVector(-30.,0.,180.));
    Key(17.75f,EKeys::B);
    auto Finish=[this,&Click,&Check](float Time,double Y,uint32 Expected){
        Click(Time,404,Y);
        Check(Time+.26f,TEXT("finish preview leaves save untouched"),[this,Expected](){
            return Home.Decorating() && Home.DecorPreview()==Expected && Home.Pack()==0;
        });
    };
    Finish(18.01f,177,Paint);
    Finish(18.42f,226,Paint|Paper);
    Finish(18.83f,373,Paint|Paper|Rug);
    Finish(19.24f,446,Decor);
    Key(19.75f,EKeys::Enter);
    Check(20.36f,TEXT("apply four finishes and leave TV off"),[this,Walking](){
        return Walking() && !Home.Decorating() && Home.Pack()==Decor && Home.TVChannel()==0;
    });
    Look(20.56f,-130,57,FVector(-378,5,89));
    Shot(20.91f,TEXT("Decor.png"));

    // Set up an evening, then use the bed itself to wake on the next day.
    At(21.51f,[this](){Mode->Simulation.Advance(12.f*60.f*float(Vectra::SecondsPerMinute));});
    Look(21.63f,-248,445,FVector(-390,445,50));
    Check(22.02f,TEXT("evening before bed"),[Walking,Clock](){
        return Walking() && Clock().Day==2 && Clock().Hour>20. && Clock().Hour<21.;
    });
    Shot(22.11f,TEXT("Bed.png"));
    Key(22.83f,EKeys::E);
    Check(23.44f,TEXT("wake at eight with room choices intact"),[this,Walking,Clock](){
        return Walking() && Clock().Day==3 && Clock().Hour>=8. && Clock().Hour<8.05 && Home.Pack()==Decor;
    });
    Shot(23.57f,TEXT("Wake.png"));

    auto DesktopApp=[this](int Site){
        return View==EView::Desk && !bDesktop && !bOrdersTab && !bMarketTab &&
            bSupplierTab==(Site==0) && !bCalendar && Entertainment.Site==Site;
    };
    Look(24.28f,-165,-32,FVector(20,-14,111));
    Key(24.80f,EKeys::E);
    Check(25.63f,TEXT("computer after sleep"),[this](){return View==EView::Desk && bDesktop;});
    Shot(25.76f,TEXT("HomeDesktop.png"));
    Key(26.45f,EKeys::Two);
    Check(26.78f,TEXT("browser opens supplier"),[DesktopApp](){return DesktopApp(0);});
    Shot(26.92f,TEXT("Shop.png"));
    Key(27.54f,EKeys::Home);
    Click(27.92f,365,165);
    Check(28.25f,TEXT("video starts paused"),[this,DesktopApp](){
        return DesktopApp(1) && !Entertainment.bPlaying && Entertainment.ClipTime==0.f;
    });
    Key(28.40f,EKeys::SpaceBar);
    Check(28.95f,TEXT("video advances"),[this,DesktopApp](){
        return DesktopApp(1) && Entertainment.bPlaying && Entertainment.ClipTime>.2f;
    });
    Click(29.08f,1285,430);
    Check(29.55f,TEXT("play another clip"),[this,DesktopApp](){
        return DesktopApp(1) && Entertainment.ClipIndex==1 && Entertainment.bPlaying &&
            Entertainment.ClipTime>0.f && Entertainment.ClipTime<.8f;
    });
    Shot(29.66f,TEXT("Video.png"));
    Key(30.30f,EKeys::SpaceBar);
    Check(30.65f,TEXT("pause clip"),[this,DesktopApp](){return DesktopApp(1) && !Entertainment.bPlaying;});

    // Solve the first circuit by hand. Space and W then fly into the first
    // ring. Neither a game action nor a desktop change may fill the shopping cart.
    Key(30.83f,EKeys::Home);
    Click(31.19f,365,326);
    Check(31.51f,TEXT("open first arcade board"),[this,DesktopApp](){
        return DesktopApp(2) && Entertainment.Game==0 && Entertainment.Moves==0 && !Entertainment.bSolved;
    });
    Shot(31.60f,TEXT("Arcade.png"));
    Click(32.20f,364,282);
    Check(32.59f,TEXT("one click rotates one tile"),[this,DesktopApp](){
        return DesktopApp(2) && Entertainment.Moves==1 && !Entertainment.bSolved;
    });
    Click(32.78f,790,282);
    Click(33.28f,506,424);
    Click(33.78f,790,424);
    Click(34.28f,648,566);
    Check(34.75f,TEXT("power all twelve tiles"),[this,DesktopApp](){
        return DesktopApp(2) && Entertainment.Moves==5 && Entertainment.bSolved && Entertainment.Powered==12;
    });
    Shot(34.95f,TEXT("GameOne.png"));
    Key(35.60f,EKeys::Home);
    Key(36.01f,EKeys::Seven);
    Check(36.37f,TEXT("open courier game"),[this,DesktopApp](){
        return DesktopApp(2) && Entertainment.Game==1 && !Entertainment.bRunning;
    });
    Key(36.53f,EKeys::SpaceBar);
    Key(37.04f,EKeys::W);
    Check(37.47f,TEXT("fly into top lane"),[this,DesktopApp](){
        return DesktopApp(2) && Entertainment.bRunning && Entertainment.Lane==0 && Entertainment.Rings==0;
    });
    Check(40.24f,TEXT("score first ring without damage"),[this,DesktopApp](){
        return DesktopApp(2) && Entertainment.Rings==1 && Entertainment.Hearts==3;
    });
    Shot(40.33f,TEXT("GameTwo.png"));
    Key(40.98f,EKeys::SpaceBar);
    Check(41.31f,TEXT("pause flight"),[this,DesktopApp](){return DesktopApp(2) && !Entertainment.bRunning;});
    // Check both desktop launch methods. Leaving and reopening a game
    // must preserve its own progress and leave the shopping cart untouched.
    Key(41.47f,EKeys::Home);
    Key(41.86f,EKeys::Six);
    Check(42.18f,TEXT("reopen solved circuit"),[this,DesktopApp](){
        return DesktopApp(2) && Entertainment.Game==0 && Entertainment.bSolved;
    });
    Key(42.32f,EKeys::Home);
    Click(42.68f,365,487);
    Check(43.04f,TEXT("reopen paused courier game"),[this,DesktopApp](){
        return DesktopApp(2) && Entertainment.Game==1 && Entertainment.Rings==1 && !Entertainment.bRunning;
    });
    Key(43.21f,EKeys::Home);
    Check(43.55f,TEXT("leave arcade for desktop"),[this](){return View==EView::Desk && bDesktop;});
    Key(43.65f,EKeys::Two);
    Check(44.00f,TEXT("browser reopens supplier"),[DesktopApp](){return DesktopApp(0);});
    Key(44.11f,EKeys::Escape);
    Check(44.27f,TEXT("close supplier to desktop"),[this](){return View==EView::Desk && bDesktop && !bSettings;});
    Key(44.36f,EKeys::Escape);
    Check(44.80f,TEXT("leave computer with apartment intact"),[this,Walking](){
        return Walking() && Home.Pack()==Decor;
    });
    Look(45.1f,-185,70,FVector(-35,0,11));
    Shot(45.52f,TEXT("Rug.png"));
    Look(46.3f,-116,349,FVector(-37,230,177));
    Shot(46.76f,TEXT("Print.png"));

    // Previewing must leave the committed room unchanged. Cancel once,
    // then commit mixed inputs.
    Key(47.54f,EKeys::B);
    auto Preview=[this](uint32 Expected){
        return Home.Decorating() && Home.Pack()==Decor && Home.DecorPreview()==Expected;
    };
    Check(48.13f,TEXT("decorate with current finishes"),[this,Preview](){
        return Preview(Decor) && Home.DecorRow()==0;
    });
    Key(48.32f,EKeys::Right);
    Check(48.71f,TEXT("preview wall change only"),[Preview](){return Preview(Decor+Paint);});
    Key(48.89f,EKeys::B);
    Check(49.53f,TEXT("cancel restores room"),[this,Walking](){
        return Walking() && !Home.Decorating() && Home.Pack()==Decor;
    });
    constexpr uint32 Ceiling=1u<<12, Cabinets=1u<<14, Plant=1u<<16, Books=1u<<18;
    constexpr uint32 Customized=Decor|Ceiling|Cabinets|Plant|Books;
    Key(49.83f,EKeys::B);
    Key(50.46f,EKeys::Down);
    Key(50.89f,EKeys::Down);
    Key(51.32f,EKeys::Right);
    Check(51.74f,TEXT("preview ceiling"),[this,Preview](){
        return Preview(Decor|Ceiling) && Home.DecorRow()==2;
    });
    Click(52.06f,404,324);
    Check(52.51f,TEXT("preview cabinets"),[Preview](){return Preview(Decor|Ceiling|Cabinets);});
    Shot(52.80f,TEXT("DecorPreview.png"));
    Click(53.57f,404,495);
    Click(54.18f,404,544);
    Check(54.68f,TEXT("preview two movable items"),[Preview](){return Preview(Customized);});
    Key(54.97f,EKeys::Enter);
    Check(55.65f,TEXT("apply and leave decor"),[this,Walking](){
        return Walking() && !Home.Decorating() && Home.Pack()==Customized;
    });
    Look(55.95f,-205,14,FVector(-59,187,146));
    Shot(56.40f,TEXT("Customized.png"));
    Key(57.05f,EKeys::B);
    Check(57.60f,TEXT("reopen committed layout"),[this](){
        return Home.Decorating() && Home.DecorPreview()==Customized && Home.Pack()==Customized;
    });
    Click(57.76f,404,373);
    Key(58.08f,EKeys::A);
    Key(58.39f,EKeys::S);
    Check(58.72f,TEXT("move whole rug without committing"),[this](){
        return Home.Decorating() && Home.RugOffset().Equals(FVector(-15,-15,0)) && Home.Pack()==Customized;
    });
    Shot(58.88f,TEXT("RugMove.png"));
    Key(59.24f,EKeys::Escape);
    Check(59.84f,TEXT("escape restores original rug"),[this,Walking](){
        return Walking() && !Home.Decorating() && Home.Pack()==Customized && Home.RugOffset().IsNearlyZero();
    });

    // Use a separate ordered fixture after the empty-cart checks. The game
    // must keep collecting payment during video playback and across sleep.
    At(60.75f,[this,Passed](){
        using namespace Vectra;
        auto& S=Mode->Simulation;
        auto Prepare=[&](){
            if(!S.BuyKit(S.Revision())) return false;
            S.Advance(FCompanySimulation::DeliverySeconds);
            if(!S.Unpack(S.Revision()) || !S.TakeKit(S.Revision()) || !S.SetDown(S.Revision())) return false;
            if (S.Cash()!=238 || S.Tier()!=0 || S.ChipsRequired()!=4) return false;
            while(!S.Assembled()) if(!S.FitNext(S.Revision())) return false;
            if(!S.StartBenchmark(S.Revision())) return false;
            S.Advance(FCompanySimulation::BenchmarkSeconds);
            return S.LiftCard(S.Revision()) && S.PackCard(S.Revision()) && S.PrintLabel(S.Revision()) &&
                S.TakeLabel(S.Revision()) && S.ApplyLabel(S.Revision()) && S.TakeParcel(S.Revision()) &&
                S.StageBox(S.Revision()) && S.SchedulePickup(S.Revision());
        };
        if(!Prepare()) { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Home courier setup failed")); }
    });
    Look(61.05f,-165,-32,FVector(20,-14,111));
    Key(61.38f,EKeys::E);
    Key(62.30f,EKeys::Five);
    Key(63.62f,EKeys::SpaceBar);
    At(67.81f,[this,Passed,DesktopApp](){
        const auto& Sim=Mode->Simulation;
        if(!DesktopApp(1) || !Entertainment.bPlaying || Sim.Cash()!=238 ||
            Sim.Dispatch()!=Vectra::EDispatch::Scheduled || Sim.PickupSecondsLeft()<=0.)
        {
            *Passed=false; UE_LOG(LogTemp,Error,TEXT("Home courier paid before the new pickup time"));
        }
    });
    At(71.81f,[this,Passed,DesktopApp](){
        const auto& Sim=Mode->Simulation;
        if(!DesktopApp(1) || !Entertainment.bPlaying || Sim.Cash()!=898 ||
            Sim.Dispatch()!=Vectra::EDispatch::Collected || Sim.AtDestination())
        {
            *Passed=false; UE_LOG(LogTemp,Error,TEXT("Home courier did not settle once during playback"));
        }
    });
    Shot(72.13f,TEXT("PaidDuringVideo.png"));
    Key(72.90f,EKeys::Escape);
    At(73.09f,[this,Passed](){
        if(View!=EView::Desk || !bDesktop || bSettings || Entertainment.Site || Mode->Simulation.Cash()!=898 ||
           Mode->Simulation.Dispatch()!=Vectra::EDispatch::Collected || Mode->Simulation.CartTotal()!=512)
        { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Drift TV exit lost the paid order or desktop")); }
    });
    Key(73.23f,EKeys::Escape);
    Look(73.76f,-248,445,FVector(-390,445,50));
    Key(74.25f,EKeys::E);
    At(75.11f,[this,Passed,Clock](){
        if(!Mode->Simulation.AtDestination() || Mode->Simulation.Cash()!=898 || Clock().Day!=4 || Home.Pack()!=Customized)
        {
            *Passed=false; UE_LOG(LogTemp,Error,TEXT("Home overnight delivery failed"));
        }
    });
    Look(75.42f,-40,603,FVector(-14,700,144));
    Key(75.87f,EKeys::B);
    Key(76.43f,EKeys::Right);
    const auto HoldPaint=[this,&At](float T,float Duration){
        At(T,[this](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::F,IE_Pressed,1.f));});
        At(T+Duration,[this](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::F,IE_Released,0.f));});
    };
    HoldPaint(76.68f,1.45f);
    Shot(78.20f,TEXT("Roller.png"));
    At(78.48f,[this,Passed](){
        if(!Home.Painting() || Home.PaintPercent()<12 || Home.PaintPercent()>55 || Home.Pack()!=Customized)
        { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Home partial paint failed")); }
    });
    Key(78.69f,EKeys::Escape);
    At(79.16f,[this,Passed](){
        if(Home.Decorating() || Home.Pack()!=Customized)
        { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Home paint cancel failed")); }
    });
    Key(79.46f,EKeys::B);
    HoldPaint(80.03f,5.55f);
    Key(85.86f,EKeys::Enter);
    At(86.49f,[this,Passed](){
        if(Home.Decorating() || Home.Pack()!=(Customized|(3u<<26)))
        { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Home paint apply failed")); }
    });
    Shot(86.72f,TEXT("Painted.png"));

    // Keep the completed 16 GB sale and the moved planter. Household shopping
    // must neither reset the buyer's reply nor spend the next build's reserve.
    using FCompany=Vectra::FCompanySimulation;
    using Vectra::EPlant;
    using Vectra::GoodHouseplant;
    const auto Household=[this,&At,Passed](float Time,const TCHAR* Stage,int Cash,TFunction<bool(const FCompany&)> Expect){
        At(Time,[this,Time,Stage,Cash,Expect,Passed](){
            const auto& S=Mode->Simulation;
            if (!bTitle && !bSettings && ActiveSlot==INDEX_NONE && Home.Pack()==(Customized|(3u<<26)) &&
                S.Dispatch()==Vectra::EDispatch::Collected && S.CanBeginNextOrder() && S.Tier()==0 &&
                S.CartTotal()==512 && S.PartsReserve()==556 && S.Cash()==Cash && S.CompanyValue()==Cash &&
                S.GroceryBudget()==Cash-556 && Expect(S)) return;
            *Passed=false;
            UE_LOG(LogTemp,Error,TEXT("Home path failed at %s (t %.2f, cash %d, groceries %d, ETA %.2f, plant %d, age %.5f)"),
                Stage,Time,S.Cash(),S.GroceryTotal(),S.GrocerySecondsLeft(),int32(S.PlantState()),S.PlantAgeDays());
        });
    };
    const auto Restorable=[](const FCompany& S){
        const auto Saved=S.Snapshot();
        FCompany Copy;
        return Copy.Restore(Saved) && Copy.Snapshot()==Saved;
    };
    const auto InPantry=[this,DesktopApp](){return DesktopApp(0) && bHouseholdShop;};
    Look(87.35f,-165,-32,FVector(20,-14,111));
    Key(87.78f,EKeys::E);
    Key(88.73f,EKeys::Two);
    Household(89.06f,TEXT("parts tab after first sale"),898,[this,DesktopApp](const FCompany& S){
        return DesktopApp(0) && !bHouseholdShop && !S.GroceriesOrdered() && S.GroceryTotal()==0;
    });
    Click(89.22f,900,77);
    Click(89.67f,864,283);
    Key(90.05f,EKeys::Two);
    Key(90.44f,EKeys::Three);
    Click(90.83f,864,471);
    Household(91.10f,TEXT("add two spare plants"),898,[InPantry](const FCompany& S){
        return InPantry() && S.GroceryCount(GoodHouseplant)==2 && S.GroceryTotal()==45;
    });
    Key(91.23f,EKeys::BackSpace);
    Key(91.60f,EKeys::Four);
    Key(91.98f,EKeys::Five);
    Click(92.35f,747,659);
    Household(92.62f,TEXT("subtract the selected pack and use minus"),898,[InPantry](const FCompany& S){
        return InPantry() && S.GroceryCount(GoodHouseplant)==1 &&
            !S.GroceryCount(Vectra::GoodCigarettes) && S.GroceryTotal()==31;
    });
    Click(92.79f,864,659);
    Key(93.18f,EKeys::Tab);
    Household(93.47f,TEXT("parts and pantry carts remain separate"),898,[this,DesktopApp](const FCompany& S){
        return DesktopApp(0) && !bHouseholdShop && S.GroceryReady() && S.GroceryTotal()==43;
    });
    Click(93.63f,900,77);
    Shot(94.20f,TEXT("Groceries.png"));
    Click(95.06f,1290,550);
    Key(95.46f,EKeys::B);
    Household(95.83f,TEXT("pay once for five pending packs"),855,[this,InPantry,Restorable](const FCompany& S){
        for (int I=0; I<Vectra::GoodCount; ++I)
            if (S.GroceryPending(I)!=1 || S.GroceryCount(I) || S.Stock(I)!=Vectra::Goods[I].Starter) return false;
        return InPantry() && S.GrocerySecondsLeft()>13.5 && S.GrocerySecondsLeft()<15. &&
            !Home.BagVisible() && Restorable(S);
    });
    Key(96.15f,EKeys::Escape);
    Household(96.32f,TEXT("close pantry to desktop"),855,[this](const FCompany& S){
        return View==EView::Desk && bDesktop && !bHouseholdShop && S.GroceriesOrdered();
    });
    Key(96.46f,EKeys::Escape);

    // The courier runs in real time while we fill the can. A delivery
    // needs empty hands even if the player is looking directly at the bag.
    const FVector Bag=Vectra::FHomeControls::BagCenter(), Leaves(50,119,94);
    const FVector CanTarget=Vectra::FKitchen::CanHome()+FVector(0.,0.,5.);
    Look(96.93f,-95,108,CanTarget);
    Key(97.32f,EKeys::E);
    Household(97.88f,TEXT("take empty can with E"),855,[this,Walking](const FCompany&){
        return Walking() && Kitchen.CarryingCan() && !Kitchen.CarryingWater() && !Kitchen.HoldingMug();
    });
    Look(98.04f,-95,108,FVector(-38,189,102));
    Key(98.37f,EKeys::E);
    Shot(99.82f,TEXT("CanFill.png"));
    Household(102.52f,TEXT("fill without using the mug"),855,[this](const FCompany&){
        return Kitchen.CarryingWater() && Kitchen.Carrying() && !Kitchen.Watering();
    });
    Look(103.02f,-292,-85,Bag);
    Household(108.92f,TEXT("no early bag or stock"),855,[this](const FCompany& S){
        return S.GrocerySecondsLeft()>0. && S.GrocerySecondsLeft()<2. && !Home.BagVisible() &&
            S.Stock(GoodHouseplant)==1 && S.GroceryPending(GoodHouseplant)==1;
    });
    Household(110.70f,TEXT("bag reaches the door while holding the can"),855,[this](const FCompany& S){
        return Kitchen.CarryingWater() && Home.BagVisible() && S.GroceriesAtDoor() && S.Stock(GoodHouseplant)==1;
    });
    Key(110.88f,EKeys::E);
    Household(111.21f,TEXT("full hands cannot collect the bag"),855,[this](const FCompany& S){
        return Home.BagVisible() && S.GroceriesAtDoor() && S.Stock(GoodHouseplant)==1;
    });

    // Skip idle days only. Cross each threshold under the normal game tick,
    // measuring from the last watering rather than from a calendar date.
    static_assert(Vectra::HouseholdDay==1440.*Vectra::SecondsPerMinute);
    const auto ApproachAge=[this,&At](float Time,double Days){
        At(Time,[this,Days](){
            auto& S=Mode->Simulation;
            S.Advance(float((Days-S.PlantAgeDays())*Vectra::HouseholdDay-1.));
        });
    };
    ApproachAge(111.95f,3.);
    Household(112.35f,TEXT("healthy until three days"),855,[this](const FCompany& S){
        return Kitchen.CarryingWater() && S.PlantAgeDays()>2.999 && S.PlantState()==EPlant::Healthy;
    });
    Look(112.48f,-94,108,Leaves);
    Household(113.41f,TEXT("wilt at three days"),855,[](const FCompany& S){
        return S.PlantState()==EPlant::Wilting && S.PlantAgeDays()<3.001;
    });
    Shot(113.63f,TEXT("Wilted.png"));
    Key(114.44f,EKeys::E);
    Household(114.94f,TEXT("pour from the carried can"),855,[this](const FCompany&){
        return Kitchen.Watering() && Kitchen.Carrying();
    });
    Shot(115.13f,TEXT("Watering.png"));
    Household(116.48f,TEXT("water only the right sill"),855,[this,Restorable](const FCompany& S){
        return Kitchen.CarryingCan() && !Kitchen.CarryingWater() && !Kitchen.Watering() &&
            S.PlantState(true)==EPlant::Wilting && S.Stock(GoodHouseplant)==1 &&
            S.PlantState()==EPlant::Healthy && S.PlantAgeDays()<.001 && S.GroceriesAtDoor() && Restorable(S);
    });
    Look(116.54f,-95,108,CanTarget);
    Key(116.79f,EKeys::E);
    Look(117.32f,-292,-85,Bag);
    Shot(117.78f,TEXT("GroceryBag.png"));
    Key(118.18f,EKeys::E);
    const auto Stocked=[this](const FCompany& S){
        for (int I=0; I<Vectra::GoodCount; ++I)
            if (S.GroceryPending(I) || S.Stock(I)!=Vectra::Goods[I].Starter+Vectra::Goods[I].Portions) return false;
        return !Home.BagVisible() && !S.GroceriesOrdered() && !S.GroceryTotal();
    };
    Household(118.60f,TEXT("collect all five packs"),855,Stocked);
    Key(118.79f,EKeys::E);
    Household(119.20f,TEXT("no duplicate contents"),855,Stocked);
    Look(119.44f,-94,108,Leaves);
    ApproachAge(119.84f,6.);
    Household(120.21f,TEXT("still alive before six days"),855,[](const FCompany& S){
        return S.PlantAgeDays()>5.999 && S.PlantState()==EPlant::Wilting;
    });
    Household(121.28f,TEXT("dead at six days since watering"),855,[Stocked](const FCompany& S){
        return Stocked(S) && S.PlantState()==EPlant::Dead && S.PlantAgeDays()<6.001;
    });
    Shot(121.52f,TEXT("DeadPlant.png"));
    Key(122.36f,EKeys::E);
    const auto Replaced=[Walking,Restorable](const FCompany& S){
        return Walking() && S.PlantState()==EPlant::Healthy && S.PlantAgeDays()<.001 &&
            S.Stock(GoodHouseplant)==1 && Restorable(S);
    };
    Household(122.79f,TEXT("replace dead plant with one spare"),855,Replaced);
    Key(123.00f,EKeys::E);
    Household(123.41f,TEXT("healthy plant keeps the remaining spare"),855,Replaced);
    Shot(123.62f,TEXT("Replanted.png"));

    // The unattended left pot died independently. Replace it, then wilt
    // both plants again and give only the left one a fresh serving.
    using WorkshopMovement::EChair;
    const auto DeskLook=[this,&At](float Time,double X,double Y,float Yaw,float Pitch){
        At(Time,[this,X,Y,Yaw,Pitch](){
            Walker->SetActorLocation(Office->GetActorLocation()+FVector(X,Y,90.));
            Walker->SetLook(Yaw,Pitch);
        });
    };
    DeskLook(123.88f,-175,-105,-26.86f,-44.22f);
    Key(124.10f,EKeys::E);
    DeskLook(124.82f,-95,-134,5.54f,-27.66f);
    Household(124.98f,TEXT("left pot still dead"),855,[](const FCompany& S){
        return S.PlantState(true)==EPlant::Dead && S.PlantState()==EPlant::Healthy;
    });
    Key(125.15f,EKeys::E);
    Household(125.48f,TEXT("replace left separately"),855,[Restorable](const FCompany& S){
        return S.PlantState(true)==EPlant::Healthy && S.Stock(GoodHouseplant)==0 && Restorable(S);
    });
    DeskLook(125.56f,-175,-50,25.06f,-44.66f);
    Key(125.77f,EKeys::E);
    ApproachAge(126.12f,3.);
    Look(126.48f,-95,108,CanTarget);
    Key(126.72f,EKeys::E);
    Look(127.05f,-95,108,FVector(-38,189,102));
    Key(127.27f,EKeys::E);
    Household(130.45f,TEXT("refill for the wilted desk plant"),855,[this,Walking](const FCompany& S){
        return Walking() && Walker->ChairState==EChair::Home && S.PlantState(true)==EPlant::Wilting &&
            Kitchen.CarryingWater() && Kitchen.CarryingCan() && !Kitchen.Watering();
    });
    DeskLook(130.50f,-175,-105,-26.86f,-44.22f);
    Key(130.73f,EKeys::E);
    Household(131.43f,TEXT("clear the chair without dropping the can"),855,[this,Walking](const FCompany& S){
        return Walking() && Walker->ChairState==EChair::Aside && Kitchen.CarryingWater() &&
            !Kitchen.Watering() && S.PlantState()==EPlant::Wilting;
    });
    DeskLook(131.59f,-95,-134,5.54f,-27.66f);
    Key(131.96f,EKeys::E);
    Household(132.46f,TEXT("water at the left edge of the desk"),855,[this,Walking](const FCompany&){
        return Walking() && Walker->ChairState==EChair::Aside && Kitchen.Watering() && Kitchen.Carrying();
    });
    Shot(132.64f,TEXT("DeskWater.png"));
    Household(133.96f,TEXT("desk pour leaves right sill wilted"),855,[this,Restorable](const FCompany& S){
        return Walker->ChairState==EChair::Aside && !Kitchen.Watering() && Kitchen.CarryingCan() &&
            !Kitchen.CarryingWater() && S.PlantState(true)==EPlant::Healthy && S.PlantAgeDays(true)<.001 &&
            S.PlantState()==EPlant::Wilting && Restorable(S);
    });
    Look(134.02f,-95,108,CanTarget);
    Key(134.24f,EKeys::E);
    // Test exactly the same return action from inside and outside its sweep.
    DeskLook(134.77f,-95,-134,91.43f,-34.98f);
    Key(134.96f,EKeys::E);
    Household(135.28f,TEXT("chair cannot roll over the player"),855,[this,Walking](const FCompany&){
        return Walking() && Walker->ChairState==EChair::Aside &&
            (Walker->EyeLocation()-Office->GetActorLocation()).Equals(FVector(-95,-134,165),2.);
    });
    DeskLook(135.38f,-175,-50,25.06f,-44.66f);
    Key(135.73f,EKeys::E);
    Household(136.45f,TEXT("return the chair from the aisle"),855,[this,Walking,Restorable](const FCompany& S){
        return Walking() && Walker->ChairState==EChair::Home && !Kitchen.Carrying() &&
            S.Stock(GoodHouseplant)==0 && S.PlantState(true)==EPlant::Healthy &&
            S.PlantState()==EPlant::Wilting && Restorable(S);
    });
    // Sit on each cushion through the real E path. The save clock advances at
    // normal speed and WASD must not move the pawn under the seated camera.
    auto BeforeSeat=MakeShared<double>(0.);
    Look(136.70f,-288.,-30.,FVector(-381.5,-29.8,44.));
    At(136.89f,[this,BeforeSeat](){ *BeforeSeat=Mode->Simulation.ElapsedSeconds(); });
    Key(137.08f,EKeys::E);
    Key(137.79f,EKeys::W);
    const auto Seated=[this](double Y)
    {
        return bOnSofa && !Walker->IsActorTickEnabled() && PlayerOwner->GetViewTarget()==ViewCamera.Get() &&
            (ViewCamera->GetActorLocation()-Office->GetActorLocation()).Equals(FVector(-384.,Y,119.),1.);
    };
    Household(138.18f,TEXT("left cushion, no movement or clock skip"),855,[this,Seated,BeforeSeat](const FCompany& S){
        const double Elapsed=S.ElapsedSeconds()-*BeforeSeat;
        return Seated(-29.8) && Elapsed>.1 && Elapsed<4. &&
            (Walker->EyeLocation()-Office->GetActorLocation()).Equals(FVector(-288.,-30.,165.),1.);
    });
    Shot(138.28f,TEXT("Sofa.png"));
    Key(138.82f,EKeys::Escape);
    Household(139.52f,TEXT("Escape stands without opening settings"),855,[this,Walking](const FCompany&){
        return Walking() && !bOnSofa && Walker->IsActorTickEnabled();
    });
    Look(139.79f,-288.,30.,FVector(-381.5,29.8,44.));
    Key(140.12f,EKeys::E);
    Household(140.96f,TEXT("right cushion"),855,[Seated](const FCompany&){ return Seated(29.8); });
    Key(141.22f,EKeys::E);
    Household(141.92f,TEXT("E returns to original aisle position"),855,[this,Walking](const FCompany&){
        return Walking() && !bOnSofa && Walker->IsActorTickEnabled() &&
            (Walker->EyeLocation()-Office->GetActorLocation()).Equals(FVector(-288.,30.,165.),1.);
    });
    Look(142.01f,-288.,30.,FVector(-30.,0.,105.));
    Key(142.25f,EKeys::B);
    Click(142.81f,404,593);
    Click(143.22f,404,593);
    Shot(143.67f,TEXT("OfficeMove.png"));
    const auto OfficeCheck=[this](int32 Steps){
        const FVector Delta(-15.*Steps,0.,0.);
        const FVector Origin=Office->GetActorLocation()+Delta;
        const auto* Lead=Office->FindComponentByTag<UPrimitiveComponent>(FName(*FString::Printf(TEXT("OfficeLead%d"),Steps)));
        const auto* Notice=Office->FindComponentByTag<USceneComponent>(TEXT("CustomerMailNotice"));
        return Home.DeskOffset().Equals(Delta) && Walker->DeskX==Delta.X &&
            Notice && Notice->GetRelativeLocation().Equals(Delta) && Lead && !Lead->bHiddenInGame &&
            Shipping.Printer.IsValid() && Shipping.Printer->GetActorLocation().Equals(Origin+FVector(-20.,53.,83.)) &&
            Shipping.Carton.IsValid() && Shipping.Carton->GetActorLocation().Equals(Origin+FVector(9.,53.,80.));
    };
    Household(143.74f,TEXT("move home PC with both shipping fixtures"),855,[this,OfficeCheck](const FCompany&){
        return OfficeCheck(2) && !Home.Layout() && Home.Decorating();
    });
    Key(143.96f,EKeys::Z);
    Household(144.27f,TEXT("undo one desk adjustment"),855,[OfficeCheck](const FCompany&){return OfficeCheck(1);});
    Click(144.46f,404,642);
    Click(144.88f,404,691);
    Click(145.31f,180,373);
    Key(145.74f,EKeys::T);
    Key(146.06f,EKeys::Enter);
    Household(146.56f,TEXT("floor chair and turned rug"),855,[this,OfficeCheck](const FCompany&){
        return OfficeCheck(1) && Home.Layout()==(1|4|16|64) && Home.RugTurned() &&
            Walker->ChairState==WorkshopMovement::EChair::Aside;
    });
    Look(146.71f,-95.,-129.,FVector(20.,-14.,111.));
    Key(147.04f,EKeys::B);
    Click(147.51f,404,691);
    Household(147.84f,TEXT("reject a chair move through the player"),855,[this](const FCompany&){
        return Home.Decorating() && Home.LayoutPreview()==Home.Layout() && !Home.PlacementIssue().IsEmpty();
    });
    Key(148.06f,EKeys::Escape);
    Look(148.61f,-179.,-31.,FVector(5.,-14.,111.));
    Key(149.02f,EKeys::E);
    Household(149.95f,TEXT("focus the relocated PC"),855,[this](const FCompany&){
        return View==EView::Desk && bDesktop &&
            ViewCamera->GetActorLocation().Equals(Office->GetActorLocation()+FVector(-57.,-14.,111.));
    });
    // A real input path. Try an obstructed pose, then move the rug through
    // the divider using the other room's floor view and undo after commit.
    Key(150.28f,EKeys::Escape);
    Key(151.20f,EKeys::B);
    Key(151.82f,EKeys::M);
    Key(152.25f,EKeys::E);
    Key(152.52f,EKeys::Enter);
    Household(152.85f,TEXT("reject diagonal rug through window trim"),855,[this](const FCompany&){
        return bRugMove && !Vectra::FitsRug(RugPreview.X,RugPreview.Y,RugPreview.Z) &&
            FreeRug.Equals(FVector(-80.,0.,90.));
    });
    Key(153.08f,EKeys::Tab);
    At(153.52f,[this](){ bTestPointer=true; TestPointer=FVector2D(800.,450.); });
    Household(153.88f,TEXT("move actual rug to other room"),855,[this](const FCompany&){
        return bRugMove && bRugNorth && FMath::Abs(RugPreview.Y-462.)<12. &&
            Vectra::FitsRug(RugPreview.X,RugPreview.Y,RugPreview.Z);
    });
    Shot(154.07f,TEXT("FreePlacement.png"));
    Click(154.48f,800,450);
    Household(154.87f,TEXT("place diagonal rug across rooms"),855,[this](const FCompany&){
        // A single floor click commits a clean draft and restores walking.
        return !bRugMove && !Home.Decorating() && Home.CanUndoPlacement54() &&
            FreeRug.Y>400. && FMath::Abs(FreeRug.Z-105.)<.01 && RugDraft().Equals(FreeRug);
    });
    Key(154.96f,EKeys::LeftControl,.38f);
    Key(155.13f,EKeys::Z);
    Household(155.45f,TEXT("restore the original room"),855,[this](const FCompany&){
        return !Home.Decorating() && !Home.CanUndoPlacement54() &&
            FreeRug.Equals(FVector(-80.,0.,90.)) && FreeRug.Equals(RugDraft());
    });
    Key(155.75f,EKeys::B);
    Key(156.22f,EKeys::M);
    Household(156.52f,TEXT("reopen rug preview after undo"),855,[this](const FCompany&){
        return bRugMove && Home.Decorating() && FreeRug.Equals(FVector(-80.,0.,90.));
    });
    Key(156.74f,EKeys::Escape);
    Household(157.10f,TEXT("cancel move stays in build mode"),855,[this](const FCompany&){
        return !bRugMove && Home.Decorating() && FreeRug.Equals(FVector(-80.,0.,90.));
    });
    Key(157.36f,EKeys::Escape);
    Household(157.75f,TEXT("leave build mode with the original rug"),855,[this](const FCompany&){
        return !Home.Decorating() && !bRugMove && FreeRug.Equals(FVector(-80.,0.,90.));
    });
    At(158.05f,[Passed](){
        if (*Passed) { UE_LOG(LogTemp,Display,TEXT("VECTRA_HOME_PASS")); }
        FPlatformMisc::RequestExit(false);
    });
}
#endif
