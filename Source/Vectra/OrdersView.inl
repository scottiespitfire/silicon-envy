// The parts shipment and the customer's card are different parcels. Keep the
// inbound history in place as the right pane changes from offer to receipt.
const int32 ReceiptJob=Sim.JobIndex();
const bool StudioBuyer47=CustomBuyer==Vectra::FEdition::Jules47;
const int32 ReceiptCraft=Sim.CraftPremium(ReceiptJob);
const bool ReceiptStable46=(Sim.CraftMarksForJob(ReceiptJob)&Vectra::Craft::Stable)!=0;
const int32 ReceiptScore=Paid && Sim.BuildSpec().Score ? Sim.BuildSpec().Score : Lab.LastScore();
const bool InTransit=Kit==EKit::Ordered;
const bool HasPrice=(Ready && Sim.MeetsSpec()) || Paid;
// Payment unlocks parts checkout. Physical placement unlocks the organizer.
// A delivery still in its carton is owned and must never be bought again.
const auto& OrderGear=Sim.Equipment();
const bool NeedsWorkshop=!Purchased && !OrderGear.BuildReady();
const bool BoxedGear=WaitingEquipment.Mask!=0;
// Dispatch codes are stable across saves. New physical stages are appended
// to the enum, so their numeric order does not describe parcel progress.
const bool HasLabel=Stage!=EDispatch::Bench && Stage!=EDispatch::Carrying;
const bool CanPrint=Stage==EDispatch::Packed;
const bool PaperMissing=CanPrint && (!OrderGear.Has(Vectra::EquipPrinter) || WaitingEquipment.Has(Vectra::EquipPrinter));
const bool Booked=Stage==EDispatch::Scheduled;
const bool DeliveredToBuyer=Paid && Sim.AtDestination();
const bool AwaitingReply40=Paid && !DeliveredToBuyer;
// Once unpacked, the completed inbound timeline is reference material.
const FLinearColor PartsAccent=Inbound ? Mint : MutedUI;
const auto TickMark=[&](float X,float Y,FLinearColor C)
{
    Stroke(X-6,Y,X-2,Y+4,C,2.6f);
    Stroke(X-2,Y+4,X+6,Y-5,C,2.6f);
};

{
    FCanvasFill OrdChrome(160);
    OrdChrome.SoftRect(Left+79.f*Scale,Top+108.f*Scale,1442.f*Scale,687.f*Scale,10.f*Scale,StudioRule.CopyWithNewOpacity(.92f));
    OrdChrome.SoftRect(Left+80.f*Scale,Top+109.f*Scale,1440.f*Scale,685.f*Scale,9.f*Scale,Ink);
    OrdChrome.SoftRect(Left+80.f*Scale,Top+109.f*Scale,431.f*Scale,685.f*Scale,9.f*Scale,Graphite);
    OrdChrome.SoftRect(Left+104.f*Scale,Top+109.5f*Scale,1392.f*Scale,1.5f*Scale,.75f*Scale,StudioWhite.CopyWithNewOpacity(.14f));
    OrdChrome.Flush(Canvas);
}
Box(511,109,1,685,Rule);
Text(TEXT("Parts delivery"),122,147,32,White,0,true);
Readout(TEXT("INCOMING"),470,153,19,MutedUI,1);
Text(TEXT("Circuit Supply"),123,202,23,BodyText,0,true);
if (Purchased) Readout(TEXT("CS-000")+Digits(Sim.JobIndex()+1),470,204,20,MutedUI,1);
Text(DeskPlatform+TEXT(" kit"),123,242,22,MutedUI);
Text(Purchased ? Money(PartsCost)+TEXT(" paid") : Money(Sim.PartsCost()),470,239,24,
    Purchased ? PartsAccent : White,1,true);
Box(123,290,347,1,Rule);
if (Purchased)
{
    // Offsets follow simulation time, including after leaving the desk or
    // restoring a save. Market valuation timestamps are unrelated to checkout.
    constexpr double DeliveryTime=Vectra::FCompanySimulation::DeliverySeconds;
    const double RemainingTime=Sim.DeliverySecondsLeft();
    const double ElapsedTime=FMath::Clamp(DeliveryTime-RemainingTime,0.,DeliveryTime);
    const double StepTime=DeliveryTime/3.;
    const int32 CurrentStep=InTransit ? FMath::Min(2,FMath::FloorToInt32(ElapsedTime/StepTime)) : 3;
    const TCHAR* Milestones[]={CurrentStep==0 ? TEXT("Processing") : TEXT("Processed"),
        TEXT("Dispatched"),TEXT("Out for delivery"),TEXT("Delivered")};
    constexpr float CenterX=138.f, FirstY=346.f, Interval=78.f;
    Box(CenterX-1.5f,FirstY,3,Interval*3,Rule);
    if (ElapsedTime>0.) Box(CenterX-1.5f,FirstY,3,Interval*3*float(ElapsedTime/DeliveryTime),PartsAccent);
    for (int32 I=0;I<4;++I)
    {
        const float Y=FirstY+Interval*I;
        const bool Done=I<CurrentStep || !InTransit;
        const bool Active=I==CurrentStep && InTransit;
        Round(CenterX-13,Y-13,26,26,13,Done ? PartsAccent : Active ? Amber : Hairline);
        if (Done) TickMark(CenterX,Y,Ink);
        else
        {
            Round(CenterX-10,Y-10,20,20,10,Graphite);
            if (Active) Round(CenterX-5,Y-5,10,10,5,Amber);
        }
        Text(Milestones[I],172,Y-12,24,Active ? Amber : Done ? White : MutedUI,0,Done || Active,213);
        Readout(TEXT("+")+Digits(FMath::RoundToInt32(I*StepTime))+TEXT(" s"),470,Y-10,19,MutedUI,1);
    }
    Box(123,635,347,1,Rule);
    Text(InTransit ? TEXT("Arriving in ")+Digits(FMath::CeilToInt32(RemainingTime))+TEXT(" s") :
        FString(TEXT("Parts delivered to your door")),123,664,26,InTransit ? Amber : PartsAccent,0,true,347);
}
else
{
    Text(TEXT("Parts not ordered"),123,335,26,White,0,true);
    if (NeedsWorkshop || BoxedGear)
    {
        Text(TEXT("Workshop"),123,391,22,BodyText,0,true);
        Text(NeedsWorkshop ? Money(OrderGear.Remaining())+TEXT(" left to buy") : FString(TEXT("Paid in full")),
            470,391,21,NeedsWorkshop ? Amber : Mint,1,true,192);
        Text(Digits(OrderGear.Count())+TEXT(" of ")+Digits(Vectra::EquipmentCount)+TEXT(" paid    /    ")+
            Digits(OrderGear.Count()-WaitingEquipment.Count())+TEXT(" installed"),123,428,21,BodyText,0,false,347);
        Text(TEXT("Cash after equipment and parts"),123,478,19,MutedUI,0,false,255);
        Text(Money(Sim.Cash()-OrderGear.Remaining()-Sim.PartsCost()),470,476,21,White,1,true,84);
    }
    else
    {
        Text(TEXT("One box includes the board, GPU,"),123,392,22,BodyText,0,false,347);
        Text(TEXT("memory tray, heatsink and fans."),123,427,22,BodyText,0,false,347);
    }
    Text(TEXT("Free delivery"),123,550,24,Mint,0,true);
    Readout(Digits(FMath::RoundToInt(Vectra::FCompanySimulation::DeliverySeconds))+TEXT(" s"),470,552,22,White,1);
    Box(123,635,347,1,Rule);
    Text(TEXT("Delivery address"),123,664,26,White,0,true,347);
}
// The apartment receives parts and sends finished cards. Keep its return
// address distinct from each fictional buyer's delivery instructions.
const TCHAR* HomePostal=TEXT("Elkton MD 21921");
Text(TEXT("Cherry Hill Flats    /    Front door"),123,706,21,MutedUI,0,false,347);
Text(HomePostal,123,736,20,MutedUI,0,false,347);

// One tested GPU goes directly to the buyer. Never reveal the predicted score
// before testing, and never use a pinned comparison for the sale price.
Text(Paid ? FString(TEXT("Payment received")) : CurrentModel+TEXT(" for ")+DeskRecipient,562,140,39,White,0,true,538);
Box(563,201,5,24,Swatch(StripeColors[Sim.Brand().Stripe[Sim.Tier()]]));
const FString OrderIssuer(UTF8_TO_TCHAR(Sim.EditionSeller(Sim.Tier())));
Text((OrderIssuer.IsEmpty() ? FString() : OrderIssuer+TEXT("    /    "))+CurrentModel+TEXT("    /    ")+DeskAccount,582,199,23,BodyText,0,false,850);
Readout((Paid ? TEXT("RECEIPT — ") : TEXT("ORDER — "))+DeskBuyer.ToUpper()+TEXT("  •  ")+GB(Sim.Capacity(ReceiptJob)),
    1465,153,19,Paid ? Mint : MutedUI,1);
Box(563,250,902,1,Rule);
const auto LedgerRow=[&](float Y,const FString& Caption,const FString& Amount,
                         FLinearColor AmountColor=FLinearColor::White)
{
    Text(Caption,563,Y,23,BodyText,0,false,285);
    Text(Amount,1020,Y-2,25,AmountColor,1,true,158);
};
if (HasPrice)
{
    const int32 Sale=Sim.PriceFor(ReceiptJob)+ReceiptCraft;
    const int32 Net=Sim.DealNet(ReceiptJob);
    // Keep memory and score legible even with a full-width custom model.
    Text(CurrentModel,563,291,28,White,0,true,306);
    Readout(GB(Sim.Capacity(ReceiptJob)),1020,281,18,MutedUI,1);
    Readout(Digits(ReceiptScore ? ReceiptScore : Product.Score)+TEXT(" pts"),1020,307,22,Mint,1);
    LedgerRow(345,TEXT("Agreed price"),Money(Sim.PriceFor(ReceiptJob)));
    LedgerRow(379,Paid ? TEXT("Awards paid") : ReceiptStable46 ? TEXT("Awards + stability") : TEXT("Awards at pickup"),TEXT("+")+Money(ReceiptCraft));
    LedgerRow(413,Paid ? TEXT("Received at pickup") : TEXT("Total at pickup"),Money(Sale));
    LedgerRow(447,TEXT("Parts already paid"),TEXT("-")+Money(PartsCost));
    Box(563,474,457,1,Rule);
    LedgerRow(481,TEXT("Card profit"),TEXT("+")+Money(Net),Mint);
    // The printer is capital equipment. It affects available cash once,
    // never the card margin, even if its carton has not been opened yet.
    const int32 PrinterDue=Paid || OrderGear.Has(Vectra::EquipPrinter) ? 0 :
        Vectra::EquipmentCatalog[Vectra::EquipPrinter].Price;
    if (PrinterDue) LedgerRow(511,TEXT("Printer still needed"),TEXT("-")+Money(PrinterDue));
    LedgerRow(PrinterDue ? 545 : 539,Paid ? TEXT("Cash balance") : TEXT("Cash after collection"),
        Money(Paid ? Sim.Cash() : Sim.Cash()+Sale-PrinterDue));
}
else
{
    Text(DeskRecipient+(Purchased ? TEXT("'s order") : TEXT("'s brief")),563,286,28,White,0,true,450);
    Text(Purchased ? TEXT("Checkout complete. Buyer and components locked.") :
        TEXT("Choose in Foundry. Paying for parts confirms the buyer."),563,322,18,Mint,0,false,452);
    Text(UTF8_TO_TCHAR(Sim.BuyerGoal(ReceiptJob,CustomBuyer)),563,353,21,MutedUI,0,false,452);
    Box(563,390,457,1,Rule);
    LedgerRow(416,TEXT("Video memory"),GB(Sim.Capacity(ReceiptJob)));
    LedgerRow(468,TEXT("Minimum score"),Digits(Sim.RequiredScore()));
    LedgerRow(520,TEXT("Before awards"),Money(Sim.PriceFor(ReceiptJob)),Mint);
}
// A pin belongs to this order and may be a smaller test than the sold card.
if (!HasPrice)
    Text(FString(UTF8_TO_TCHAR(Vectra::FEdition::Compound(Sim.BuildSpec().Interface)))+
        (Purchased ? TEXT(" kit locked") : TEXT("   /   Change in Blueprint before checkout")),563,571,19,MutedUI,0,false,457);
else if(StudioBuyer47)
    Text(FString::Printf(TEXT("%d RPM finish   /   %s"),Sim.BuildSpec().RPM,Sim.JulesHit47(ReceiptJob) ?
        TEXT("Night Drive ready") : TEXT("Missed Night Drive goal")),
        563,575,19,Sim.JulesHit47(ReceiptJob) ? Mint : Amber,0,true,457);
else if (Order.HasReference())
    Text(TEXT("Pinned test    /    ")+GB(Order.Reference().MemoryGB)+TEXT("    /    ")+
        Digits(Order.Reference().Score)+TEXT(" pts"),563,575,19,MutedUI,0,false,457);

if (HasLabel)
{
    // Match the VX mark, service stripe, route block and 28 tracking bars
    // on the shipping prop in WorkshopShipping.cpp. All print is fictional.
    const FLinearColor Paper(.95f,.937f,.89f), Carbon(.008f,.011f,.014f);
    Round(1124,278,280,344,6,Graphite);
    Round(1119,273,280,344,5,Paper);
    Box(1134,287,250,7,Carbon);
    // Give twenty-character names the full printable width. The fixed-pitch
    // face keeps even a string of wide capitals clear of the service line.
    const VectraUI::FStudioUI LabelType(Canvas,Left,Top,Scale);
    LabelType.Type(CurrentModel,1134,319,30,Carbon,700,0,250);
    Box(1134,344,250,2,Carbon);
    Readout(TEXT("FROM"),1134,353,16,Carbon);
    Text(OrderIssuer.IsEmpty() ? FString(TEXT("Cherry Hill Flats")) : OrderIssuer,1190,352,18,Carbon,0,true,194);
    Text(HomePostal,1190,374,17,Carbon,0,false,194);
    Readout(TEXT("SHIP TO"),1134,400,16,Carbon);
    Readout(TEXT("DIRECT   1 OF 1"),1384,400,16,Carbon,1);
    Text(DeskRecipient,1134,420,24,Carbon,0,true,187);
    Text(StudioBuyer47 ? TEXT("Night Drive studio") : (StarterJob || CustomBuyer) ? TEXT("Home delivery") : TEXT("Northline Retail"),1134,449,19,Carbon,0,true,187);
    Text(CustomBuyer ? TEXT("Direct courier") : StarterJob ? (EliJob ? TEXT("8 Cove Street") : TEXT("21 Pier Lane")) : TEXT("14 Beacon Row"),1134,474,19,Carbon,0,false,187);
    Box(1330,420,54,62,Carbon);
    Readout(TEXT("CH"),1357,438,26,Paper,.5f);
    if (Sim.JobIndex()>=1 && Runs37.Latest.Id && Runs37.Latest.Job==Sim.JobIndex() && Runs37.Latest.Passed)
    {
        const auto& LabelTune=Runs37.Latest.Tune;
        const auto ShipT=Runs37.Latest.Sample(1.f);
        const bool WonB=(PersonalRecords.ChallengeFlags & (1u<<Sim.JobIndex()))!=0;
        const FString Badge=WonB ? TEXT(" ★") : TEXT("");
        const FString TuneLine=FString::Printf(TEXT("%+d MHz  PL %d%%  %.1f dBA%s"),
            LabelTune.ClockOffsetMHz(),LabelTune.PowerLimitPct,ShipT.Metrics.NoiseDBA,*Badge);
        LabelType.Type(TuneLine,1259,497,11.5f,Carbon,700,.5f,248.f);
    }
    Box(1134,511,250,2,Carbon);
    for (int32 I=0; I<28; ++I)
        Box(1135+8.9f*I,521,(I%5==0 || I%3==1) ? 6.6f : 3.f,52,Carbon);
    Readout((StarterJob ? TEXT("VX-10-000") : TEXT("VX-90-000"))+Digits(Sim.JobIndex()+1),1259,583,20,Carbon,.5f);
}
else if (Sim.JobIndex()>0)
{
    // Job advancement proves approval. Nora's edition survives the switch
    // to Northline, where the family-local layout index starts at zero again.
    const auto& PriorCard=Sim.JobBoard(Sim.JobIndex()-1);
    const bool CrossFamily=Sim.Tier()==0;
    const auto& PriorBrand=CrossFamily ? Sim.FirstEdition() : Sim.Brand();
    const int32 PriorLayout=CrossFamily ? Vectra::StarterCount-1 : Sim.Tier()-1;
    const auto& PriorEdition=Sim.Foundry().Cards[ReceiptJob-1];
    const int32 PriorScore=PriorEdition.Score ? PriorEdition.Score : PriorCard.Score;
    const FString PriorBuyer(UTF8_TO_TCHAR(Sim.BuyerName(ReceiptJob-1,PriorEdition.Buyer)));
    const int32 PriorProfit=Sim.DealNet(ReceiptJob-1);
    const int32 Gain=(HasPrice ? (ReceiptScore ? ReceiptScore : Product.Score) : Sim.RequiredScore())-PriorScore;
    const int32 MarginChange=Sim.DealNet(ReceiptJob)-PriorProfit;
    const VectraUI::FStudioUI CompareUI(Canvas,Left,Top,Scale);
    Round(1083,284,382,287,4,Raised);
    CompareUI.Body(FString(PriorBuyer)+TEXT(" approved"),1109,314,21,BodyText,0,330);
    CompareUI.Rect(1109,338,5,23,Swatch(StripeColors[PriorBrand.Stripe[PriorLayout]]));
    CompareUI.Type(UTF8_TO_TCHAR(PriorBrand.Models[PriorLayout]),1126,349,25,White,700,0,313);
    CompareUI.Body(GB(Sim.Capacity(ReceiptJob-1))+TEXT("   /   ")+Digits(PriorScore)+TEXT(" pts   /   ")+
        Money(PriorProfit)+TEXT(" net"),1109,387,20,BodyText,0,330);
    CompareUI.Line(1109,413,1439,413,Rule);
    CompareUI.Body(HasPrice ? FString(TEXT("Your test vs. the last sale")) : TEXT("To meet ")+DeskRecipient+TEXT("'s target"),
        1109,443,20,White,0,330);
    CompareUI.Type(FString(Gain>0 ? TEXT("+") : TEXT(""))+Digits(Gain)+TEXT(" pts"),1109,479,21,White,600,0,182);
    CompareUI.Type((MarginChange<0 ? TEXT("-") : TEXT("+"))+Money(FMath::Abs(MarginChange))+TEXT(" net"),
        1439,479,21,MarginChange<0 ? Amber : Mint,600,1,133);
    CompareUI.Body(StarterJob ?
        (Sim.Kit()==Vectra::EKit::AtBench ? TEXT("Quick fit is ready at the bench.") :
            TEXT("Quick fit opens when parts reach the bench.")) :
        CrossFamily ? TEXT("VX 90 uses 4 GB memory modules.") :
        Vectra::BulkAddUnlocked(Sim.Tier()) ? TEXT("Bulk add is ready in Circuit Supply.") :
        TEXT("The 32 GB job unlocks bulk add."),1109,533,19,BodyText,0,330);
}
else
{
    Round(1083,284,382,287,4,Raised);
    Text(StarterJob ? TEXT("First customers") : TEXT("Northline builds"),1109,310,25,White,0,true,330);
    Text(TEXT("Each approval opens the next build."),1109,353,20,BodyText,0,false,330);
    for (int32 I=0;I<3;++I)
    {
        const auto& Layout=Sim.BoardAt(I);
        const bool Selected=I==Sim.Tier();
        const float Y=405+50.f*I;
        Text(GB(Layout.MemoryGB),1109,Y,22,Selected ? Mint : White,0,true);
        if (StarterJob)
            Text(Selected ? *DeskBuyer : I==0 ? TEXT("Eli") : I==1 ? TEXT("Nora") : TEXT("Northline"),1193,Y,21,Selected ? Mint : BodyText);
        else for (int32 J=0;J<8;++J)
            Round(1193+J*16.f,Y+2,11,18,2,J<Layout.ChipsRequired() ? (I<=Sim.Tier()?Mint:MutedUI) : Panel);
        Text(Selected ? (Purchased ? TEXT("Order") : TEXT("Draft")) : I<Sim.Tier() ? TEXT("Approved") : TEXT("Locked"),
             1438,Y,20,Selected ? Mint : BodyText,1,Selected);
    }
}

// The bottom strip states what can physically happen next. Printing and
// booking use the same target, separated by the physical parcel handoff.
FString Heading, Instruction;
if (NeedsWorkshop)
{
    // Workshop opens on the first unpaid line, even if the printer came first.
    int32 UnpaidItem=0;
    while (UnpaidItem+1<Vectra::EquipmentCount && OrderGear.Has(UnpaidItem)) ++UnpaidItem;
    const auto& NextPurchase=Vectra::EquipmentCatalog[UnpaidItem];
    Heading=TEXT("Next purchase    /    ")+FString(UTF8_TO_TCHAR(NextPurchase.Name))+TEXT("    ")+Money(NextPurchase.Price);
    Instruction=TEXT("In Workshop, press Enter to buy each selected item.");
}
else if (!Purchased)
{
    int32 ToAdd=0;
    while (ToAdd<Vectra::PartCount && Sim.CartCount(ToAdd)==Sim.Required(ToAdd)) ++ToAdd;
    if (ToAdd==Vectra::PartCount)
    {
        Heading=TEXT("Your parts cart is ready");
        Instruction=TEXT("In Circuit Supply, press B to pay ")+Money(Sim.CartTotal())+TEXT(".");
    }
    else if (!StarterJob && Vectra::BulkAddUnlocked(Sim.Tier()))
    {
        Heading=TEXT("Order the parts");
        Instruction=Walker->Bindings.AppLabel(EKeys::A)+TEXT(" adds all missing parts. ")+Walker->Bindings.AppLabel(EKeys::B)+TEXT(" pays for the full kit.");
    }
    else
    {
        Heading=TEXT("Next    /    ")+Digits(Sim.Required(ToAdd)-Sim.CartCount(ToAdd))+
            TEXT(" x ")+UTF8_TO_TCHAR(Sim.Catalog(ToAdd).Name);
        Instruction=Walker->Bindings.AppLabel(EKeys::A)+TEXT(" fills one line at a time. ")+Walker->Bindings.AppLabel(EKeys::B)+TEXT(" pays for the full kit.");
    }
}
else if (InTransit)
{
    Heading=TEXT("Your parts are on the way");
    Instruction=TEXT("The courier will leave the box at the wooden front door in the living room.");
}
else if (Kit==EKit::Delivered)
{
    Heading=TEXT("Unpack the box at the front door");
    Instruction=TEXT("Move the five packages into the organizer on the shelf.");
}
else if (Kit==EKit::Stored && (WaitingEquipment.Mask & ((1<<Vectra::EquipPrinter)-1)))
{
    Heading=TEXT("Finish setting up the workshop");
    Instruction=TEXT("Install the paid equipment before taking the organizer from the shelf.");
}
else if (Kit==EKit::Stored || Kit==EKit::Carried)
{
    Heading=BenchInBedroom ? TEXT("Use the bedroom bench") : TEXT("Use the living room bench");
    Instruction=Kit==EKit::Stored ? TEXT("The organizer is on the shelf next to your front door.") :
        TEXT("Set the organizer on the workbench under the orange lamp.");
}
else if (Ready && !Sim.MeetsSpec())
{
    Heading=TEXT("Below the requested specification");
    Instruction=TEXT("Select ")+GB(Sim.Capacity(ReceiptJob))+TEXT(" at the workbench and test again before shipping.");
}
else if (!HasPrice)
{
    Heading=Sim.IsRunning() ? FString(TEXT("Test in progress")) : TEXT("Build and test one ")+DeskPlatform;
    Instruction=Sim.IsRunning() ? FString(TEXT("Your score and payment will appear here after the test.")) :
        FString(BenchInBedroom ? TEXT("Build at the bedroom bench, then run the city test.") :
            TEXT("Build at the living room bench, then run the city test."));
}
else if (Stage==EDispatch::Bench && !IsSecured())
{
    Heading=TEXT("Fasten the cooler");
    Instruction=TEXT("Your test is on file. Tighten all four screws at the bench before packing.");
}
else if (Stage==EDispatch::Bench && StudioBuyer47 && !Sim.JulesHit47(ReceiptJob))
{
    Heading=TEXT("Score passed. No shoutout yet.");
    Instruction=TEXT("Select Quiet and retest in Relay. Shipping now pays the invoice without airplay.");
}
else if (Stage==EDispatch::Bench || Stage==EDispatch::Carrying)
{
    Heading=ReceiptStable46 ? TEXT("Pack the certified card") : TEXT("Score passed without stability");
    Instruction=Stage==EDispatch::Bench ?
        TEXT("Take the ")+DeskPlatform+TEXT(" from the workbench to the open box beside your PC.") :
        FString(DeskInBedroom ? TEXT("Pack the card beside the bedroom PC.") :
            TEXT("Pack the card beside the living room PC."));
}
else if (CanPrint)
{
    Heading=TEXT("Shipping label preview");
    Instruction=PaperMissing ? (WaitingEquipment.Has(Vectra::EquipPrinter) ? TEXT("Place the boxed printer by the PC first.") : TEXT("Order the ")+Money(Vectra::EquipmentCatalog[Vectra::EquipPrinter].Price)+TEXT(" label printer in Workshop.")) :
        TEXT("Your ")+DeskPlatform+TEXT(" is packed for ")+DeskRecipient+TEXT(".");
}
else if (Stage==EDispatch::Printed)
{
    const float Paper=PrintProgress();
    Heading=Paper<1.f ? TEXT("Printing shipping label") : TEXT("Pick up the printed label");
    Instruction=Paper<1.f ? TEXT("Feeding paper through the desktop printer.") :
        TEXT("Take the label from the printer beside your computer.");
    if (Paper>0.f && Paper<1.f) Box(563,713,440*Paper,3,Mint);
}
else if (Stage==EDispatch::LabelInHand)
{
    Heading=TEXT("Attach the label");
    Instruction=TEXT("Put the label on the box beside the printer.");
}
else if (Stage==EDispatch::Sealed)
{
    Heading=TEXT("Pick up the labelled box");
    Instruction=TEXT("Take the parcel from beside your computer to the front door.");
}
else if (Stage==EDispatch::Labelled)
{
    Heading=TEXT("Take the parcel to the front door");
    Instruction=TEXT("Set it down inside the door. Book pickup there or here in Orders.");
}
else if (CanBook)
{
    Heading=OrderNotice;
    Instruction=TEXT("Your ")+DeskPlatform+TEXT(" is waiting at the front door.");
}
else if (Booked)
{
    Heading=TEXT("Pickup booked");
    Instruction=DeskBuyer+TEXT(" will pay when the courier collects the box.");
}
else if (Sim.BuyerTesting())
{
    Heading=DeskPlatform+TEXT(" delivered to ")+DeskRecipient;
    Instruction=TEXT("Testing now. Keep working or skip to the reply.");
}
else if (Paid && !DeliveredToBuyer)
{
    Heading=DeskPlatform+TEXT(" in transit to ")+DeskBuyer;
    Instruction=TEXT("Paid at pickup. Keep working or skip to the reply.");
}
else if (Sim.CanBeginNextOrder())
{
    const int32 FollowUpJob=ReceiptJob+1;
    Heading=DeskRecipient+TEXT(" approved ")+CurrentModel;
    Instruction=Sim.JulesHit47(ReceiptJob) ? FString(TEXT("Night Drive   /   Two new inquiries in Mail")) :
        Sim.JulesAvailable47() ? TEXT("Next draft   /   ")+GB(Sim.Capacity(FollowUpJob))+TEXT("   /   Jules is in Mail") :
        TEXT("Next draft   /   ")+GB(Sim.Capacity(FollowUpJob))+TEXT("   /   ")+
        Money(Sim.PriceFor(FollowUpJob)-Sim.NextPartsCost())+TEXT(" net   /   6 buyers in Foundry");
}
else
{
    Heading=DeskPlatform+TEXT(" delivered to ")+DeskRecipient;
    Instruction=DeskRecipient+TEXT(" sent test results to your inbox.");
}
Box(563,606,457,1,Rule);
Text(Heading,563,635,27,Paid ? Mint : CanBook ? Amber : White,0,true,493);
Text(Instruction,563,683,22,BodyText,0,false,CanPrint || CanBook || !Purchased || Paid ? 501.f : 895.f);
if (BoxedGear && !HasPrice)
{
    // A later purchase may still be travelling while an earlier box is ready.
    const int32 Arrivals=WaitingEquipment.Ready(Sim.ElapsedSeconds());
    const int32 NextMask=WaitingEquipment.Held ? WaitingEquipment.Held : Arrivals ? Arrivals : WaitingEquipment.Mask;
    int32 BoxedItem=0;
    while (BoxedItem+1<Vectra::EquipmentCount && !(NextMask & (1<<BoxedItem))) ++BoxedItem;
    const FString ParcelItem(UTF8_TO_TCHAR(Vectra::EquipmentCatalog[BoxedItem].Name));
    const FString UseGear=Walker->Bindings.Label(EKeys::E);
    const FString GearAction=WaitingEquipment.Held ?
        UseGear+TEXT("  Quick setup    /    ")+Walker->Bindings.Label(EKeys::B)+TEXT("  Position") :
        Arrivals ? UseGear+TEXT("  Collect at the front door") :
        TEXT("Arriving in ")+Digits(FMath::CeilToInt32(WaitingEquipment.Due-Sim.ElapsedSeconds()))+TEXT(" s");
    Text(TEXT("Paid equipment    /    ")+Digits(WaitingEquipment.Count())+TEXT(" to place    /    ")+
        ParcelItem+TEXT("    /    ")+GearAction,563,737,20,Arrivals ? Mint : BodyText,0,false,895);
}
if(AwaitingReply40)
{
    const int32 Wait40=FMath::Max(1,FMath::CeilToInt32(Sim.EffectiveTransitDuration()-Sim.TransitSeconds()));
    const bool WaitHot40=Over(1089,636,340,60);
    Round(1089,636,340,60,4,WaitHot40 ? Bright : Raised);
    Text(Walker->Bindings.AppLabel(EKeys::T)+TEXT("   Wait for reply   /   ")+Digits(Wait40)+TEXT(" s"),1259,654,22,WaitHot40 ? Ink : Mint,.5f,true,303);
    if((Click && WaitHot40) || Pressed(Walker->Bindings.AppKey(EKeys::T)))
    {
        bWaitForReply=true;
        AllowClickAt=Clock+.52;
        Cue(Vectra::UiConfirm);
    }
}
else if (!Purchased || CanPrint || CanBook || DeliveredToBuyer)
{
    const bool Hot=Over(1089,636,340,60);
    Round(1089,636,340,60,4,Hot ? Bright : Mint);
    Text(DeliveredToBuyer ? (StudioBuyer47 ? TEXT("Read Jules's reply") : Sim.CanBeginNextOrder() ? TEXT("Review next offer") : TEXT("Read buyer feedback")) :
        PaperMissing ? TEXT("Open Workshop") : CanPrint ? TEXT("Print label") : CanBook ? TEXT("Book courier pickup") :
        NeedsWorkshop ? TEXT("Enter   Open Workshop") : TEXT("Enter   Circuit Supply"),
        1259,654,24,Ink,.5f,true,301);
    const bool FollowLink=(Click && Hot) || Pressed(EKeys::Enter);
    if (DeliveredToBuyer && FollowLink)
    {
        const bool ToOffer=Sim.CanBeginNextOrder() && !StudioBuyer47;
        OpenPage(1); bMailOpen=true; InboxRow=ToOffer ? 3 : 0; if(!ToOffer) ReadMail|=CustomerBit;
        AllowClickAt=Clock+.52;
    }
    if (!Purchased && FollowLink)
    {
        OpenPage(NeedsWorkshop ? 8 : 2);
        // This hitbox overlaps the printer order and the supplier's add button.
        if (Click) AllowClickAt=Clock+.52;
    }
    if (CanPrint && (FollowLink || Pressed(Walker->Bindings.AppKey(EKeys::P))))
    {
        if(PaperMissing) OpenPage(8);
        else Sim.PrintLabel(Revision);
    }
    if (CanBook && ((Click && Hot) || Pressed(Walker->Bindings.AppKey(EKeys::S)))) Sim.SchedulePickup(Revision);
}

// Keep the physical label and the incoming history visible. Up to the
// booking, only a real handoff advances the route. The final two legs use
// the same clocks as pickup/payment and the buyer's delivery confirmation.
if (HasPrice)
{
    const bool LabelAttached=Stage==EDispatch::Sealed || Stage==EDispatch::Labelled;
    const int32 Reached=(DeliveredToBuyer || Sim.BuyerTesting()) ? 5 : Paid ? 4 : Booked ? 3 :
        CanBook ? 2 : LabelAttached ? 1 : HasLabel ? 0 : -1;
    const TCHAR* Milestone[]={TEXT("Packed"),TEXT("Labelled"),TEXT("At door"),
        TEXT("Booked"),TEXT("Collected"),TEXT("Delivered")};
    const TCHAR* NextAction[]={TEXT("Pack card"),TEXT("Label box"),TEXT("To door"),
        TEXT("Book pickup"),TEXT("Courier due"),TEXT("In transit")};
    constexpr float OriginX=622.f, PitchX=156.f, RouteY=732.f;
    double LegFraction=0.;
    if (Booked || (Paid && !DeliveredToBuyer && !Sim.BuyerTesting()))
    {
        const double Duration=Booked ? Sim.EffectivePickupSeconds() :
            Sim.CourierSeconds();
        const double Remaining=Booked ? Sim.PickupSecondsLeft() : Duration-Sim.TransitSeconds();
        LegFraction=FMath::Clamp(1.-Remaining/Duration,0.,1.);
        if(Booked) Readout(TEXT("Pickup in ")+
            Digits(FMath::CeilToInt32(Remaining))+TEXT(" s"),1429,651,23,Amber,1);
    }
    Box(OriginX,RouteY-1.5f,5*PitchX,3,Rule);
    if (Reached>0) Box(OriginX,RouteY-1.5f,(Reached+float(LegFraction))*PitchX,3,Mint);
    for (int32 I=0;I<6;++I)
    {
        const bool Done=I<=Reached, Active=I==Reached+1;
        const float X=OriginX+I*PitchX;
        Round(X-12,RouteY-12,24,24,12,Done ? Mint : Active ? Amber : Hairline);
        if (Done) TickMark(X,RouteY,Ink);
        else
        {
            Round(X-9,RouteY-9,18,18,9,Panel);
            if (Active) Round(X-4.5f,RouteY-4.5f,9,9,4.5f,Amber);
        }
        Text(Active ? NextAction[I] : Milestone[I],X,754,20,
            Active ? Amber : Done ? White : MutedUI,.5f,Done || Active,134);
    }
}
return;
