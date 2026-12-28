#include "VectraLab.h"

#if !UE_BUILD_SHIPPING
#include "WorkshopPawn.h"
#include "WorldClock.h"
#include "WorkshopRadioProp.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "InputKeyEventArgs.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void AVectraLab::TestWalk()
{
    if (!PlayerOwner || !Office || !Mode)
    {
        UE_LOG(LogTemp, Error, TEXT("Walk path failed at initialization"));
        FPlatformMisc::RequestExit(false);
        return;
    }

    float PrepDelay=0.f;
    auto At = [this,&PrepDelay](float Time, TFunction<void()> Action)
    {
        FTimerHandle Handle;
        GetWorld()->GetTimerManager().SetTimer(Handle,
            FTimerDelegate::CreateWeakLambda(this, MoveTemp(Action)), Time+PrepDelay, false);
    };
    auto Key = [this, &At](float Time, FKey Code, float Duration = 0.16f)
    {
        At(Time, [this, Code](){
            PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(Code, IE_Pressed, 1.f));
        });
        At(Time + Duration, [this, Code](){
            PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(Code, IE_Released, 0.f));
        });
    };
    auto Click = [this, &At](float Time, double X, double Y)
    {
        At(Time, [this, X, Y](){
            bTestPointer = true;
            TestPointer = FVector2D(X, Y);
            bTestPress = true;
            bTestHeld = true;
        });
        At(Time + 0.18f, [this](){ bTestHeld = false; });
        At(Time + 0.30f, [this](){ bTestPointer = false; });
    };
    auto Face = [this, &At](float Time, float Yaw, float Pitch)
    {
        At(Time, [this, Yaw, Pitch](){ if (Walker) Walker->SetLook(Yaw, Pitch); });
    };
    auto Aim = [this, &At](float Time, FVector Target)
    {
        At(Time, [this, Target](){
            if (!Walker || !Office) return;
            const auto Look = (Office->GetActorLocation() + Target - Walker->EyeLocation()).Rotation();
            Walker->SetLook(Look.Yaw, Look.Pitch);
        });
    };
    const bool bProfile = FParse::Param(FCommandLine::Get(), TEXT("VectraProfile"));
    const bool bOutdoor = FParse::Param(FCommandLine::Get(), TEXT("VectraOutdoor"));
    if (bProfile)
    {
        At(bOutdoor ? 7.f : 2.f, [this](){ PlayerOwner->ConsoleCommand(TEXT("csvprofile start")); });
        At(bOutdoor ? 55.4f : 95.f, [this](){ PlayerOwner->ConsoleCommand(TEXT("csvprofile stop")); });
    }
    auto Shot = [&At,bProfile](float Time, FString Name)
    {
        if (bProfile || FParse::Param(FCommandLine::Get(),TEXT("StudioWindow51"))) return;
        At(Time, [Name](){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / Name, false, false); });
    };
    const auto Passed = MakeShared<bool>(true);
    auto Check = [this, &At, Passed](float Time, const TCHAR* Stage, TFunction<bool()> Expected)
    {
        At(Time, [this, Passed, Stage, Expected](){
            if (Expected()) return;
            *Passed = false;
            const FVector Eye = Walker ? Walker->EyeLocation() - Office->GetActorLocation() : FVector::ZeroVector;
            UE_LOG(LogTemp, Error, TEXT("Walk path failed at %s (view %d, eye %s, kit %d, cash %d, cart %d, unpacked %d, delivery %.2f s, radio %d)"),
                Stage, static_cast<int32>(View), *Eye.ToString(),
                static_cast<int32>(Mode->Simulation.Kit()), Mode->Simulation.Cash(),
                Mode->Simulation.CartTotal(), Mode->Simulation.UnpackedCount(),
                Mode->Simulation.DeliverySecondsLeft(), RadioStation);
        });
    };
    // Input edges land on frame boundaries. Allow some longitudinal drift, but
    // require the correct lane, eye height and active camera throughout the walk.
    auto OnFoot = [this](double X, double Y, double YTolerance, double XTolerance = 2.)
    {
        if (View != EView::Walk || bTitle || !Walker || PlayerOwner->GetViewTarget() != Walker.Get()) return false;
        const FVector Eye = Walker->EyeLocation() - Office->GetActorLocation();
        return FMath::Abs(Eye.X - X) <= XTolerance && FMath::Abs(Eye.Y - Y) <= YTolerance &&
            FMath::Abs(Eye.Z - 165.) <= 1.;
    };
    if(bAutomated && ActiveSlot==INDEX_NONE && FParse::Param(FCommandLine::Get(),TEXT("VectraLocalBoardTest")))
    {
#include "ExchangePlayback48.inl"
        return;
    }
    if (bOutdoor)
    {
        // Choose a repeatable spring downpour before capture. The normal
        // game clock runs continuously through the complete measured route.
        const bool RainRun=FParse::Param(FCommandLine::Get(),TEXT("VectraRainRoute"));
        if (RainRun && bAutomated && ActiveSlot==INDEX_NONE)
            Mode->Simulation.Advance(875.f); // 14:34 to 14:53, inside the rain plateau.
        auto Visit = [this,&Check,RainRun](float T,const TCHAR* Name,FVector Target,double Drift,
                                   bool Slider,bool Gate)
        {
            Check(T,Name,[this,T,Name,Target,Drift,Slider,Gate,RainRun](){
                if (!Walker || !bAutomated || ActiveSlot!=INDEX_NONE || bTitle || bSettings ||
                    View!=EView::Walk || PlayerOwner->GetViewTarget()!=Walker.Get() ||
                    PlayerOwner->GetPawn()!=Walker.Get() || !Walker->IsActorTickEnabled()) return false;
                const FVector Eye=Walker->EyeLocation()-Office->GetActorLocation();
                UE_LOG(LogTemp,Display,TEXT("VECTRA_OUTDOOR_STEP %.2f %s eye=%s slider=%d gate=%d"),
                    T,Name,*Eye.ToString(),int32(Walker->bBalconyAccess),int32(Walker->bCourtAccess));
                if (RainRun)
                {
                    const auto Weather=Vectra::WorldTime(Mode->Simulation.ElapsedSeconds());
                    if (Weather.Rain<.99f || Weather.Damp<.99f) return false;
                    UE_LOG(LogTemp,Display,TEXT("VECTRA_ROUTE_RAIN %.2f damp=%.2f"),Weather.Rain,Weather.Damp);
                }
                return FMath::Abs(Eye.X-Target.X)<=Drift && FMath::Abs(Eye.Y-Target.Y)<=18. &&
                    FMath::Abs(Eye.Z-Target.Z)<1. && bPatioOpen==Slider &&
                    (Slider ? DoorOpen>.96f : DoorOpen<.04f) && Walker->bBalconyAccess==Slider &&
                    Court.GateOpen()==Gate && Walker->bCourtAccess==Gate && !Court.Held() &&
                    BreakStarted<0. && Mode->Simulation.Kit()==Vectra::EKit::Empty && Mode->Simulation.Cash()==750;
            });
        };
        // Align against the back wall, then approach the closed slider along
        // the centre of its lane. The closed gate anchors each subsequent lap.
        Visit(.45f,TEXT("outdoor spawn"),{-295,-32,165},2.,false,false);
        Face(.54f,90.f,0.f);
        Key(.68f,EKeys::W,3.75f);
        Visit(4.61f,TEXT("bedroom"),{-295,647,165},2.,false,false);
        Face(4.67f,-17.5f,0.f);
        Key(4.80f,EKeys::W,.56f);
        Face(5.60f,0.f,0.f);
        Key(5.73f,EKeys::W,1.27f);
        Visit(7.20f,TEXT("closed slider"),{7,614,165},2.,false,false);
        Aim(7.30f,{65,623,108});
        Key(7.50f,EKeys::E);
        Visit(8.30f,TEXT("slider opens"),{7,614,165},2.,true,false);
        Face(8.38f,0.f,-8.f);
        Key(8.53f,EKeys::W,1.74f);
        Visit(10.46f,TEXT("first threshold crossing"),{292,614,165},2.,true,false);

        // Daylight robin hops on the rail from 6.8 to 18.3 seconds.
        Face(10.53f,-113.f,-9.f);
        Key(10.66f,EKeys::W,.99f);
        Visit(11.92f,TEXT("balcony rail"),{214,431,165},18.,true,false);
        Aim(12.01f,{322,355,105});
        Shot(12.53f,TEXT("OutdoorBird.png"));
        Face(13.10f,90.f,0.f);
        Key(13.24f,EKeys::W,1.56f);
        Face(15.01f,-90.f,0.f);
        Key(15.11f,EKeys::W,.46f);
        Face(15.80f,0.f,-7.f);
        Key(15.93f,EKeys::W,.59f);

        for (int32 Lap=0;Lap<3;++Lap)
        {
            const float T=16.75f+12.35f*Lap;
            Visit(T,TEXT("closed gate blocks movement"),{292,614,165},2.,true,false);
            Aim(T+.08f,{333,616,96});
            Key(T+.26f,EKeys::E);
            Visit(T+1.03f,TEXT("gate opens"),{292,614,165},2.,true,true);
            Face(T+1.10f,0.f,-7.f);
            Key(T+1.24f,EKeys::W,1.27f);
            Visit(T+2.81f,TEXT("lower court"),{548,614,151},27.,true,true);
            Aim(T+2.91f,{1030,580,186});
            if (!Lap) Shot(T+3.37f,TEXT("OutdoorCourt.png"));
            Aim(T+3.86f,{410,-235,183});
            Face(T+4.32f,180.f,-7.f);
            Key(T+4.46f,EKeys::W,1.62f);
            Visit(T+6.34f,TEXT("step back onto patio"),{220,614,165},39.,true,true);
            Aim(T+6.45f,{333,616,96});
            Key(T+6.64f,EKeys::E);
            Visit(T+7.36f,TEXT("close gate after return"),{220,614,165},39.,true,false);
            Face(T+7.46f,180.f,-6.f);
            Key(T+7.60f,EKeys::W,1.52f);
            Visit(T+9.38f,TEXT("return to bedroom"),{-87,614,165},47.,true,false);
            if (Lap<2)
            {
                Face(T+9.49f,0.f,-6.f);
                Key(T+9.62f,EKeys::W,2.23f);
            }
        }

        Aim(51.01f,{65,623,108});
        Key(51.22f,EKeys::E);
        Visit(52.06f,TEXT("slider closes inside"),{-87,614,165},47.,false,false);
        Face(52.19f,180.f,0.f);
        Key(52.31f,EKeys::W,.54f);
        Aim(53.11f,{-192,688,166});
        Key(53.31f,EKeys::E);
        Visit(54.13f,TEXT("garden window"),{-193,614,165},56.,false,false);
        // End on the squirrel's bench during the second feeding interval.
        Aim(54.18f,{-251,1086,42});
        Check(54.89f,TEXT("look through open window"),[this](){
            return bWindowOpen && WindowOpen>.96f && Walker && PlayerOwner->PlayerCameraManager &&
                PlayerOwner->PlayerCameraManager->GetCameraLocation().Equals(Walker->EyeLocation(),1.) &&
                PlayerOwner->GetControlRotation().Vector().Y>.89;
        });
        Shot(55.14f,TEXT("OutdoorGarden.png"));
        float FinishAt=57.50f;
        if (!bProfile && FParse::Param(FCommandLine::Get(),TEXT("VectraMaterialReview")))
        {
            // Fixed eye poses follow all walking checks. Keep readbacks and
            // test-only repositioning entirely outside the measured route.
            auto Material=[this,&At,&Check,&Shot,RainRun](float T,const TCHAR* Name,FVector Eye,float Yaw,float Pitch)
            {
                At(T,[this,Eye,Yaw,Pitch](){
                    if (!bAutomated || ActiveSlot!=INDEX_NONE || !Walker || View!=EView::Walk) return;
                    Walker->SetActorLocation(Office->GetActorLocation()+Eye-FVector(0.,0.,75.));
                    Walker->SetLook(Yaw,Pitch);
                });
                Check(T+.95f,Name,[this,Eye,Yaw,Pitch,RainRun](){
                    if (!bAutomated || ActiveSlot!=INDEX_NONE || bTitle || bSettings || View!=EView::Walk ||
                        !Walker || !Walker->IsActorTickEnabled() || PlayerOwner->GetPawn()!=Walker.Get() ||
                        PlayerOwner->GetViewTarget()!=Walker.Get() || !PlayerOwner->PlayerCameraManager) return false;
                    const auto Weather=Vectra::WorldTime(Mode->Simulation.ElapsedSeconds());
                    const auto& Camera=*PlayerOwner->PlayerCameraManager;
                    return (Walker->EyeLocation()-Office->GetActorLocation()).Equals(Eye,.5) &&
                        Camera.GetCameraLocation().Equals(Walker->EyeLocation(),1.) &&
                        Camera.GetCameraRotation().Equals(FRotator(Pitch,Yaw,0.),.5) &&
                        (RainRun ? Weather.Rain>=.99f && Weather.Damp>=.99f :
                                   Weather.Rain<.01f && Weather.Damp<.01f);
                });
                Shot(T+.95f,Name);
            };
            Material(56.80f,TEXT("MaterialSky.png"),{768,10,151},18.f,36.f);
            Material(59.10f,TEXT("MaterialLeaves.png"),{555,-235,151},180.f,30.f);
            Material(61.40f,TEXT("MaterialGrass.png"),{455,60,151},180.f,-58.f);
            Material(63.70f,TEXT("MaterialGround.png"),{716,145,151},-113.f,-46.f);
            FinishAt=66.20f;
        }
        At(FinishAt,[Passed](){
            if (*Passed) { UE_LOG(LogTemp,Display,TEXT("VECTRA_OUTDOOR_PASS")); }
            FPlatformMisc::RequestExit(false);
        });
        return;
    }
    // View changes immediately, while the player's active camera travels for
    // 0.62 seconds. Sample its actual position before and after that movement.
    auto Approaching = [this](const FVector& From)
    {
        if (!ViewCamera || !PlayerOwner->PlayerCameraManager || bReducedMotion) return false;
        const FVector Path = ViewCamera->GetActorLocation() - From;
        if (Path.SizeSquared() < 1.) return false;
        const FVector Moved = PlayerOwner->PlayerCameraManager->GetCameraLocation() - From;
        const double Fraction = FVector::DotProduct(Moved, Path) / Path.SizeSquared();
        return Fraction > 0.05 && Fraction < 0.95;
    };
    auto Seated = [this]()
    {
        return ViewCamera && PlayerOwner->PlayerCameraManager &&
            PlayerOwner->PlayerCameraManager->GetCameraLocation().Equals(ViewCamera->GetActorLocation(), 1.);
    };
    auto Finished = [this]()
    {
        const auto& Sim = Mode->Simulation;
        return Sim.Kit() == Vectra::EKit::AtBench && Sim.Cash() == 238 && Sim.Fitted() == 4 &&
            Sim.ChipsFitted() == 4 && Sim.ChipsRequired() == 4 &&
            Sim.HasResult() && Sim.MeetsSpec() && Sim.WasTested(0) && !Sim.WasTested(1) && !Sim.WasTested(2) &&
            Sim.GetOrder().Lab.Board().MemoryGB == 16 &&
            Sim.GetOrder().Lab.LastScore() == 18450 && !Sim.GetOrder().HasReference() &&
            !Sim.GetOrder().IsShipped();
    };

    Check(0.45f, TEXT("office spawn"), [this, OnFoot](){
        return OnFoot(-295., -32., 2.) && !bWalkHints && !bSettings && !bMuted && !bReducedMotion &&
            Walker->GetActorForwardVector().X > 0.999 &&
            Mode->Simulation.Kit() == Vectra::EKit::Empty && Mode->Simulation.Cash() == 750;
    });
    Key(0.65f, EKeys::E);
    Check(0.93f, TEXT("desk out of reach"), [OnFoot](){ return OnFoot(-295., -32., 2.); });
    Key(1.05f, EKeys::W, 0.62f);
    Check(1.91f, TEXT("approach desk"), [OnFoot](){ return OnFoot(-172., -32., 2., 23.); });

    // Keep the actual endpoint of the timed approach. A same-room interaction
    // must preserve the player's pose, including any frame timing variation.
    struct FDeskPose
    {
        FVector Eye = FVector::ZeroVector;
        FRotator Direction = FRotator::ZeroRotator;
    };
    const auto DeskPose = MakeShared<FDeskPose>();
    At(1.97f, [this, DeskPose](){
        if (Walker) DeskPose->Eye = Walker->EyeLocation();
        DeskPose->Direction = PlayerOwner->GetControlRotation();
    });
    Key(2.05f, EKeys::E);
    Check(2.40f, TEXT("approach monitor"), [this, Approaching, DeskPose](){
        return View == EView::Desk && Approaching(DeskPose->Eye);
    });
    auto Unpaid = [this](){
        const auto& Sim = Mode->Simulation;
        return View == EView::Desk && !bTitle && !bSettings && Sim.Kit() == Vectra::EKit::Empty &&
            Sim.Cash() == 750 && Sim.CompanyValue() == 750 && Sim.Tier() == 0 &&
            Sim.Required(2) == 4 && Sim.Pieces() == 8 && Sim.PartsCost() == 512;
    };
    Check(2.85f, TEXT("sit down at desktop"), [this, Seated, Unpaid](){
        return Unpaid() && Seated() && bDesktop && !bMailOpen && ReadMail == 0;
    });
    Shot(2.98f, TEXT("Terminal.png"));
    // Start with the actual notification. Maya and Jon both offer a route to
    // the same parts list. Reading either message must never commit money.
    auto Mail = [this](){
        return View == EView::Desk && !bDesktop && !bOrdersTab && !bSupplierTab && !bMarketTab;
    };
    auto EmptyList = [this, Unpaid](){
        return Unpaid() && !bDesktop && !bOrdersTab && bSupplierTab && Mode->Simulation.CartTotal() == 0;
    };
    Click(3.45f, 1265, 145);
    Check(3.75f, TEXT("Maya notification opens her request"), [this, Mail, Unpaid](){
        return Mail() && Unpaid() && bMailOpen && InboxRow == 0 && ReadMail == 1;
    });
    Shot(3.82f, TEXT("Retailer.png"));
    Key(4.30f, EKeys::B);
    Check(4.57f, TEXT("no purchase from retailer email"), [this, Mail, Unpaid](){
        return Mail() && Unpaid() && bMailOpen && Mode->Simulation.CartTotal() == 0;
    });
    Click(4.68f, 1250, 703);
    Check(4.99f, TEXT("Maya action opens Circuit Supply"), EmptyList);
    Shot(5.07f, TEXT("Supplier.png"));
    Key(5.55f, EKeys::Right);
    Check(5.88f, TEXT("orders empty before purchase"), [this, Unpaid](){
        return Unpaid() && !bDesktop && bOrdersTab && !bSupplierTab && !bMarketTab;
    });
    Shot(6.00f, TEXT("EmptyOrders.png"));
    Key(6.50f, EKeys::Home);
    Check(6.78f, TEXT("return to desktop"), [this, Unpaid](){ return Unpaid() && bDesktop; });
    Click(6.91f, 193, 165);
    Check(7.19f, TEXT("mail icon opens inbox with Maya read"), [this, Mail](){
        return Mail() && !bMailOpen && ReadMail == 1;
    });
    Shot(7.30f, TEXT("Inbox.png"));
    Click(7.77f, 865, 390);
    Check(8.06f, TEXT("open Jon advice without changing purchase"), [this, Mail, Unpaid](){
        return Mail() && Unpaid() && bMailOpen && InboxRow == 1 && ReadMail == 3;
    });
    Shot(8.12f, TEXT("Jon.png"));
    Key(8.58f, EKeys::BackSpace);
    Check(8.87f, TEXT("messages stay read in inbox"), [this, Mail](){
        return Mail() && !bMailOpen && ReadMail == 3;
    });
    Key(8.99f, EKeys::Enter);
    Check(9.26f, TEXT("reopen Jon message"), [this, Mail](){
        return Mail() && bMailOpen && InboxRow == 1;
    });
    Key(9.40f, EKeys::Enter);
    Check(9.72f, TEXT("Jon action opens the same parts list"), EmptyList);

    // The first order caps memory at four chips. Filling a line must add only the shortfall.
    Key(9.97f, EKeys::B);
    Check(10.20f, TEXT("block empty checkout"), [this, Unpaid](){
        return Unpaid() && bSupplierTab && Mode->Simulation.CartTotal() == 0;
    });
    Key(10.31f, EKeys::One);
    Key(10.59f, EKeys::Two);
    Key(10.87f, EKeys::Three);
    auto PartialCart = [this, Unpaid](){
        const auto& Sim = Mode->Simulation;
        return Unpaid() && bSupplierTab && Sim.CartCount(0) == 1 && Sim.CartCount(1) == 1 &&
            Sim.CartCount(2) == 1 && Sim.CartTotal() == 368 && !Sim.CartReady();
    };
    Check(11.11f, TEXT("add board, processor and one chip"), [this, PartialCart](){
        return PartialCart() && ShopRow == 2;
    });
    Key(11.20f, EKeys::Up);
    Check(11.40f, TEXT("select processor without changing order"), [this, PartialCart](){
        return PartialCart() && ShopRow == 1;
    });
    Key(11.49f, EKeys::Down);
    Check(11.70f, TEXT("return to memory without changing order"), [this, PartialCart](){
        return PartialCart() && ShopRow == 2;
    });
    Click(11.79f, 1169, 438);
    Check(12.05f, TEXT("fill chip line by pointer"), [this, Unpaid](){
        return Unpaid() && ShopRow == 2 && Mode->Simulation.CartCount(2) == 4;
    });
    Key(12.15f, EKeys::BackSpace);
    Check(12.38f, TEXT("remove just one chip"), [this](){
        return Mode->Simulation.CartCount(2) == 3;
    });
    Key(12.45f, EKeys::LeftShift, 0.46f);
    Key(12.58f, EKeys::Three);
    Check(12.86f, TEXT("replace only the missing chip by keyboard"), [this, Unpaid](){
        return Unpaid() && Mode->Simulation.CartCount(2) == 4;
    });
    // The early shopping guide fills a single product line per click.
    Click(13.10f, 1284, 640);
    auto CompleteCart = [this, Unpaid](){
        const auto& Sim = Mode->Simulation;
        return Unpaid() && bSupplierTab && Sim.CartReady() && Sim.CartCount(0) == 1 &&
            Sim.CartCount(1) == 1 && Sim.CartCount(2) == 4 && Sim.CartCount(3) == 1 &&
            Sim.CartCount(4) == 1 && Sim.CartTotal() == 512;
    };
    Check(13.38f, TEXT("guide adds only heatsink"), [this, Unpaid](){
        const auto& Sim = Mode->Simulation;
        return Unpaid() && !Sim.CartReady() && Sim.CartCount(3)==1 && Sim.CartCount(4)==0 && Sim.CartTotal()==480;
    });
    Click(13.49f,934,561);
    Check(13.76f, TEXT("highlighted shroud completes cart"), [this, CompleteCart](){
        return CompleteCart() && ShopRow == 4;
    });
    Key(13.85f, EKeys::BackSpace);
    Key(14.15f, EKeys::B);
    Check(14.40f, TEXT("remove fans and block partial checkout"), [this, Unpaid](){
        const auto& Sim = Mode->Simulation;
        return Unpaid() && bSupplierTab && !Sim.CartReady() && Sim.CartCount(4) == 0 && Sim.CartTotal() == 480;
    });
    Click(14.51f, 1060, 721);
    Check(14.79f, TEXT("restore fans by pointer"), CompleteCart);
    // With a full cart the mail link and Place order share screen coordinates.
    // The second click must not fall through to the newly opened browser.
    Key(14.91f, EKeys::Left);
    Check(15.17f, TEXT("return to inbox without losing cart"), [this, Mail, Unpaid](){
        return Mail() && Unpaid() && !bMailOpen && Mode->Simulation.CartReady();
    });
    Click(15.28f, 865, 270);
    Check(15.56f, TEXT("Maya request before paying"), [this, Mail](){
        return Mail() && bMailOpen && InboxRow == 0 && Mode->Simulation.CartReady();
    });
    Click(15.66f, 1250, 703);
    Click(15.99f, 1250, 703);
    Check(16.28f, TEXT("double click from mail cannot place order"), CompleteCart);
    Shot(16.41f, TEXT("Cart.png"));

    // Observe the actual fifteen-second trip in game time. Leaving the app,
    // following the desktop status and checking mail cannot restart the timer.
    static_assert(Vectra::FCompanySimulation::DeliverySeconds == 15.f);
    constexpr float Checkout = 17.00f;
    Click(Checkout, 1284, 712);
    auto Tracking = [this](double SecondsLeft){
        const auto& Sim = Mode->Simulation;
        const bool Delivered = SecondsLeft == 0.;
        const double Remaining = Sim.DeliverySecondsLeft();
        return View == EView::Desk && !bTitle && !bSettings && bOrdersTab && !bSupplierTab && !bDesktop &&
            Sim.Kit() == (Delivered ? Vectra::EKit::Delivered : Vectra::EKit::Ordered) &&
            (Delivered ? Remaining == 0. : Remaining > 0. && FMath::Abs(Remaining - SecondsLeft) < 0.35) &&
            Sim.Cash() == 238 && Sim.CompanyValue() == 750 && Sim.CartTotal() == 512 &&
            !Sim.CartReady() && Sim.UnpackedCount() == 0 && !bCartonOpen &&
            Parcel && Parcel->IsHidden() != Delivered;
    };
    Check(Checkout + 0.30f, TEXT("buy eight parts once"), [Tracking](){ return Tracking(14.70); });
    Shot(Checkout + 1.f, TEXT("Processing.png"));
    Key(Checkout + 1.60f, EKeys::Home);
    Check(Checkout + 1.88f, TEXT("desktop during delivery"), [this](){
        return View == EView::Desk && bDesktop && Mode->Simulation.Kit() == Vectra::EKit::Ordered;
    });
    Click(Checkout + 2.02f, 1265, 145);
    Check(Checkout + 2.36f, TEXT("status notification reopens tracking"), [Tracking](){ return Tracking(12.64); });
    Check(Checkout + 5.90f, TEXT("parts dispatched"), [Tracking](){ return Tracking(9.10); });
    Shot(Checkout + 6.f, TEXT("Dispatched.png"));
    Click(Checkout + 6.60f, 310, 824);
    Check(Checkout + 6.93f, TEXT("return to mail while in transit"), [this, Mail](){ return Mail() && !bMailOpen; });
    Click(Checkout + 7.11f, 865, 270);
    Check(Checkout + 7.43f, TEXT("Maya request after checkout"), [this, Mail](){
        return Mail() && bMailOpen && InboxRow == 0 && ReadMail == 3;
    });
    Click(Checkout + 7.60f, 1250, 703);
    Check(Checkout + 7.94f, TEXT("Maya action follows existing shipment"), [Tracking](){ return Tracking(7.06); });
    Check(Checkout + 10.90f, TEXT("out for delivery"), [Tracking](){ return Tracking(4.10); });
    Shot(Checkout + 11.f, TEXT("OutForDelivery.png"));
    Check(Checkout + 14.65f, TEXT("no early delivery"), [Tracking](){ return Tracking(0.35); });
    Check(Checkout + 15.42f, TEXT("delivery recorded and parcel at door"), [Tracking](){ return Tracking(0.); });
    Shot(Checkout + 15.65f, TEXT("Delivered.png"));
    Key(33.38f, EKeys::Escape); // Close Orders before standing.
    Key(33.67f, EKeys::Escape);
    Check(34.25f, TEXT("restore office pose"), [this, OnFoot, DeskPose](){
        return OnFoot(-172., -32., 2., 23.) && Walker->EyeLocation().Equals(DeskPose->Eye, 0.1) &&
            PlayerOwner->GetControlRotation().Equals(DeskPose->Direction, 0.1);
    });
    Face(34.39f, 0.f, -25.f);
    Shot(34.62f, TEXT("WalkOffice.png"));

    // Opening the carton exposes the pieces without unpacking any of them.
    Face(35.00f, -164.f, 0.f);
    Check(35.05f, TEXT("sealed carton persists after leaving PC"), [this](){
        return View == EView::Walk && Mode->Simulation.Kit() == Vectra::EKit::Delivered &&
            Mode->Simulation.DeliverySecondsLeft() == 0. && Parcel && !Parcel->IsHidden();
    });
    Key(35.15f, EKeys::W, 0.60f);
    Check(36.00f, TEXT("receive sealed parcel"), [this, OnFoot](){
        return OnFoot(-286., -65., 10., 29.) && Mode->Simulation.Kit() == Vectra::EKit::Delivered &&
            Parcel && !Parcel->IsHidden() && !bCartonOpen && Mode->Simulation.UnpackedCount() == 0;
    });
    Face(36.10f, -62.f, -46.f);
    Shot(36.42f, TEXT("Delivery.png"));
    Key(36.89f, EKeys::E);
    // Verify both phases. Allow the 285 ms pull, the input frame and the
    // next presentation tick before checking the open flaps.
    Check(37.07f, TEXT("single carton crosses sill"), [this](){
        return bCartonOpen && Mode->Simulation.UnpackedCount()==0 && Parcel && OpenCarton &&
            (Parcel->IsHidden()!=OpenCarton->IsHidden());
    });
    Check(37.53f, TEXT("open carton"), [this](){
        return View == EView::Walk && Mode->Simulation.Kit() == Vectra::EKit::Delivered &&
            bCartonOpen && Mode->Simulation.UnpackedCount() == 0 && OpenCarton && !OpenCarton->IsHidden() &&
            Parcel && Parcel->IsHidden() && BoxContents && !BoxContents->IsHidden();
    });
    Shot(37.69f, TEXT("OpenBox.png"));
    // Each press moves one package. The third package is a tray holding
    // four chips. The final two transfers are the heatsink and fans.
    static_assert(Vectra::FDeliveryPieces::Packages == 5);
    const int Counts[] = {1, 2, 6, 7, 8};
    for (int Package = 0; Package < Vectra::FDeliveryPieces::Packages; ++Package)
    {
        const float Lift = 38.05f + 1.03f * Package;
        const int Count = Counts[Package];
        // The profile also exercises holding E through the final three lifts.
        if (bProfile && Package == 2) Key(Lift, EKeys::E, 2.25f);
        else if (!bProfile || Package < 2) Key(Lift, EKeys::E);
        if (bProfile && Package >= 2 && Count < 8) continue;
        if (Package == 0)
        {
            // Finish the rapid second tap before the 4K capture. A blocking
            // image write can otherwise delay that press until after landing.
            Key(Lift + 0.24f, EKeys::E, 0.10f);
            Check(Lift + 0.39f, TEXT("second tap leaves one package in flight"), [this](){
                return DisplayedPieces < 0 && Mode->Simulation.UnpackedCount() == 1;
            });
            Shot(Lift + 0.40f, TEXT("Piece.png"));
        }
        if (Package == 2) Shot(Lift + 0.23f, TEXT("MemoryTray.png"));
        Check(Lift + 0.78f, TEXT("one package reaches organizer"), [this, Package, Count](){
            const auto& Sim = Mode->Simulation;
            const bool Last = Count == 8;
            if (View != EView::Walk || Sim.Kit() != (Last ? Vectra::EKit::Stored : Vectra::EKit::Delivered) ||
                Sim.Pieces() != 8 || Sim.PieceAt(Count-1) != Package || Sim.UnpackedCount() != Count ||
                Sim.Cash() != 238 || bCartonOpen == Last ||
                !DeliveryPieces.Insert.IsValid() || !DeliveryPieces.Organizer.IsValid()) return false;
            for (int I = 0; I < Vectra::FDeliveryPieces::Packages; ++I)
            {
                const auto* Item = DeliveryPieces.Items[I].Get();
                if (!Item || Item->IsHidden() != Last) return false;
                if (Last) continue;
                const FVector Pos = Item->GetActorLocation();
                const double Shelf = FVector::DistSquared(Pos, DeliveryPieces.Organizer->GetActorLocation());
                const double Box = FVector::DistSquared(Pos, DeliveryPieces.Insert->GetActorLocation());
                if ((Shelf < Box) != (I <= Package)) return false;
            }
            return true;
        });
    }
    Face(43.58f, -116.f, -27.f);
    Check(44.24f, TEXT("all parts on shelf"), [this](){
        return View == EView::Walk && Mode->Simulation.Kit() == Vectra::EKit::Stored &&
            Mode->Simulation.UnpackedCount() == 8 && Stock && !Stock->IsHidden();
    });
    Shot(44.60f, TEXT("Stock.png"));
    Key(45.05f, EKeys::E);
    Check(45.31f, TEXT("take kit from shelf"), [this](){
        return View == EView::Walk && Mode->Simulation.Kit() == Vectra::EKit::Carried &&
            Stock && Stock->IsHidden() && Carry && !Carry->IsHidden();
    });
    Face(45.40f, 85.f, -10.f);
    Shot(45.70f, TEXT("Carry.png"));
    Face(46.15f, 18.f, 0.f);
    // Center travel between the right door jamb (x=-153) and the bench
    // interaction limit (x=-220) so a long frame at key-up is tolerable.
    Key(46.30f, EKeys::W, 0.535f);
    Check(47.14f, TEXT("carry to aisle"), [this, OnFoot](){
        // Keep 2.5 cm clear of either X limit, including enough reach for
        // a 30 cm offset along the bench when the movement key is released.
        return OnFoot(-186.5, -32., 12., 31.) && Mode->Simulation.Kit() == Vectra::EKit::Carried;
    });
    const auto LaneX = MakeShared<double>(0.);
    At(47.20f, [this, LaneX](){
        if (Walker) *LaneX = Walker->EyeLocation().X - Office->GetActorLocation().X;
    });
    auto InLane = [OnFoot, LaneX](double Y, double Tolerance){
        return OnFoot(*LaneX, Y, Tolerance);
    };

    // Only aim is scripted. The pawn has to walk through the actual divider.
    Face(47.40f, 90.f, 0.f);
    Key(47.60f, EKeys::W, 2.40f);
    Check(48.30f, TEXT("approach doorway"), [InLane](){ return InLane(99., 30.); });
    Shot(48.35f, TEXT("Doorway.png"));
    Check(49.35f, TEXT("cross divider"), [InLane](){ return InLane(314., 30.); });
    Check(50.28f, TEXT("arrive with kit"), [this, InLane](){
        return InLane(460., 30.) && Mode->Simulation.Kit() == Vectra::EKit::Carried;
    });
    Face(50.35f, 0.f, -25.f);
    Shot(50.65f, TEXT("WalkLab.png"));
    const auto BenchEye = MakeShared<FVector>(FVector::ZeroVector);
    At(51.00f, [this, BenchEye](){ if (Walker) *BenchEye = Walker->EyeLocation(); });
    Key(51.15f, EKeys::E);
    Check(51.46f, TEXT("placing the kit leaves player standing"), [this, InLane, BenchEye](){
        const auto& Sim = Mode->Simulation;
        return InLane(460., 30.) && Walker->EyeLocation().Equals(*BenchEye, 0.1) &&
            Carry && Carry->IsHidden() && BenchKit && !BenchKit->IsHidden() &&
            Sim.Kit() == Vectra::EKit::AtBench && Sim.Cash() == 238 && Sim.Fitted() == 0;
    });
    Shot(51.55f, TEXT("Standing.png"));
    Key(52.06f, EKeys::E);
    Check(52.40f, TEXT("second interaction approaches workbench"), [this, Approaching, BenchEye](){
        return View == EView::Lab && Approaching(*BenchEye);
    });
    auto FirstBoard = [this, Seated](){
        const auto& Sim = Mode->Simulation;
        return View == EView::Lab && Seated() && Sim.Tier() == 0 && Sim.GetOrder().Lab.Board().MemoryGB == 16 &&
            Sim.Fitted() == 0 && Sim.ChipsRequired() == 4 && !Sim.IsRunning() && !Sim.HasResult();
    };
    Check(52.89f, TEXT("start with bare 16 GB card"), FirstBoard);
    Shot(52.94f, TEXT("Bare.png"));
    Key(53.42f, EKeys::Two);
    Check(53.69f, TEXT("block 24 GB keyboard shortcut"), FirstBoard);
    Click(53.79f, 1474, 164);
    Check(54.07f, TEXT("block 32 GB by pointer"), FirstBoard);
    Key(54.15f, EKeys::SpaceBar);
    Check(54.40f, TEXT("block empty benchmark"), FirstBoard);

    // Check the half-populated PCB before completing the first contract.
    auto Fit = [&Key, &Check, this](float Time, int Stage, int Chips)
    {
        Key(Time, EKeys::F);
        Check(Time + 0.26f, TEXT("fit bench component"), [this, Stage, Chips](){
            const auto& Sim = Mode->Simulation;
            return View == EView::Lab && Sim.Fitted() == Stage && Sim.ChipsRequired() == 4 &&
                Sim.ChipsFitted() == Chips && !Sim.IsRunning() && !Sim.HasResult();
        });
    };
    Fit(54.55f, 1, 0);
    Fit(54.93f, 1, 1);
    Fit(55.31f, 1, 2);
    Shot(55.62f, TEXT("Chips.png"));
    Fit(56.02f, 1, 3);
    Fit(56.40f, 2, 4);
    Shot(56.72f, TEXT("Memory.png"));
    Key(57.19f,EKeys::F);
    Key(57.8f,EKeys::F);
    Check(58.1f,TEXT("no fitting during reflow"),[this](){
        return ReflowDesign==0 && Prep[0]==0 && Mode->Simulation.Fitted()==2 && !Cooler->IsVisible();
    });
    Shot(59.17f,TEXT("Reflow.png"));
    Key(60.68f,EKeys::F);
    Check(60.91f,TEXT("pad populated memory only"),[this](){
        UE_LOG(LogTemp,Display,TEXT("WALK_PAD_CHECK stage=%d pads=%d fourth=%d fifth=%d paste=%d"),int(Prep[0]),HeatPads.Num(),
            int(HeatPads[3]->IsVisible()),int(HeatPads[4]->IsVisible()),int(ThermalPaste->IsVisible()));
        return Prep[0]==2 && HeatPads.Num()==8 && HeatPads[3]->IsVisible() &&
            !HeatPads[4]->IsVisible() && !ThermalPaste->IsVisible();
    });
    Key(61.10f,EKeys::F);
    Shot(61.36f,TEXT("Thermal.png"));
    PrepDelay=4.6f;
    Fit(57.19f, 3, 4);
    Fit(57.56f, 4, 4);
    Shot(57.92f, TEXT("Bench.png"));
    Key(58.40f, EKeys::F);
    Check(58.71f, TEXT("fastening leaves the rig disconnected"), [this](){
        return View == EView::Lab && !bRigConnected && DriverStart >= 0. && BenchDriver &&
            BenchDriver->IsVisible() && Mode->Simulation.Assembled() &&
            !Mode->Simulation.IsRunning() && !Mode->Simulation.HasResult();
    });
    Shot(58.83f, TEXT("Fasten.png"));
    Key(59.70f, EKeys::F);
    Check(59.98f, TEXT("connect without testing"), [this](){
        return View == EView::Lab && bRigConnected && IsSecured() && ScrewCount[0] == 4 && !Mode->Simulation.IsRunning() && !Mode->Simulation.HasResult();
    });
    Key(60.14f, EKeys::SpaceBar);
    Check(60.83f, TEXT("start benchmark on monitor"), [this, Seated](){
        return View == EView::Test && Seated() && Mode->Simulation.IsRunning() && !Mode->Simulation.HasResult();
    });
    Key(60.92f, EKeys::Escape);
    Check(61.22f, TEXT("leave monitor mid-test"), [this, BenchEye](){
        const auto& Sim = Mode->Simulation;
        // The camera can still be blending from the monitor back to the pawn.
        return View == EView::Walk && !bSettings && Walker && Walker->EyeLocation().Equals(*BenchEye, 0.1) &&
            BenchKit && !BenchKit->IsHidden() &&
            Sim.IsRunning() && Sim.Progress() > 0.f && !Sim.HasResult();
    });
    Check(62.30f, TEXT("complete on foot with one card on the mat"), [this, InLane, Finished](){
        return InLane(460., 30.) && Finished() && Mode->Simulation.Dispatch() == Vectra::EDispatch::Bench &&
            ShippedPropsMatch(4);
    });
    Shot(62.31f, TEXT("OnFootResult.png"));

    // Revisit the physical monitor without going through assembly first.
    Aim(62.77f, FVector(17.5,391,109));
    Key(62.95f, EKeys::E);
    Check(63.74f, TEXT("open results directly at monitor"), [this, Seated, Finished](){
        return View==EView::Test && Seated() && Finished();
    });
    Key(63.85f, EKeys::Escape);
    Check(64.40f, TEXT("stand at test PC"), [InLane, Finished](){ return InLane(460., 30.) && Finished(); });

    Face(64.54f, 0.f, -28.f);
    Key(64.74f, EKeys::E);
    Check(65.09f, TEXT("lift sole unpinned sample"), [this, Finished](){
        return View == EView::Walk && Finished() && Mode->Simulation.Dispatch() == Vectra::EDispatch::Carrying &&
            ShippedPropsMatch(4);
    });
    Shot(65.23f, TEXT("CarryCard.png"));
    Face(65.72f, -90.f, 0.f);
    Key(65.86f, EKeys::W, 2.40f);
    Check(68.53f, TEXT("carry card home to desk"), [this, InLane, Finished](){
        return InLane(-32., 35.) && Finished() && Mode->Simulation.Dispatch() == Vectra::EDispatch::Carrying;
    });
    TestDispatch(68.80f+PrepDelay, false, false, Passed);
    auto Settled = [this](){
        const auto& Sim = Mode->Simulation;
        return Sim.Kit() == Vectra::EKit::AtBench && Sim.Cash() == 898 && Sim.CompanyValue() == 898 &&
            Sim.Dispatch() == Vectra::EDispatch::Collected && Sim.GetOrder().IsShipped() &&
            Sim.GetOrder().ShippedBoard().MemoryGB == 16 && !Sim.GetOrder().HasReference() && ReadMail == 3;
    };

    // Esc backs out one layer. Tab opens quick actions in place. Leaving
    // the menu must restore walking before Esc can open settings.
    auto AtDesk = [OnFoot](){ return OnFoot(-158., -32., 39., 35.); };
    Key(94.43f, EKeys::Escape); // Close Orders before standing.
    Key(94.70f, EKeys::Escape);
    Check(95.32f, TEXT("stand at office desk"), [this, AtDesk](){
        return AtDesk() && !bWalkHints && !bSettings;
    });
    Key(95.36f, EKeys::Tab);
    Check(95.54f, TEXT("Tab opens quick actions on foot"), [this, AtDesk](){
        return AtDesk() && QuickOpen49 && !bSettings && PlayerOwner->bShowMouseCursor;
    });
    Key(95.61f, EKeys::Escape);
    Check(95.81f, TEXT("escape closes only quick actions"), [this, AtDesk](){
        return AtDesk() && !QuickOpen49 && !bSettings && !PlayerOwner->bShowMouseCursor;
    });
    Key(95.90f, EKeys::Escape);
    Check(96.20f, TEXT("escape opens walk settings"), [this, AtDesk](){ return AtDesk() && bSettings; });
    Key(96.35f, EKeys::Escape);
    Check(96.65f, TEXT("escape closes walk settings"), [this, AtDesk](){ return AtDesk() && !bSettings; });
    Key(96.80f, EKeys::H);
    Check(97.11f, TEXT("show walk hints"), [this](){ return View == EView::Walk && bWalkHints; });
    Key(97.40f, EKeys::H);
    Check(97.70f, TEXT("hide walk hints"), [this](){ return View == EView::Walk && !bWalkHints; });
    Face(97.84f, -44.f, -35.f);
    Shot(98.12f, TEXT("Chair.png"));
    Face(98.60f, 58.f, -12.f);
    Shot(98.89f, TEXT("Wayfinding.png"));

    // At 112 degrees per second the right arrow should turn us about 50 degrees.
    Face(99.45f, 0.f, -25.f);
    Key(99.65f, EKeys::Right, 0.45f);
    Check(100.35f, TEXT("right arrow look"), [this, AtDesk](){
        if (!AtDesk()) return false;
        const FVector Forward = Walker->GetActorForwardVector();
        return Forward.X > 0.40 && Forward.Y > 0.60 && Forward.Y < 0.90;
    });
    Face(100.45f, 0.f, -16.f);
    Check(100.70f, TEXT("restore desk aim"), [this](){
        return View == EView::Walk && Walker && Walker->GetActorForwardVector().X > 0.999;
    });
    Aim(100.78f, FVector(20,-14,111));
    Key(100.95f, EKeys::E);
    Check(101.74f, TEXT("reopen desktop after collection"), [this, Settled](){
        return View == EView::Desk && bDesktop && !bSettings && Settled();
    });

    Key(101.82f, EKeys::F10);
    Check(102.04f, TEXT("open preferences"), [this](){
        return bSettings && !bSettingsKeys && View == EView::Desk;
    });
    Shot(102.12f, TEXT("Settings.png"));
    Key(102.62f, EKeys::K);
    Check(102.91f, TEXT("show controls"), [this](){ return bSettings && bSettingsKeys; });
    Shot(103.03f, TEXT("SettingsKeys.png"));
    Key(103.54f, EKeys::P);
    Check(103.82f, TEXT("return to preferences"), [this](){ return bSettings && !bSettingsKeys; });
    Key(103.93f, EKeys::M);
    Check(104.22f, TEXT("toggle mute"), [this](){ return bSettings && bMuted; });
    Key(104.35f, EKeys::M);
    Check(104.62f, TEXT("restore mute"), [this](){ return bSettings && !bMuted; });
    Key(104.76f, EKeys::F10);
    Check(105.08f, TEXT("close settings"), [this, Settled](){
        return !bSettings && View == EView::Desk && bDesktop && Settled();
    });

    // Aim at the physical radio from the actual endpoint of the return walk.
    // Every channel change must leave the player standing and the order intact.
    Key(105.25f, EKeys::Escape);
    Check(105.84f, TEXT("stand to tune radio"), [this, AtDesk](){
        return AtDesk() && !bSettings && RadioStation == 1;
    });
    Aim(105.90f, Vectra::RadioLocation());
    auto Tune = [this, &Key, &Check, AtDesk, Settled](float Time, int32 Expected){
        Key(Time, EKeys::E);
        Check(Time + 0.32f, TEXT("tune console radio"), [this, AtDesk, Settled, Expected](){
            return AtDesk() && !bSettings && RadioStation == Expected && Settled();
        });
    };
    Tune(106.20f, 2);
    Shot(106.64f, TEXT("Radio.png"));
    Tune(106.95f, 3);
    Tune(107.41f, 4);
    Shot(107.78f, TEXT("RadioNews.png"));
    Tune(107.94f, 0);
    Tune(108.39f, 1);

    // Verify the customer has not yet received the paid sample.
    Aim(108.82f, FVector(20,-14,111));
    Key(109.02f, EKeys::E);
    Check(109.84f, TEXT("open desktop while in transit"), [this, Settled](){
        return View == EView::Desk && bDesktop && Settled();
    });
    Key(110.04f, EKeys::Three);
    Check(110.41f, TEXT("payment alone cannot unlock another order"), [this, Settled](){
        return View == EView::Desk && bOrdersTab && !bDesktop && Settled() &&
            !Mode->Simulation.AtDestination() && !Mode->Simulation.CanBeginNextOrder() && ShippedPropsMatch(4);
    });
    Key(110.75f, EKeys::Escape); // Close Orders before standing.
    Key(111.06f, EKeys::Escape);
    Check(111.74f, TEXT("stand after confirming receipt"), [AtDesk, Settled](){
        return AtDesk() && Settled();
    });

    Aim(112.01f, FVector(-391,0,92));
    Shot(112.31f, TEXT("Apartment.png"));
    Aim(112.86f, FVector(-47,185,114));
    Shot(113.15f, TEXT("Kitchen.png"));

    // Leave the profile interval unchanged by the optional break. Walk through
    // the real opening in both directions, with the paid order intact.
    Face(113.70f, 180.f, 0.f);
    Key(113.85f, EKeys::W, 0.28f);
    Face(114.34f, 90.f, 0.f);
    Key(114.48f, EKeys::W, 3.75f);
    Check(118.52f, TEXT("window closed on arrival"), [this, OnFoot](){
        return OnFoot(-211., 647., 2., 52.) && !bWindowOpen && !bPatioOpen;
    });
    Aim(118.56f, FVector(-192,688,146));
    Key(118.71f, EKeys::E);
    Check(119.52f, TEXT("open apartment window"), [this](){
        return View == EView::Walk && bWindowOpen && WindowOpen > 0.95f && !bPatioOpen;
    });
    Shot(119.56f, TEXT("Window.png"));
    Face(120.01f, -17.5f, 0.f);
    Key(120.16f, EKeys::W, 0.56f);
    // Try walking straight through the closed door first. The same path
    // must allow passage only after the slider has actually opened.
    Face(120.90f, 0.f, 0.f);
    Key(121.02f, EKeys::W, 0.92f);
    Check(122.01f, TEXT("closed balcony door stops movement"), [this, OnFoot](){
        return OnFoot(7., 614., 18., 2.) && !bPatioOpen && DoorOpen < 0.05f;
    });
    Aim(122.05f, FVector(65,623,108));
    Key(122.23f, EKeys::E);
    Check(123.03f, TEXT("open sliding balcony door"), [this](){
        return View == EView::Walk && bPatioOpen && DoorOpen > 0.95f;
    });
    Face(123.15f, 0.f, 0.f);
    Key(123.34f, EKeys::W, 1.72f);
    Check(125.32f, TEXT("step onto balcony"), [OnFoot, Settled](){
        return OnFoot(292., 614., 18., 3.) && Settled();
    });
    Face(125.42f, -94.f, -12.f);
    Shot(125.66f, TEXT("Balcony.png"));

    // The break is voluntary. Walking onto the balcony cannot start it.
    Face(126.16f, -90.f, 0.f);
    Key(126.35f, EKeys::W, 0.57f);
    Check(127.17f, TEXT("approach rail without starting break"), [this, OnFoot](){
        return OnFoot(292., 502., 25., 3.) && BreakStarted < 0. && Cigarette && Cigarette->IsHidden();
    });
    Aim(127.25f, FVector(301,405,99));
    Key(127.48f, EKeys::E);
    Check(128.20f, TEXT("opt into break at rail"), [this, OnFoot, Settled](){
        return OnFoot(292., 502., 25., 3.) && BreakStarted >= 0. &&
            Cigarette && !Cigarette->IsHidden() && Settled();
    });
    // The old right button should leave the cigarette alone. Compare the
    // length before and after a real left-button hold and release.
    auto BurnMatches = [this](double Burn){
        if (!Cigarette || Cigarette->IsHidden()) return false;
        int Tips = 0;
        bool Paper = false;
        TInlineComponentArray<UInstancedStaticMeshComponent*> Parts(Cigarette.Get());
        for (const auto* Part : Parts)
        {
            if (Part->ComponentHasTag(TEXT("Tip")))
            {
                if (!Part->GetRelativeLocation().Equals(FVector(-Burn,0.,0.), 0.03)) return false;
                ++Tips;
            }
            if (Part->ComponentHasTag(TEXT("Paper")))
            {
                // Check the two ends in actor space. The filter end must
                // stay put as the cylinder and glowing tip move together.
                const auto Pose = Part->GetRelativeTransform();
                const double A = Pose.TransformPosition(FVector(0.,0.,-2.9)).X;
                const double B = Pose.TransformPosition(FVector(0.,0.,2.9)).X;
                Paper = FMath::Abs(FMath::Min(A,B) + 2.9) < 0.03 &&
                    FMath::Abs(FMath::Max(A,B) + Burn - 2.9) < 0.03;
            }
        }
        return Paper && Tips == 3;
    };
    Key(128.27f, EKeys::RightMouseButton, 0.47f);
    Check(128.46f, TEXT("right click does not inhale"), [this, BurnMatches](){
        return PlayerOwner->IsInputKeyDown(EKeys::RightMouseButton) && !bInhaling &&
            Breath == 0.f && ExhaleAt < 0. && CigaretteUsed == 0.f && BurnMatches(0.);
    });
    Shot(128.49f, TEXT("Break.png"));
    Key(129.00f, EKeys::LeftMouseButton, 1.68f);
    Check(129.70f, TEXT("hold to inhale"), [this, Settled](){
        return BreakStarted >= 0. && Breath > 0.f && Breath < 1.f &&
            PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton) && bInhaling && Settled();
    });
    Shot(130.28f, TEXT("Inhale.png"));
    Check(130.55f, TEXT("complete inhale before release"), [this](){
        return BreakStarted >= 0. && Breath >= 0.95f && PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton);
    });
    Check(131.04f, TEXT("release starts exhale and shortens cigarette"), [this, OnFoot, Settled, BurnMatches](){
        return OnFoot(292., 502., 25., 3.) && BreakStarted >= 0. && ExhaleAt > 0. &&
            !PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton) && !bInhaling &&
            FMath::IsNearlyEqual(CigaretteUsed, 0.2f, 0.01f) && BurnMatches(1.08) && Settled();
    });
    Shot(131.20f, TEXT("Exhale.png"));
    Key(131.80f, EKeys::E);
    Check(132.13f, TEXT("dismiss break and remove prop"), [this, OnFoot, Settled](){
        return OnFoot(292., 502., 25., 3.) && BreakStarted < 0. &&
            Cigarette && Cigarette->IsHidden() && Settled();
    });

    // Use the end of the railing to realign with the open doorway.
    Face(132.28f, 90.f, 0.f);
    Key(132.47f, EKeys::W, 1.30f);
    Face(134.04f, -90.f, 0.f);
    Key(134.21f, EKeys::W, 0.46f);
    Face(134.95f, 180.f, 0.f);
    Key(135.15f, EKeys::W, 2.00f);
    Check(137.46f, TEXT("return from balcony"), [OnFoot](){ return OnFoot(-114., 614., 18., 25.); });
    Aim(137.59f, FVector(65,623,108));
    Key(137.80f, EKeys::E);
    Check(138.70f, TEXT("close door independently of window"), [this, Settled](){
        return View == EView::Walk && !bPatioOpen && DoorOpen < 0.05f && bWindowOpen && Settled();
    });
    Aim(138.87f, FVector(-391,445,76));
    Shot(139.16f, TEXT("Bedroom.png"));
    // The shipped card has left the apartment. Its saved result must still
    // be available on the physical test PC without another trip to the mat.
    Face(139.74f, -90.f, 0.f);
    Key(139.88f, EKeys::W, 0.70f);
    Aim(140.96f, FVector(17.5,391,109));
    Key(141.20f, EKeys::E);
    Check(142.04f, TEXT("review dispatched card at independent test PC"), [this, Settled, Seated](){
        return View == EView::Test && bTestLog && LogLayout == 0 && Seated() && Settled() &&
            !Mode->Simulation.IsRunning() && Mode->Simulation.GetOrder().ShippedBoard().Score == 18450;
    });
    Shot(142.18f, TEXT("TestLog.png"));
    Key(142.83f, EKeys::Escape);
    Check(143.41f, TEXT("leave history once"), [this, Settled, OnFoot](){
        return OnFoot(-114., 475., 46., 29.) && !bSettings && Settled();
    });

    // Align on the edge of the bench, then walk back through the doorway.
    Face(143.57f, 0.f, 0.f);
    Key(143.72f, EKeys::W, 0.68f);
    Face(144.65f, 180.f, 0.f);
    Key(144.80f, EKeys::W, 0.583f);
    Face(145.66f, -90.f, 0.f);
    Key(145.81f, EKeys::W, 2.46f);
    At(146.22f,[this](){Mode->Simulation.Advance(60.f);});
    Check(147.33f, TEXT("still in transit before two minutes"), [this, Settled](){
        return Settled() && !Mode->Simulation.AtDestination() && !Mode->Simulation.CanBeginNextOrder();
    });
    Check(148.59f, TEXT("walk back for buyer reply"), [OnFoot, Settled](){
        return OnFoot(-184., -25., 54., 29.) && Settled();
    });
    Aim(148.73f, FVector(20,-14,111));
    Key(149.00f, EKeys::E);
    Check(149.89f, TEXT("return to desk after delivery"), [this, Settled](){
        return View == EView::Desk && bDesktop && Settled();
    });
    auto Received = [this, Settled](){
        const auto& Sim = Mode->Simulation;
        return Settled() && Sim.AtDestination() && Sim.CanBeginNextOrder() && Sim.Tier() == 0 && ShippedPropsMatch(4);
    };
    Check(151.96f, TEXT("buyer receives exactly one sample"), Received);
    Key(152.14f, EKeys::Three);
    Check(152.44f, TEXT("Northline receipt in Orders"), [this, Received](){
        return View == EView::Desk && bOrdersTab && !bDesktop && Received();
    });
    Shot(152.52f, TEXT("Received.png"));
    Key(153.10f, EKeys::Home);
    Click(153.53f, 1200, 150);
    Check(153.86f, TEXT("notification opens buyer reply"), [this, Mail](){
        return Mail() && bMailOpen && InboxRow == 0 && (ReadMail & 8) != 0 &&
            Mode->Simulation.CanBeginNextOrder() && Mode->Simulation.Cash() == 898;
    });
    Shot(153.98f, TEXT("BuyerReply.png"));
    Click(154.65f, 1250, 703);
    auto NextOrder = [this](){
        const auto& Sim = Mode->Simulation;
        return View == EView::Desk && bSupplierTab && !bDesktop && Sim.Tier() == 1 &&
            Sim.Kit() == Vectra::EKit::Empty && Sim.GetOrder().Lab.Board().MemoryGB == 24 &&
            Sim.Cash() == 898 && Sim.CompanyValue() == 898 && !Sim.CanBeginNextOrder() &&
            !Sim.GetOrder().IsShipped() && Sim.Dispatch() == Vectra::EDispatch::Bench &&
            !Sim.HasResult() && !Sim.WasTested(0) && !Sim.GetOrder().HasReference() &&
            Sim.PartsCost() == 556 && Sim.Required(2) == 6 && Sim.Pieces() == 10 &&
            Shipping.Parcel.IsValid() && Shipping.Parcel->IsHidden();
    };
    Check(155.06f, TEXT("buyer reply unlocks 24 GB with no purchase"), [this, NextOrder](){
        return NextOrder() && Mode->Simulation.CartTotal() == 0;
    });
    Shot(155.40f, TEXT("NextOrder.png"));
    Click(156.20f, 231, 408);
    Check(156.57f, TEXT("memory category without a purchase"), [this, NextOrder](){
        return NextOrder() && ShopRow == 2 && Mode->Simulation.CartTotal() == 0;
    });
    Click(156.73f, 231, 462);
    Check(157.05f, TEXT("cooling category starts on heatsink"), [this, NextOrder](){
        return NextOrder() && ShopRow == 3 && Mode->Simulation.CartTotal() == 0;
    });
    Click(157.23f, 231, 462);
    Check(157.58f, TEXT("second cooling click selects fan shroud"), [this, NextOrder](){
        return NextOrder() && ShopRow == 4 && Mode->Simulation.CartTotal() == 0;
    });
    Key(157.81f, EKeys::A,.09f);
    Check(157.96f,TEXT("second guide adds PCB alone"),[this](){
        const auto& Sim=Mode->Simulation;
        return Sim.CartCount(0)==1 && Sim.CartTotal()==92 && !Sim.CartReady();
    });
    for (int I=0; I<4; ++I) Key(158.01f+.20f*I,EKeys::A,.09f);
    Check(158.85f, TEXT("six chips only on second order"), [this, NextOrder](){
        const auto& Sim = Mode->Simulation;
        return NextOrder() && Sim.CartReady() && Sim.CartTotal() == 556 && Sim.CartCount(2) == 6;
    });
    Key(159.07f, EKeys::B);
    Check(159.50f, TEXT("pay for the next tray from proceeds"), [this](){
        const auto& Sim = Mode->Simulation;
        return bOrdersTab && Sim.Tier() == 1 && Sim.Cash() == 342 && Sim.Kit() == Vectra::EKit::Ordered &&
            Sim.DeliverySecondsLeft() > 14. && Sim.DeliverySecondsLeft() < 15.;
    });
    Key(159.68f, EKeys::Escape); // Close Orders before standing.
    Key(159.94f, EKeys::Escape);
    Aim(160.72f,{20.,-71.,95.});
    Key(161.04f,EKeys::E);
    Check(161.68f,TEXT("desk fan spins independently of monitor"),[this](){
        return View==EView::Walk && HarborRotor && bHarborOn && HarborSpeed>100.f;
    });
    Key(161.93f,EKeys::E);
    Check(164.04f,TEXT("desk fan coasts to rest"),[this](){
        return View==EView::Walk && !bHarborOn && HarborSpeed==0.f;
    });
    At(164.29f, [Passed](){
        if (*Passed) { UE_LOG(LogTemp, Display, TEXT("VECTRA_WALK_PASS")); }
        FPlatformMisc::RequestExit(false);
    });
}
#endif
