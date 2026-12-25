// In-world Workshop app. Every milestone reads the active company's contracts.
const VectraUI::FStudioUI WorkUI(Canvas,Left,Top,Scale);
const auto ShopText=[&](const FString& Str,float X,float Y,float Height,FLinearColor Tint,float Align=0.f,bool Bold=false,float Limit=0.f)
{
    if (Bold) WorkUI.Type(Str,X,Y+Height*.5f,Height,Tint,Height>26.f ? 700 : 600,Align,Limit);
    else WorkUI.Body(Str,X,Y+Height*.5f,Height,Tint,Align,Limit);
};
const auto& Gear=Sim.Equipment();
const bool GearWaiting=WaitingEquipment.Mask!=0;
const auto& Catalog=Vectra::EquipmentCatalog;
const int32 Completed=Sim.JobIndex()+(HasReply ? 1 : 0);
const int32 ToPlace=GearWaiting ? WaitingEquipment.Count() : 0;
const int32 PlacedCount=Gear.Count()-ToPlace;
const bool GearInTransit=GearWaiting && WaitingEquipment.Due>Sim.ElapsedSeconds();
const int32 ShopArrivals=WaitingEquipment.Ready(Sim.ElapsedSeconds());
const bool BoxedBench=WaitingEquipment.Has(Vectra::EquipBench);
const bool BoxedPrinter=WaitingEquipment.Has(Vectra::EquipPrinter);
const bool BenchPlaced=Gear.Has(Vectra::EquipBench) && !BoxedBench;
const bool PendingTools=ToPlace>int32(BoxedPrinter)+int32(BoxedBench);
const FString InstallKey=Walker->Bindings.Label(EKeys::E);
const FString ArrangeKey=Walker->Bindings.Label(EKeys::B);
const TCHAR* ArrangeToolsKey=Walker->Bindings.Key(EKeys::B)==EKeys::K ? TEXT("Tab") : TEXT("K");
const bool ReadyShop=Gear.Complete() && !GearWaiting;
const bool ManagePairs=HasOffers && (Sim.Pairs().Active!=INDEX_NONE || Sim.Pairs().Completed()>0 || (ReadMail&CustomerBit));
const auto ShopPaper=Swatch(0x131D1F);
const auto DimLine=Swatch(0x2D3C3C);
const auto ShopLime=Swatch(0xC0F65B);
const auto ShopSoft=Swatch(0xAABAB9);
const auto ShopChip=Swatch(0x233332);
// Open the same saved milestone and before/after view as Market's R control.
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
Box(80,109,1440,685,Graphite);
Box(80,109,486,685,ShopPaper);
ShopText(TEXT("Company path"),119,145,32,White,0,true);
// Keep the next action in sync with the current order, including the
// waiting period between the courier's handoff and the buyer's reply.
FString WorkshopGoal;
if (ManagePairs && Sim.Pairs().Completed()>=Sim.Pairs().MaxOrders)
    WorkshopGoal=TEXT("All pairs shipped. See the last receipt in Orders.");
else if (ManagePairs && Sim.Pairs().Active==INDEX_NONE)
    WorkshopGoal=TEXT("Review pair contracts in Orders.");
else if (ShopArrivals) WorkshopGoal=TEXT("Esc twice to stand. Press ")+InstallKey+TEXT(" to carry a box.");
else if (!Gear.Complete())
    WorkshopGoal=Gear.Has(Vectra::EquipBench) ? TEXT("Order the remaining equipment for your build.") : TEXT("Order the test bench to unlock the tools.");
else if (GearInTransit) WorkshopGoal=TEXT("Esc twice to stand. Wait by the front door.");
else if (HasReply)
    WorkshopGoal=Sim.CanBeginNextOrder() ? TEXT("Review the ")+GB(Sim.NextBoard().MemoryGB)+TEXT(" offer in Mail.") : OrderNotice;
else if (!Purchased)
    WorkshopGoal=Sim.CartReady() ? FString(TEXT("Place your order in Browser.")) :
        TEXT("Order ")+GB(Target.MemoryGB)+TEXT(" parts for ")+DeskBuyer+TEXT(".");
else if (Stage==EDispatch::Carrying) WorkshopGoal=TEXT("Pack the card beside the home PC.");
else if (Stage==EDispatch::Staged) WorkshopGoal=TEXT("Book the courier in Orders.");
else if (Kit==EKit::Delivered) WorkshopGoal=TEXT("Unpack the box at the front door.");
else if (!OrderNotice.IsEmpty()) WorkshopGoal=OrderNotice;
else if (Kit==EKit::Stored) WorkshopGoal=TEXT("Take the organizer from the shelf.");
else if (Kit!=EKit::AtBench) WorkshopGoal=TEXT("Take the organizer to the bench.");
else if (Sim.IsRunning()) WorkshopGoal=TEXT("Check the test PC for live results.");
else if (Ready && Sim.MeetsSpec() && IsSecured()) WorkshopGoal=TEXT("Lift the tested card at the bench.");
else if (Lab.Selection()!=Sim.Tier()) WorkshopGoal=TEXT("Choose the ")+GB(Target.MemoryGB)+TEXT(" layout at the bench.");
else if (Sim.Assembled() && !IsSecured()) WorkshopGoal=TEXT("Tighten all four cooler screws.");
else if (Sim.Assembled() && !bRigConnected)
    WorkshopGoal=bRiserSeated ? TEXT("Connect the extra power lead.") : TEXT("Connect the PCIe riser to the card.");
else if (Sim.Assembled()) WorkshopGoal=TEXT("Run the city test at the bench.");
else WorkshopGoal=TEXT("Build and test the card at the bench.");
ShopText(WorkshopGoal,120,193,19,ShopArrivals ? White : ShopSoft,0,false,405);
const int32 Milestones=Sim.JobCount()+2;
for(int32 Step=0;Step<Milestones;++Step)
{
    const float Y=248.f+Step*64.f;
    const bool Final=Step==Milestones-1;
    const bool Done=Step==0 ? ReadyShop : Final ? Sim.Pairs().Completed()>0 : Step<=Completed;
    const bool Current=!Done && (ReadyShop ? Step==Completed+1 : Step==0);
    const bool InBox=Current && Step>0 && !Final && Sim.JobIndex()<Step-1;
    const auto Tint=Done || Current ? ShopLime : ShopSoft;
    if(!Final) Box(137,Y,2,64,Done?ShopLime:DimLine);
    Round(127,Y-11,22,22,11,Current || Done ? ShopLime : DimLine);
    if(Done)
    {
        Stroke(132,Y,136,Y+4,Graphite,2.5f);
        Stroke(136,Y+4,144,Y-5,Graphite,2.5f);
    }
    else Round(131,Y-7,14,14,7,ShopPaper);
    if(Current) Round(135,Y-3,6,6,3,ShopLime);
    const bool Personal=Step>0 && Step<=2 && Sim.JobCount()>3;
    const FString Title=Step==0 ? FString(TEXT("Equip the workshop")) : Final ? FString(TEXT("Partner production")) :
        GB(Sim.JobBoard(Step-1).MemoryGB)+TEXT("   /   ")+(Personal ? (Step==1 ? TEXT("Eli") : TEXT("Nora")) : TEXT("Northline"));
    FString Detail=Step==0 ? (ReadyShop ? TEXT("On foot, press ")+ArrangeKey+TEXT(" to move the desk, bench or seats.") : Digits(Gear.Count())+TEXT(" of ")+
        Digits(Vectra::EquipmentCount)+TEXT(" paid for    /    ")+Digits(PlacedCount)+TEXT(" installed")) :
        Final ? (Sim.PairUnlocked() ? FString(TEXT("Manage pairs in Orders")) : FString(TEXT("After all builds"))) :
        Done ? FString(TEXT("Buyer approved")) : InBox ? FString(TEXT("Accept the offer in Mail")) :
        Current && Sim.BuyerTesting() ? FString(TEXT("Delivered, buyer testing")) :
        Money(Sim.JobBoard(Step-1).CostUSD)+TEXT(" parts   /   ")+Money(FTerms::UnitPrice(Sim.JobBoard(Step-1).Score))+TEXT(" sale");
    if (Step>0 && !Final)
    {
        const auto& MilestoneCard=Sim.JobBoard(Step-1);
        if (Done) Detail=TEXT("Approved   /   ")+Digits(MilestoneCard.Score)+TEXT(" pts");
        else if (Current && !InBox && !Paid && Sim.WasTested(Sim.Tier()))
            Detail=Digits(MilestoneCard.Score)+TEXT(" pts   /   Test saved");
        else if (!Current && Personal && Step==2) Detail=TEXT("Quick fit with Nora's 8 GB job");
        else if (!Current && MilestoneCard.MemoryGB==32) Detail=TEXT("Bulk add in Circuit Supply");
    }
    ShopText(Title,164,Y-16,23,Current || Done ? White : ShopSoft,0,true,271);
    ShopText(Detail,164,Y+14,18,ShopSoft,0,false,360);
    if (!Done) ShopText(Current ? TEXT("NOW") : TEXT("LOCKED"),530,Y-10,16,Tint,1,true);
}
// A sketch below the timeline, separate from playable order milestones.
// There is no price, progress gate or hit target for the future workshop.
Box(119,682,411,1,DimLine);
WorkUI.Line(120,729,167,704,ShopSoft,2);
WorkUI.Line(167,704,214,729,ShopSoft,2);
WorkUI.Line(127,726,127,766,ShopSoft,2);
WorkUI.Line(207,726,207,766,ShopSoft,2);
Box(119,766,96,2,ShopSoft);
Box(136,732,62,34,ShopSoft);
Box(138,734,58,32,ShopPaper);
for (int32 Slat=0;Slat<3;++Slat) Box(138,737+Slat*5,58,2,DimLine);
Box(157,721,20,3,ShopLime);
Box(145,755,44,2,ShopSoft);
Box(147,757,2,9,ShopSoft);
Box(185,757,2,9,ShopSoft);
ShopText(TEXT("Garage workshop"),234,700,22,White,0,true,207);
ShopText(TEXT("PLANNED"),530,704,16,ShopSoft,1,true,82);
ShopText(TEXT("Space to inspect cards in-house."),234,730,18,ShopSoft,0,false,296);
ShopText(TEXT("Further ahead    /    R&D lab"),234,754,18,ShopSoft,0,false,296);
ShopText(TEXT("Starter equipment"),610,143,33,White,0,true);
// A second order can be in transit while the first carton stays at the door.
// Keep that pickup visible, even if some equipment is still for sale.
FString DeliveryStatus=TEXT("Delivered boxed to your front door");
if (ReadyShop)
{
    // Each row already says Installed. Use that space for the two destinations.
    if (DeskInBedroom==BenchInBedroom)
        DeliveryStatus=DeskInBedroom ? TEXT("PC and bench in the bedroom") : TEXT("PC and bench in the living room");
    else
        DeliveryStatus=DeskInBedroom ? TEXT("PC in bedroom   /   Bench in living room") :
            TEXT("PC in living room   /   Bench in bedroom");
}
else if (GearWaiting)
{
    if (GearInTransit)
    {
        DeliveryStatus=ShopArrivals ? TEXT("At your front door   /   More in ") : TEXT("Paid   /   Awaiting delivery   ");
        DeliveryStatus+=Digits(FMath::CeilToInt32(WaitingEquipment.Due-Sim.ElapsedSeconds()))+TEXT(" s");
    }
    else DeliveryStatus=TEXT("At your front door   /   Unpack to place");
}
ShopText(DeliveryStatus,1472,150,20,ReadyShop ? ShopLime : GearWaiting ? WarnAmber : ShopSoft,1,true,477);
FString WorkshopSkill=TEXT("Up / Down to select. Click Order or press Enter to pay now.");
if (GearWaiting)
    WorkshopSkill=TEXT("Box in hand    /    ")+InstallKey+TEXT("  Quick setup    /    ")+ArrangeKey+
        TEXT("  Position    /    Esc  Keep boxed");
if (ReadyShop)
{
    if (EliJob && HasReply) WorkshopSkill=TEXT("Accept Nora's 8 GB offer to use Quick fit at the bench.");
    else if (EliJob) WorkshopSkill=Digits(Target.PowerWatts)+TEXT(" W fits the 75 W slot. Connect only the PCIe riser.");
    else
    {
        WorkshopSkill=Walker->Bindings.BenchLabel(EKeys::F)+TEXT("   Quick fit   /   ");
        if (StarterJob) WorkshopSkill+=Digits(Target.PowerWatts)+TEXT(" W exceeds 75 W. Connect the riser and power lead.");
        else if (Vectra::BulkAddUnlocked(Sim.Tier())) WorkshopSkill+=TEXT("A fills missing parts in Browser.");
        else WorkshopSkill+=TEXT("Bulk add starts with the 32 GB order.");
    }
}
ShopText(WorkshopSkill,611,193,19,ShopSoft,0,false,Gear.Complete() ? 855 : 625);
if (!Gear.Complete()) Readout(TEXT("Still to buy   ")+Money(Gear.Remaining()),1472,193,19,ShopLime,1);
Box(611,230,861,1,DimLine);
if (Pressed(EKeys::Up)) GearRow=FMath::Max(0,GearRow-1);
if (Pressed(EKeys::Down)) GearRow=FMath::Min(int32(Vectra::EquipmentCount)-1,GearRow+1);
for (int32 Row=0;Row<Vectra::EquipmentCount;++Row)
{
    const auto& ProductLine=Catalog[Row];
    const float Y=236.f+Row*56.f;
    const bool Hot=Over(609,Y,868,54);
    const bool Can=Gear.CanBuy(Row,Sim.Cash(),Sim.PartsReserve());
    const bool Owned=Gear.Has(Row);
    const bool Waiting=GearWaiting && WaitingEquipment.Has(Row);
    const bool BuyHot=Can && Over(1335,Y+6,136,42);
    const bool SelectedGear=!Gear.Complete() && Row==GearRow;
    if (Hot || SelectedGear) Round(607,Y,872,54,4,ShopChip);
    if (SelectedGear) Box(607,Y+7,3,40,ShopLime);
    ShopText(UTF8_TO_TCHAR(ProductLine.Name),624,Y+15,21,White,0,true,219);
    // The bench has to be installed before the tools in the same carton.
    // Keep the individual product specs visible while choosing equipment.
    FString RowSpec(UTF8_TO_TCHAR(ProductLine.Spec));
    if (Row==Vectra::EquipBench && Waiting)
        RowSpec=FString(BenchInBedroom ? TEXT("Bedroom wall   /   ") : TEXT("Living room wall   /   "))+
            (PendingTools ? TEXT("Place the bench before its tools.") : TEXT("Set up the worktable here."));
    else if (Row==Vectra::EquipPrinter && Waiting)
        RowSpec=TEXT("Separate box   /   ")+InstallKey+
            (DeskInBedroom ? TEXT(" quick setup at bedroom PC") : TEXT(" quick setup at living room PC"));
    else if (Row==Vectra::EquipPrinter && Owned && CanMovePrinter())
        RowSpec=TEXT("Aim at printer and press ")+ArrangeKey+
            (Walker->Bindings.Key(EKeys::B)==EKeys::P ? TEXT(", or Tab in Build.") : TEXT(", or P in Build."));
    else if (Row==Vectra::EquipBench && BenchPlaced && CanMoveTools())
        RowSpec=(BenchInBedroom ? TEXT("Bedroom   /   ") : TEXT("Living room   /   "))+ArrangeKey+
            TEXT("  Build   /   ")+ArrangeToolsKey+TEXT("  Arrange tools");
    else if (Row==Vectra::EquipBench && BenchPlaced && PendingTools)
        RowSpec=BenchInBedroom ? TEXT("Bedroom bench   /   Place one tool at a time.") :
            TEXT("Living room bench   /   Place one tool at a time.");
    else if (Row==Vectra::EquipBench && BenchPlaced)
        RowSpec=TEXT("On foot   /   ")+ArrangeKey+TEXT("   /   Workstation   /   Move (M), Place, Apply");
    const bool AtDoorNow=(ShopArrivals&(1<<Row))!=0;
    const bool SetupGuide=Row==Vectra::EquipBench ? Waiting || PendingTools : Row==Vectra::EquipPrinter && Waiting;
    ShopText(RowSpec,856,Y+17,SetupGuide ? 18 : 17,SetupGuide ? White : ShopSoft,0,false,Owned ? 458 : 387);
    if (!Owned) Readout(Money(ProductLine.Price),1313,Y+15,20,White,1);
    if (Can) Round(1335,Y+6,136,42,4,BuyHot?Bright:SelectedGear?ShopLime:DimLine);
    const bool NeedsBench=!Gear.Has(Vectra::EquipBench) && Row!=Vectra::EquipBench && Row!=Vectra::EquipPrinter;
    const TCHAR* GearStatus=Waiting ? (AtDoorNow ? TEXT("At door") : TEXT("In transit")) :
        Owned ? TEXT("Installed") : Can ? TEXT("Order") : NeedsBench ? TEXT("Bench first") : TEXT("Low cash");
    ShopText(GearStatus,1403,Y+17,18,AtDoorNow ? WarnAmber : Waiting ? ShopSoft : Owned ? ShopLime :
        Can ? (SelectedGear || BuyHot ? Graphite : White) : ShopSoft,.5f,true,127);
    if (Click && Hot) GearRow=Row;
    if (Can && ((Click && BuyHot) || (Pressed(EKeys::Enter) && GearRow==Row)))
    {
        if (Sim.PurchaseEquipment(Row,Revision))
        {
            WaitingEquipment.Order(Row,Sim.ElapsedSeconds());
            SyncWorkshop();
            Cue(Vectra::UiCheckout);
            AllowClickAt=Clock+.23;
            for (int32 J=0;J<Vectra::EquipmentCount;++J)
                if (!Gear.Has(J)) { GearRow=J; break; }
            if (ActiveSlot>=0) SaveProgress(true);
        }
        return;
    }
}
Box(611,692,861,1,DimLine);
// The contract reserve already includes any unpaid parts for this job.
// It limits household spending and is never a second charge at checkout.
const int32 ShopAmount=!ReadyShop ? Sim.Cash()-Gear.Remaining() : !Purchased ? Sim.Cash()-Target.CostUSD :
    FTerms::UnitPrice(Paid ? Product.Score : Target.Score);
ShopText(!ReadyShop ? TEXT("Cash after setup") : !Purchased ? TEXT("Cash after parts") :
    Paid ? TEXT("Card payment received") : TEXT("Card payment at pickup"),612,711,21,White,0,true,345);
Readout(Money(ShopAmount),1128,711,22,White,1);
ShopText(Money(Sim.PartsReserve())+TEXT(" reserved for contracts   /   ")+Money(Sim.GroceryBudget())+TEXT(" for groceries"),
    612,748,18,ShopSoft,0,false,535);
const bool GoHot=ReadyShop && Over(1191,712,280,56);
const TCHAR* WorkshopLink=ManagePairs ? TEXT("Pair contracts") : HasReply ? TEXT("Read feedback") : Purchased ? TEXT("Track order") : TEXT("Browse parts");
if (ReadyShop)
{
    Round(1191,712,280,56,4,GoHot?HoverLime:ShopLime);
    ShopText(FString(TEXT("Enter   "))+WorkshopLink,1331,729,19,Graphite,.5f,true,240);
}
else
{
    ShopText(TEXT("Installed"),1192,715,19,ShopSoft,0,true);
    ShopText(Digits(PlacedCount)+TEXT(" / ")+Digits(Vectra::EquipmentCount),1471,715,19,White,1,true);
    for (int32 Piece=0;Piece<Vectra::EquipmentCount;++Piece)
        Box(1192+Piece*35,752,30,6,Piece<PlacedCount?ShopLime:DimLine);
}
if ((GoHot && Click) || (ReadyShop && Pressed(EKeys::Enter)))
{
    const bool ReadFeedback=HasReply && !ManagePairs;
    OpenPage(ReadFeedback ? 1 : Purchased ? 3 : 2);
    if(ReadFeedback) { bMailOpen=true; InboxRow=0; ReadMail|=CustomerBit; }
    AllowClickAt=Clock+.50;
}
