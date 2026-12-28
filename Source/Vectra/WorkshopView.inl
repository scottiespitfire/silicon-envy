// In-world Workshop. Selection only changes the preview. The individual order
// buttons and the first unpaid line still follow the equipment catalog order.
const VectraUI::FStudioUI WorkUI(Canvas,Left,Top,Scale);
const auto& Gear=Sim.Equipment();
const auto& Catalog=Vectra::EquipmentCatalog;
const int32 WorkJob=Sim.JobIndex();
constexpr int32 GearTotal=int32(Vectra::EquipmentCount);
const int32 ShopArrivals=WaitingEquipment.Ready(Sim.ElapsedSeconds());
const bool GearWaiting=WaitingEquipment.Mask!=0;
const bool GearInTransit=GearWaiting && WaitingEquipment.Due>Sim.ElapsedSeconds();
const bool HasPrinter=Gear.Has(Vectra::EquipPrinter);
const bool BoxedPrinter=WaitingEquipment.Has(Vectra::EquipPrinter);
const bool BoxedBench=WaitingEquipment.Has(Vectra::EquipBench);
const bool BenchPlaced=Gear.Has(Vectra::EquipBench) && !BoxedBench;
const bool PendingBuildGear=(WaitingEquipment.Mask & ((1<<Vectra::EquipPrinter)-1))!=0;
const bool ReadyShop=Gear.BuildReady() && !PendingBuildGear;
const bool ManagePairs=HasOffers && (Sim.Pairs().Active!=INDEX_NONE || Sim.Pairs().Completed()>0 || (ReadMail&CustomerBit));
const FString InstallKey=Walker->Bindings.Label(EKeys::E);
const FString ArrangeKey=Walker->Bindings.Label(EKeys::B);
const TCHAR* ArrangeToolsKey=Walker->Bindings.Key(EKeys::B)==EKeys::K ? TEXT("Tab") : TEXT("K");
const auto ShopChip=Swatch(0x243634);
const auto ShopPaper=Swatch(0x141F21);
const auto ShopSoft=StudioMuted;
const auto ShopLime=StudioLime;
const auto DimLine=StudioRule;
const auto PhaseFor=[](int32 Item) { return Item<Vectra::EquipMat ? 0 : Item<Vectra::EquipPrinter ? 1 : 2; };
constexpr int32 ShopStarts[]={Vectra::EquipBench,Vectra::EquipMat,Vectra::EquipPrinter,Vectra::EquipmentCount};
static const TCHAR* const ShopPhases[]={TEXT("Set up the test station"),TEXT("Assemble the card"),TEXT("Ship the order")};
const int32 ProvenStudies=Vectra::VisualTier(Sim);
const bool StudiesHot=Over(546,54,282,46);
WorkUI.Chip(546,54,282,46,StudiesHot ? DimLine : ShopChip,7);
WorkUI.Type(TEXT("R   MARKET STUDIES   ")+Digits(ProvenStudies)+TEXT("/3"),687,77,20,ShopLime,600,.5f,258);
if ((Click && StudiesHot) || Pressed(EKeys::R))
{
    OpenPage(4);
    VisualStudy=FMath::Max(1,ProvenStudies);
    return;
}

// Choose a phase without purchasing anything. A phase with all items paid
// points to its first box still waiting for placement, then its first item.
const bool GearUp51=Pressed(EKeys::Up), GearDown51=Pressed(EKeys::Down);
bool GearNav51=GearUp51 || GearDown51 || (ReadyShop && Pressed(EKeys::C));
if (GearUp51) GearRow=FMath::Max(0,GearRow-1);
if (GearDown51) GearRow=FMath::Min(GearTotal-1,GearRow+1);
const auto PhaseHot=[&](int32 Phase) { return Over(116,511.f+Phase*54.f,414,49); };
const FKey PhaseKeys[]={EKeys::One,EKeys::Two,EKeys::Three};
for (int32 Phase=0;Phase<3;++Phase)
{
    if (!Pressed(PhaseKeys[Phase]) && !(Click && PhaseHot(Phase))) continue;
    GearNav51=true;
    GearRow=ShopStarts[Phase];
    bool ChoseBox=false;
    for (int32 I=ShopStarts[Phase];I<ShopStarts[Phase+1];++I)
    {
        if (!Gear.Has(I)) { GearRow=I; break; }
        if (!ChoseBox && WaitingEquipment.Has(I)) { GearRow=I; ChoseBox=true; }
    }
    Cue(Vectra::UiNavigate);
    break;
}
const int32 ShopPhase=PhaseFor(GearRow);
Box(80,109,1440,685,Graphite);
Box(80,109,486,685,ShopPaper);

// Mail opens a draft. Only the parts order commits the buyer and components.
const TCHAR* ShopState=HasReply ? TEXT("APPROVED") : Sim.BuyerTesting() ? TEXT("BUYER TESTING") :
    Paid ? TEXT("IN TRANSIT") : Purchased ? TEXT("COMMITTED") : TEXT("DRAFT");
WorkUI.Type(DeskRecipient+TEXT("  /  ")+GB(Sim.Capacity(WorkJob)),116,151,28,White,700,0,265);
WorkUI.Type(ShopState,530,151,17,ShopLime,600,1,142);
const int32 ShopReceipt=Sim.PriceFor(WorkJob)+(Paid ? Sim.CraftPremium(WorkJob) : Sim.CertifiedPremium());
const int32 ShopMaterials=Sim.ProductCost(WorkJob);
const auto ShopFigure=[&](float X,const TCHAR* Caption,int32 Amount,FLinearColor Tint)
{
    WorkUI.Body(Caption,X,195,19,ShopSoft,0,123);
    WorkUI.Type(Money(Amount),X,225,25,Tint,500,0,123);
};
ShopFigure(116,Purchased ? TEXT("Parts paid") : TEXT("Parts"),ShopMaterials,White);
ShopFigure(258,Paid ? TEXT("Paid at pickup") : TEXT("At pickup"),ShopReceipt,White);
ShopFigure(404,TEXT("Card profit"),ShopReceipt-ShopMaterials,ShopLime);
WorkUI.Line(116,253,530,253,DimLine);
#include "WorkshopExamples.inl"
WorkUI.Type(UTF8_TO_TCHAR(Catalog[GearRow].Name),116,453,23,White,600,0,406);
WorkUI.Body(UTF8_TO_TCHAR(Catalog[GearRow].Spec),116,482,19,ShopSoft,0,414);
for (int32 Phase=0;Phase<3;++Phase)
{
    const float Y=511.f+Phase*54.f;
    const bool FocusedPhase=ShopPhase==Phase;
    int32 DueNow=0,SetupBoxes=0;
    for (int32 I=ShopStarts[Phase];I<ShopStarts[Phase+1];++I)
    {
        if (!Gear.Has(I)) DueNow+=Catalog[I].Price;
        if (WaitingEquipment.Has(I)) ++SetupBoxes;
    }
    if (FocusedPhase || PhaseHot(Phase))
        WorkUI.Field(116,Y,414,49,FocusedPhase ? ShopLime : ShopSoft,ShopChip,FocusedPhase);
    WorkUI.Type(Digits(Phase+1),135,Y+24,19,FocusedPhase ? ShopLime : ShopSoft);
    WorkUI.Body(ShopPhases[Phase],166,Y+24,21,White,0,248);
    WorkUI.Type(DueNow ? Money(DueNow)+TEXT(" left") : FString(SetupBoxes ? TEXT("Paid") : TEXT("Installed")),
        514,Y+24,17,DueNow || SetupBoxes ? ShopSoft : ShopLime,500,1,96);
}

FString WorkshopGoal;
if (ManagePairs && Sim.Pairs().Completed()>=Sim.Pairs().MaxOrders)
    WorkshopGoal=TEXT("All pairs shipped. See the receipt in Orders.");
else if (ManagePairs && Sim.Pairs().Active==INDEX_NONE)
    WorkshopGoal=TEXT("Review pair contracts in Orders.");
else if (WaitingEquipment.Held) WorkshopGoal=InstallKey+TEXT("  Quick setup    /    ")+ArrangeKey+TEXT("  Position");
else if (ShopArrivals) WorkshopGoal=TEXT("Esc twice to stand. ")+InstallKey+TEXT(" takes a box at the door.");
else if (!Gear.Has(Vectra::EquipBench))
    WorkshopGoal=GearRow==Vectra::EquipPrinter && !HasPrinter ? TEXT("Order now or wait until shipping.") : TEXT("Buy the bench to unlock the tools.");
else if (!Gear.BuildReady()) WorkshopGoal=TEXT("Buy the test PC and tools in any order.");
else if (PendingBuildGear) WorkshopGoal=BoxedBench ? TEXT("Set up the bench first, then its tools.") :
    TEXT("Place the tools on your bench when they arrive.");
else if (!HasPrinter && Purchased) WorkshopGoal=TEXT("Buy the printer here before shipping.");
else if (BoxedPrinter && Stage==EDispatch::Packed) WorkshopGoal=TEXT("Install the printer beside your home PC.");
else if (HasReply)
    WorkshopGoal=Sim.CanBeginNextOrder() ? TEXT("Review the ")+GB(Sim.Capacity(WorkJob+1))+TEXT(" offer in Mail.") : OrderNotice;
else if (!Purchased)
    WorkshopGoal=Sim.CartReady() ? FString(TEXT("Checkout in Browser locks this buyer.")) :
        TEXT("Order ")+GB(Sim.Capacity(WorkJob))+TEXT(" parts for ")+DeskBuyer+TEXT(".");
else if (Stage==EDispatch::Carrying) WorkshopGoal=TEXT("Pack the card beside the home PC.");
else if (Stage==EDispatch::Staged) WorkshopGoal=TEXT("Book the courier in Orders.");
else if (Kit==EKit::Delivered) WorkshopGoal=TEXT("Unpack the box at the front door.");
else if (!OrderNotice.IsEmpty()) WorkshopGoal=OrderNotice;
else if (Kit==EKit::Stored) WorkshopGoal=TEXT("Take the organizer from the shelf.");
else if (Kit!=EKit::AtBench) WorkshopGoal=TEXT("Take the organizer to the bench.");
else if (Sim.IsRunning()) WorkshopGoal=TEXT("Check the test PC for live results.");
else if (Ready && Sim.MeetsSpec() && IsSecured()) WorkshopGoal=TEXT("Lift the tested card at the bench.");
else if (Lab.Selection()!=Sim.Tier()) WorkshopGoal=TEXT("Choose the ")+GB(Sim.Capacity(WorkJob))+TEXT(" layout at the bench.");
else if (Sim.Assembled() && !IsSecured()) WorkshopGoal=TEXT("Tighten all four cooler screws.");
else if (Sim.Assembled() && !bRigConnected)
    WorkshopGoal=bRiserSeated ? TEXT("Connect the extra power lead.") : TEXT("Connect the PCIe riser to the card.");
else if (Sim.Assembled()) WorkshopGoal=TEXT("Run Relay at the bench.");
else WorkshopGoal=TEXT("Build and test the card at the bench.");
WorkUI.Line(116,689,530,689,DimLine);
if (bGuided36)
{
    WorkUI.Type(Sim.CanBeginNextOrder() ? TEXT("NEW OFFER") : TEXT("NEXT STEP"),116,716,17,ShopLime);
    WorkUI.Body(WorkshopGoal,116,751,20,White,0,414);
}
else
{
    WorkUI.Type(TEXT("CUSTOMER APPROVALS"),116,716,17,ShopSoft);
    WorkUI.Type(Digits(Sim.ApprovedCount())+TEXT(" / ")+Digits(Sim.JobCount()),530,716,19,White,500,1);
    WorkUI.Body(Sim.CanBeginNextOrder() ? FString(TEXT("New offer in Mail")) :
        TEXT("Relay target   /   ")+Digits(Sim.RequiredScore())+TEXT(" pts"),116,751,20,White,0,414);
}

WorkUI.Type(TEXT("Workshop equipment"),610,151,31,White,700,0,368);
// Show a waiting parcel even if a later purchase has a different ETA.
FString DeliveryStatus=FounderProfile.Story==2 && bGuided36 ? TEXT("Entrepreneur   /   Equipment in 10 s") :
    TEXT("Boxed delivery to your front door");
if (GearWaiting)
{
    if (GearInTransit)
    {
        DeliveryStatus=ShopArrivals ? TEXT("At your front door   /   More in ") : TEXT("Delivery in ");
        DeliveryStatus+=Digits(FMath::CeilToInt32(WaitingEquipment.Due-Sim.ElapsedSeconds()))+TEXT(" s");
    }
    else DeliveryStatus=WaitingEquipment.Held ? TEXT("Carrying equipment") : TEXT("Equipment at your front door");
}
else if (ReadyShop)
{
    if (DeskInBedroom==BenchInBedroom)
        DeliveryStatus=DeskInBedroom ? TEXT("PC and bench in the bedroom") : TEXT("PC and bench in the living room");
    else DeliveryStatus=DeskInBedroom ? TEXT("PC in bedroom   /   Bench in living room") :
        TEXT("PC in living room   /   Bench in bedroom");
}
WorkUI.Type(DeliveryStatus,1472,151,19,GearWaiting ? WarnAmber : ReadyShop ? ShopLime : ShopSoft,600,1,470);
FString WorkshopSkill=TEXT("1 - 3  Select group     Up / Down  Select item     Enter  Buy");
if (WaitingEquipment.Held)
    WorkshopSkill=TEXT("Box in hand    /    ")+InstallKey+TEXT("  Quick setup    /    ")+ArrangeKey+TEXT("  Position    /    Esc  Keep boxed");
else if (ReadyShop && !HasPrinter)
    WorkshopSkill=Purchased ? TEXT("Your printer ships separately. Install it beside the home PC.") :
        TEXT("C opens Circuit Supply. Buy the printer now or return before shipping.");
else if (Gear.BuildReady() && !HasPrinter)
    WorkshopSkill=TEXT("Install your bench, PC and tools to browse parts. The printer can wait.");
else if (Gear.Complete() && GearWaiting)
    WorkshopSkill=BoxedBench ? TEXT("Place the bench first. The printer comes in a separate box.") :
        PendingBuildGear ? TEXT("Place the test gear one item at a time at your bench.") :
        TEXT("Your build can start. Set up the printer beside the home PC before shipping.");
else if (ReadyShop)
{
    if (EliJob && HasReply) WorkshopSkill=TEXT("Start an 8 GB draft in Mail to unlock Quick Fit. Pick your buyer before checkout.");
    else if (StarterJob)
    {
        const FString Packages=Digits(Sim.Required(Vectra::MemoryItem))+TEXT(" x ")+GB(Target.PackageGB);
        WorkshopSkill=Packages+TEXT("    /    ")+Digits(Target.PowerWatts)+
            (EliJob ? TEXT(" W via the PCIe riser. No extra lead.") : TEXT(" W   /   Riser + auxiliary lead"));
        if (!EliJob) WorkshopSkill+=TEXT("    /    ")+Walker->Bindings.BenchLabel(EKeys::F)+TEXT("   Quick Fit unlocked");
    }
    else
    {
        WorkshopSkill=Walker->Bindings.BenchLabel(EKeys::F)+TEXT("   Quick fit   /   ");
        if (Vectra::BulkAddUnlocked(Sim.Tier())) WorkshopSkill+=TEXT("A fills missing parts in Browser.");
        else WorkshopSkill+=TEXT("Bulk add starts with the 32 GB order.");
    }
}
WorkUI.Body(WorkshopSkill,611,201,20,ShopSoft,0,659);
WorkUI.Type(Digits(Gear.Count()-WaitingEquipment.Count())+TEXT(" / ")+Digits(GearTotal)+TEXT(" installed"),
    1472,201,18,ShopLime,500,1,177);
WorkUI.Line(611,230,1472,230,DimLine);

static const TCHAR* const ShopUses[]={
    TEXT("Table only. Add the test PC separately."),
    TEXT("Run Relay without tying up your home PC."),
    TEXT("Ground the board while fitting parts."),
    TEXT("Seat the cooler with all four screws."),
    TEXT("Carry heat from the GPU to the heatsink."),
    TEXT("Touch up solder joints that fail inspection."),
    TEXT("Reflow the solder to seat the chips."),
    TEXT("Print a courier label before shipping.")
};
static_assert(UE_ARRAY_COUNT(ShopUses)==GearTotal);
// Resolve both inputs against the displayed selection. Navigation is preview only.
const bool GearEnter51=Pressed(EKeys::Enter);
constexpr auto OrderIntent51=[](bool Navigate,bool Confirm,bool Clicked,bool Focused,bool OnOrder)
{
    if (Navigate) return false;
    if (Clicked) return OnOrder && (!Confirm || Focused);
    return Confirm && Focused;
};
static_assert(!OrderIntent51(false,true,true,true,false));  // Enter + click elsewhere
static_assert(!OrderIntent51(false,true,true,false,true));  // conflicting pointer target
static_assert(!OrderIntent51(true,true,false,true,false));  // navigation + Enter
static_assert(!OrderIntent51(false,false,false,false,true)); // hover alone
static_assert(OrderIntent51(false,true,true,true,true));    // both confirm the same order
for (int32 Row=0;Row<GearTotal;++Row)
{
    const auto& ProductLine=Catalog[Row];
    const float Y=236.f+Row*56.f;
    const bool Hot=Over(609,Y,868,54);
    const bool Can=Gear.CanBuy(Row,Sim.Cash(),Sim.PartsReserve());
    const bool Owned=Gear.Has(Row);
    const bool Waiting=WaitingEquipment.Has(Row);
    const bool BuyHot=Can && Over(1335,Y+6,136,42);
    const bool SelectedGear=Row==GearRow;
    const int32 ThisPhase=PhaseFor(Row);
    if (Hot || SelectedGear) WorkUI.Rect(607,Y,872,54,SelectedGear ? ShopChip : ShopPaper);
    if (SelectedGear) WorkUI.Rect(607,Y+6,3,42,ShopLime);
    if (Row==ShopStarts[ThisPhase])
    {
        if (Row) WorkUI.Line(611,Y-1,1472,Y-1,DimLine);
        WorkUI.Type(Digits(ThisPhase+1),625,Y+27,17,ThisPhase==ShopPhase ? ShopLime : ShopSoft);
    }
    WorkUI.Type(UTF8_TO_TCHAR(ProductLine.Name),651,Y+27,21,White,600,0,193);
    FString RowSpec(ShopUses[Row]);
    if (Row==Vectra::EquipBench && Waiting)
        RowSpec=FString(BenchInBedroom ? TEXT("Bedroom wall   /   ") : TEXT("Living room wall   /   "))+TEXT("Set up before tools.");
    else if (Row==Vectra::EquipPrinter && Waiting)
        RowSpec=TEXT("Separate box   /   ")+InstallKey+
            (DeskInBedroom ? TEXT(" quick setup at bedroom PC") : TEXT(" quick setup at living room PC"));
    else if (Row==Vectra::EquipPrinter && Owned && CanMovePrinter())
        RowSpec=TEXT("Aim at printer and press ")+ArrangeKey+
            (Walker->Bindings.Key(EKeys::B)==EKeys::P ? TEXT(", or Tab in Build.") : TEXT(", or P in Build."));
    else if (Row==Vectra::EquipPrinter && !Owned && !Purchased)
        RowSpec=TEXT("Buy now or wait until you need a label.");
    else if (Row==Vectra::EquipBench && BenchPlaced && CanMoveTools())
        RowSpec=(BenchInBedroom ? TEXT("Bedroom   /   ") : TEXT("Living room   /   "))+ArrangeKey+
            TEXT("  Build   /   ")+ArrangeToolsKey+TEXT("  Arrange tools");
    else if (Row==Vectra::EquipBench && BenchPlaced && PendingBuildGear)
        RowSpec=BenchInBedroom ? TEXT("Bedroom bench   /   Place one tool at a time.") :
            TEXT("Living room bench   /   Place one tool at a time.");
    else if (Row==Vectra::EquipBench && BenchPlaced)
        RowSpec=TEXT("On foot   /   ")+ArrangeKey+TEXT("   /   Workstation   /   Move (M), Place, Apply");
    else if (Row==Vectra::EquipComputer && !Owned && bGuided36 && EliJob && !CustomBuyer)
    {
        static const TCHAR* const FirstPC[]={
            TEXT("Test Eli's game-night card in Relay."),
            TEXT("Check Eli's card on slot power alone."),
            TEXT("Prove the card passes before pickup.")
        };
        RowSpec=FirstPC[FounderProfile.Story];
    }
    const bool AtDoorNow=(ShopArrivals&(1<<Row))!=0;
    const bool InHand=(WaitingEquipment.Held&(1<<Row))!=0;
    WorkUI.Body(RowSpec,858,Y+27,19,SelectedGear ? White : ShopSoft,0,Owned ? 455 : 384);
    if (!Owned) WorkUI.Type(Money(ProductLine.Price),1313,Y+27,21,White,500,1,60);
    if (Can) WorkUI.Chip(1335,Y+6,136,42,SelectedGear ? (BuyHot ? Bright : ShopLime) : (BuyHot ? ShopSoft : DimLine),5);
    const bool NeedsBench=!Gear.Has(Vectra::EquipBench) && Row!=Vectra::EquipBench && Row!=Vectra::EquipPrinter;
    const TCHAR* GearStatus=InHand ? TEXT("Carried") : Waiting ? (AtDoorNow ? TEXT("At door") : TEXT("In transit")) :
        Owned ? TEXT("Installed") : Can ? (SelectedGear ? TEXT("Enter  Buy") : TEXT("Order")) : NeedsBench ? TEXT("Bench first") : TEXT("Low cash");
    WorkUI.Type(GearStatus,1403,Y+27,18,AtDoorNow ? WarnAmber : Waiting ? ShopSoft : Owned ? ShopLime :
        Can ? (SelectedGear || BuyHot ? Graphite : White) : ShopSoft,600,.5f,127);
    if (Click && Hot && !GearEnter51 && !GearNav51) GearRow=Row;
    if (Can && OrderIntent51(GearNav51,GearEnter51,Click,SelectedGear,BuyHot))
    {
        if (Sim.PurchaseEquipment(Row,Revision))
        {
            WaitingEquipment.Order(Row,Sim.ElapsedSeconds(),FounderProfile.Story==2 ? 10. : 15.);
            SyncWorkshop();
            Cue(Vectra::UiCheckout);
            AllowClickAt=Clock+.23;
            for (int32 J=0;J<GearTotal;++J)
                if (!Gear.Has(J)) { GearRow=J; break; }
            if (ActiveSlot>=0) SaveProgress(true);
        }
        return;
    }
}
WorkUI.Line(611,692,1472,692,DimLine);
// Equipment is a reusable asset. Neither its cost nor the unspent reserve
// is subtracted from card profit. Remaining includes the deferred printer.
WorkUI.Type(TEXT("Gear paid ")+Money(Gear.Spent())+TEXT("    /    Still to buy ")+Money(Gear.Remaining()),
    612,721,20,White,600,0,554);
WorkUI.Body(Money(Sim.PartsReserve())+TEXT(" held for contracts    /    ")+Money(Sim.GroceryBudget())+TEXT(" free to spend"),
    612,758,19,ShopSoft,0,554);
if (ReadyShop)
{
    const bool GoHot=Over(1191,712,280,56);
    const TCHAR* WorkshopLink=ManagePairs ? TEXT("Pair contracts") : HasReply ? TEXT("Read feedback") :
        Purchased ? TEXT("Track order") : TEXT("Browse parts");
    WorkUI.Chip(1191,712,280,56,GoHot ? HoverLime : ShopLime);
    WorkUI.Type(FString(HasPrinter ? TEXT("Enter   ") : TEXT("C   "))+WorkshopLink,1331,740,19,Graphite,600,.5f,246);
    if ((Click && GoHot) || Pressed(EKeys::C) || (HasPrinter && GearEnter51 && !Click && !GearNav51))
    {
        const bool ReadFeedback=HasReply && !ManagePairs;
        OpenPage(ReadFeedback ? 1 : Purchased ? 3 : 2);
        if(ReadFeedback) { bMailOpen=true; InboxRow=0; ReadMail|=CustomerBit; }
        AllowClickAt=Clock+.50;
    }
}
else
{
    WorkUI.Type(TEXT("Cash after all gear"),1471,719,18,ShopSoft,500,1,276);
    WorkUI.Type(Money(Sim.Cash()-Gear.Remaining()),1471,756,24,White,600,1,276);
}
