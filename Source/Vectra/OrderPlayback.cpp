#include "VectraLab.h"

#if !UE_BUILD_SHIPPING
#include "WorkshopPawn.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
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

// Follow the single sample through dispatch. Check the actor on the mat,
// the carried/packed card and the labelled parcel independently of the UI.
bool AVectraLab::ShippedPropsMatch(int32 Chips) const
{
    using Vectra::EDispatch;
    const EDispatch State=Mode->Simulation.Dispatch();
    const bool PaperInHand=State==EDispatch::LabelInHand;
    const bool Paper=State==EDispatch::Printed || PaperInHand;
    const bool InCarton=State==EDispatch::Packed || State==EDispatch::Printed || PaperInHand;
    const bool Card=(State==EDispatch::Carrying && View==EView::Walk) || InCarton;
    const bool OpenBox=State==EDispatch::Bench || State==EDispatch::Carrying || InCarton;
    const bool InCourierHands=State==EDispatch::Collected && Block48.Courier.Visible && Block48.Collected &&
        Block48.Departure>=0. && Mode->Simulation.ElapsedSeconds()-Block48.Departure<3.6;
    if(InCourierHands && (!Shipping.Parcel.IsValid() || !Block48.Courier.Body.IsValid() ||
        FVector::Dist2D(Shipping.Parcel->GetActorLocation(),Block48.Courier.Body->GetActorLocation())>90.)) return false;
    const bool Box=InCourierHands || State==EDispatch::Sealed || State==EDispatch::Labelled ||
        State==EDispatch::Staged || State==EDispatch::Scheduled;
    if (!ReferenceRig || ReferenceRig->IsHidden()==Card || !BenchKit || BenchKit->IsHidden() ||
        !Pivot || !Pivot->GetOwner() || Pivot->GetOwner()->IsHidden()==(State==EDispatch::Bench) ||
        ReferenceMemoryBanks.Num()!=8 || Chips<0 || Chips>8) return false;
    if (!Shipping.Carton.IsValid() || !Shipping.Printer.IsValid() || Shipping.Printer->IsHidden() ||
        !Shipping.Label.IsValid() || Shipping.Label->IsHidden()==Paper ||
        !Shipping.Parcel.IsValid() || Shipping.Parcel->IsHidden()==Box) return false;
    if (Shipping.Carton->IsHidden()==OpenBox) return false;
    if (Box || Card)
    {
        const auto& Business=Mode->Simulation;
        const auto Layout=Business.GetOrder().Lab.Selection();
        const FString Seller(UTF8_TO_TCHAR(Business.EditionSeller(Layout)));
        const FString ModelName(UTF8_TO_TCHAR(Business.Brand().Models[Layout]));
        const auto* Nameplate=Box ? BoxModel.Get() : SampleModel[1].Get();
        const auto* Issuer=Box ? BoxMaker.Get() : SampleMaker[1].Get();
        if (!Nameplate || !Issuer || !Nameplate->Text.ToString().StartsWith(ModelName) ||
            Issuer->Text.ToString()!=Seller || Nameplate->GetTextLocalSize().Y>(Box ? 11.5 : 3.65)) return false;
    }
    if (!Walker || !Office || (ReferenceRig->GetAttachParentActor()==Walker.Get())!=(State==EDispatch::Carrying) ||
        (Shipping.Label->GetAttachParentActor()==Walker.Get())!=PaperInHand ||
        (Shipping.Parcel->GetAttachParentActor()==Walker.Get())!=(State==EDispatch::Labelled)) return false;
    if (InCarton && !ReferenceRig->GetActorLocation().Equals(Shipping.Carton->GetActorLocation(),1.)) return false;
    if (State==EDispatch::Printed &&
        !Shipping.Label->GetActorLocation().Equals((Vectra::PrintedLabelPose(PrintProgress())*
            Shipping.Printer->GetActorTransform()).GetLocation(),1.))
        return false;
    if (State==EDispatch::Sealed &&
        !Shipping.Parcel->GetActorLocation().Equals(Office->GetActorLocation()+Home.DeskPose().TransformPosition({9,53,80}),1.)) return false;
    if ((State==EDispatch::Staged || State==EDispatch::Scheduled) &&
        !Shipping.Parcel->GetActorLocation().Equals(Office->GetActorLocation()+FVector(-220,-274,6.22),1.))
        return false;
    // The shroud obscures the packages. Inspect the actual chip meshes while
    // the prototype is in hand and in its open carton, before sealing it.
    for (int32 Index=0; Card && Index<8; ++Index)
    {
        const auto* Bank=ReferenceMemoryBanks[Index].Get();
        const bool Installed=Index<Chips;
        if (!Bank || Bank->GetOwner()!=ReferenceRig.Get() || Bank->IsVisible()!=Installed ||
            Bank->GetAttachChildren().IsEmpty() || !Bank->GetRelativeLocation().Equals(MemoryPad(Index),.1))
            return false;
        for (const USceneComponent* Mesh : Bank->GetAttachChildren())
            if (!Mesh || Mesh->IsVisible()!=Installed) return false;
    }

    // The PCB belongs on the card. Each of the other eleven wells has several
    // material batches. All must agree, and every expected slot must exist.
    static_assert(Vectra::FDeliveryPieces::Count==12);
    bool Seen[Vectra::FDeliveryPieces::Count]{};
    TInlineComponentArray<UInstancedStaticMeshComponent*> Tray(BenchKit.Get());
    for (const auto* Mesh : Tray)
    {
        for (const FName& Tag : Mesh->ComponentTags)
        {
            const int32 Slot=Tag.GetNumber()-1;
            if (Slot<1 || Slot>=Vectra::FDeliveryPieces::Count || Tag!=FName(TEXT("TrayComponent"),Slot+1)) continue;
            Seen[Slot]=true;
            const bool Spare=Slot>=2+Chips && Slot<2+Mode->Simulation.Required(2);
            if (Mesh->IsVisible()!=Spare) return false;
        }
    }
    for (int32 Slot=1; Slot<Vectra::FDeliveryPieces::Count; ++Slot)
        if (!Seen[Slot]) return false;
    return true;
}

// Called at setup, with times relative to arrival back at the apartment desk.
// Both the unpinned walk and the two comparison routes must pass these checks.
void AVectraLab::TestDispatch(float Start, bool bPinned, bool bSkip, TSharedRef<bool> Passed)
{
    using Vectra::EDispatch;
    auto At=[this,Start](float Time,TFunction<void()> Fn){
        FTimerHandle Id;
        GetWorld()->GetTimerManager().SetTimer(Id,FTimerDelegate::CreateWeakLambda(this,MoveTemp(Fn)),Start+Time,false);
    };
    auto Key=[this,&At](float Time,FKey K,float Duration=0.16f){
        At(Time,[this,K](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.f));});
        At(Time+Duration,[this,K](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Released,0.f));});
    };
    auto Action=[this,&At,&Key,bSkip](float Time,FKey K){
        if (!bSkip) { Key(Time,K); return; }
        At(Time,[this,K](){
            bTestPointer=true;
            TestPointer=K==EKeys::Three ? FVector2D(193,487) : FVector2D(1259,665);
            bTestPress=bTestHeld=true;
        });
        At(Time+0.16f,[this](){ bTestHeld=false; });
        At(Time+0.28f,[this](){ bTestPointer=false; });
    };
    auto Aim=[this,&At](float Time,FVector Local){
        At(Time,[this,Local](){
            if (!Walker || !Office) return;
            const auto Look=(Office->GetActorLocation()+Local-Walker->EyeLocation()).Rotation();
            Walker->SetLook(Look.Yaw,Look.Pitch);
        });
    };
    auto Face=[this,&At](float Time,float Yaw){
        At(Time,[this,Yaw](){ if (Walker) Walker->SetLook(Yaw,-15.f); });
    };
    const bool bProfile=FParse::Param(FCommandLine::Get(),TEXT("VectraProfile"));
    auto Shot=[&At,bProfile](float Time,FString Name){
        if (!bProfile && !FParse::Param(FCommandLine::Get(),TEXT("StudioWindow51"))) At(Time,[Name](){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);});
    };
    const auto& Sim=Mode->Simulation;
    const auto& Order=Sim.GetOrder();
    auto Check=[this,&At,Passed,bPinned,&Sim](float Time,const TCHAR* Step,TFunction<bool()> Expected){
        At(Time,[this,Passed,bPinned,&Sim,Step,Expected](){
            if (Expected()) return;
            *Passed=false;
            const FVector Eye=Walker && Office ? Walker->EyeLocation()-Office->GetActorLocation() : FVector::ZeroVector;
            UE_LOG(LogTemp,Error,TEXT("%s path failed at %s (dispatch %d, view %d, cash %d, value %d, eye %s)"),
                bPinned ? TEXT("Order") : TEXT("Walk"), Step,static_cast<int32>(Sim.Dispatch()),
                static_cast<int32>(View),Sim.Cash(),Sim.CompanyValue(),*Eye.ToString());
        });
    };
    // Walk ships the first order. Keyboard Order and pointer Skip ship the
    // second and third. Keep the ledger independent of the pricing model.
    const int Tier=bPinned ? (bSkip ? 2 : 1) : 0;
    const int Chips=4+2*Tier;
    const int Score=bPinned ? (bSkip ? 21010 : 20160) : 18450;
    const int Balance=bPinned ? (bSkip ? 482 : 342) : 238;
    const int Tested=bPinned ? (bSkip ? 1167 : 990) : 824;
    const int Booked=bPinned ? (bSkip ? 1209 : 1036) : 861;
    const int Closing=bPinned ? (bSkip ? 1252 : 1082) : 898;
    auto Matches=[this,bPinned,Tier,Chips,Score,Balance,Tested,Booked,Closing,&Sim,&Order](EDispatch State){
        const bool Paid=State==EDispatch::Collected;
        const int Cash=Paid ? Closing : Balance;
        const int Value=Paid ? Closing : State==EDispatch::Scheduled ? Booked : Tested;
        return Sim.Dispatch()==State && Sim.Cash()==Cash && Sim.CompanyValue()==Value &&
            Sim.CompanyValueAt(Sim.ValueCount()-1)==Value && Order.IsShipped()==Paid && Sim.MeetsSpec() &&
            Sim.Tier()==Tier && Sim.Required(2)==Chips && Sim.Pieces()==Chips+4 &&
            Sim.Kit()==Vectra::EKit::AtBench && Sim.ChipsFitted()==Chips &&
            Order.Lab.Board().MemoryGB==4*Chips && Order.Lab.LastScore()==Score &&
            Order.HasReference()==bPinned && (!bPinned || (Order.Reference().MemoryGB==24 && Order.Reference().Score==20160)) &&
            ShippedPropsMatch(Chips);
    };
    auto UsingPC=[this](){
        return View==EView::Desk && !bTitle && !bSettings && Confirmation==EPrompt::None;
    };
    auto Desktop=[this,UsingPC](){return UsingPC() && bDesktop;};
    auto Orders=[this,UsingPC](){return UsingPC() && !bDesktop && bOrdersTab && !bSupplierTab && !bMarketTab;};
    // The alternate order ships from a custom office, through the same
    // physical placement API. The original route retains the factory preset.
    const bool OffsetOffice=bSkip && bPinned;
    const FTransform Frame=OffsetOffice ? FTransform(FRotator(0.,2.,0.),FVector(-20.,0.,0.)) : FTransform::Identity;
    if(OffsetOffice)
    {
        At(.02f,[this](){
            auto Moved=Home.Seats;
            Moved.CustomDesk=true;
            Moved.DeskX=-20.; Moved.DeskYaw=2.;
            Home.SetBayOccupant(Walker->EyeLocation()-Office->GetActorLocation());
            if(Home.BeginDecor())
            {
                Home.PlaceSeat(Moved);
                Home.EndDecor(true);
                Walker->Seats=Home.Seats;
                SyncWorkshop();
            }
        });
        Check(.48f,TEXT("custom office ready for shipment"),[this,Frame](){
            return Home.Seats.CustomDesk && Home.DeskPose().Equals(Frame,.01) && Walker->Seats==Home.Seats;
        });
    }
    const FVector Table=Frame.TransformPosition({9,53,80}), Computer=Frame.TransformPosition({20,-14,111}), Door(-220,-274,6.22);

    // Use the collision edge as a common starting point for the pack table.
    Face(0.00f,0.f);
    Key(0.13f,EKeys::W,0.90f);
    Check(1.28f,TEXT("desk stops the carried GPU"),[this,Matches,Frame](){
        if(!Walker || !Office) return false;
        const FVector Center=Frame.InverseTransformPosition(Walker->EyeLocation()-Office->GetActorLocation());
        const FVector Axis=Frame.GetUnitAxis(EAxis::X);
        const double Support=40.+WorkshopMovement::Radius*(FMath::Abs(Axis.X)+FMath::Abs(Axis.Y));
        return View==EView::Walk && Walker && Office && Matches(EDispatch::Carrying) &&
            FMath::Abs(Center.X+Support)<2.;
    });
    Key(1.38f,EKeys::S,0.46f);
    Aim(2.08f,Table);
    Key(2.32f,EKeys::E);
    Check(2.68f,TEXT("pack selected sample"),[this,Matches](){
        return View==EView::Walk && Matches(EDispatch::Packed);
    });
    Shot(2.85f,TEXT("Packed.png"));
    Aim(3.35f,Computer);
    Key(3.55f,EKeys::E);
    Check(4.35f,TEXT("desktop after packing"),Desktop);
    Action(4.45f,EKeys::Three);
    Key(4.85f,EKeys::S);
    Check(5.13f,TEXT("cannot collect an unlabelled sample"),[Orders,Matches](){
        return Orders() && Matches(EDispatch::Packed);
    });
    Shot(5.24f,TEXT("LabelPreview.png"));
    Action(5.74f,EKeys::P);
    Check(6.04f,TEXT("feed label without payment"),[this,Orders,Matches](){
        return Orders() && PrintProgress()>0.f && PrintProgress()<.5f && Matches(EDispatch::Printed);
    });
    if (!bPinned) Shot(6.08f,TEXT("Returned.png"));
    Key(6.26f,EKeys::Escape); // Close Orders before standing.
    Key(6.54f,EKeys::Escape);
    Aim(7.00f,Frame.TransformPosition({-20,53,83}));
    Check(7.16f,TEXT("printed label waiting at printer"),[this,Matches](){
        return View==EView::Walk && PrintProgress()==1.f && Matches(EDispatch::Printed);
    });
    Shot(7.23f,TEXT("Printed.png"));
    // Pick the paper off the printer, attach it to the open carton, then
    // lift the sealed box. No single interaction can skip a handoff.
    const auto SheetMoving=[this](){
        return bReducedMotion || (Shipping.TransferAt>=0. && Shipping.Label.IsValid() &&
            !Shipping.Label->IsHidden() && CarryHands.Right.Actor && !CarryHands.Right.Actor->IsHidden() &&
            Shipping.Label->GetAttachParentActor()==Walker.Get() &&
            !Shipping.Label->GetActorLocation().Equals(Shipping.TransferFrom.GetLocation(),.1));
    };
    Key(7.76f,EKeys::E);
    Check(7.92f,TEXT("lift label with right hand"),SheetMoving);
    Check(8.06f,TEXT("hold just the printed label"),[this,Matches](){
        return View==EView::Walk && Matches(EDispatch::LabelInHand);
    });
    Shot(8.17f,TEXT("LabelInHand.png"));
    Aim(8.65f,Table);
    Key(8.82f,EKeys::E,.065f);
    // Repeat the tap while the same paper is still in flight. The sealed box
    // must remain on the desk. With reduced motion it can be lifted at once.
    if(!bReducedMotion) Key(8.95f,EKeys::E,.05f);
    Check(8.98f,TEXT("press label with right hand"),SheetMoving);
    Check(9.13f,TEXT("sealed parcel rests on the table"),[this,Matches](){
        return View==EView::Walk && Matches(EDispatch::Sealed);
    });
    Shot(9.22f,TEXT("Sealed.png"));
    Key(9.76f,EKeys::E);
    Check(10.09f,TEXT("lift only the sealed parcel"),[this,Matches](){
        return View==EView::Walk && Matches(EDispatch::Labelled);
    });
    if (!bPinned) Shot(10.18f,TEXT("Labelled.png"));

    // The same spot is used for incoming and outgoing parcels. Leaving the
    // parcel here does not book the courier or pay for the card.
    Face(10.65f,-116.f);
    Key(10.78f,EKeys::W,0.46f);
    Aim(11.48f,Door);
    Key(11.68f,EKeys::E);
    Check(12.00f,TEXT("parcel staged without booking"),[this,Matches,&Sim](){
        return View==EView::Walk && Matches(EDispatch::Staged) && Sim.PickupSecondsLeft()==0.;
    });
    Shot(12.14f,TEXT("Staged.png"));
    auto WalkToPC=[&Face,&Key,&Aim,&Check,Desktop,Computer](float T){
        Face(T,64.f);
        Key(T+0.12f,EKeys::W,0.46f);
        Aim(T+0.83f,Computer);
        Key(T+1.02f,EKeys::E);
        Check(T+1.82f,TEXT("walk back to desktop"),Desktop);
    };
    auto Market=[this,UsingPC](){return UsingPC() && bMarketTab && !bOrdersTab && !bDesktop;};
    auto Paid=[Matches,&Sim,&Order,Tier,Chips,Score,Booked,Tested,Closing,Balance](){
        const int Last=Sim.ValueCount()-1;
        return Matches(EDispatch::Collected) && Sim.PickupSecondsLeft()==0. && Order.Quantity==1 &&
            Order.ShippedBoard().MemoryGB==Chips*4 && Order.ShippedBoard().Score==Score &&
            Order.UnitPrice(Score)==Closing-Balance && Sim.ProjectedProfit(Tier)==Closing-Balance-Sim.PartsCost() &&
            Last>=2 && Sim.CompanyValueAt(Last-1)==Booked && Sim.CompanyValueAt(Last-2)==Tested &&
            Sim.ValueTimeAt(Last)>Sim.ValueTimeAt(Last-1);
    };
    // The walk route stays at the door to witness collection. The other two
    // routes exercise both keyboard and pointer booking in the Orders app.
    const bool BookAtDoor=!bPinned;
    const float Booking=BookAtDoor ? 12.94f : 15.04f;
    auto BookingView=[this,BookAtDoor,Orders](){
        return BookAtDoor ? View==EView::Walk && !bSettings && !bTitle : Orders();
    };
    if (BookAtDoor)
    {
        Key(Booking,EKeys::E);
        Key(Booking+0.38f,EKeys::E);
        // Follow the handoff at eye level after comparing the label on the mat.
        At(Booking+4.9f,[this](){
            const FVector Hands48=Office->GetActorLocation()+FVector(-219.,-321.,105.);
            const auto Look48=(Hands48-Walker->EyeLocation()).Rotation();
            Walker->SetLook(Look48.Yaw,Look48.Pitch);
        });
    }
    else
    {
        WalkToPC(12.65f);
        Action(14.58f,EKeys::Three);
        Check(14.88f,TEXT("Orders still offers pickup"),[Orders,Matches](){
            return Orders() && Matches(EDispatch::Staged);
        });
        Action(Booking,EKeys::S);
        Action(Booking+0.38f,EKeys::S);
    }
    Check(Booking+0.29f,TEXT("book pickup before payout"),[BookingView,Matches,&Sim](){
        return BookingView() && Matches(EDispatch::Scheduled) && Sim.PickupSecondsLeft()>9.4;
    });
    Shot(Booking+0.73f,TEXT("Scheduled.png"));
    if (!BookAtDoor)
    {
        Key(Booking+1.22f,EKeys::Right);
        // Select one hour, restore all history, then leave the crosshair on
        // an earlier event. The current estimate must still show pickup.
        At(16.92f,[this](){bTestPointer=bTestPress=true; TestPointer=FVector2D(800,208);});
        Check(17.22f,TEXT("select one hour by pointer"),[this,Market](){return Market() && MarketRange==1;});
        Key(17.37f,EKeys::Down);
        Check(17.70f,TEXT("restore all market history"),[this,Market](){return Market() && MarketRange==0;});
        At(17.84f,[this](){TestPointer=FVector2D(685,422);});
        Shot(18.27f,TEXT("MarketHistory.png"));
        At(18.93f,[this](){bTestPointer=bTestPress=false;});
        Key(19.09f,EKeys::L);
        Check(19.47f,TEXT("cash flow before pickup"),[this,&Sim,Tier,Market](){
            const auto Row=Sim.Statement();
            return Market() && bCashStatement && Row.Orders==Tier && Row.Balance==Sim.Cash() &&
                Row.InProgress==Sim.PartsCost();
        });
        Shot(19.62f,TEXT("UnpaidCash.png"));
        Check(21.49f,TEXT("paid invoice replaces pending cost once"),[this,&Sim,Tier,Market,Closing](){
            const auto Row=Sim.Statement();
            return Market() && bCashStatement && Row.Orders==Tier+1 && Row.Balance==Closing && Row.InProgress==0;
        });
        Shot(21.62f,TEXT("PaidCash.png"));
        At(22.16f,[this](){ bTestPointer=bTestPress=true; TestPointer=FVector2D(980,76); });
        At(22.46f,[this](){ bTestPointer=bTestPress=false; });
        Check(22.64f,TEXT("cash flow returns to valuation by pointer"),[this,Market](){
            return Market() && !bCashStatement && !VisualStudy;
        });
    }
    auto Waiting=[BookAtDoor,BookingView,Market](){return BookAtDoor ? BookingView() : Market();};
    Check(Booking+1.54f,TEXT("duplicate booking does not restart clock"),[Waiting,Matches,&Sim](){
        return Waiting() && Matches(EDispatch::Scheduled) && Sim.PickupSecondsLeft()<8.8 && Sim.PickupSecondsLeft()>8.;
    });
    // Skip four idle seconds only. The resume route also checks the full ten in real time.
    At(Booking+2.f,[this](){Mode->Simulation.Advance(4.f);});
    Check(Booking+5.62f,TEXT("parcel present and buyer unpaid until pickup"),[Waiting,Matches,&Sim](){
        return Waiting() && Matches(EDispatch::Scheduled) && Sim.PickupSecondsLeft()>0. && Sim.PickupSecondsLeft()<0.68;
    });
    Check(Booking+6.26f,TEXT("one collection removes parcel and pays once"),[Waiting,Paid](){return Waiting() && Paid();});
    if (BookAtDoor)
    {
        Shot(19.39f,TEXT("Collected.png"));
        Check(19.57f,TEXT("courier carries the scanned sleeve clear of the landing"),[this](){
            return Block48.Hall.Active() && Block48.Courier.Visible && Shipping.Parcel.IsValid() &&
                !Shipping.Parcel->IsHidden() && (Shipping.Parcel->GetActorLocation()-Office->GetActorLocation()).Z>91.;
        });
        WalkToPC(19.94f);
        Key(22.02f,EKeys::Four);
        At(22.18f,[this](){bTestPointer=true; TestPointer=FVector2D(80,85);});
        Shot(22.41f,TEXT("Market.png"));
        At(22.86f,[this](){bTestPointer=false;});
    }
    Check(22.32f,TEXT("market reflects settled balance"),[Market,Paid](){return Market() && Paid();});
    Key(22.94f,EKeys::Left);
    Check(23.25f,TEXT("paid and in transit before final handoff"),[Orders,Paid,&Sim](){
        return Orders() && Paid() && !Sim.AtDestination();
    });
    Shot(23.42f,TEXT("Receipt.png"));
    Key(23.93f,EKeys::S);
    Check(24.23f,TEXT("cannot charge again"),[Orders,Paid](){return Orders() && Paid();});
    Key(24.39f,EKeys::N);
    Check(24.79f,TEXT("retired replay key preserves receipt and paid card"),[Orders,Paid](){
        return Orders() && Paid();
    });
}

void AVectraLab::TestOrder(bool bSkip)
{
    float PrepDelay=0.f;
    auto At=[this,&PrepDelay](float When,TFunction<void()> Fn){
        FTimerHandle Id;
        GetWorld()->GetTimerManager().SetTimer(Id,FTimerDelegate::CreateWeakLambda(this,MoveTemp(Fn)),When+PrepDelay,false);
    };
    auto Key=[this,&At](float Time,FKey K,float Duration=0.16f){
        At(Time,[this,K](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.f));});
        At(Time+Duration,[this,K](){PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Released,0.f));});
    };
    // Omit synchronous screenshot readbacks during profiling. Use world time to
    // measure the same actions at different frame rates, after initial loading.
    const bool bProfile = FParse::Param(FCommandLine::Get(), TEXT("VectraProfile"));
    if (bProfile)
    {
        At(2.f, [this](){ PlayerOwner->ConsoleCommand(TEXT("csvprofile start")); });
        At(82.65f, [this](){ PlayerOwner->ConsoleCommand(TEXT("csvprofile stop")); });
    }
    auto Shot=[&At,bProfile](float Time,FString Name){
        if (bProfile || FParse::Param(FCommandLine::Get(),TEXT("StudioWindow51"))) { return; }
        At(Time,[Name](){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false); });
    };
    auto Click=[this,&At](float Time,double X,double Y,float Hold=0.16f){
        At(Time,[this,X,Y](){ bTestPointer=true; TestPointer={X,Y}; bTestPress=true; bTestHeld=true; });
        At(Time+Hold,[this](){ bTestHeld=false; });
    };
    auto MovePointer=[this,&At](float Time,double X,double Y){
        At(Time,[this,X,Y](){ TestPointer=FVector2D(X,Y); });
    };
    auto& Sim=Mode->Simulation;
    const auto& Order=Sim.GetOrder();
    auto Passed=MakeShared<bool>(true);
    auto Check=[this,&At,Passed,&Sim,&Order](float Time,const TCHAR* Stage,TFunction<bool()> Expected){
        At(Time,[this,Passed,&Sim,&Order,Stage,Expected](){
            if (Expected()) return;
            *Passed=false;
            UE_LOG(LogTemp,Error,TEXT("Order path failed at %s (view %d, %d GB, stage %d, chips %d/%d, score %d)"),
                Stage,static_cast<int32>(View),Order.Lab.Board().MemoryGB,Sim.Fitted(),
                Sim.ChipsFitted(),Sim.ChipsRequired(),Order.Lab.LastScore());
        });
    };
    auto Face=[this,&At](float Time,float Yaw,float Pitch){
        At(Time,[this,Yaw,Pitch](){ if (Walker) Walker->SetLook(Yaw,Pitch); });
    };
    auto OnFoot=[this](double Y){
        if (!Walker || !Office || View!=EView::Walk || bSettings || PlayerOwner->GetViewTarget()!=Walker.Get())
            return false;
        const FVector Eye=Walker->EyeLocation()-Office->GetActorLocation();
        return FMath::Abs(Eye.X+185.)<31. && FMath::Abs(Eye.Y-Y)<32. && FMath::Abs(Eye.Z-165.)<1.;
    };
    // A seated chip and a part waiting in the tray are both visible. Confirm
    // each installed mesh is at its own socket, including on a cached build.
    auto MemoryMatches=[this](int Chips,bool InTray){
        const FVector2D Pads[]={{4.16,-1.29},{4.16,1.29},{-4.16,-1.29},{-4.16,1.29},
                                {-1.29,-4.16},{-1.29,4.16},{1.29,-4.16},{1.29,4.16}};
        if (MemoryBanks.Num()!=8) return false;
        for (int I=0; I<MemoryBanks.Num(); ++I)
        {
            const auto* Bank=MemoryBanks[I].Get();
            if (!Bank || Bank->IsVisible()!=(I<Chips || (I==Chips && InTray))) return false;
            const FVector Pos=Bank->GetRelativeLocation();
            if (I<Chips && !FVector2D(Pos.X,Pos.Y).Equals(Pads[I],0.1)) return false;
            if (I==Chips && InTray && Pos.Size2D()<=20.) return false;
        }
        return true;
    };
    auto BuildSample=[this,&Key,&Check,&Sim,&Order,MemoryMatches,&PrepDelay,&Click,bSkip](float Start,int Memory,int StartStep=1){
        const int Required=Memory/4;
        // GPU, one press per package, heatsink, fans. Stage stays at one
        // until the final memory package has actually been fitted.
        for (int Step=StartStep; Step<=Required+3; ++Step)
        {
            const float Time=Start+float(Step-StartStep)*0.40f;
            const int Chips=FMath::Min(Step-1,Required);
            const int Stage=Step<=Required ? 1 : Step-Required+1;
            if (Stage==3)
            {
                if (bSkip) Click(Time,1345,480); else Key(Time,EKeys::F);
                Check(Time+.25f,TEXT("reflow in progress before cooler"),[this,&Sim](){
                    return ReflowDesign==Sim.GetOrder().Lab.Selection() && Sim.Fitted()==2 && !Cooler->IsVisible();
                });
                Key(Time+3.45f,EKeys::F);
                Key(Time+3.87f,EKeys::F);
                Check(Time+4.13f,TEXT("padded memory and paste"),[this,&Sim](){
                    return !PreparingBoard() && Sim.Fitted()==2 && ThermalPaste->IsVisible() &&
                        HeatPads[Sim.ChipsRequired()-1]->IsVisible();
                });
                PrepDelay+=4.3f;
            }
            Key(Time,EKeys::F);
            Check(Time+0.26f,TEXT("fit component"),[this,&Sim,&Order,Stage,Memory,Chips,Required,MemoryMatches](){
                return View==EView::Lab && Order.Lab.Board().MemoryGB==Memory && Sim.Fitted()==Stage &&
                    Sim.ChipsRequired()==Required && Sim.ChipsFitted()==Chips && MemoryMatches(Chips,Stage==1) &&
                    !Sim.IsRunning() && !Sim.HasResult() && Order.Lab.LastScore()==0 &&
                    !Sim.WasTested(Order.Lab.Selection());
            });
        }
    };

    Check(0.45f,TEXT("walk on launch"),[this](){
        return View==EView::Walk && !bTitle && Walker && Office &&
            (Walker->EyeLocation()-Office->GetActorLocation()).Equals(FVector(-295.,-32.,165.),2.);
    });
    // Earn each prior tier through the public simulation commands. The Walk
    // route separately covers checkout, unloading, and accepting via Mail.
    const int Tier=bSkip ? 2 : 1;
    const int Balance=bSkip ? 482 : 342;
    Check(.50f,TEXT("fresh company"),[this,&Sim](){
        return bAutomated && ActiveSlot==INDEX_NONE && Sim.Tier()==0 &&
            Sim.Kit()==Vectra::EKit::Empty && Sim.Cash()==750;
    });
    Check(.82f,TEXT("earn contract and obtain paid kit"),[&Sim,Tier,Balance](){
        using Vectra::FCompanySimulation;
        for (int I=0; I<=Tier; ++I)
        {
            if (Sim.Tier()!=I || Sim.GetOrder().Lab.Selection()!=I || !Sim.BuyKit(Sim.Revision())) return false;
            Sim.Advance(FCompanySimulation::DeliverySeconds);
            if (!Sim.Unpack(Sim.Revision()) || !Sim.TakeKit(Sim.Revision()) || !Sim.SetDown(Sim.Revision())) return false;
            if (I==Tier) break;
            if (Sim.Select(I+1,Sim.Revision())) return false;
            while (!Sim.Assembled()) if (!Sim.FitNext(Sim.Revision())) return false;
            if (!Sim.StartBenchmark(Sim.Revision())) return false;
            Sim.Advance(FCompanySimulation::BenchmarkSeconds);
            if (!Sim.MeetsSpec() || !Sim.LiftCard(Sim.Revision()) || !Sim.PackCard(Sim.Revision()) ||
                !Sim.PrintLabel(Sim.Revision()) || !Sim.TakeLabel(Sim.Revision()) || !Sim.ApplyLabel(Sim.Revision()) ||
                !Sim.TakeParcel(Sim.Revision()) || !Sim.StageBox(Sim.Revision()) || !Sim.SchedulePickup(Sim.Revision()))
                return false;
            Sim.Advance(FCompanySimulation::PickupSeconds);
            if (Sim.Cash()!=(I==0 ? 898 : 1082) || Sim.BeginNextOrder(Sim.Revision())) return false;
            Sim.Advance(float(FCompanySimulation::TransitDuration));
            if (!Sim.CanBeginNextOrder() || !Sim.BeginNextOrder(Sim.Revision())) return false;
        }
        return Sim.Kit()==Vectra::EKit::AtBench && Sim.Cash()==Balance && Sim.Required(2)==4+2*Tier &&
            Sim.PartsCost()==512+44*Tier && !Sim.HasResult() && !Sim.WasTested(0) && !Sim.WasTested(1);
    });
    // Both variants walk from the PC through the doorway to the bench.
    // The skip route uses pointer controls and ships a different sample.
    if (!bSkip) Shot(0.60f,TEXT("Opening.png"));
    Key(0.95f,EKeys::W,0.56f);
    Check(1.75f,TEXT("approach order desk"),[OnFoot](){return OnFoot(-32.);});
    Key(1.85f,EKeys::E);
    Check(2.65f,TEXT("start at apartment desktop"),[this](){return View==EView::Desk && bDesktop;});
    Shot(2.82f,TEXT("Desk.png"));
    if (bSkip) { Click(3.26f,193,487); } else { Key(3.26f,EKeys::Three); }
    auto UntestedDesk=[this,&Sim,Balance](){
        return View==EView::Desk && !bDesktop && bOrdersTab && !bSupplierTab && !bSettings &&
            !Sim.HasResult() && Sim.Dispatch()==Vectra::EDispatch::Bench && Sim.Cash()==Balance;
    };
    Key(3.55f,EKeys::P);
    Check(3.78f,TEXT("block label before packing"),UntestedDesk);
    Key(3.81f,EKeys::L);
    Check(4.09f,TEXT("block L from PC"),UntestedDesk);
    Key(4.21f,EKeys::Tab);
    Check(4.51f,TEXT("block Tab at PC"),UntestedDesk);
    Key(4.60f,EKeys::Escape); // Close Orders.
    Key(4.86f,EKeys::Escape); // Stand from desktop.
    Check(5.25f,TEXT("stand at PC"),[OnFoot](){return OnFoot(-32.);});
    Face(5.30f,90.f,0.f);
    Key(5.50f,EKeys::W,2.42f);
    Check(6.85f,TEXT("cross doorway to bench"),[OnFoot](){return OnFoot(232.);});
    Check(8.15f,TEXT("reach bench"),[OnFoot](){return OnFoot(460.);});
    Face(8.26f,0.f,-25.f);
    Key(8.45f,EKeys::E);
    auto AtBench=[this](){
        return View==EView::Lab && !bSettings && GetWorld()->GetTimeSeconds()>=StationReadyAt;
    };
    Check(9.25f,TEXT("enter workbench"),AtBench);
    Key(9.38f,bSkip ? EKeys::Two : EKeys::D);
    Check(9.66f,TEXT("start comparison on 24 GB"),[AtBench,&Order](){
        return AtBench() && Order.Lab.Board().MemoryGB==24;
    });
    Key(9.80f,EKeys::Tab);
    Check(10.10f,TEXT("block Tab at bench"),AtBench);
    Click(10.30f,455,389,0.38f);
    MovePointer(10.50f,602,290);
    Check(10.85f,TEXT("turn and tilt board"),[this,AtBench](){
        return AtBench() && FMath::IsNearlyEqual(Turn,51.45f,0.1f) && FMath::IsNearlyEqual(Tilt,18.81f,0.1f) &&
            Pivot && Pivot->GetUpVector().Z>0.93 && Pivot->GetUpVector().Z<0.96;
    });
    Shot(10.95f,TEXT("Tilt.png"));
    if (bSkip) { Click(11.45f,334,824); } else { Key(11.45f,EKeys::R); }
    Key(11.80f,EKeys::SpaceBar);
    Check(12.07f,TEXT("reset both axes and block unfinished benchmark"),[this,&Sim](){
        return Turn==0 && Tilt==0 && Pivot && Pivot->GetUpVector().Z>0.999 &&
            Sim.Fitted()==0 && !Sim.IsRunning() && !Sim.HasResult();
    });

    // Drop just outside the board, then drag the same GPU onto it. Neither
    // the initial press nor hovering over a valid target should install it.
    Click(12.23f,1345,405,0.44f);
    MovePointer(12.44f,1040,650);
    Check(12.56f,TEXT("hold GPU off board"),[this](){return bHoldingPart && PartPointer.X==1040;});
    Check(12.92f,TEXT("cancel part drag"),[this,&Sim](){
        return !bHoldingPart && !bPartLatched && Sim.Fitted()==0;
    });
    Click(13.10f,1345,405,1.00f);
    MovePointer(13.34f,580,440);
    Check(13.55f,TEXT("hold GPU over board"),[this,&Sim](){
        return bHoldingPart && Sim.Fitted()==0 && Turn==0;
    });
    Shot(13.63f,TEXT("Dragging.png"));
    Check(14.31f,TEXT("drop GPU"),[this,&Sim](){
        return !bHoldingPart && !bPartLatched && Sim.Fitted()==1 && Sim.ChipsFitted()==0 && Turn==0 && Tilt==0;
    });

    // Releasing a memory chip at a later socket must not consume it. Drag
    // it to the first pad, undo just that package, then retry by two clicks.
    Click(14.50f,1345,405,0.44f);
    MovePointer(14.71f,608,514);
    Check(14.83f,TEXT("hold chip at later socket"),[this](){return bHoldingPart && PartPointer.Y==514;});
    auto NoChips=[this,&Sim,MemoryMatches](){
        return !bHoldingPart && !bPartLatched && Sim.Fitted()==1 && Sim.ChipsFitted()==0 &&
            Sim.ChipsRequired()==6 && MemoryMatches(0,true);
    };
    Check(15.17f,TEXT("reject out-of-order memory pad"),NoChips);
    Click(15.32f,1345,405,1.05f);
    MovePointer(15.57f,561,355);
    Check(15.82f,TEXT("hover over first memory pad"),[this,&Sim](){
        return bHoldingPart && Sim.Fitted()==1 && Sim.ChipsFitted()==0;
    });
    Shot(15.91f,TEXT("Chip.png"));
    auto FirstChip=[this,&Sim,MemoryMatches](){
        return !bHoldingPart && !bPartLatched && Sim.Fitted()==1 && Sim.ChipsFitted()==1 &&
            MemoryMatches(1,true) && Turn==0 && Tilt==0;
    };
    Check(16.61f,TEXT("drop first chip"),FirstChip);
    Key(16.79f,EKeys::U);
    Check(17.07f,TEXT("undo chip without removing GPU"),NoChips);
    Click(17.22f,1345,405);
    MovePointer(17.52f,561,355);
    Check(17.65f,TEXT("pick memory by click"),[this,&Sim](){return bPartLatched && Sim.ChipsFitted()==0;});
    Click(17.79f,561,355);
    Check(18.06f,TEXT("place memory by click"),FirstChip);
    BuildSample(18.22f,24,3);
    // Connecting the completed card is a separate action. The automated
    // clock advances a full load test in 1.8 seconds of world time.
    auto Fasten=[this,&Click,&Key,&Check,&Sim,bSkip](float Time){
        if (bSkip) { Click(Time,1345,462); } else { Key(Time,EKeys::F); }
        Check(Time+0.33f,TEXT("fastening does not connect the rig"),[this,&Sim](){
            return View==EView::Lab && Sim.Assembled() && !bRigConnected && !Sim.IsRunning() && !Sim.HasResult();
        });
    };
    auto Connect=[this,&Click,&Key,&Check,&Sim,bSkip](float Time){
        if (bSkip) { Click(Time,1345,460); } else { Key(Time,EKeys::F); }
        Check(Time+0.27f,TEXT("connect test rig"),[this,&Sim](){
            return View==EView::Lab && IsSecured() && bRigConnected && Sim.Assembled() && !Sim.IsRunning() && !Sim.HasResult();
        });
    };
    auto StartRun=[this,&Click,&Key,&Check,&Sim,bSkip](float Time){
        if (bSkip) { Click(Time,1345,460); } else { Key(Time,EKeys::SpaceBar); }
        Check(Time+0.70f,TEXT("monitor under load"),[this,&Sim](){
            return View==EView::Test && GetWorld()->GetTimeSeconds()>=StationReadyAt &&
                Sim.IsRunning() && Sim.Progress()>0.f && !Sim.HasResult();
        });
    };
    Key(21.02f,EKeys::SpaceBar);
    Check(21.29f,TEXT("block disconnected benchmark"),[this,&Sim](){
        return View==EView::Lab && Sim.Assembled() && !bRigConnected && !Sim.IsRunning() && !Sim.HasResult();
    });
    Fasten(21.44f);
    Connect(22.74f);
    StartRun(23.16f);
    Shot(24.09f,TEXT("Benchmark.png"));
    Check(25.36f,TEXT("24 GB monitor result"),[this,&Sim,&Order](){
        return View==EView::Test && Sim.HasResult() && !Sim.WasTested(0) && Sim.WasTested(1) &&
            !Sim.WasTested(2) && Order.Lab.LastScore()==20160;
    });
    Shot(25.46f,TEXT("Result.png"));
    auto Mounted=[&Order](){
        return Order.HasReference() && Order.Reference().MemoryGB==24 && Order.Reference().Score==20160;
    };
    if (bSkip)
    {
        Key(26.00f,EKeys::B);
        Check(26.70f,TEXT("leave monitor for bench"),AtBench);
        Click(26.75f,1345,623);
    }
    else
    {
        Key(26.00f,EKeys::M);
        Check(26.32f,TEXT("pin result at monitor"),Mounted);
        Key(26.42f,EKeys::B);
    }
    Check(27.15f,TEXT("bench with reference"),[AtBench,Mounted](){return AtBench() && Mounted();});
    Click(27.30f,1474,125);
    if (!bSkip)
    {
        Check(27.60f,TEXT("32 GB still locked on second job"),[&Sim,&Order,Mounted](){
            return Sim.Tier()==1 && Sim.MeetsSpec() && Order.Lab.Board().MemoryGB==24 &&
                Order.Lab.LastScore()==20160 && Mounted();
        });
        Key(27.78f,EKeys::One);
        Check(28.08f,TEXT("select smaller comparison card"),[&Sim,&Order](){
            return Order.Lab.Board().MemoryGB==16 && !Sim.HasResult() && Sim.Fitted()==0;
        });
        BuildSample(28.23f,16);
        // Start on the far corner, then take the opposite screw. Keep
        // each physical stroke distinct, including the reverse trip.
        Click(31.02f,904,282);
        Check(31.59f,TEXT("start on opposite corner"),[this](){
            return ScrewCount[0]==1 && (ScrewOrder[0]&3)==1 && DriverStart<0. && !bRigConnected;
        });
        Click(31.77f,225,496);
        Check(32.34f,TEXT("opposite pair in player order"),[this](){
            return ScrewCount[0]==2 && (ScrewOrder[0]&15)==1 && DriverStart<0. && !bRigConnected;
        });
        Key(32.48f,EKeys::U);
        const auto Removing=[this,&Sim](int Corner,int Left){
            return BenchDriver && BenchDriver->IsVisible() && DriverStart>=0. && ScrewCount[0]==Left &&
                FVector::Dist2D(BenchDriver->GetRelativeLocation(),ScrewPosition(Corner))<.1 && Sim.Fitted()==4;
        };
        Check(32.61f,TEXT("back out the near corner first"),[Removing](){return Removing(0,2);});
        // Sample the settled second contact, after the .31 phase travel and one HUD frame.
        Check(32.86f,TEXT("finish on the chosen first screw"),[Removing](){return Removing(1,1);});
        Check(33.04f,TEXT("fans stay seated after releasing both screws"),[this,&Sim](){
            return !ScrewCount[0] && DriverStart<0. && Sim.Fitted()==4;
        });
        PrepDelay+=1.24f;
    }
    else
    {
        Check(27.57f,TEXT("fresh 32 GB"),[this,&Sim,&Order](){
            return !bRigConnected && Order.Lab.Board().MemoryGB==32 && Sim.Fitted()==0 && Sim.ChipsFitted()==0 &&
                !Sim.HasResult() && !Sim.WasTested(2) && !Order.Lab.LastScore();
        });
        BuildSample(27.70f,32);
    }
    Fasten(32.11f);
    Connect(33.41f);
    StartRun(33.85f);
    Click(34.84f,1210,605); // Frame rate is the fourth telemetry tile.
    Check(35.16f,TEXT("select frame rate by pointer"),[this](){return View==EView::Test && PlotIndex==2;});
    Key(35.23f,EKeys::Up);
    Check(35.50f,TEXT("switch to temperature by keyboard"),[this](){return PlotIndex==1;});
    Key(35.59f,EKeys::Up);
    MovePointer(35.63f,696,395);
    Shot(35.86f,TEXT("History.png"));
    Check(35.99f,TEXT("second monitor result"),[this,bSkip,&Sim,&Order](){
        return View==EView::Test && PlotIndex==0 && Sim.HasResult() && Sim.WasTested(bSkip ? 2 : 0) &&
            Order.Lab.LastScore()==(bSkip ? 21010 : 18450) && Sim.MeetsSpec()==bSkip;
    });
    Key(36.11f,EKeys::B);
    Check(36.86f,TEXT("compare to 24 GB pin"),[this,bSkip,&Sim,&Order,Mounted](){
        return View==EView::Lab && Sim.HasResult() && Mounted() &&
            Order.Lab.LastScore()-Order.Reference().Score==(bSkip ? 850 : -1710);
    });
    Shot(37.04f,TEXT("Compare.png"));
    if (!bSkip)
    {
        // A genuine result is still below the customer's specification.
        // E on this board must reopen the workbench without taking the card.
        Key(37.56f,EKeys::Escape);
        Check(38.20f,TEXT("stand beside insufficient sample"),[OnFoot,&Sim](){
            return OnFoot(460.) && Sim.HasResult() && !Sim.MeetsSpec();
        });
        Face(38.40f,0.f,-28.f);
        Key(38.66f,EKeys::E);
        Check(39.54f,TEXT("cannot ship smaller sample"),[AtBench,&Sim](){
            return AtBench() && Sim.Dispatch()==Vectra::EDispatch::Bench && !Sim.MeetsSpec() &&
                Sim.HasResult() && Sim.Cash()==342 && Sim.CompanyValue()==898;
        });
        Key(39.90f,EKeys::Three);
        Check(40.23f,TEXT("32 GB remains locked by key"),[AtBench,&Order,&Sim](){
            return AtBench() && Sim.HasResult() && Order.Lab.Board().MemoryGB==16 && !Sim.WasTested(2);
        });
        Key(42.10f,EKeys::T);
        Check(43.00f,TEXT("review below-spec test"),[this,&Sim](){
            return View==EView::Test && !Sim.IsRunning() && Sim.HasResult() && !Sim.MeetsSpec();
        });
        Key(43.35f,EKeys::B);
        Check(44.12f,TEXT("return from below-spec history"),AtBench);
        Key(45.00f,EKeys::Two);
        Check(45.45f,TEXT("recover qualifying design"),[AtBench,&Sim,Mounted](){
            return AtBench() && Sim.MeetsSpec() && Mounted() && Sim.ChipsFitted()==6;
        });
        Key(46.15f,EKeys::One);
    }
    else
    {
        Key(37.56f,EKeys::One);
        Check(37.82f,TEXT("fresh 16 GB"),[this,&Sim,&Order](){
            return !bRigConnected && Order.Lab.Board().MemoryGB==16 && Sim.Fitted()==0 && Sim.ChipsFitted()==0 &&
                !Sim.HasResult() && !Sim.WasTested(0) && !Order.Lab.LastScore();
        });
        BuildSample(37.96f,16);
        Fasten(40.76f);
        Connect(42.06f);
        StartRun(42.49f);
        // Return to the bench while under load, then interrupt the 16 GB run
        // with a tested sample. Check both sides of the original finish time.
        Key(43.24f,EKeys::B);
        Check(43.88f,TEXT("bench under load"),[AtBench,&Sim](){
            return AtBench() && Sim.IsRunning() && Sim.Progress()>0.f && !Sim.HasResult();
        });
        Key(43.95f,EKeys::Three);
        auto Cancelled=[this,&Sim,&Order](){
            return View==EView::Lab && !bRigConnected && !Sim.IsRunning() && Sim.HasResult() && Sim.Fitted()==4 &&
                Order.Lab.Board().MemoryGB==32 && Order.Lab.LastScore()==21010 &&
                !Sim.WasTested(0) && Sim.WasTested(1) && Sim.WasTested(2);
        };
        Check(44.17f,TEXT("recall cancels pending run"),Cancelled);
        Check(44.84f,TEXT("no late result on recalled card"),Cancelled);
        Key(45.00f,EKeys::One);
        Check(45.30f,TEXT("cancelled card has no score"),[this,&Sim,&Order](){
            return !bRigConnected && Order.Lab.Board().MemoryGB==16 && Sim.Fitted()==4 && !Sim.HasResult() &&
                !Sim.IsRunning() && Order.Lab.LastScore()==0 && !Sim.WasTested(0);
        });
        Connect(45.56f);
        StartRun(46.00f);
        Check(48.16f,TEXT("16 GB monitor result"),[this,&Sim,&Order](){
            return View==EView::Test && Sim.HasResult() && Sim.WasTested(0) && Order.Lab.LastScore()==18450;
        });
        Key(48.32f,EKeys::B);
    }
    // Check the visible memory groups as well as the saved score. A stale
    // 32 GB mesh must not remain on the bench after recalling a smaller card.
    auto PartsMatch=[this,&Sim,MemoryMatches](int Chips,bool WithFans){
        if (!GpuDie || !GpuDie->IsVisible() || !Cooler || !Cooler->IsVisible() ||
            !Shroud || !Shroud->IsVisible()) return false;
        // Undo moves the shroud back to the parts tray instead of hiding it.
        const double Offset=Shroud->GetRelativeLocation().Size2D();
        if (WithFans ? Offset>=0.1 : Offset<=20.) return false;
        return Sim.ChipsRequired()==Chips && Sim.ChipsFitted()==Chips && MemoryMatches(Chips,false);
    };
    // Unplugging preserves the live result. Starting a reverse stroke breaks
    // the seal in either motion mode, retaining only the historical score.
    const auto Sample16=[AtBench,&Sim,&Order,PartsMatch,Mounted,Balance,bSkip](bool Sealed){
        const auto Record=Sim.Snapshot();
        return AtBench() && PartsMatch(4,true) && Sim.Fitted()==4 && !Sim.IsRunning() &&
            Order.Lab.Selection()==0 && Order.Lab.Board().MemoryGB==16 && Sim.WasTested(0) &&
            Record.Scores[0]==18450 && Record.ResultValid[0]==Sealed && Sim.HasResult()==Sealed &&
            Order.Lab.LastScore()==(Sealed ? 18450 : 0) && !Sim.MeetsSpec() && !Sim.CertifiedPremium() &&
            Mounted() && Record.Scores[1]==20160 && Record.ResultValid[1] &&
            Sim.Cash()==Balance && Sim.CompanyValue()==(bSkip ? 1082 : 898) &&
            Order.UnitPrice(Record.Scores[0])==660 && Sim.ProjectedProfit(0)==(bSkip ? 60 : 104);
    };
    const auto Complete16=[Sample16](){return Sample16(true);};
    // Returning from the monitor leaves the rig attached. Reselecting an
    // earlier sample does not. Neither path may remove fans with screws in.
    const auto Loose16=[this,Sample16](){
        return Sample16(false) && !bRigConnected && !IsSecured() && !ScrewCount[0] &&
            DriverStart<0. && ScrewCount[1]==4;
    };
    if (bSkip)
    {
        Check(49.06f,TEXT("16 GB result on connected rig"),[this,Complete16](){
            return Complete16() && bRigConnected && IsSecured() && DriverStart<0.;
        });
        Click(49.23f,538,824);
        Check(49.55f,TEXT("unplug without turning screws"),[this,Complete16](){
            return Complete16() && !bRigConnected && IsSecured() && DriverStart<0.;
        });
        Click(49.73f,538,824);
        Click(50.07f,538,824); // Another undo during travel must not lift the shroud.
        Check(50.26f,TEXT("back out opposite pairs with fans seated"),[this,Sample16](){
            return Sample16(false) && !bRigConnected && DriverStart>=0. && ScrewCount[0]==2 &&
                BenchDriver && BenchDriver->IsVisible();
        });
        Check(50.78f,TEXT("all four fasteners released before removal"),Loose16);
        PrepDelay+=1.75f;
    }
    else
    {
        // Use Preferences in the gap after the last selection. Restore the
        // original motion setting before the rest of the physical handoff.
        Key(46.57f,EKeys::F10);
        Key(46.96f,EKeys::R);
        Key(47.33f,EKeys::F10);
        Check(47.62f,TEXT("recalled 16 GB disconnected but still secured"),[this,Complete16](){
            return Complete16() && bReducedMotion && !bRigConnected && IsSecured() && DriverStart<0.;
        });
        Key(47.79f,EKeys::U);
        Check(48.01f,TEXT("reduced motion releases screws without removing fans"),[this,Loose16](){
            return bReducedMotion && Loose16();
        });
        Key(48.14f,EKeys::F10);
        Key(48.49f,EKeys::R);
        Key(48.84f,EKeys::F10);
        Check(49.06f,TEXT("restore motion with 16 GB history intact and retest required"),[this,Loose16](){
            return !bReducedMotion && Loose16();
        });
    }
    if (bSkip) { Click(49.23f,538,824); } else { Key(49.23f,EKeys::U); }
    Check(49.51f,TEXT("removing fans hides score"),[this,&Sim,&Order,PartsMatch](){
        return !bRigConnected && !ScrewCount[0] && DriverStart<0. && PartsMatch(4,false) && Sim.Fitted()==3 &&
            !Sim.HasResult() && !Sim.IsRunning() && Sim.WasTested(0) &&
            Order.Lab.Board().MemoryGB==16 && Order.Lab.LastScore()==0 && Order.Reference().Score==20160;
    });
    Key(49.71f,EKeys::F);
    Check(49.99f,TEXT("refitted fans need retest but retain history"),[this,&Sim,&Order,PartsMatch,AtBench,Balance](){
        return AtBench() && !bRigConnected && !IsSecured() && !ScrewCount[0] && DriverStart<0. &&
            ScrewCount[1]==4 && PartsMatch(4,true) && Sim.Fitted()==4 && !Sim.HasResult() &&
            !Sim.MeetsSpec() && !Sim.CertifiedPremium() && Sim.WasTested(0) && Order.Lab.LastScore()==0 &&
            Order.Lab.Board().MemoryGB==16 && Sim.Cash()==Balance && Order.Reference().Score==20160;
    });

    // The unchanged pinned design still has its certified result.
    MovePointer(50.16f,12,12);
    Key(50.29f,bSkip ? EKeys::Three : EKeys::Two);
    Check(50.61f,TEXT("restore completed sample"),[this,bSkip,&Sim,&Order,PartsMatch](){
        return View==EView::Lab && PartsMatch(bSkip ? 8 : 6,true) && Sim.Fitted()==4 && Sim.HasResult() && !Sim.IsRunning() &&
            Sim.WasTested(0) && Sim.WasTested(1) && Sim.WasTested(2)==bSkip && Sim.MeetsSpec() &&
            Order.Lab.Board().MemoryGB==(bSkip ? 32 : 24) && Order.Lab.LastScore()==(bSkip ? 21010 : 20160) &&
            Sim.ProjectedProfit(Sim.Tier())==(bSkip ? 170 : 184);
    });
    Shot(50.84f,TEXT("Recalled.png"));
    // The last live test was 16 GB. T must open the selected 32 GB result
    // without starting another run or replacing the 24 GB reference.
    if (bSkip)
    {
        Key(51.26f,EKeys::T);
        Check(51.94f,TEXT("view cached monitor result"),[this,&Sim,&Order,Mounted](){
            return View==EView::Test && GetWorld()->GetTimeSeconds()>=StationReadyAt &&
                !Sim.IsRunning() && Sim.HasResult() && Order.Lab.Board().MemoryGB==32 &&
                Order.Lab.LastScore()==21010 && Mounted();
        });
    }
    else
    {
        // The player may still return to the mat before committing the card.
        Key(51.28f,EKeys::Escape);
        Check(51.86f,TEXT("stand before revisiting"),[OnFoot](){return OnFoot(460.);});
        Face(51.91f,0.f,-28.f);
        Key(52.04f,EKeys::R);
        Check(52.84f,TEXT("revisit tested design before lifting"),[AtBench,&Sim,&Order,Mounted,PartsMatch](){
            return AtBench() && Sim.Dispatch()==Vectra::EDispatch::Bench && Sim.HasResult() &&
                !Sim.IsRunning() && Order.Lab.LastScore()==20160 && Mounted() && PartsMatch(6,true);
        });
    }
    Key(52.96f,EKeys::Escape);
    Check(53.52f,TEXT("stand at bench"),[OnFoot](){return OnFoot(460.);});
    Face(53.56f,0.f,-28.f);
    Key(53.74f,EKeys::E);
    Check(54.09f,TEXT("lift tested card without cloning pinned sample"),[this,bSkip,&Sim,Mounted,OnFoot](){
        return OnFoot(460.) && Mounted() && Sim.Dispatch()==Vectra::EDispatch::Carrying &&
            ShippedPropsMatch(bSkip ? 8 : 6);
    });
    Face(54.20f,-90.f,0.f);
    Key(54.35f,EKeys::W,2.42f);
    Check(55.70f,TEXT("carry through doorway to PC"),[OnFoot](){return OnFoot(196.);});
    Check(57.06f,TEXT("return to apartment desk"),[OnFoot](){return OnFoot(-32.);});
    TestDispatch(57.26f+PrepDelay,true,bSkip,Passed);
    At(83.65f,[Passed](){
        if (*Passed) { UE_LOG(LogTemp,Display,TEXT("VECTRA_ORDER_PASS")); }
        FPlatformMisc::RequestExit(false);
    });
}
#endif
