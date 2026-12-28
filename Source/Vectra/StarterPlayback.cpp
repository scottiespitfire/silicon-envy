#include "VectraLab.h"

#if !UE_BUILD_SHIPPING
#include "WorkshopPawn.h"
#include "AudioMixerBlueprintLibrary.h"
#include "AfterHoursPhoto.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"
#include "Engine/GameViewportClient.h"
#include "WorldClock.h"
#include "LateShift47.h"
#include "JulesConversation.h"
#include "Cast54.h"
#include "JulesPortrait.h"
#include "Components/AudioComponent.h"
extern bool WriteStage38(const TCHAR* Mark,const Vectra::FCompanySave& Save);
#include "CompanySave.h"
#include "LocalNews.h"
#include "StudioRecordings.h"
#include "ModularBay.h"
#include "BenchToolMeshes.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/PrimitiveComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/Crc.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void AVectraLab::TestStarter()
{
    using namespace Vectra;
    if (!bAutomated || !FParse::Param(FCommandLine::Get(),TEXT("VectraStarterTest")) ||
        !Mode || !Office || !Walker || !PlayerOwner || !ViewCamera || bTitle || ActiveSlot!=INDEX_NONE ||
        View!=EView::Walk || Mode->Simulation.Kit()!=EKit::Empty)
    {
        UE_LOG(LogTemp,Error,TEXT("Starter path failed at isolated setup"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    // Eli's interrupted assembly uses QA slot 1. Nora's later handoff uses
    // slot 0. The starter flag above directs both to this run's SaveGamesQA.
    const bool KeysOnly=FParse::Param(FCommandLine::Get(),TEXT("VectraBenchKeys"));
    const bool Rooms=FParse::Param(FCommandLine::Get(),TEXT("VectraRooms"));
    const bool TurnedBench=FParse::Param(FCommandLine::Get(),TEXT("VectraTurnedBench"));
    auto& Sim=Mode->Simulation;
    Sim=FCompanySimulation::NewCompany();
    const auto Passed=MakeShared<bool>(true);
    // A 4K readback can coalesce press, move and release into one timer tick.
    // Shift the remaining script together at the first event after each shot,
    // preserving the original gaps within a drag or screwdriver sequence.
    float ReadbackDelay=0.f, ResumeAfter=-1.f;
    auto At=[this,&ReadbackDelay,&ResumeAfter](float Time,TFunction<void()> Fn){
        if (ResumeAfter>=0.f)
        {
            ReadbackDelay+=FMath::Max(0.f,ResumeAfter-Time);
            ResumeAfter=-1.f;
        }
        FTimerHandle Handle;
        GetWorld()->GetTimerManager().SetTimer(Handle,
            FTimerDelegate::CreateWeakLambda(this,MoveTemp(Fn)),Time+ReadbackDelay,false);
    };
    TFunction<bool(const TCHAR*)> SaveStage;
    auto Check=[this,&At,&Sim,Passed,&SaveStage](float Time,const TCHAR* Step,TFunction<bool()> Expect){
        At(Time,[this,Time,Step,Expect,&Sim,Passed,SaveStage](){
            if (!bTitle && !bSettings && ActiveSlot==INDEX_NONE && Sim.Starter() && Sim.JobIndex()==0 &&
                Sim.GetOrder().Lab.Selection()==0 && Expect() && (!SaveStage || SaveStage(Step))) return;
            *Passed=false;
            UE_LOG(LogTemp,Error,TEXT("Starter path failed at %s (%.2fs view %d cash %d kit %d stage %d chips %d prep %d screws %d rig %d)"),
                Step,Time,int32(View),Sim.Cash(),int32(Sim.Kit()),Sim.Fitted(),Sim.ChipsFitted(),
                int32(Prep[0]),int32(ScrewCount[0]),int32(bRigConnected));
        });
    };
    const bool Buyer54=FParse::Param(FCommandLine::Get(),TEXT("VectraBuyer52"));
#include "BuyerSlate54.inl"
    auto Key=[this,&At,Buyer54,&SlateInput54](float Time,FKey Code,float Duration=.15f){
        if(Buyer54)
        {
            SlateInput54(Time,Code,true);
            SlateInput54(Time+Duration,Code,false);
            return;
        }
        At(Time,[this,Code](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(Code,IE_Pressed,1.f));});
        At(Time+Duration,[this,Code](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(Code,IE_Released,0.f));});
    };
    auto Click=[this,&At,Buyer54,&SlateInput54](float Time,double X,double Y){
        if(Buyer54)
        {
            SlateInput54(Time,EKeys::LeftMouseButton,true,FVector2D(X,Y));
            SlateInput54(Time+.16f,EKeys::LeftMouseButton,false,FVector2D(X,Y));
            return;
        }
        At(Time,[this,X,Y](){bTestPointer=bTestPress=true; TestPointer=FVector2D(X,Y);});
        At(Time+.16f,[this](){bTestPointer=bTestPress=false;});
    };
    auto Look=[this,&At](float Time,double X,double Y,float Yaw,float Pitch){
        At(Time,[this,X,Y,Yaw,Pitch](){
            Walker->SetActorLocation(Office->GetActorLocation()+FVector(X,Y,90.));
            Walker->SetLook(Yaw,Pitch);
        });
    };
    auto Shot=[&At,&ResumeAfter,&ReadbackDelay](float Time,FString Name){
        if(!FParse::Param(FCommandLine::Get(),TEXT("StudioWindow51"))) At(Time,[Name](){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);});
        if(FParse::Param(FCommandLine::Get(),TEXT("VectraFilm51")))
            UE_LOG(LogTemp,Display,TEXT("STUDIO51 anchor=%s timer=%.3f"),*Name,Time+ReadbackDelay);
        ResumeAfter=Time+1.20f;
    };

    if(Buyer54)
    {
#include "BuyerOffer52.inl"
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("VectraNightDrive47")))
    {
#include "NightDrivePlayback47.inl"
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("VectraCraftRoute")))
    {
#include "Workflow38.inl"
#include "CraftRoute.inl"
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("VectraShowcaseShot")))
    {
        // Live visual QA of adopted tabby cat in empty pizza box + CoopBot doorway routing!
        At(.4f,[this](){
            // Empty open pizza box on the open living-room floor.
            PizzaState=5;
            PizzaKind=1;
            PizzaSlices=0;
            PizzaBox.PlacedPos={-195.,360.,.2};
            PizzaBox.PlacedYaw=-18.f;
            PizzaBox.LidOpen=102.f;
            PizzaBox.Update(Walker->FindComponentByClass<UCameraComponent>(),PizzaState,PizzaKind,PizzaSlices,1.f,true);
            Vectra::Tabby::FBond Bond;
            Bond.Trust=Vectra::Tabby::ETrust::Adopted;
            Bond.LastAdvance=1.0;
            Neighborhood.Reset(0,false,10.0,Bond,false);
            Neighborhood.SetEmptyPizzaBox(true,PizzaBox.PlacedPos);
        });
        // Give the adopted cat a couple seconds to walk straight to the box and curl up (or load near it).
        Look(.6f,-260.,250.,58.f,-34.f);
        At(5.5f,[this](){
            UE_LOG(LogTemp,Display,TEXT("VECTRA_CAT_PIZZA_STATE inside=%d inBox=%d"),
                int32(Neighborhood.CatInside()),int32(Neighborhood.CatInPizzaBox()));
        });
        Shot(6.0f,TEXT("CatPizzaBox.png"));
        // CoopBot doorway routing test: spawn in living room, assign BenchHelper across divider wall!
        At(6.6f,[this](){
            CoopBot.Toggle(GetWorld(),Surface.Get(),{-240.,60.,0.},GetWorld()->GetTimeSeconds());
            CoopBot.LocalFeet={-275.,40.,0.};
            CoopBot.TargetFeet={-168.,488.,0.};
            CoopBot.Mode=Vectra::EBotWorkflow::BenchHelper;
        });
        Look(6.8f,-245.,-65.,92.f,-8.f);
        At(8.0f,[this](){
            UE_LOG(LogTemp,Display,TEXT("VECTRA_BOT_DOOR_POS x=%.1f y=%.1f"),CoopBot.LocalFeet.X,CoopBot.LocalFeet.Y);
        });
        Shot(8.4f,TEXT("CoopBotDoorway.png"));
        At(9.0f,[](){
            UE_LOG(LogTemp,Display,TEXT("VECTRA_SHOWCASE_SHOTS_PASS"));
            FPlatformMisc::RequestExit(false);
        });
        return;
    }

    if(FParse::Param(FCommandLine::Get(),TEXT("VectraBotShot")))
    {
        // Visual QA shot of the F8 Dev Co-op Friend Bot & AI workflows.
        At(.4f,[this](){
            const FVector Local(-215.,-20.,0.);
            CoopBot.Toggle(GetWorld(),Surface.Get(),Local,GetWorld()->GetTimeSeconds());
            CoopBot.Mode=Vectra::EBotWorkflow::Wander;
            CoopBot.NextWanderAt=99999.;
            CoopBot.LocalFeet={-160.,-65.,0.};
            CoopBot.TargetFeet={-160.,-65.,0.};
            CoopBot.TriggerWave(GetWorld()->GetTimeSeconds(),false);
        });
        Look(.5f,-305.,-12.,-24.f,-8.f);
        At(.8f,[this](){
            CoopBot.Emote=1;
            CoopBot.EmoteUntil=GetWorld()->GetTimeSeconds()+4.0;
            Vectra::FBotContext Ctx;
            Ctx.FriendName=Vectra::FCoopBot::CastName(CoopBot.StyleId);
            Ctx.StyleId=CoopBot.StyleId;
            Ctx.Cash=Mode->Simulation.Cash();
            Ctx.BestFPS=63.4f;
            Ctx.BestEfficiency=0.62f;
            Ctx.QuietestDBA=31.8f;
            Ctx.BonusEarnedUSD=25;
            CoopBot.Dialogue.Submit(TEXT("How are our cash and GPU records?"),Ctx,GetWorld()->GetTimeSeconds());
            CoopBot.Dialogue.bChatOpen=true;
        });
        Shot(1.3f,TEXT("CoopBotWave.png"));
        At(1.6f,[this](){
            CoopBot.CycleMode(GetWorld()->GetTimeSeconds());
            CoopBot.Mode=Vectra::EBotWorkflow::Wander;
            CoopBot.NextWanderAt=99999.;
            CoopBot.CycleLook(GetWorld(),Surface.Get(),GetWorld()->GetTimeSeconds());
            CoopBot.LocalFeet={-165.,-62.,0.};
            CoopBot.TargetFeet={-165.,-62.,0.};
            CoopBot.Emote=2;
            CoopBot.EmoteUntil=GetWorld()->GetTimeSeconds()+4.0;
            Vectra::FBotContext Ctx;
            Ctx.FriendName=Vectra::FCoopBot::CastName(CoopBot.StyleId);
            Ctx.StyleId=CoopBot.StyleId;
            CoopBot.Dialogue.bChatOpen=false;
            CoopBot.Dialogue.Submit(TEXT("Plug in NVIGI?"),Ctx,GetWorld()->GetTimeSeconds());
        });
        Shot(2.2f,TEXT("CoopBotCelebrate.png"));
        At(2.7f,[](){
            UE_LOG(LogTemp,Display,TEXT("VECTRA_BOT_SHOTS_PASS"));
            FPlatformMisc::RequestExit(false);
        });
        return;
    }

    if(FParse::Param(FCommandLine::Get(),TEXT("VectraMoveIn")))
    {
        // Real fresh New Game state: MoveInBits=0, Rail.Owned=0.
        At(.2f,[this](){
            MoveInBits=0;
            InstrumentSetup.Owned=0;
            Home.SetMoveIn(0);
            MoveInProps.Sync(0);
            if(Walker) Walker->MoveInBits=0;
            UpdateInstruments();
        });
        // 1. Empty apartment & moving boxes facing the player from living room center.
        Look(.6f,-210.,-25.,174.f,-12.f);
        Shot(1.2f,TEXT("MoveInEmpty.png"));
        // 2. App-based Smartphone OS Home Screen (2x3 app grid) in upgraded sculpted right hand!
        At(1.8f,[this](){ LookSpeed=1.f; bPhoneOpen=true; PhoneTab=0; PhoneHomeCursor=2; });
        Look(1.9f,-295.,-32.,0.f,-9.f);
        Shot(2.8f,TEXT("MoveInPhoneHome.png"));
        // 3. Slice (Pizza) app.
        At(3.4f,[this](){ PhoneTab=3; PhonePizzaRow=1; });
        Shot(4.2f,TEXT("MoveInPhonePizza.png"));
        // 4. Paid Balcony Shop app ($120 Telescope, $95 Weather Station).
        At(4.8f,[this](){ PhoneTab=5; PhoneShopRow=0; });
        Shot(5.6f,TEXT("MoveInPhoneShop.png"));
        // 5. Goals & Studio Rank app + GPU Personal Records page.
        At(6.2f,[this](){ PhoneTab=6; PhoneGoalsPage=0; });
        Shot(7.0f,TEXT("MoveInPhoneGoals.png"));
        At(7.2f,[this](){
            PhoneGoalsPage=1;
            PersonalRecords.TryUpdate(1,63.4f,0.62f,31.8f,185);
            BonusEarnedUSD=25;
        });
        Shot(7.55f,TEXT("MoveInPhoneRecords.png"));
        // 6. Sculpted circular thin-crust Pepperoni pizza hero close-up!
        At(7.6f,[this](){
            bPhoneOpen=false;
            PizzaKind=1;
            PizzaSlices=6;
            PizzaState=4;
            PizzaBox.PlacedPos={-268.,-30.,.2};
            PizzaBox.PlacedYaw=165.f;
            PizzaBox.LidOpen=102.f;
            PizzaBox.Update(Walker->FindComponentByClass<UCameraComponent>(),PizzaState,PizzaKind,PizzaSlices,1.f,true);
        });
        Look(8.0f,-254.,-30.,180.f,-84.f);
        Shot(8.8f,TEXT("MoveInPizzaBox.png"));
        // 7. Balcony ashtray, cigarette pack & lighter close-up.
        Look(9.2f,282.,406.,0.f,-72.f);
        Shot(9.9f,TEXT("MoveInAshtray.png"));
        // 8. Settings preferences screen (anti-aliased Mouse / Speaker / Camera icons).
        At(10.2f,[this](){ bSettings=true; bSettingsAudio=bSettingsKeys=bSettingsGraphics=false; });
        Shot(10.8f,TEXT("MoveInSettings.png"));
        At(11.3f,[](){
            UE_LOG(LogTemp,Display,TEXT("VECTRA_MOVEIN_SHOTS_PASS"));
            FPlatformMisc::RequestExit(false);
        });
        return;
    }

    if(FParse::Param(FCommandLine::Get(),TEXT("VectraDrop")))
    {
        const int32 Initial=DeliveryVisits;
        const auto Bill=MakeShared<int32>(0);
        Check(.65f,TEXT("separate orders on one visit"),[this,&Sim,Bill](){
            // Two empty slots per shelf. Neither paying nor reloading a
            // delivery may put the extra apple and juice into the fridge.
            Neighborhood.Reset(0x2e);
            for(int I=0;I<EquipmentCount;++I)
            {
                if(!Sim.PurchaseEquipment(I,Sim.Revision())) return false;
                WaitingEquipment.Order(I,Sim.ElapsedSeconds());
            }
            for(int I=0;I<PartCount;++I)
                if(!Sim.ChangeCart(I,Sim.Required(I),Sim.Revision())) return false;
            if(!Sim.Checkout(Sim.Revision()) || !Sim.ChangeGrocery(GoodCatFood,1,Sim.Revision()) ||
                !Sim.ChangeGrocery(GoodRamen,1,Sim.Revision()) || !Sim.BuyGroceries(Sim.Revision())) return false;
            *Bill=Sim.Cash();
            SyncWorkshop();
            return *Bill==435-Goods[GoodCatFood].Price-Goods[GoodRamen].Price && !ArrivedEquipment &&
                !Sim.GroceriesAtDoor() && Sim.Kit()==EKit::Ordered;
        });
        Look(.89f,-291.,-45.,-60.f,-38.f);
        At(1.18f,[this,&Sim](){Sim.Advance(16.); SyncWorkshop(); SyncWorkshop();});
        const auto SameDrop=[this,&Sim,Initial,Bill](){
            return Neighborhood.SnacksUsed()==0x2e && DeliveryVisits==Initial+1 && Sim.Cash()==*Bill && Sim.GroceriesAtDoor() &&
                Sim.Kit()==EKit::Delivered && ArrivedEquipment==255 && !WaitingEquipment.Held &&
                GearBox && !GearBox->IsHidden() && PrinterBox && !PrinterBox->IsHidden() &&
                Parcel && !Parcel->IsHidden() && Home.BagVisible();
        };
        Check(1.68f,TEXT("one visit for parts, groceries and equipment"),SameDrop);
        Shot(1.89f,TEXT("CombinedDrop.png"));
        Check(2.19f,TEXT("save four unopened packages"),[this](){
            FCompanySave Disk;
            if(LoadCompany(1,Disk)!=ESaveStatus::Empty) return false;
            SlotStatus[1]=ESaveStatus::Empty;
            Slots[1]=FCompanySave{};
            ActiveSlot=1;
            const bool Written=SaveProgress(true);
            ActiveSlot=INDEX_NONE;
            return Written && LoadCompany(1,Disk)==ESaveStatus::Valid && Disk.Work.Delivery.Mask==255;
        });
        for(int I=0;I<2;++I)
        {
            At(2.66f+I*1.25f,[this](){
                OpenTitle();
                if(bTitle && SelectedSlot==1) StartSlot(false);
                ActiveSlot=INDEX_NONE;
            });
            Check(3.35f+I*1.25f,TEXT("reload with no duplicate visit"),SameDrop);
        }
        // Closing the door must prevent an E press aimed at a box from
        // collecting it through the panel. E can only reopen the door.
        Look(4.89f,-220.,-110.,-90.f,-4.f);
        Key(5.50f,EKeys::E);
        Check(6.07f,TEXT("front door manually shut"),[this](){
            return Block48.Manual && !Block48.Open && Block48.Yaw<.01;
        });
        Look(6.16f,-295.,-65.,-59.f,-46.f);
        Key(6.40f,EKeys::E);
        Check(6.85f,TEXT("closed door shields all three boxes"),[this,&Sim](){
            return Sim.Kit()==EKit::Delivered && !bCartonOpen && !WaitingEquipment.Held &&
                Sim.GroceriesAtDoor() && Block48.Accessible();
        });
        ReadbackDelay+=2.25f;
        // Target the middle of the three deliveries first. Its carton
        // must be reachable while the two workshop boxes are still stacked.
        Look(4.92f,-295.,-65.,-59.f,-46.f);
        Key(5.25f,EKeys::E);
        Check(5.64f,TEXT("pick middle box independently"),[this,&Sim](){
            return bCartonOpen && !WaitingEquipment.Held && Sim.GroceriesAtDoor();
        });
        Key(5.92f,EKeys::E,3.64f);
        Check(9.88f,TEXT("tray cleared beside workshop boxes"),[this,&Sim](){
            return !bCartonOpen && Sim.Kit()==EKit::Stored && !WaitingEquipment.Held && Sim.GroceriesAtDoor();
        });
        Look(10.09f,-271.,-110.,-90.f,-62.f);
        Key(10.37f,EKeys::E);
        Check(10.78f,TEXT("claim pantry once"),[this,&Sim](){
            return Neighborhood.SnacksUsed()==0x24 && Neighborhood.SnacksLeft(false)==2 && Neighborhood.SnacksLeft(true)==2 &&
                Sim.Stock(GoodRamen)==Goods[GoodRamen].Starter+Goods[GoodRamen].Portions &&
                !Sim.GroceriesOrdered() && !Home.BagVisible() && !WaitingEquipment.Held &&
                !Sim.CollectGroceries(Sim.Revision()) && !Sim.Unpack(Sim.Revision());
        });
        Look(11.05f,-295.,-65.,-43.4f,-40.f);
        Key(11.38f,EKeys::E);
        Check(11.67f,TEXT("take bench from stack"),[this](){return WaitingEquipment.Next()==0;});
        Look(11.86f,-175.,460.,0.f,-28.f);
        Key(12.15f,EKeys::B);
        Key(12.85f,EKeys::Down);
        Check(13.15f,TEXT("save with a floating workbench"),[this](){
            if(!Home.Installing() || !Home.bFloatingBay || !bMoveBay || RugPreview.X>=0.) return false;
            ActiveSlot=1;
            const bool Written=SaveProgress(true);
            ActiveSlot=INDEX_NONE;
            FCompanySave Disk;
            return Written && LoadCompany(1,Disk)==ESaveStatus::Valid &&
                Disk.Work.SnacksUsed==0x24 && Disk.Work.Delivery.Held==WaitingEquipment.Held && !Disk.Work.Bay;
        });
        Key(13.43f,EKeys::Escape);
        Check(13.89f,TEXT("reload cancelled placement with paid bench in hand"),[this,&Sim,Initial,Bill](){
            OpenTitle();
            if(SelectedSlot!=1) return false;
            StartSlot(false);
            const bool Restored=!bTitle && ActiveSlot==1 && !bSaveFailed;
            ActiveSlot=INDEX_NONE;
            return Restored && !Home.Decorating() && !Home.CustomBay() && !Walker->bHasBench &&
                WaitingEquipment.Next()==EquipBench && WaitingEquipment.Count()==8 &&
                Neighborhood.SnacksUsed()==0x24 && Sim.Stock(GoodRamen)==Goods[GoodRamen].Starter+Goods[GoodRamen].Portions &&
                Sim.Cash()==*Bill && DeliveryVisits==Initial+1;
        });
        Look(14.52f,-175.,460.,0.f,-28.f);
        Key(14.94f,EKeys::B);
        Key(15.68f,EKeys::Down);
        Key(16.01f,EKeys::Down);
        Key(16.36f,EKeys::Down);
        Key(16.72f,EKeys::E);
        Key(17.1f,EKeys::Enter);
        Check(17.47f,TEXT("install a turned bench directly from its carton"),[this](){
            return !Home.Decorating() && Home.CustomBay() && Home.BayPose().Z==15. &&
                Home.BayPose().X<0 && Walker->bHasBench && WaitingEquipment.Next()==1;
        });
        ReadbackDelay+=5.35f;
        for(int32 I=1;I<7;++I) Key(12.15f+.4f*I,EKeys::E);
        Check(14.87f,TEXT("only printer remains"),[this](){
            return !WaitingEquipment.Held && WaitingEquipment.Mask==(1<<EquipPrinter) &&
                GearBox->IsHidden() && !PrinterBox->IsHidden();
        });
        Look(15.04f,-295.,-65.,-43.4f,-37.f);
        // Check clearance before the press. The last item leaving the mat
        // triggers the automatic close, so check the held carton afterwards.
        Check(15.31f,TEXT("door clear for printer pickup"),[this](){
            return Block48.Accessible() && !WaitingEquipment.Held;
        });
        Key(15.34f,EKeys::E);
        Check(15.56f,TEXT("collect printer immediately after approaching"),[this](){
            return WaitingEquipment.Next()==EquipPrinter && PrinterBox && !PrinterBox->IsHidden();
        });
        Look(15.64f,-165.,-32.,5.55f,-16.f);
        Key(15.97f,EKeys::E);
        Check(16.36f,TEXT("printer installed after kit first"),[this,&Sim,Initial,Bill](){
            return DeliveryVisits==Initial+1 && Sim.Kit()==EKit::Stored && !WaitingEquipment.Mask &&
                !WaitingEquipment.Collect(Sim.ElapsedSeconds(),true) && !WaitingEquipment.Collect(Sim.ElapsedSeconds(),false) &&
                Sim.Cash()==*Bill && Shipping.Printer.IsValid() && !Shipping.Printer->IsHidden() &&
                Sim.Stock(GoodCatFood)==Goods[GoodCatFood].Starter+Goods[GoodCatFood].Portions;
        });
        Check(16.70f,TEXT("only a new shipment alerts again"),[this,&Sim,Initial,Bill](){
            if(!Sim.ChangeGrocery(GoodCatFood,1,Sim.Revision()) || !Sim.BuyGroceries(Sim.Revision())) return false;
            SyncWorkshop();
            Sim.Advance(16.);
            SyncWorkshop();
            SyncWorkshop();
            return Neighborhood.SnacksUsed()==0x24 && DeliveryVisits==Initial+2 && Sim.GroceriesAtDoor() && Sim.Cash()==*Bill-Goods[GoodCatFood].Price;
        });
        At(17.06f,[this,&Sim](){
            PizzaState=1;
            PizzaSlices=6;
            PizzaDue=Sim.ElapsedSeconds();
            PizzaBox.PlacedPos={-20.,62.,75.2};
            PizzaBox.BindSurface(FTransform::Identity,FTransform::Identity);
        });
        Check(17.55f,TEXT("repeat pizza arrives at the door"),[this](){
            if(PizzaState!=2 || !PizzaBox.PlacedPos.Equals({-192.,-164.,.2},.01)) return false;
            FPizzaBoxProp Probe40;
            Probe40.PlacedPos={-21.,56.,75.2};
            Probe40.PlacedYaw=180.f;
            const FTransform Turn40(FRotator(0.,37.,0.),FVector(-212.,421.,0.));
            Probe40.BindSurface(FTransform::Identity,FTransform::Identity);
            float Angle40=0.f;
            Probe40.PlacedPos=Probe40.LocationOn(Turn40,FTransform::Identity,Angle40);
            Probe40.PlacedYaw=Angle40;
            Probe40.BindSurface(Turn40,FTransform::Identity);
            return FMath::Abs(Angle40+143.f)<.001f && Probe40.LocationOn(FTransform::Identity,Turn40,Angle40)
                .Equals({-21.,56.,75.2},.001);
        });
        Look(17.75f,-245.,-78.,-58.35f,-58.f);
        Key(18.05f,EKeys::E);
        Check(18.42f,TEXT("pick up hot pizza"),[this](){return View==EView::Walk && PizzaState==3;});
        Look(18.65f,-238.,323.,0.f,-42.f);
        Key(18.98f,EKeys::E);
        Check(19.55f,TEXT("open box in second room with raised lid"),[this](){
            return PizzaState==4 && PizzaBox.PlacedPos.Equals({-156.,323.,.2},2.) && PizzaBox.LidOpen>99.f;
        });
        Look(19.78f,-238.,323.,0.f,-63.f);
        Key(20.05f,EKeys::E);
        Check(20.40f,TEXT("eat from the open box"),[this](){return PizzaState==4 && PizzaSlices==5;});
        // Use the actual placement handler, including its occupied-desk path.
        At(20.66f,[this](){PizzaState=3; bRecordPrompt46=true;});
        Look(20.81f,-101.,55.,0.f,-41.f);
        Key(21.14f,EKeys::E);
        Check(21.46f,TEXT("printer blocks desk pizza"),[this](){
            if(PizzaState!=3 || PizzaSlices!=5 || !WalkPrompt46.IsEmpty()) return false;
            auto ClearDesk46=Home.Seats;
            ClearDesk46.PrinterX=-18.;
            ClearDesk46.PrinterY=-42.;
            if(Home.LiveRoomIssue(ClearDesk46,Home.Layout(),Home.BayPose(),true,nullptr)) return false;
            Home.Seats=ClearDesk46;
            Walker->Seats=Home.Seats;
            SyncWorkshop();
            return true;
        });
        Check(21.75f,TEXT("cleared desktop offers pizza placement"),[this](){
            return WalkPrompt46==TEXT("Set pizza box on desk");
        });
        Key(21.92f,EKeys::E);
        Check(22.43f,TEXT("placed box belongs to the desktop"),[this](){
            return PizzaState==4 && PizzaBox.Support==FPizzaBoxProp::ESupport::Desk && PizzaSlices==5 &&
                PizzaBox.PrinterConflict46(-20.,53.) && !PizzaBox.PrinterConflict46(Home.Seats.PrinterX,Home.Seats.PrinterY);
        });
        ReadbackDelay+=1.88f;
        Look(20.81f,-152.,-3.,23.88f,-31.5f);
        Check(21.20f,TEXT("slices own the desk prompt"),[this](){
            UE_LOG(LogTemp,Display,TEXT("TARGET46 pizza %s"),*WalkPrompt46);
            return WalkPrompt46.Contains(TEXT("slice")) && PizzaSlices==5 && View==EView::Walk;
        });
        Shot(21.28f,TEXT("DeskPizza46.png"));
        Key(21.52f,EKeys::E);
        Check(21.86f,TEXT("desktop slice only"),[this](){return View==EView::Walk && PizzaSlices==4;});
        Look(22.02f,-165.,-32.,5.55f,-16.f);
        Check(22.43f,TEXT("PC owns its own prompt"),[this](){
            UE_LOG(LogTemp,Display,TEXT("TARGET46 monitor %s"),*WalkPrompt46);
            return WalkPrompt46==TEXT("Use computer") && PizzaSlices==4;
        });
        Shot(22.54f,TEXT("DeskPC46.png"));
        Key(22.85f,EKeys::E);
        Check(23.96f,TEXT("open PC without taking a slice"),[this](){
            bRecordPrompt46=false;
            return View==EView::Desk && PizzaSlices==4;
        });
        At(24.25f,[Passed](){
            if(*Passed){UE_LOG(LogTemp,Display,TEXT("VECTRA_DROP_PASS")); UE_LOG(LogTemp,Display,TEXT("VECTRA_STARTER_PASS"));}
            FPlatformMisc::RequestExit(false);
        });
        return;
    }
    Check(.70f,TEXT("fresh Eli request"),[this,&Sim](){
        const auto& Card=Sim.GetOrder().Lab.Board();
        return View==EView::Walk && !Home.FirstSaleVisible() && !ReadMail && Sim.JobCount()==5 && Sim.Tier()==0 &&
            Card.MemoryGB==4 && Card.PackageGB==2 && Card.PowerWatts==60 && Sim.RequiredScore()==8000 &&
            Sim.Cash()==750 && Sim.Kit()==EKit::Empty && !Sim.CartTotal() && Sim.PartsCost()==105 &&
            Sim.Required(2)==2 && Sim.Pieces()==6 && !Sim.PairUnlocked();
    });
    Shot(1.04f,TEXT("StarterHUD.png"));
    if(Rooms)
    {
        Look(1.96f,-252.,20.,-76.f,22.f);
        Key(2.27f,EKeys::B);
        Key(2.79f,EKeys::X);
        Check(3.17f,TEXT("no exchange before bench delivery"),[this](){
            return Home.Decorating() && !Home.bHasBench && !Home.PlacementIssue().IsEmpty() &&
                !Home.Seating().CustomDesk && !Home.BayChanged();
        });
        Key(3.39f,EKeys::Escape);
        ReadbackDelay+=2.23f;
    }
    Look(1.88f,-165,-32,5.55f,-16.2f);
    Key(2.17f,EKeys::E);
    Check(2.96f,TEXT("unread desktop invitation"),[this](){return View==EView::Desk && bDesktop && !ReadMail;});
    Key(3.10f,EKeys::P);
    Check(3.43f,TEXT("desktop path opens without reading the job"),[this,&Sim](){
        return bMarketTab && VisualStudy==4 && !ReadMail && Sim.Cash()==750 && Sim.JobIndex()==0;
    });
    Key(3.57f,EKeys::Home);
    ReadbackDelay+=1.10f;
    // Visit Market before opening the request. Research previews must never
    // clear the invitation, spend cash, grant credit or unlock the 8 GB job.
    Key(3.06f,EKeys::Four);
    Key(3.50f,EKeys::R);
    Check(3.82f,TEXT("first study preview"),[this](){return bMarketTab && VisualStudy==1;});
    Shot(3.88f,TEXT("ResearchAfter.png"));
    Key(4.00f,EKeys::SpaceBar);
    Check(4.34f,TEXT("baseline study"),[this](){return bMarketTab && VisualStudy==-1;});
    Shot(4.47f,TEXT("ResearchBefore.png"));
    Key(4.64f,EKeys::Two);
    Check(4.92f,TEXT("second study locked"),[this](){return bMarketTab && VisualStudy==-1;});
    Key(5.10f,EKeys::P);
    Check(5.42f,TEXT("view the company path without unlocking work"),[this,&Sim](){
        return VisualStudy==-4 && Sim.JobIndex()==0 && !Sim.PairUnlocked() && !ReadMail;
    });
    Shot(5.50f,TEXT("CompanyPath.png"));
    Key(5.68f,EKeys::P);
    Check(5.96f,TEXT("return to baseline study"),[this](){return VisualStudy==-1;});
    ReadbackDelay+=1.12f;
    Key(5.16f,EKeys::R);
    Key(5.48f,EKeys::Home);
    Check(5.83f,TEXT("desktop preserved after preview"),[this,&Sim](){
        return bDesktop && !VisualStudy && !ReadMail && Sim.Cash()==750 && !Sim.CartTotal() && Sim.Tier()==0;
    });
    // Orders must take an unfunded founder to the equipment catalog without
    // sending a second click through to the purchase controls.
    Key(6.06f,EKeys::Three);
    Check(6.45f,TEXT("orders before the first purchase"),[this](){
        return bOrdersTab && !bWorkshopApp && !ReadMail;
    });
    Click(6.60f,1250,665);
    Click(6.85f,1250,665);
    ReadbackDelay+=.94f;
    const auto MatchesPurchase=[this,&Sim](int32 Count){
        const FName Tags[]={TEXT("EquipBench"),TEXT("EquipPC"),TEXT("EquipMat"),TEXT("EquipDriver"),
            TEXT("EquipPaste"),TEXT("EquipIron"),TEXT("EquipHeat")};
        static_assert(UE_ARRAY_COUNT(Tags)==int32(EquipPrinter));
        if ((Sim.Equipment().Mask & ~WaitingEquipment.Mask)!=((1<<Count)-1) || !Shipping.Printer.IsValid() ||
            Shipping.Printer->IsHidden()!=(Count<=EquipPrinter)) return false;
        for (int32 I=0; I<EquipPrinter; ++I)
        {
            const auto TaggedMeshes=Office->GetComponentsByTag(UPrimitiveComponent::StaticClass(),Tags[I]);
            if (TaggedMeshes.IsEmpty()) return false;
            for (const auto* Part : TaggedMeshes)
                if (CastChecked<UPrimitiveComponent>(Part)->bHiddenInGame!=(I>=Count)) return false;
        }
        return true;
    };
    Check(6.37f,TEXT("empty workshop and physical printer absent"),[this,&Sim,MatchesPurchase](){
        return bWorkshopApp && !Sim.Equipment().Count() && !Walker->bHasBench &&
            Sim.GroceryBudget()==226 && MatchesPurchase(0);
    });
    Shot(6.46f,TEXT("StarterWorkshop.png"));
    for(int32 Item=0;Item<EquipmentCount;++Item)
    {
        Click(6.85f+Item*.43f,1400.,263.+Item*56.);
        Check(7.11f+Item*.43f,TEXT("paid goods stay boxed"),[this,MatchesPurchase,Item](){
            return MatchesPurchase(0) && WaitingEquipment.Count()==Item+1;
        });
    }
    Check(10.21f,TEXT("eight purchases in transit"),[this,&Sim,MatchesPurchase](){
        return Sim.Equipment().Complete() && Sim.Cash()==540 && Sim.CompanyValue()==750 &&
            !Walker->bHasBench && MatchesPurchase(0) && WaitingEquipment.Count()==8;
    });
    Click(10.40f,1450,75);
    Check(10.75f,TEXT("return to desktop"),[this](){return bDesktop && !bWorkshopApp;});
    Key(11.08f,EKeys::Escape);
    At(11.60f,[&Sim](){Sim.Advance(16.);});
    Look(11.75f,-295,-65,-43.4f,-40.f);
    Shot(11.99f,TEXT("StarterEquipment.png"));
    Key(12.08f,EKeys::E);
    Check(12.32f,TEXT("carrying the bench carton"),[this](){return WaitingEquipment.Next()==0;});
    Look(12.45f,-175,460,0.f,-28.f);
    if(Rooms)
    {
        Key(12.75f,EKeys::B);
        Check(13.19f,TEXT("preview bench with the carton still owned"),[this](){
            return Home.Installing() && bMoveBay && !Walker->bHasBench && GearBox->IsHidden() &&
                WaitingEquipment.Count()==8 && WaitingEquipment.Next()==0;
        });
        Key(13.35f,EKeys::Down);
        Key(13.69f,EKeys::Escape);
        Check(14.06f,TEXT("cancelling restores the boxed bench"),[this,MatchesPurchase](){
            return !Home.Decorating() && !Walker->bHasBench && !GearBox->IsHidden() &&
                WaitingEquipment.Next()==0 && MatchesPurchase(0);
        });
        Key(14.44f,EKeys::B);
        Shot(15.08f,TEXT("StarterBenchInstall.png"));
        Key(15.2f,EKeys::Enter);
        Check(15.6f,TEXT("accept bench without consuming tools"),[this,MatchesPurchase](){
            return Walker->bHasBench && MatchesPurchase(1) && WaitingEquipment.Next()==1;
        });
        ReadbackDelay+=2.99f;
    }
    for (int32 I=Rooms ? 1 : 0; I<7; ++I)
    {
        if(Rooms)
        {
            const float T=12.75f+.38f*I;
            Key(T,EKeys::B);
            Check(T+.42f,TEXT("preview only the held worktop purchase"),[this,I](){
                return ToolItem==I && Home.InstallingTool()==I && WaitingEquipment.Next()==I &&
                    !WorktopWarning.Len() && ToolOffset.IsZero();
            });
            if(I==2)
            {
                for(int J=0;J<4;++J) Key(T+.60f+.30f*J,EKeys::Down);
                Key(T+1.83f,EKeys::Enter);
                Check(T+2.13f,TEXT("mat cannot overhang the wood"),[this,I](){
                    return Home.InstallingTool()==I && WaitingEquipment.Next()==I && ToolOffset.X==-4. &&
                        !WorktopWarning.IsEmpty() && Home.Seats.ToolX[I]==0.;
                });
                Shot(T+2.22f,TEXT("StarterToolBlocked.png"));
                Key(T+2.54f,EKeys::Escape);
                Check(T+2.91f,TEXT("cancel mat keeps it in hand"),[this,MatchesPurchase](){
                    return !Home.Decorating() && !ToolItem && WaitingEquipment.Next()==2 && MatchesPurchase(2);
                });
                Key(T+3.16f,EKeys::B);
                ReadbackDelay+=3.16f;
            }
            const FKey Step=I==1 ? EKeys::Left : I==3 || I==5 ? EKeys::Down : I==4 ? EKeys::Right : EKeys::Up;
            Key(T+.65f,Step);
            if(I==1) Key(T+.98f,Step);
            if(I==6) Shot(T+1.12f,TEXT("StarterWorktop.png"));
            Key(T+1.33f,EKeys::Enter);
            Check(T+1.67f,TEXT("install exactly once with custom worktop offset"),[this,I,MatchesPurchase](){
                return !Home.Decorating() && !ToolItem && MatchesPurchase(I+1) &&
                    Home.Seats.ToolX[I]==(I==3 || I==5 ? -1. : I==2 || I==6 ? 1. : 0.) &&
                    Home.Seats.ToolY[I]==(I==1 ? -2. : I==4 ? 1. : 0.);
            });
            ReadbackDelay+=1.62f;
            continue;
        }
        Key(12.75f+.38f*I,EKeys::E);
        Check(13.0f+.38f*I,TEXT("unpack each bench item"),[I,MatchesPurchase](){return MatchesPurchase(I+1);});
    }
    Look(15.5f,-295,-65,-43.4f,-37.f);
    Key(15.8f,EKeys::E);
    Look(16.1f,-165,-32,5.55f,-16.f);
    if(Rooms)
    {
        Key(16.4f,EKeys::B);
        Check(16.85f,TEXT("preview printer without opening the box"),[this](){
            return Home.InstallingPrinter() && bMovePrinter && WaitingEquipment.Next()==EquipPrinter &&
                PrinterBox->IsHidden() && Shipping.Printer.IsValid() && !Shipping.Printer->IsHidden();
        });
        for(int32 I=0;I<3;++I) Key(17.f+.31f*I,EKeys::Up);
        Key(17.98f,EKeys::Enter);
        Check(18.39f,TEXT("reject printer through the carton lid"),[this](){
            return Home.InstallingPrinter() && SeatBlock && WaitingEquipment.Next()==EquipPrinter &&
                Home.Seats.PrinterX==-20. && PrinterPreview.X==-5.;
        });
        Shot(18.48f,TEXT("StarterPrinterBlocked.png"));
        Key(18.9f,EKeys::Escape);
        Check(19.3f,TEXT("cancel keeps the printer boxed"),[this,MatchesPurchase](){
            return !Home.Decorating() && !bMovePrinter && WaitingEquipment.Next()==EquipPrinter &&
                !PrinterBox->IsHidden() && MatchesPurchase(7);
        });
        Key(19.56f,EKeys::B);
        for(int32 I=0;I<3;++I) Key(20.16f+.31f*I,EKeys::Right);
        Shot(21.1f,TEXT("StarterPrinterInstall.png"));
        Key(21.41f,EKeys::Enter);
        Check(21.8f,TEXT("one installation at the chosen spot"),[this,MatchesPurchase](){
            return !Home.Decorating() && MatchesPurchase(8) && Home.Seats.PrinterY==68.;
        });
        Look(22.05f,-252.,20.,-76.f,22.f);
        Key(22.38f,EKeys::B);
        Key(23.05f,EKeys::K);
        Check(23.46f,TEXT("arrange installed equipment"),[this](){
            return Home.Decorating() && !Home.Installing() && ToolItem==1 && ToolOffset.Y==-2.;
        });
        Key(23.75f,EKeys::Tab);
        Shot(24.29f,TEXT("StarterToolMove.png"));
        auto PickTool=[this,&At](float Time,double X,double Y){
            At(Time,[this,X,Y](){
                FVector2D Pixel;
                const FVector Point=Office->GetActorLocation()+Home.BayPoint({X,Y,81.});
                if(!PlayerOwner->ProjectWorldLocationToScreen(Point,Pixel)) return;
                int32 W,H;
                PlayerOwner->GetViewportSize(W,H);
                const double Ratio=FMath::Min(W/1600.,H/900.);
                if(Ratio<=0.) return;
                TestPointer=(Pixel-FVector2D(W-1600.*Ratio,H-900.*Ratio)*.5)/Ratio;
                bTestPointer=bTestPress=true;
            });
        };
        PickTool(24.58f,-20.,523.);
        Check(24.89f,TEXT("click away from the mat does not grab it"),[this](){
            return ToolItem==2 && !bFollowTool && ToolOffset.X==1.;
        });
        PickTool(25.08f,2.,460.);
        Check(25.39f,TEXT("grip inside mat"),[this](){return ToolItem==2 && bFollowTool;});
        PickTool(25.62f,3.,460.);
        At(25.85f,[this](){bTestPointer=false;});
        Check(26.f,TEXT("pointer move stages only"),[this](){
            return !ToolItem && Home.Decorating() && Home.Seating().ToolX[2]==2. && Home.Seats.ToolX[2]==1.;
        });
        Key(26.25f,EKeys::Z);
        Check(26.55f,TEXT("undo restores the mat"),[this](){
            return Home.Seating().ToolX[2]==1. && DisplayedWorktop.ToolX[2]==1.;
        });
        Key(26.8f,EKeys::K);
        Key(27.22f,EKeys::LeftShift,.45f);
        Key(27.34f,EKeys::Right);
        Key(27.93f,EKeys::Tab);
        Check(28.17f,TEXT("switching cannot lose a fine adjustment"),[this](){
            return ToolItem==1 && ToolOffset.Y==-1.75 && !WorktopWarning.IsEmpty();
        });
        PickTool(28.36f,-5.,395.);
        PickTool(28.69f,-5.,395.);
        At(28.90f,[this](){bTestPointer=false;});
        Check(29.f,TEXT("stationary drop keeps quarter centimetres"),[this](){
            return !ToolItem && Home.Seating().ToolY[1]==-1.75;
        });
        Key(29.24f,EKeys::Z);
        Key(29.63f,EKeys::K);
        Click(30.10f,711.,130.); // Driver set.
        Key(30.52f,EKeys::L);
        Check(30.83f,TEXT("left-handed driver preview only"),[this](){
            return ToolItem==3 && ToolOffset==FVector2D(-2.,-135.) && WorktopWarning.IsEmpty() &&
                Home.Seats.ToolX[3]==-1. && Home.Seats.ToolY[3]==0.;
        });
        Shot(30.94f,TEXT("StarterLeftTools.png"));
        Key(31.29f,EKeys::Enter);
        Key(31.70f,EKeys::Enter);
        Check(32.12f,TEXT("apply the left-handed setup"),[this,MatchesPurchase](){
            return !Home.Decorating() && MatchesPurchase(8) && Home.Seats.ToolY[3]==-135.;
        });
        Key(32.34f,EKeys::B);
        ReadbackDelay+=9.96f;
        Key(23.05f,EKeys::P);
        auto PickDeskPoint=[this,&At](float Time){
            At(Time,[this](){
                FVector2D Pixel;
                const FVector Point=Office->GetActorLocation()+Home.DeskPose().TransformPosition({-18.,72.,75.});
                if(!PlayerOwner->ProjectWorldLocationToScreen(Point,Pixel)) return;
                int32 W,H;
                PlayerOwner->GetViewportSize(W,H);
                const double Ratio=FMath::Min(W/1600.,H/900.);
                if(Ratio<=0.) return;
                TestPointer=(Pixel-FVector2D(W-1600.*Ratio,H-900.*Ratio)*.5)/Ratio;
                bTestPointer=bTestPress=true;
            });
            At(Time+.15f,[this](){bTestPointer=bTestPress=false;});
        };
        PickDeskPoint(23.92f);
        Check(24.28f,TEXT("mouse move is only a draft"),[this](){
            return Home.Decorating() && !bMovePrinter && Home.Seats.PrinterY==68. &&
                Home.Seating().PrinterX==-18. && Home.Seating().PrinterY==72.;
        });
        Key(24.5f,EKeys::Z);
        Check(24.82f,TEXT("undo printer without returning the purchase"),[this](){
            return Home.Decorating() && Home.Seating().PrinterY==68. && !WaitingEquipment.Mask;
        });
        Key(25.f,EKeys::P);
        PickDeskPoint(25.83f);
        Key(26.21f,EKeys::Enter);
        Check(26.53f,TEXT("apply custom printer offset"),[this](){
            return !Home.Decorating() && Home.Seats.PrinterX==-18. && Home.Seats.PrinterY==72.;
        });
        Look(26.7f,-165,-32,5.55f,-16.f);
        ReadbackDelay+=10.18f;
    }
    else Key(16.4f,EKeys::E);
    Check(16.7f,TEXT("install printer at home"),[this,MatchesPurchase](){
        return !WaitingEquipment.Mask && MatchesPurchase(8);
    });
    Key(17.05f,EKeys::E);
    Check(17.92f,TEXT("reopen desktop"),[this](){return View==EView::Desk && bDesktop;});
    ReadbackDelay+=7.40f;
    ReadbackDelay+=8.02f;
    Click(3.12f,1265,145);
    Check(3.44f,TEXT("open Eli in Mail"),[this](){
        return View==EView::Desk && !bDesktop && !bSupplierTab && !bOrdersTab && !bMarketTab &&
            bMailOpen && InboxRow==0 && ReadMail==1;
    });
    Shot(3.55f,TEXT("StarterMail.png"));
    Key(4.36f,EKeys::Enter);
    Check(4.65f,TEXT("parts list without a purchase"),[this,&Sim](){
        return bSupplierTab && !bHouseholdShop && Sim.CartTotal()==0 && Sim.Cash()==540;
    });
    Key(4.80f,EKeys::A);
    Key(5.14f,EKeys::A);
    Check(5.41f,TEXT("two guided lines before memory"),[&Sim](){
        return Sim.CartCount(0)==1 && Sim.CartCount(1)==1 && !Sim.CartCount(2) && Sim.CartTotal()==55;
    });
    Shot(5.55f,TEXT("StarterStore.png"));
    Click(6.38f,1284,640);
    Key(6.74f,EKeys::A);
    Key(7.09f,EKeys::A);
    Check(7.36f,TEXT("two modules and a complete bill"),[&Sim](){
        return Sim.CartReady() && Sim.CartTotal()==105 && Sim.CartCount(2)==2 && Sim.Cash()==540;
    });
    Click(7.51f,1284,712);
    Check(7.86f,TEXT("Eli checkout reserves the next kit"),[this,&Sim](){
        return bOrdersTab && Sim.Kit()==EKit::Ordered && Sim.Cash()==435 &&
            Sim.PartsReserve()==209 && Sim.GroceryBudget()==226;
    });
    Key(8.03f,EKeys::Escape);
    Key(8.29f,EKeys::Escape);
    At(8.48f,[&Sim](){Sim.Advance(FCompanySimulation::DeliverySeconds);});
    Look(8.62f,-295,-65,-59.f,-46.f);
    Key(8.92f,EKeys::E);
    Check(9.24f,TEXT("open delivered carton"),[this,&Sim](){
        return View==EView::Walk && Sim.Kit()==EKit::Delivered && bCartonOpen && !Sim.UnpackedCount();
    });
    Key(9.45f,EKeys::E,3.64f);
    Check(13.38f,TEXT("five packages contain six components"),[this,&Sim](){
        return Sim.Kit()==EKit::Stored && Sim.UnpackedCount()==6 && Stock && !Stock->IsHidden();
    });
    Look(13.53f,-295,-65,-113.f,-28.f);
    Key(13.83f,EKeys::E);
    Check(14.17f,TEXT("lift organizer"),[this,&Sim](){return Sim.Kit()==EKit::Carried && Carry && !Carry->IsHidden();});
    Look(14.38f,-175,460,0.f,-28.f);
    Key(14.71f,EKeys::E);
    Check(15.02f,TEXT("place organizer while standing"),[this,&Sim](){
        return View==EView::Walk && Sim.Kit()==EKit::AtBench;
    });
    // Move a loaded organizer in the actual B editor. A cancelled move must
    // leave both the original collision and the inventory in place.
    Key(15.20f,EKeys::B);
    Key(15.67f,EKeys::Up);
    Key(16.03f,EKeys::Right);
    const auto BayMoved=[this](bool Moved){
        const FVector Offset=Moved ? FVector(-30,-15,0) : FVector::ZeroVector;
        const FVector Origin=Office->GetActorLocation()+Offset;
        const auto* Cable=Office->FindComponentByTag<UPrimitiveComponent>(TEXT("WorkshopMainsOriginal"));
        // A single procedural cord now runs from the wall outlet to the moved PC.
        const FVector MainsPort=Origin+FVector(38.,391.,74.)+Home.ToolDelta(Home.Seating(),1);
        const auto* Task=Office->FindComponentByTag<USceneComponent>(TEXT("WorkshopTaskLight"));
        const auto* Fill=Office->FindComponentByTag<USceneComponent>(TEXT("WorkshopTaskFill"));
        if (!Cable || Cable->bHiddenInGame || !Cable->Bounds.GetBox().ExpandBy(1.).IsInsideOrOn(MainsPort) ||
            !Task || !Task->GetRelativeLocation().Equals(FVector(4,515,116)+Offset) ||
            !Fill || !Fill->GetRelativeLocation().Equals(FVector(30,462,155)+Offset)) return false;
        int32 Group=0;
        for (const auto* Tag : {TEXT("EquipBench"),TEXT("EquipPC"),TEXT("EquipMat"),TEXT("EquipDriver"),
                                TEXT("EquipPaste"),TEXT("EquipIron"),TEXT("EquipHeat")})
        {
            const auto Pieces=Office->GetComponentsByTag(UPrimitiveComponent::StaticClass(),Tag);
            if (Pieces.IsEmpty()) return false;
            for (auto* Part : Pieces)
                if (!CastChecked<UPrimitiveComponent>(Part)->GetRelativeLocation().Equals(Offset+Home.ToolDelta(Home.Seating(),Group))) return false;
            ++Group;
        }
        const FVector Mat=Home.ToolDelta(Home.Seating(),2);
        return Walker->BenchShift.Equals(Offset) && Home.BayInset()==Moved &&
            LabCenter.Equals(Origin+Mat+FVector(0,460,94)) && BenchKit &&
            BenchKit->GetActorLocation().Equals(Origin+Mat+FVector(8,493,85)) &&
            Pivot && Pivot->GetComponentLocation().Equals(Origin+Mat+FVector(0,460,83.23),.01) &&
            BayLights.Num()==5 && BayLights[0]->GetActorLocation().Equals(Origin+FVector(-20,435,136)) &&
            BayLights[1]->GetActorLocation().Equals(Origin+FVector(-19,496,102)) &&
            BayLights[2]->GetActorLocation().Equals(Origin+FVector(22,467,114)) &&
            BayLights[3]->GetActorLocation().Equals(Origin+FVector(4,460,146)) &&
            BayLights[4]==BenchSparkLight && BayLights[4]->GetActorLocation().Equals(Origin+FVector(2,460,103)) &&
            (!Harness || Harness->GetActorLocation().Equals(Origin));
    };
    Check(16.39f,TEXT("preview loaded bench without committing"),[this,BayMoved](){
        return Home.Decorating() && !Home.bBayInset && BayMoved(true);
    });
    Key(16.56f,EKeys::Escape);
    Check(16.95f,TEXT("cancel loaded bench placement"),[this,BayMoved](){
        return !Home.Decorating() && !Home.bBayInset && BayMoved(false);
    });
    Key(17.20f,EKeys::B);
    Click(17.73f,404.,740.);
    Check(18.06f,TEXT("preview from placement row"),[this,BayMoved](){
        return Home.Decorating() && !Home.bBayInset && BayMoved(true);
    });
    Shot(18.12f,TEXT("StarterPlacement.png"));
    Key(18.24f,EKeys::Enter);
    Check(18.72f,TEXT("loaded workbench follows B edit"),[this,BayMoved,&Sim](){
        return !Home.Decorating() && Home.bBayInset && BayMoved(true) && Sim.Kit()==EKit::AtBench && Sim.Cash()==435;
    });
    // Exercise free placement using the player controls before the saved-angle fixture.
    Key(19.f,EKeys::B);
    Key(19.48f,EKeys::Up);
    At(19.74f,[this](){bTestPointer=true; TestPointer=FVector2D(299,130);});
    Key(19.87f,EKeys::M);
    Key(20.26f,EKeys::Down);
    Key(20.62f,EKeys::Down);
    Key(20.98f,EKeys::E);
    Check(21.27f,TEXT("rotate a loaded preview"),[this](){
        return bMoveBay && bRugMove && Home.bFloatingBay && RugPreview.X<-40. &&
            RugPreview.Z==15. && Home.bBayInset && !Home.bFreeBay;
    });
    Shot(21.4f,TEXT("StarterFreeBench.png"));
    Key(21.6f,EKeys::Enter);
    Check(22.02f,TEXT("stage a rotated bench"),[this](){
        return Home.CustomBay() && !bMoveBay && !Home.bFreeBay && Home.BayPose().Z==15.;
    });
    Key(22.2f,EKeys::Z);
    Check(22.56f,TEXT("undo a rotated bench"),[this,BayMoved](){
        return BayMoved(true) && Home.Decorating() && !Home.CustomBay();
    });
    Key(22.73f,EKeys::Escape);
    At(22.96f,[this](){bTestPointer=false;});
    Check(23.1f,TEXT("leave with original layout"),[this,BayMoved](){
        return !Home.Decorating() && !Home.bFreeBay && BayMoved(true);
    });
    ReadbackDelay+=9.2f;
    Key(15.18f,EKeys::E);
    // Verify real, separate tool bodies and cable sections. No stand-in HUD
    // icon or stale lead from the previous connection can satisfy this check.
    const auto Docks=[this](bool Riser,bool Power)
    {
        if (BenchPickups.Num()!=7 || !PickupLead || !Harness ||
            PickupLead->IsVisible()!=(Riser || Power) ||
            PickupLead->IsMeshSectionVisible(0)!=Riser || PickupLead->IsMeshSectionVisible(1)!=Power ||
            !PickupLead->GetComponentTransform().Equals(Harness->GetActorTransform(),.001)) return false;
        // Parked tool *centres* project to the labelled docks. Tips, plugs
        // and the driver have different offsets from those centres.
#include "BenchDocks.inl"
        const FRotator Lens(-60.,Home.BayYaw(),0.);
        const FVector Camera=LabCenter+Lens.RotateVector(FVector(-87.5,9.722,-1.65));
        const double Focal=800./FMath::Tan(FMath::DegreesToRadians((PreparingBoard()?37.5:44.)*.5));
        for (int32 Id:{1,3,4,5,6})
        {
            const auto* Part=BenchPickups[Id].Get();
            const bool Parked=Id==5 ? Riser : Id==6 ? Power : true;
            if (!Part || Part->IsVisible()!=Parked || Part->GetAttachChildren().IsEmpty()) return false;
            if (!Parked) continue;
            const FVector Local=Id>=5 ? FVector(Id==5 ? -1.64 : 1.64,0.,0.) :
                FVector(Id==1 ? -1.33 : 0.,0.,Id==4 ? 8.85 : Id==3 ? 4.4 : 6.);
            const FVector Centre=Part->GetComponentTransform().TransformPosition(Local);
            const FVector Ray=Lens.UnrotateVector(Centre-Camera);
            const FVector2D Pixel(800.+Ray.Y*Focal/Ray.X,450.-Ray.Z*Focal/Ray.X);
            if(Ray.X<=0. || !Pixel.Equals({ToolDocks[Id].X,ToolDocks[Id].Y},.1) ||
                Centre.Z<LabCenter.Z-13. || Centre.Z>LabCenter.Z-11.4)
            {
                UE_LOG(LogTemp,Error,TEXT("Starter dock %d misplaced at %s, height %.2f"),Id,*Pixel.ToString(),Centre.Z-LabCenter.Z);
                return false;
            }
        }
        return true;
    };
    Check(15.99f,TEXT("bare starter PCB and five parked tools"),[this,&Sim,Docks](){
        return View==EView::Lab && !Sim.Fitted() && Sim.ChipsRequired()==2 && !Sim.HasResult() && Docks(true,true);
    });
    Shot(16.04f,TEXT("StarterMat.png"));
    Key(16.12f,EKeys::F);
    Key(16.45f,EKeys::Two);
    Check(16.75f,TEXT("no quick fit or 8 GB upgrade"),[this,&Sim](){
        return View==EView::Lab && !Sim.Fitted() && !bHoldingPart && !bPartLatched && !bRigConnected;
    });

    // Hold, move and release over a socket. Reject accidental placement on
    // press as well as a release which leaves the package latched to the cursor.
    auto Drop=[this,&At,&Check,&Sim,&Key,KeysOnly](float Time,double X,double Y,int Stage,int Chips){
        if(KeysOnly)
        {
            Key(Time,EKeys::Enter);
            Check(Time+.29f,TEXT("keyboard aligns before fitting"),[this,&Sim,Stage,Chips](){
                return bPartLatched && bBenchKeyPart && (Sim.Fitted()!=Stage || Sim.ChipsFitted()!=Chips);
            });
            Key(Time+.43f,EKeys::Enter);
        }
        else
        {
        At(Time,[this,Stage,Chips](){
            bTestPress=bTestPointer=bTestHeld=true;
            TestPointer=Stage==1 && Chips==0 ? FVector2D(1197,322) : Stage>=3 ? FVector2D(1320,Stage==3 ? 507 : 660) :
                FVector2D(Chips==1 ? 1330 : 1425,322);
        });
        At(Time+.21f,[this,X,Y](){TestPointer=FVector2D(X,Y);});
        Check(Time+.37f,TEXT("part follows the pointer before release"),[this,&Sim,Stage,Chips,X,Y](){
            return View==EView::Lab && bHoldingPart && !bPartLatched && PartPointer.Equals(FVector2D(X,Y),.5) &&
                (Sim.Fitted()!=Stage || Sim.ChipsFitted()!=Chips);
        });
        At(Time+.52f,[this](){bTestHeld=false;});
        }
        Check(Time+.76f,TEXT("seat exactly one part"),[this,&Sim,Stage,Chips](){
            return View==EView::Lab && !bHoldingPart && !bPartLatched && !bDropPart && !bRigConnected &&
                Sim.Fitted()==Stage && Sim.ChipsFitted()==Chips && Turn==0.f && Tilt==0.f;
        });
    };
    auto Stroke=[this,&At,&Key,KeysOnly](float Time,FVector Contact,float Duration,int32 Kind=2){
        const bool Stencil=Kind==0;
        if(KeysOnly)
        {
            Key(Time,EKeys::Enter,Stencil ? .80f : Duration);
            return;
        }
        At(Time,[this,Kind](){
            bTestPress=bTestPointer=bTestHeld=true;
            TestPointer=Kind==0 ? FVector2D(448,438) : Kind==1 ? FVector2D(92,229) :
                Kind==3 ? FVector2D(54,446) : Kind==5 ? FVector2D(107,661) :
                Kind==6 ? FVector2D(185,184) : FVector2D(366,156);
        });
        At(Time+.18f,[this,Contact,Stencil](){
            const auto V=ViewCamera->GetActorQuat().UnrotateVector(BenchPose().TransformPosition(Contact)-ViewCamera->GetActorLocation());
            const double Focal=800./FMath::Tan(FMath::DegreesToRadians(double(ViewCamera->GetCameraComponent()->FieldOfView)*.5));
            TestPointer=FVector2D(800.+V.Y*Focal/V.X+(Stencil ? 140. : 0.),450.-V.Z*Focal/V.X);
        });
        At(Time+Duration,[this](){ bTestHeld=false; });
        At(Time+Duration+.14f,[this](){ bTestPointer=false; });
    };
    if(KeysOnly)
    {
        Key(16.89f,EKeys::Enter,.24f);
        Check(17.34f,TEXT("an incomplete stencil cancels"),[this](){return NeedsStencil() && !bToolHeld && ToolCharge==0.f;});
        ReadbackDelay+=.68f;
    }
    Stroke(16.89f,{0.,0.,-1.67},1.14f,0);
    ReadbackDelay+=.84f;
    if(KeysOnly) ReadbackDelay+=.48f;
    Check(17.54f,TEXT("solder stencil applied"),[this](){return !NeedsStencil() && !bToolHeld;});
    ReadbackDelay+=.91f;
    if(KeysOnly)
    {
        Key(16.94f,EKeys::Enter);
        Key(17.32f,EKeys::BackSpace);
        Check(17.64f,TEXT("cancel keyboard alignment"),[this,&Sim](){return !bPartLatched && !Sim.Fitted();});
        ReadbackDelay+=1.f;
    }
    Drop(16.94f,580,440,1,0);
    Drop(17.85f,561,355,1,1);
    Shot(18.74f,TEXT("StarterBench.png"));
    Drop(19.55f,617,355,2,2);
    Stroke(20.49f,{0.,0.,-1.37},1.68f,1);
    ReadbackDelay+=1.52f;
    Check(20.87f,TEXT("reflow before thermal material"),[this,&Sim](){
        return ReflowDesign==0 && !Prep[0] && Sim.Fitted()==2 && PreparingBoard();
    });
    Key(21.05f,EKeys::H);
    Check(21.37f,TEXT("open field guide during reflow"),[this](){return bBenchGuide && ReflowDesign==0;});
    Shot(21.54f,TEXT("StarterGuide.png"));
    Click(22.42f,997,824);
    Check(22.77f,TEXT("close guide without interrupting reflow"),[this](){
        return !bBenchGuide && ReflowDesign==0 && !Prep[0];
    });
    Shot(22.95f,TEXT("StarterReflow.png"));
    Check(24.02f,TEXT("reflow finished and heat gun parked"),[this,Docks](){
        return ReflowDesign==INDEX_NONE && Prep[0]==1 && Docks(true,true) &&
            BenchPickups[2] && BenchPickups[2]->IsVisible() && BenchToolMeshes::Sections(2)>0 && BenchPickups[2]->GetAttachChildren().Num()==BenchToolMeshes::Sections(2);
    });
    // This fixture starts with clean contacts and the cooler film already off.
    // The pad-first route must still start with a bare die. A pre-painted die
    // correctly skips the separate paste step when the final pad lands.
    At(24.04f,[this](){
        ClearPasteCanvas(0);
        RecomputePasteStats(0);
    });
    Shot(24.06f,TEXT("StarterPads.png"));
    // Pointer starts on the far socket. Keys target the first free socket.
    const int FirstPad=KeysOnly ? 0 : 1;
    Stroke(24.18f,MemoryPad(FirstPad)+FVector(0.,0.,-1.37),.40f);
    Check(24.74f,TEXT("one pad only"),[this,FirstPad](){
        return Prep[0]==1 && PlacedPads[0].Count()==1 && PlacedPads[0].Has(FirstPad) &&
            !AssemblyDefects[0].bThermalPasteApplied && AssemblyDefects[0].ThermalPasteCoverage==0.f;
    });
    Check(24.78f,TEXT("reopen Eli with one committed pad"),[this,&Sim,FirstPad](){
        constexpr int32 PadSlot=1;
        FCompanySave Disk;
        if (LoadCompany(PadSlot,Disk)!=ESaveStatus::Empty || Sim.Cash()!=435 ||
            !Sim.Equipment().Complete() || Sim.Fitted()!=2 || Sim.ChipsFitted()!=2) return false;
        const auto Before=Sim.Snapshot();
        SlotStatus[PadSlot]=ESaveStatus::Empty;
        Slots[PadSlot]=FCompanySave{};
        ActiveSlot=PadSlot;
        const bool Written=SaveProgress(true);
        ActiveSlot=INDEX_NONE;
        if (!Written || LoadCompany(PadSlot,Disk)!=ESaveStatus::Valid || Disk.State!=Before ||
            Disk.Work.Bay!=1 || Disk.Work.Pads[0].Order!=uint32(FirstPad+1) || Disk.Work.Pads[1].Order || Disk.Work.Pads[2].Order ||
            Disk.Work.Riser || Disk.bRigConnected || Disk.Fasteners!=(1u<<9)) return false;
        // Clear the live bench first so an omitted restore cannot pass by
        // keeping the original HUD's cached socket order.
        OpenTitle();
        if (!bTitle || SelectedSlot!=PadSlot || Prep[0] || PlacedPads[0].Order) return false;
        StartSlot(false);
        const bool Restored=!bTitle && ActiveSlot==PadSlot && View==EView::Walk &&
            !bSaveFailed && Home.bBayInset && Walker->BenchShift.Equals(FVector(-30,-15,0)) && Sim.Snapshot()==Before && Prep[0]==1 && PlacedPads[0].Order==uint32(FirstPad+1) &&
            bStenciled[0] && !bToolHeld && !bRigConnected && !bRiserSeated;
        ActiveSlot=INDEX_NONE;
        return Restored;
    });
    if (Rooms)
    {
        // Test the 5 cm difference in length using the pawn's actual sweep,
        // at an offset where the desk clears but the workbench must stop us.
        auto Clearances=[this](){
            const auto Sweep=[this](double Y){
                return WorkshopMovement::Sweep(-164.,Y,158.,true,false,false,Walker->ChairState,
                    Walker->bHasBench,Walker->BenchShift.X,Walker->BenchShift.Y,Walker->DeskX,Walker->BenchYaw,&Walker->Seats);
            };
            return Sweep(120.)<=-67.9 && Sweep(580.)>-8.;
        };
        Look(24.97f,-252.,20.,-76.f,22.f);
        Key(25.2f,EKeys::B);
        Click(25.78f,404.,740.);
        Key(26.07f,EKeys::X);
        Check(26.42f,TEXT("preview both stations without committing either"),[this](){
            return Home.Decorating() && Home.BayPose().Equals(FVector::ZeroVector) &&
                Home.DeskPose().GetLocation().Y==460. && Home.bBayInset && !Home.Seats.CustomDesk;
        });
        Shot(26.52f,TEXT("StarterRoomSwap.png"));
        Key(26.79f,EKeys::Z);
        Check(27.11f,TEXT("one undo reverses both moves"),[this](){
            return Home.Decorating() && Home.BayPose()==FVector(0.,460.,0.) && !Home.Seating().CustomDesk;
        });
        Key(27.28f,EKeys::X);
        Key(27.66f,EKeys::Escape);
        Check(28.03f,TEXT("cancel keeps the loaded inset bench"),[this,FirstPad](){
            return !Home.Decorating() && !Home.Seats.CustomDesk && Home.BayPose()==FVector(-30.,445.,0.) &&
                PlacedPads[0].Order==uint32(FirstPad+1);
        });
        Key(28.16f,EKeys::B);
        Click(28.72f,404.,740.);
        Click(29.14f,1302.,70.);
        Key(29.58f,EKeys::Enter);
        Check(30.05f,TEXT("save both moved stations and pawn clearance"),[this,&Sim,FirstPad,Clearances](){
            if(Home.Decorating() || Home.BayPose()!=FVector::ZeroVector || !Home.Seats.CustomDesk ||
                Home.Seats.DeskY!=460. || !Clearances()) return false;
            const auto Before=Sim.Snapshot();
            ActiveSlot=1;
            const bool Written=SaveProgress(true);
            ActiveSlot=INDEX_NONE;
            if(!Written) return false;
            OpenTitle();
            if(SelectedSlot!=1 || Home.CustomBay()) return false;
            StartSlot(false);
            const bool OK=!bTitle && ActiveSlot==1 && !bSaveFailed && Sim.Snapshot()==Before;
            ActiveSlot=INDEX_NONE;
            return OK && Home.BayPose()==FVector::ZeroVector && Home.Seats.DeskY==460. && Clearances() &&
                LabCenter.Equals(Office->GetActorLocation()+FVector(1.,0.,94.)) &&
                Prep[0]==1 && PlacedPads[0].Order==uint32(FirstPad+1);
        });
        // The inverse exchange must be one edit too. A single-station
        // transfer into the occupied desk must stay blocked until cancelled.
        Look(30.27f,-252.,20.,-76.f,22.f);
        Key(30.51f,EKeys::B);
        Key(31.01f,EKeys::X);
        Check(31.48f,TEXT("reverse exchange restores both original stations"),[this](){
            return Home.Decorating() && Home.BayPose()==FVector(0.,460.,0.) &&
                !Home.Seating().CustomDesk && !Home.CustomBay();
        });
        Key(31.69f,EKeys::Z);
        Click(32.14f,271.,740.);
        At(32.54f,[this](){bTestPointer=true; TestPointer={187.,86.};});
        Key(32.76f,EKeys::Tab);
        Key(33.13f,EKeys::Enter);
        Check(33.58f,TEXT("reject bench on occupied bedroom desk"),[this](){
            return bMoveBay && bRugNorth && SeatBlock && Home.bFloatingBay && Home.Seats.DeskY==460.;
        });
        Key(33.79f,EKeys::Escape);
        Key(34.19f,EKeys::Escape);
        At(34.51f,[this](){bTestPointer=false;});
        Check(34.76f,TEXT("cancel single station move"),[this,Clearances](){
            return !Home.Decorating() && Home.Seats.DeskY==460. && Home.BayPose()==FVector::ZeroVector && Clearances();
        });
        ReadbackDelay+=4.58f;
        Look(30.43f,-165.,428.,5.55f,-16.f);
        Shot(30.90f,TEXT("StarterBedroomPC.png"));
        Key(31.1f,EKeys::E);
        Check(32.18f,TEXT("use the PC in the bedroom"),[this](){
            return View==EView::Desk && bDesktop && ViewCamera->GetActorLocation().Y>Office->GetActorLocation().Y+380.;
        });
        Key(32.35f,EKeys::Escape);
        Look(33.08f,-175.,0.,0.f,-28.f);
        Shot(33.59f,TEXT("StarterFrontBench.png"));
        // Exercise tilted and exchanged workstations together. Use the same
        // placement model as the pointer, with blocked and unplugged previews.
        Look(34.24f,-285.,20.,0.f,0.f);
        Check(34.58f,TEXT("both power cords refit and a turned bench clears its chair"),[this,FirstPad](){
            const FVector Eye=Walker->EyeLocation()-Office->GetActorLocation();
            if(!Home.BeginDecor()) return false;
            Home.SetBayOccupant(Eye);
            auto Desk=Home.Seats;
            Desk.DeskX=-62.; Desk.DeskY=459.; Desk.DeskYaw=37.;
            Home.ShowSeats(Desk);
            Home.PlaceSeat(Desk);
            const FVector Pose(-62.,0.,37.);
            Home.bFloatingBay=true;
            Home.FloatingBay=FVector(-340.,0.,0.);
            SyncWorkshop();
            const auto* Cord=Office->FindComponentByTag<UProceduralMeshComponent>(TEXT("WorkshopMainsOriginal"));
            const bool Loose=Cord && Cord->ComponentHasTag(TEXT("WorkshopUnplugged"));
            Home.bFloatingBay=false;
            Home.MoveBay(Pose);
            Home.EndDecor(true);
            Walker->Seats=Home.Seats;
            SyncWorkshop();
            if(!Loose || Cord->ComponentHasTag(TEXT("WorkshopUnplugged")) ||
                Home.BayPose()!=Pose || Home.Seats!=Desk || BayLights.IsEmpty() || !HarborRotor) return false;
            const FVector Light=BayLights[0]->GetActorLocation();
            const FVector Fan=HarborRotor->GetComponentLocation();
            ActiveSlot=1;
            const bool Written=SaveProgress(true);
            ActiveSlot=INDEX_NONE;
            if(!Written) return false;
            OpenTitle();
            if(SelectedSlot!=1 || Home.CustomBay()) return false;
            StartSlot(false);
            const bool Restored=ActiveSlot==1 && !bTitle && !bSaveFailed;
            ActiveSlot=INDEX_NONE;
            auto* Mains=Office->FindComponentByTag<UProceduralMeshComponent>(TEXT("WorkshopMainsOriginal"));
            const auto* Wire=Mains ? Mains->GetProcMeshSection(0) : nullptr;
            if(!Wire) return false;
            const auto Wall=Vectra::Bay::BenchOutlet(Pose.Y);
            const FVector Socket(Wall.X,Wall.Y,Wall.Z), Plug=Home.ComputerPoint({38.,391.,74.});
            bool Fixed=false, Follows=false;
            for(const auto& Vertex:Wire->ProcVertexBuffer)
            {
                Fixed|=FVector::DistSquared(Vertex.Position,Socket)<.36;
                Follows|=FVector::DistSquared(Vertex.Position,Plug)<.36;
            }
            const auto* Drivers=Office->FindComponentByTag<UPrimitiveComponent>(TEXT("EquipDriver"));
            const FVector DriverShift=Home.BayPoint({-2.,-135.,0.});
            return Fixed && Follows && Drivers && Drivers->GetRelativeLocation().Equals(DriverShift,.01) &&
                Restored && Home.Seats==Desk && Home.BayPose()==Pose && Prep[0]==1 &&
                PlacedPads[0].Order==uint32(FirstPad+1) && BayLights[0]->GetActorLocation().Equals(Light,.01) &&
                HarborRotor->GetComponentLocation().Equals(Fan,.01) && Harness &&
                Harness->GetActorQuat().Equals(Home.BayTurn(),.0001);
        });
        Check(34.93f,TEXT("printer restores on the exchanged, angled desk"),[this](){
            return Home.Seats.ToolY[1]==-2. && Home.Seats.ToolX[2]==1. && Home.Seats.ToolX[3]==-2. && Home.Seats.ToolY[3]==-135. &&
                Home.Seats.ToolY[4]==1. && Home.Seats.ToolX[5]==-1. && Home.Seats.ToolX[6]==1. &&
                LabCenter.Equals(Office->GetActorLocation()+Home.BayPoint({1.,460.,94.}),.01) &&
                Shipping.Printer.IsValid() && Home.Seats.PrinterX==-18. && Home.Seats.PrinterY==72. &&
                Shipping.Printer->GetActorLocation().Equals(Office->GetActorLocation()+
                    Home.DeskPose().TransformPosition({-18.,72.,83.}),.1);
        });
        Look(35.03f,-189.78,-96.29,37.f,-28.f);
        ReadbackDelay+=10.2f;
    }
    else if (TurnedBench)
    {
        // Move a loaded bench after reloading Eli's first pad. Still require
        // the normal E interaction and the same contact targets on the mat.
        Check(25.05f,TEXT("turn loaded workbench after reload"),[this,&Sim,FirstPad](){
            const FVector Pose(-62.,459.,37.);
            const FVector Occupant=Walker->GetActorLocation()-Office->GetActorLocation();
            if (const TCHAR* Reason=Home.BlockedBay(Pose,&Occupant))
            {
                UE_LOG(LogTemp,Error,TEXT("Turned bench rejected: %s"),Reason);
                return false;
            }
            if (!Home.BeginDecor(false)) return false;
            Home.PreviewDecor(Home.BenchRow,0);
            Home.MoveBay(Pose);
            Home.EndDecor(true);
            SyncWorkshop();
            // The moved group and product must survive a second disk round trip.
            ActiveSlot=1;
            const auto Prior=Sim.Snapshot();
            if(!SaveProgress(true)) return false;
            ActiveSlot=INDEX_NONE;
            OpenTitle();
            if(SelectedSlot!=1 || Home.CustomBay()) return false;
            StartSlot(false);
            if(bTitle || ActiveSlot!=1 || bSaveFailed || Sim.Snapshot()!=Prior) return false;
            ActiveSlot=INDEX_NONE;
            const FVector Origin=Office->GetActorLocation();
            return Home.CustomBay() && Home.BayPose().Equals(Pose) && Harness &&
                LabCenter.Equals(Origin+FVector(-62.,459.,94.),.01) &&
                Harness->GetActorQuat().Equals(Home.BayTurn(),.0001) &&
                Harness->GetActorLocation().Equals(Origin+Home.BayPoint(FVector::ZeroVector),.01) &&
                Sim.Cash()==435 && Prep[0]==1 && PlacedPads[0].Order==uint32(FirstPad+1);
        });
        Look(25.24f,-169.82,377.75,37.f,-28.f);
    }
    else Look(25.24f,-175,460,0.f,-28.f);
    Key(25.58f,EKeys::E);
    Check(26.62f,TEXT("restored mat has exactly the selected pad"),[this,&Sim,FirstPad,Docks](){
        return View==EView::Lab && Sim.Cash()==435 && Sim.Equipment().Complete() && Docks(true,true) &&
            BenchPose().GetRotation().Equals(Home.BayTurn(),.0001) &&
            Prep[0]==1 && PlacedPads[0].Order==uint32(FirstPad+1) && HeatPads.Num()>=2 && HeatPads[0] && HeatPads[1] &&
            HeatPads[FirstPad]->IsVisible() && !HeatPads[1-FirstPad]->IsVisible() && ThermalPaste && !ThermalPaste->IsVisible();
    });
    ReadbackDelay+=2.20f;
    if(!KeysOnly)
    {
        for (double Y : {0.,-1.29})
        {
            Stroke(24.90f,MemoryPad(1)+FVector(0.,Y,-1.31),.40f);
            Check(25.54f,TEXT("reject duplicate or gap drop"),[this](){
                return !bToolHeld && Prep[0]==1 && PlacedPads[0].Order==2 && HeatPads.Num()>=2 &&
                    HeatPads[0] && HeatPads[1] && !HeatPads[0]->IsVisible() && HeatPads[1]->IsVisible();
            });
            ReadbackDelay+=.85f;
        }
    }
    Stroke(24.90f,MemoryPad(1-FirstPad)+FVector(0.,0.,-1.37),.40f);
    ReadbackDelay+=1.05f;
    Check(24.48f,TEXT("pad both modules"),[this](){
        return Prep[0]==2 && BenchPickups[2] && !BenchPickups[2]->IsVisible() && HeatPads.Num()>=2 && HeatPads[0] && HeatPads[1] && ThermalPaste &&
            HeatPads[0]->IsVisible() && HeatPads[1]->IsVisible() && !ThermalPaste->IsVisible();
    });
    Key(24.65f,EKeys::U);
    Check(25.02f,TEXT("lift only the last pad"),[this,FirstPad](){
        return Prep[0]==1 && PlacedPads[0].Order==uint32(FirstPad+1) &&
            HeatPads[FirstPad]->IsVisible() && !HeatPads[1-FirstPad]->IsVisible();
    });
    ReadbackDelay+=.65f;
    Stroke(24.65f,MemoryPad(1-FirstPad)+FVector(0.,0.,-1.37),.4f);
    ReadbackDelay+=.8f;
    Stroke(24.65f,{0.,0.,-1.37},1.f,3);
    ReadbackDelay+=.92f;
    Check(24.97f,TEXT("paste the GPU"),[this](){
        return Prep[0]==3 && ThermalPaste && ThermalPaste->IsVisible() && !PreparingBoard();
    });
    Shot(25.02f,TEXT("StarterPaste.png"));
    // This pre-cleaned fixture can only earn pads and stability. The
    // separate CraftRoute starts with film attached and tests its removal.
    Check(25.13f,TEXT("no credit for pre-peeled fixture"),[this,&Sim](){
        return AssemblyDefects[0].bCoolerFilmRemoved && Sim.CraftMarksForJob(0)==Craft::Pads;
    });
    ReadbackDelay+=.25f;
    if(!KeysOnly)
    {
        At(25.13f,[this](){
            bTestPress=bTestPointer=bTestHeld=true;
            TestPointer=FVector2D(1320,507);
        });
        At(25.34f,[this](){TestPointer=FVector2D(829,440);});
        Check(25.50f,TEXT("hold cooler over far end of PCB"),[this](){return bHoldingPart;});
        At(25.62f,[this](){bTestHeld=false;});
        Check(25.82f,TEXT("off-centre cooler returns to tray with paste intact"),[this,&Sim](){
            return !bHoldingPart && !bPartLatched && Sim.Fitted()==2 && Prep[0]==3 &&
                ThermalPaste && ThermalPaste->IsVisible();
        });
        ReadbackDelay+=.90f;
    }
    Drop(25.13f,580,440,3,2);
    Drop(26.06f,580,440,4,2);
    Key(27.01f,EKeys::F);
    Check(27.39f,TEXT("manual fastening required with tools restored"),[this,&Sim,Docks](){
        return Sim.Assembled() && !ScrewCount[0] && DriverStart<0. && !bRigConnected && Docks(true,true);
    });

    // Project the four actual fasteners onto the same 1600x900 input plane
    // used by the pointer, in opposite-corner order, once per driver stroke.
    auto Fasten=[this,&At,&Check,&Sim,&Key,KeysOnly](float Start,bool DragFirst){
        for (int32 I=0; I<4; ++I)
        {
            const float T=Start+.75f*I;
            if(KeysOnly) Key(T,EKeys::Enter,.36f);
            else
            {
            At(T,[this,I,DragFirst](){
                const auto V=ViewCamera->GetActorQuat().UnrotateVector(
                    BenchPose().TransformPosition(ScrewPosition((I+2)%4))-ViewCamera->GetActorLocation());
                if (V.X<=0.) return;
                const double Focal=800./FMath::Tan(FMath::DegreesToRadians(
                    double(ViewCamera->GetCameraComponent()->FieldOfView)*.5));
                TestPointer=FVector2D(800.+V.Y*Focal/V.X,450.-V.Z*Focal/V.X);
                bTestPointer=true;
                bTestPress=!(DragFirst && I==0);
                bTestHeld=false;
            });
            At(T+.16f,[this](){bTestPress=bTestPointer=false;});
            }
            Check(T+.60f,TEXT("one manual driver stroke"),[this,&Sim,I,KeysOnly](){
                return View==EView::Lab && Sim.Assembled() && ScrewCount[0]==I+1 &&
                    (KeysOnly || ((ScrewOrder[0]>>(2*I))&3)==(I+2)%4) && IsSecured()==(I==3) && DriverStart<0. && !bRigConnected;
            });
        }
    };
    Shot(27.44f,TEXT("StarterDriver.png"));
    if(KeysOnly) Key(27.52f,EKeys::Enter);
    else At(27.52f,[this](){
        TestPointer=FVector2D(1040,449);
        bTestPointer=bTestPress=bTestHeld=true;
    });
    ReadbackDelay+=.35f;
    Fasten(27.57f,true);
    Key(30.62f,EKeys::U);
    // Sample the whole reverse stroke. The key reaches DrawHUD one frame
    // after the timer, so a fixed sample at +530 ms can miss screw two.
    const auto ReverseCounts=MakeShared<uint32>(0);
    for(int I=0;I<(Rooms ? 89 : 35);++I)
        At(30.65f+.03f*I,[this,Passed,ReverseCounts,&Sim](){
            const int N=ScrewCount[0];
            if(!Sim.Assembled() || bRigConnected || N>4 || (N>0 && N<4 && DriverStart<0.) ||
               (*ReverseCounts & ((1u<<N)-1u)))
            {
                *Passed=false;
                UE_LOG(LogTemp,Error,TEXT("Starter path failed at reverse order %d after mask %u"),N,*ReverseCounts);
            }
            *ReverseCounts|=1u<<N;
        });
    Check(Rooms ? 33.35f : 31.73f,TEXT("all four screws released in order with shroud seated"),[this,&Sim,ReverseCounts](){
        return Sim.Assembled() && !ScrewCount[0] && DriverStart<0. && !bRigConnected && *ReverseCounts==31;
    });
    if(Rooms)
    {
        Key(31.03f,EKeys::F10);
        const auto HeldCount=MakeShared<int32>(-1);
        At(31.34f,[this,HeldCount](){
            if(bSettings && Mode->bCompanyPaused && DriverStart>=0.) *HeldCount=ScrewCount[0];
        });
        At(32.45f,[this,Passed,HeldCount](){
            if(!bSettings || !Mode->bCompanyPaused || *HeldCount<1 || *HeldCount>=4 ||
               ScrewCount[0]!=*HeldCount || DriverStart<0.)
            {
                *Passed=false;
                UE_LOG(LogTemp,Error,TEXT("Starter path failed at paused driver %d vs %d"),int(ScrewCount[0]),*HeldCount);
            }
        });
        Key(32.65f,EKeys::F10);
        ReadbackDelay+=1.62f;
    }
    if(KeysOnly) Key(31.82f,EKeys::Enter);
    else Click(31.82f,1040,449);
    ReadbackDelay+=.35f;
    Fasten(31.83f,false);
    Shot(34.81f,TEXT("StarterCable.png"));
    Stroke(34.89f,{-5.95,-3.7,-1.47},.4f,5);
    ReadbackDelay+=.4f;
    Shot(35.11f,TEXT("StarterGrip.png"));
    Check(35.52f,TEXT("connect the slot-powered card once"),[this,&Sim,Docks](){
        return View==EView::Lab && IsSecured() && bRigConnected && !bRiserSeated && Harness && !Harness->IsHidden() &&
            !Sim.IsRunning() && !Sim.HasResult() && Sim.GetOrder().Lab.Board().MemoryGB==4 && Docks(false,true);
    });
    Shot(35.71f,TEXT("StarterRig.png"));
    Key(36.60f,EKeys::SpaceBar);
    Check(37.49f,TEXT("live 4 GB test"),[this,&Sim](){
        return View==EView::Test && !bTestLog && Sim.IsRunning() && Sim.Progress()>0.f && !Sim.HasResult();
    });
    Check(49.04f,TEXT("Eli passes before any payout"),[this,&Sim](){
        UE_LOG(LogTemp,Display,TEXT("Starter certificate score=%d premium=%d net=%d marks=%d"),
            Sim.GetOrder().Lab.LastScore(),Sim.CertifiedPremium(),Sim.ProjectedProfit(0),Sim.CraftMarksForJob(0));
        return View==EView::Test && Sim.MeetsSpec() && Sim.GetOrder().Lab.LastScore()==8400 &&
            Sim.CraftMarksForJob(0)==(Craft::Pads|Craft::Stable) &&
            Sim.CertifiedPremium()==10 && Sim.ProjectedProfit(0)==94 && Sim.Cash()==435 && !Sim.WasTested(1) &&
            Sim.Dispatch()==EDispatch::Bench && !Sim.PairUnlocked();
    });
    if(Rooms)
    {
        // Keep the first card on screen through the entire physical hand-off.
        // The same four screws, label, company and customer must survive.
        auto Aim=[this,&At](float T,FVector Target){
            At(T,[this,Target](){
                const auto Facing=(Office->GetActorLocation()+Target-Walker->EyeLocation()).Rotation();
                Walker->SetLook(Facing.Yaw,Facing.Pitch);
            });
        };
        const FTransform Frame(FRotator(0.,37.,0.),FVector(-62.,459.,0.));
        const FVector Table=Frame.TransformPosition({9.,53.,80.});
        const FVector Door(-220.,-190.,5.);
        auto Verify=[&Check,this,&Sim](float T,const TCHAR* Name,EDispatch Step){
            Check(T,Name,[this,&Sim,Step](){
                if(Sim.Dispatch()!=Step || Sim.Cash()!=435 || !ShippedPropsMatch(2))
                {
                    UE_LOG(LogTemp,Error,TEXT("Room shipment state %d expected %d, props %d"),
                        int(Sim.Dispatch()),int(Step),int(ShippedPropsMatch(2)));
                    return false;
                }
                return true;
            });
        };
        Key(49.25f,EKeys::Escape);
        Key(49.99f,EKeys::E);
        Verify(50.32f,TEXT("lift Eli from the living room"),EDispatch::Carrying);
        Key(50.51f,EKeys::E);
        Verify(50.93f,TEXT("put Eli back on the rotated mat"),EDispatch::Bench);
        Key(51.15f,EKeys::E);
        Verify(51.53f,TEXT("retrieve the same card"),EDispatch::Carrying);
        Look(51.66f,-230.,-40.,90.f,0.f);
        Key(51.85f,EKeys::W,2.24f);
        Check(54.48f,TEXT("carry through the open doorway"),[this](){
            const FVector Local=Walker->EyeLocation()-Office->GetActorLocation();
            return Local.Y>395. && Local.Y<444. && FMath::Abs(Local.X+230.)<8.;
        });
        Aim(54.59f,Table);
        Key(54.89f,EKeys::E);
        Verify(55.32f,TEXT("pack at the bedroom desk"),EDispatch::Packed);
        Aim(55.51f,Frame.TransformPosition({20.,-14.,111.}));
        Key(55.82f,EKeys::E);
        Key(56.76f,EKeys::Three);
        Check(57.1f,TEXT("open Orders on the moved PC"),[this](){return View==EView::Desk && bOrdersTab;});
        Key(57.28f,EKeys::P);
        Check(57.63f,TEXT("printer feeds at new location"),[this,&Sim](){
            return Sim.Dispatch()==EDispatch::Printed && PrintProgress()>0.f && PrintProgress()<.6f;
        });
        Key(57.76f,EKeys::Escape);
        Key(58.03f,EKeys::Escape);
        Aim(58.78f,Frame.TransformPosition(FVector(-18.,72.,83.)+PrintedLabelPose(1.f).GetLocation()));
        Verify(59.14f,TEXT("label at the bedroom printer"),EDispatch::Printed);
        Shot(59.28f,TEXT("StarterRoomPrint.png"));
        Check(60.51f,TEXT("label emerges at relocated printer"),[this](){
            return Shipping.Printer.IsValid() && Shipping.Label.IsValid() &&
                Shipping.Label->GetActorTransform().Equals(PrintedLabelPose(1.f)*Shipping.Printer->GetActorTransform(),.1);
        });
        Key(60.58f,EKeys::E);
        Verify(60.98f,TEXT("peel the printed label"),EDispatch::LabelInHand);
        Aim(61.15f,Table);
        Key(61.39f,EKeys::E);
        Verify(61.75f,TEXT("seal one parcel"),EDispatch::Sealed);
        Key(61.96f,EKeys::E);
        Verify(62.3f,TEXT("take parcel"),EDispatch::Labelled);
        At(62.44f,[this](){Walker->SetLook(-90.f,0.f);});
        Key(62.62f,EKeys::W,2.24f);
        Aim(65.26f,Door);
        Key(65.54f,EKeys::E);
        Verify(65.93f,TEXT("return across divider to stage"),EDispatch::Staged);
        Key(66.11f,EKeys::E);
        Key(66.53f,EKeys::E);
        Verify(66.86f,TEXT("single courier booking at the door"),EDispatch::Scheduled);
        Check(67.23f,TEXT("second booking cannot restart pickup"),[&Sim](){
            return Sim.PickupSecondsLeft()<9.1 && Sim.PickupSecondsLeft()>8.5;
        });
        At(67.48f,[&Sim](){Sim.Advance(10.);});
        Check(67.92f,TEXT("collect one payment for the moved card"),[&Sim](){
            return Sim.Dispatch()==EDispatch::Collected && Sim.Cash()==634 && Sim.Statement().Orders==1;
        });
        ReadbackDelay+=18.98f;
    }
    // After the full live benchmark, fast-forward the shipping state machine
    // and exercise the second starter board in this run's private QA folder.
    At(49.36f,[this,&Sim,Passed,Rooms](){
        const auto DeliverEli=[&](){
            if (!Rooms && (!Sim.LiftCard(Sim.Revision()) || !Sim.PackCard(Sim.Revision()) ||
                !Sim.PrintLabel(Sim.Revision()) || !Sim.TakeLabel(Sim.Revision()) ||
                !Sim.ApplyLabel(Sim.Revision()) || !Sim.TakeParcel(Sim.Revision()) ||
                !Sim.StageBox(Sim.Revision()) || !Sim.SchedulePickup(Sim.Revision()))) return false;
            if(!Rooms) Sim.Advance(10.f);
            Sim.Advance(60.f);
            if (!Sim.BuyerTesting() || Sim.CanBeginNextOrder() || Sim.FirstApproved() || Sim.LatestApproval().GB) return false;
            Sim.Advance(60.f);
            if (!Sim.FirstApproved() || !Sim.CanBeginNextOrder() || Sim.Cash()!=634) return false;
            SetView(EView::Desk);
            return true;
        };
        if (!DeliverEli()) { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Starter path failed at Eli approval")); }
    });
    // Use the actual Orders and Mail controls. Fast-forward transit only, never
    // grant the next job directly or pay for the parts on the player's behalf.
    Key(50.30f,EKeys::Three);
    Check(50.76f,TEXT("one payout and one open referral"),[this,&Sim](){
        return View==EView::Desk && bOrdersTab && Sim.CanBeginNextOrder() &&
            Sim.Cash()==634 && Sim.Statement().Orders==1 && Sim.NextBoard().MemoryGB==8;
    });
    Shot(50.86f,TEXT("StarterReferral.png"));
    Click(51.20f,1250,664);
    Click(51.45f,1250,704);
    Check(51.87f,TEXT("a double click cannot accept the offer"),[this,&Sim](){
        return View==EView::Desk && bMailOpen && InboxRow==3 && !(ReadMail&8) &&
            Sim.CanBeginNextOrder() && Sim.Cash()==634;
    });
    Shot(51.99f,TEXT("StarterNora.png"));
    Click(52.30f,205,242);
    Check(52.65f,TEXT("open Eli's own follow-up before accepting Nora"),[this,&Sim](){
        return bMailOpen && InboxRow==0 && (ReadMail&8) && Sim.CanBeginNextOrder() && Sim.Statement().Orders==1 && Sim.Cash()==634;
    });
    Shot(52.76f,TEXT("StarterThanks.png"));
    Click(53.12f,201,536);
    ReadbackDelay+=1.30f;
    Click(52.30f,1250,704);
    At(52.94f,[this,&Sim,Passed](){
        const auto PrepareNora=[&](){
            if (View!=EView::Desk || !bSupplierTab || Sim.JobIndex()!=1 || !Sim.Starter() ||
                Sim.Cash()!=634 || Sim.Required(2)!=4 || Sim.CartTotal()!=0 || Sim.Kit()!=EKit::Empty ||
                Sim.CanBeginNextOrder() || bRigConnected || IsSecured()) return false;
            UE_LOG(LogTemp,Display,TEXT("VECTRA_FIRST_REFERRAL_PASS"));
            FCompanySave NewSlot, Restored;
            NewSlot.State=Sim.Snapshot();
            if (LoadCompany(0,Restored)!=ESaveStatus::Empty || !SaveCompany(0,NewSlot,&Restored,ESaveStatus::Empty) ||
                LoadCompany(0,Restored)!=ESaveStatus::Valid || Restored.State!=NewSlot.State || !Sim.Restore(Restored.State)) return false;
            for (int I=0; I<PartCount; ++I) if (!Sim.ChangeCart(I,Sim.Required(I),Sim.Revision())) return false;
            if (!Sim.Checkout(Sim.Revision())) return false;
            Sim.Advance(15.f);
            for (int I=0; I<PartCount; ++I) if (!Sim.UnpackOne(Sim.Revision())) return false;
            if (!Sim.TakeKit(Sim.Revision()) || !Sim.SetDown(Sim.Revision())) return false;
            for(int I=0; I<7; ++I) if (!Sim.FitNext(Sim.Revision())) return false;
            ScrewCount[1]=4;
            bRigConnected=bRiserSeated=false;
            SetView(EView::Lab);
            return true;
        };
        if (!PrepareNora()) { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Starter path failed at Nora handoff / isolated save")); }
    });
    ReadbackDelay+=3.58f;
    Stroke(50.45f,{-5.95,-3.7,-1.47},.4f,5);
    ReadbackDelay+=.4f;
    Key(51.03f,EKeys::SpaceBar);
    At(51.41f,[this,&Sim,Passed,Docks](){
        if (!bRiserSeated || bRigConnected || Sim.IsRunning() || Sim.GetOrder().Lab.Board().MemoryGB!=8 || !Docks(false,true))
        { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Starter path failed at 8 GB riser interlock")); }
    });
    Stroke(51.75f,{5.74,5.78,-.89},.4f,6);
    ReadbackDelay+=.4f;
    // A mouse release is consumed in DrawHUD after the timer manager ticks.
    // Keep the socket still until the release has actually been processed.
    // A 4K frame can cover both the old 50 ms release and rotation interval.
    At(51.94f,[this,Passed](){
        if (!bRigConnected || bRiserSeated || bToolHeld)
        {
            *Passed=false;
            UE_LOG(LogTemp,Error,TEXT("Starter path failed before wrist rotation (connected %d riser %d held %d)"),
                int(bRigConnected),int(bRiserSeated),int(bToolHeld));
            return;
        }
        Turn=-55.f; UpdateCard(); UpdateHarness();
    });
    Shot(52.03f,TEXT("StarterWrist.png"));
    At(52.24f,[this](){ Turn=0.f; UpdateCard(); });
    At(52.32f,[Docks,Passed](){
        if (!Docks(false,false))
        { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Starter path failed at parked tools and seated power leads")); }
    });
    Shot(52.36f,TEXT("StarterAux.png"));
    if (TurnedBench)
    {
        // Seated cables must clear the mat tools even with the cradle turned.
        auto InspectLeads=[this,&At,&Shot](float Time,float Yaw,float Angle,const TCHAR* Name){
            At(Time,[this,Yaw,Angle](){Turn=Yaw; Tilt=Angle; UpdateCard(); UpdateHarness();});
            Shot(Time+.24f,Name);
        };
        InspectLeads(52.50f,-30.f,0.f,TEXT("StarterLeads30.png"));
        InspectLeads(52.92f,-60.f,0.f,TEXT("StarterLeads60.png"));
        InspectLeads(53.34f,77.f,24.f,TEXT("StarterLeads77.png"));
        At(53.78f,[this](){Turn=Tilt=0.f; UpdateCard(); UpdateHarness();});
        ReadbackDelay+=1.4f;
    }
    Key(52.74f,EKeys::SpaceBar);
    At(53.46f,[this,&Sim,Passed](){
        if (bRiserSeated || !bRigConnected || !Sim.IsRunning())
        { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Starter path failed at auxiliary power")); }
    });
    At(53.76f,[this,&Sim,Passed](){
        SetView(EView::Walk);
        if (!Home.FirstSaleVisible() || !Sim.OriginalSeller()[0])
        { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Starter path failed at first-sale print")); }
    });
    Look(53.94f,-43,504,0.f,3.f);
    Shot(55.12f,TEXT("StarterFirstSale.png"));
    if (Rooms)
    {
        Look(55.5f,-169.,-145.,32.f,-17.f);
        Key(55.94f,EKeys::E);
        At(56.98f,[this,Passed](){
            if (View!=EView::Test)
            { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Starter path failed at living room monitor (view %d)"),int32(View)); }
        });
        Shot(57.12f,TEXT("StarterRoomMonitor.png"));
    }
    else if (TurnedBench)
    {
        Look(55.5f,-100.,344.,37.f,-25.5f);
        Key(55.94f,EKeys::E);
        At(56.98f,[this,Passed](){
            if (View!=EView::Test)
            { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Starter path failed at rotated monitor (view %d)"),int32(View)); }
        });
        Shot(57.12f,TEXT("StarterTurnedMonitor.png"));
    }
    if(!TurnedBench && !Rooms)
    {
        At(55.57f,[this,&Sim,Passed](){
            const auto Card=Sim.LatestApproval();
            const double Air=LocalNews::FirstAiring(Card.ApprovedAt);
            const double Cycle=LocalNews::StorySeconds*LocalNews::StoriesPerEdition;
            const auto Line=[this](double T){return Home.NewsCaption(WorldTime(T));};
            // The last slot before an edition can be a sponsor spot. Match
            // the installed bank, and still require the exact voice and caption.
            const auto BeforeAir=WorldTime(Air-1.);
            const auto LeadIn=LocalNews::Current(BeforeAir,StudioMaster(TEXT("Report75"))!=nullptr);
            // Airing three is reserved for a new performance record, if earned.
            const FString Detail=BonusEarnedUSD>0 ? FString::Printf(TEXT("+$%d awarded for custom engineering"),BonusEarnedUSD) :
                PersonalRecords.QuietestDBA>0.f && PersonalRecords.QuietestDBA<=35.f ?
                    FString::Printf(TEXT("Just %.1f dBA under peak city load"),PersonalRecords.QuietestDBA) :
                    FString(TEXT("Buyer approved the 4 GB model"));
            UE_LOG(LogTemp,Display,TEXT("First sale guide=%s seller=%s model=%s score=%s third=%s expected=%s"),
                *Home.NewsGuide(Air-1.),*Line(Air+6.),*Line(Air+Cycle),*Line(Air+Cycle+6.),*Line(Air+Cycle*2.+6.),*Detail);
            if(Card.GB!=4 || !Home.NewsGuide(Air-1.).Contains(WorldTime(Air).ClockText()) ||
                !Home.NewsGuide(Air).Contains(TEXT("On air now")) ||
                !Home.NewsGuide(Air+Cycle).Contains(TEXT("On air now")) ||
                !Home.NewsGuide(Air+Cycle*3.).IsEmpty() ||
                Home.NewsVoice(BeforeAir)!=LeadIn.Voice ||
                Line(Air-1.)!=LocalNews::Caption(BeforeAir,LeadIn) ||
                !Line(Air+6.).Contains(ANSI_TO_TCHAR(Card.Seller)) ||
                !Line(Air+Cycle).Contains(ANSI_TO_TCHAR(Card.Model)) ||
                !Line(Air+Cycle+6.).Contains(FString::FromInt(Card.Score)) ||
                Line(Air+Cycle*2.+6.)!=Detail ||
                Line(Air+Cycle*3.)!=LocalNews::Caption(WorldTime(Air+Cycle*3.)) ||
                Line(Air+36.)!=LocalNews::Forecast(WorldTime(Air+36.)))
            {
                *Passed=false;
                UE_LOG(LogTemp,Error,TEXT("Starter path failed at approved edition schedule, t %.2f, air %.2f"),Sim.ElapsedSeconds(),Air);
                return;
            }
            const double Remaining=Air+LocalNews::StorySeconds-Sim.ElapsedSeconds();
            const double Next=Remaining>4. ? Air : Air+Cycle;
            if(Next>Sim.ElapsedSeconds()) Sim.Advance(float(Next-Sim.ElapsedSeconds()+.25));
            Walker->SetActorLocation(Office->GetActorLocation()+FVector(-157.,-52.,90.));
            const auto Facing=(Office->GetActorLocation()+Home.TVLocation()-Walker->EyeLocation()).Rotation();
            Walker->SetLook(Facing.Yaw,Facing.Pitch);
        });
        Key(56.06f,EKeys::E);
        At(56.59f,[this,Passed](){
            if(!Home.BroadcastingSale())
            { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Starter path failed at local TV feature")); }
        });
        Shot(56.88f,TEXT("StarterNews.png"));
        Key(57.18f,EKeys::E);
        At(57.62f,[this,Passed](){
            if(Home.TVChannel()!=2 || Home.BroadcastingSale())
            { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Starter path failed at weather handoff")); }
            else if(*Passed) { UE_LOG(LogTemp,Display,TEXT("VECTRA_LOCAL_MAKER_PASS")); }
        });
    }
    At((TurnedBench || Rooms) ? 57.62f : 58.02f,[Passed,KeysOnly,TurnedBench,Rooms](){
        if (*Passed && Rooms) { UE_LOG(LogTemp,Display,TEXT("VECTRA_ROOMS_PASS")); }
        if (*Passed && TurnedBench) { UE_LOG(LogTemp,Display,TEXT("VECTRA_TURNED_BENCH_PASS")); }
        if (*Passed && KeysOnly) { UE_LOG(LogTemp,Display,TEXT("VECTRA_KEYBOARD_PASS")); }
        if (*Passed) { UE_LOG(LogTemp,Display,TEXT("VECTRA_STARTER_PASS")); }
        FPlatformMisc::RequestExit(false);
    });
}
#endif
