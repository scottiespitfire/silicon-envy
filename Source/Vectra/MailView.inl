// Inbox and reading pane share the same message identities. The buyer's
// reply arrives only after delivery. Accepting the follow-up never checks out.
const auto MailWell=VectraUI::Swatch(0x111518);
const auto Paper=VectraUI::Swatch(0x191E23);
const auto Type=VectraUI::Swatch(0xC9D0D6);
const auto Sage=VectraUI::Swatch(0xACD675);
const bool FollowOn=Sim.CanBeginNextOrder();
const bool NeedsEquipment=EliJob && !Purchased && !Sim.Equipment().Complete();
const auto& NextBoard=Sim.NextBoard();
// Job numbers continue across the VX 10 / VX 90 handoff. Edition slots
// restart at zero, and the first two names live in FirstEdition after that.
const int32 RetailStart=Sim.JobCount()-Vectra::BoardCount;
const auto EditionForJob=[&](int32 Job)->FString
{
    if (Job<RetailStart) return FString(UTF8_TO_TCHAR(Sim.FirstEdition().Models[Job]));
    return FString(UTF8_TO_TCHAR(Sim.Brand().Models[Job-RetailStart]));
};
const bool RepeatRequest=!StarterJob && Sim.Tier()>0 && !HasReply;
const FString PreviousEdition=RepeatRequest ? EditionForJob(Sim.JobIndex()-1) : FString();
const FString CustomerTitle=HasReply ?
    (StarterJob ? FString(EliJob ? TEXT("Approved — 4 GB card works great!") : TEXT("Approved — clean lap at 1080p!")) :
        GB(Product.MemoryGB)+(Sim.Tier()==0 ? TEXT(" passed the city test") :
            Sim.Tier()==1 ? TEXT(" passed on the racing rig") : TEXT(" ready for the showroom"))) :
    RepeatRequest ? TEXT("Reorder  /  ")+GB(Target.MemoryGB)+(Sim.Tier()==1 ? TEXT(" for racing") : TEXT(" for the showroom")) :
    DeskPlatform+TEXT("  /  ")+GB(Target.MemoryGB)+
        (StarterJob ? (EliJob ? TEXT(" for my old PC") : TEXT(" for racing")) :
         Sim.Tier()==0 ? TEXT(" for our demo PC") : Sim.Tier()==1 ? TEXT(" for our racing rig") : TEXT(" for our showroom"));
const TCHAR* NextSender=EliJob ? TEXT("Nora") : TEXT("Maya Ortiz");
const TCHAR* NextFirm=EliJob ? TEXT("PC gamer (referral)") : TEXT("Northline Retail");
const TCHAR* NextAddr=EliJob ? TEXT("nora@inbox.example") : TEXT("maya@northline.example");
const TCHAR* NextInitial=EliJob ? TEXT("N") : TEXT("MO");
const FString NextSubject=FollowOn ?
    (StarterJob && EliJob ? FString(TEXT("New order  /  VX 10  /  8 GB for racing")) :
        TEXT("New order  /  ")+FString(StarterJob ? TEXT("VX 90") : *DeskPlatform)+TEXT("  /  ")+GB(NextBoard.MemoryGB)) :
    FString();
const int32 RowCount=FollowOn ? 4 : 3;
if (InboxRow>=RowCount) InboxRow=0;
const TCHAR* Names[]={*DeskRecipient,TEXT("Jon Bell"),TEXT("Ren Lee"),NextSender};
const TCHAR* Firms[]={StarterJob ? TEXT("PC gamer") : TEXT("Northline Retail"),TEXT("Supplier tip — Circuit Supply"),TEXT("Cherry Hill Flats"),NextFirm};
const TCHAR* Addresses[]={StarterJob ? (EliJob ? TEXT("eli@inbox.example") : TEXT("nora@inbox.example")) :
    TEXT("maya@northline.example"),TEXT("jon@circuitsupply.example"),TEXT("ren@cherryhillflats.example"),NextAddr};
const FString Subjects[]={CustomerTitle, TEXT("Tip: Matching memory modules"), TEXT("Packages and pickups"), NextSubject};
const FString Previews[]={HasReply ? (StarterJob ?
    (EliJob ? TEXT("Game night is back on! Receipt logged — see Nora's new email below.") : TEXT("Textures load right on time! Receipt logged — see Maya's new email below.")) :
    Sim.Tier()==0 ? TEXT("First turn is smooth now. Approved and paid!") :
    Sim.Tier()==1 ? TEXT("The racing rig passed. Approved and paid!") :
    TEXT("All three machines passed. Two buyers would like quotes.")) :
    RepeatRequest ? TEXT("Your ")+PreviousEdition+TEXT(" passed. Can we order a ")+GB(Target.MemoryGB)+TEXT(" edition?") :
    NeedsEquipment ? FString(TEXT("I need a 4 GB VX 10. Open Workshop on the desktop to set up your bench first.")) :
    TEXT("One ")+DeskPlatform+TEXT(" with ")+Digits(Sim.Required(Vectra::MemoryItem))+TEXT(" memory modules. I'll pay ")+
        Money(FTerms::UnitPrice(Target.Score))+TEXT(" at pickup."),
    TEXT("Guide: Each module adds ")+GB(Target.PackageGB)+TEXT(". Match the tray to the order capacity."),
    TEXT("Welcome to Cherry Hill Flats in Elkton, MD (21921)."),
    FollowOn ? (EliJob ? TEXT("Eli passed along your name — I need an 8 GB racing card.") :
        TEXT("Referred by ")+DeskBuyer+TEXT(" — ready to order ")+GB(NextBoard.MemoryGB)+TEXT(".")) : FString()};
const TCHAR* Initials[]={StarterJob ? (EliJob ? TEXT("E") : TEXT("N")) : TEXT("MO"),TEXT("JB"),TEXT("RL"),NextInitial};
const FLinearColor Tints[]={VectraUI::Swatch(0xB4C8FF),Sage,VectraUI::Swatch(0xF5B883),VectraUI::Swatch(0xACD675)};
const auto Avatar=[&](int32 I,float X,float Y)
{
    Round(X,Y,40,40,20,FMath::Lerp(Graphite,Tints[I],.10f));
    Text(Initials[I],X+20,Y+10,18,Tints[I],.5f,true);
};
const auto MailBit=[&](int I){return I==3 ? int(CustomerBit) : (I ? 1<<I : int(CustomerBit));};
const auto MailTime=[&](int I)->FString {
    if (I==3) return TEXT("New");
    if (I>0) return I==1 ? TEXT("09:15") : TEXT("08:30");
    if (HasReply) return Vectra::WorldTime(Sim.ElapsedSeconds()-Sim.TransitSeconds()+Sim.EffectiveTransitDuration()).ClockText();
    return Sim.JobIndex()==0 ? TEXT("09:42") : TEXT("Active");
};
const float Split=bMailOpen ? 496.f : 1520.f;
{
    FCanvasFill MailChrome(160);
    MailChrome.SoftRect(Left+79.f*Scale,Top+108.f*Scale,1442.f*Scale,687.f*Scale,10.f*Scale,StudioRule.CopyWithNewOpacity(.92f));
    MailChrome.SoftRect(Left+80.f*Scale,Top+109.f*Scale,1440.f*Scale,685.f*Scale,9.f*Scale,MailWell);
    MailChrome.SoftRect(Left+104.f*Scale,Top+109.5f*Scale,1392.f*Scale,1.5f*Scale,.75f*Scale,StudioWhite.CopyWithNewOpacity(.14f));
    MailChrome.Flush(Canvas);
}
Box(80,109,Split-80,685,Graphite);
if (bMailOpen)
{
    const bool Back=Over(100,127,168,57);
    Stroke(134,150,124,160,Back?White:MutedUI); Stroke(124,160,134,170,Back?White:MutedUI);
    Text(TEXT("Inbox"),150,143,28,White,0,true);
    if ((Back && Click) || Pressed(EKeys::BackSpace)) { bMailOpen=false; Cue(Vectra::UiBack); return; }
}
else Text(TEXT("Inbox"),122,143,28,White,0,true);
Text(Unread ? Digits(Unread)+TEXT(" unread") : FString(TEXT("All read")),Split-37,149,19,MutedUI,1);
Box(111,197,Split-144,1,Rule);
if (Pressed(EKeys::Up) || Pressed(EKeys::Down))
{
    InboxRow=(InboxRow+(Pressed(EKeys::Down)?1:(RowCount-1)))%RowCount;
    if (bMailOpen) ReadMail|=MailBit(InboxRow);
}
const float RowPitch=FollowOn ? 94.f : 120.f;
const float RowH=FollowOn ? 90.f : 115.f;
for (int I=0; I<RowCount; ++I)
{
    const float Y=213+I*RowPitch;
    const bool Hover=Over(98,Y,Split-116,RowH), Chosen=I==InboxRow;
    const bool Fresh=(ReadMail&MailBit(I))==0 || (I==3 && !(bMailOpen && InboxRow==3));
    if (Hover || Chosen) Round(98,Y,Split-116,RowH,5,Hover?Raised:Paper);
    if (Chosen) Box(98,Y+10,3,RowH-20,Mint);
    if (Fresh) Round(112,Y+RowH*.30f,7,7,3.5,Mint);
    Avatar(I,129,Y+(bMailOpen ? 10 : (RowH-40.f)*.5f));
    Text(Names[I],184,Y+(bMailOpen ? 10 : (FollowOn ? 18 : 29)),21,White,0,Fresh || Chosen,171);
    Text(Firms[I],184,Y+(bMailOpen ? 36 : (FollowOn ? 46 : 58)),17,Tints[I],0,false,205);
    Readout(MailTime(I),Split-40,Y+(FollowOn ? 16 : 24),17,I==3 ? Sage : MutedUI,1);
    if (bMailOpen) Text(Subjects[I],131,Y+(FollowOn ? 62 : 76),18,Fresh ? White : Type,0,Fresh,320);
    else
    {
        Text(Subjects[I],408,Y+(FollowOn ? 17 : 27),22,White,0,Fresh,838);
        Text(Previews[I],408,Y+(FollowOn ? 49 : 60),19,MutedUI,0,false,870);
    }
    if ((Hover && Click) || (!bMailOpen && Chosen && Pressed(EKeys::Enter)))
    {
        InboxRow=I; bMailOpen=true; ReadMail|=MailBit(I); Cue(Vectra::UiOpen); return;
    }
}
// The full inbox is a product history. A saved draft belongs only to the
// next job, including while the shipped edition is still in transit.
if (!bMailOpen)
{
    Box(122,606,1356,1,Rule);
    Text(TEXT("Customer builds"),124,624,21,Type,0,true);
    const int32 ApprovedCount=Sim.JobIndex()+(HasReply ? 1 : 0);
    Text(Digits(ApprovedCount)+TEXT(" of ")+Digits(Sim.JobCount())+TEXT(" approved"),1478,625,19,Sage,1);
    const float StepWidth=1368.f/Sim.JobCount();
    for (int32 Job=0;Job<Sim.JobCount();++Job)
    {
        const float X=124.f+StepWidth*Job;
        const bool Approved=Job<ApprovedCount;
        const bool Active=Job==Sim.JobIndex() && !Approved;
        const bool Offered=FollowOn && Job==Sim.JobIndex()+1;
        const bool Drafted=Job==Sim.JobIndex()+1 && PendingModel[0];
        const TCHAR* Buyer=Job>=RetailStart ? TEXT("Northline") : Job==0 ? TEXT("Eli") : TEXT("Nora");
        const auto Color=Approved || Offered ? Sage : Active ? White : MutedUI;
        Round(X,663,StepWidth-16,3,1,Approved ? Mint : Offered ? Sage : Active ? White : Rule);
        Text(FString(Buyer)+TEXT("  /  ")+GB(Sim.JobBoard(Job).MemoryGB),X,677,20,Color,0,true,StepWidth-19);
        if (Active || Approved || Drafted)
            Text(Drafted ? FString(UTF8_TO_TCHAR(PendingModel)) : EditionForJob(Job),
                X,706,20,White,0,false,StepWidth-19);
        Text(Approved ? TEXT("Approved") : Active ? (Sim.BuyerTesting() ? TEXT("Buyer testing") :
            Paid ? TEXT("In transit") : TEXT("Active")) :
            Offered ? (Drafted ? TEXT("Offer with draft") : TEXT("New offer")) :
            Drafted ? TEXT("Draft saved") : TEXT("Locked"),X,736,17,Color,0,false,StepWidth-19);
    }
    return;
}
// The reading pane keeps only the compact family summary.
Box(122,606,324,1,Rule);
Text(StarterJob ? TEXT("First customers") : TEXT("Northline builds"),124,629,20,Type,0,true);
for (int I=0; I<3; ++I)
{
    const float X=126+I*113.f;
    const bool Done=I<Sim.Tier() || (I==Sim.Tier() && HasReply);
    const bool Current=I==Sim.Tier() && !Done;
    const bool Available=I==Sim.Tier()+1 && FollowOn;
    const auto Color=Done || Available ? Sage : Current ? White : MutedUI;
    Round(X,675,96,3,1,Done ? Mint : Available ? Sage : Current ? White : Rule);
    Text(GB(Sim.BoardAt(I).MemoryGB),X,692,21,Color,0,true);
    Text(Done ? TEXT("Approved") : Current ? TEXT("Active") : Available ? TEXT("New offer") : TEXT("Locked"),X,723,17,Color);
}
Box(495,109,1,685,Rule);
const int I=InboxRow;
const bool Review=I==0 && HasReply;
const bool Accept=(I==3 || I==0) && FollowOn;
Text(Subjects[I],564,157,29,White,0,true,850);
Avatar(I,565,216);
Text(Names[I],622,214,21,White,0,true);
Text(Addresses[I],622,242,17,MutedUI);
Text(MailTime(I),1432,224,18,MutedUI,1);
const FString OnAir=I==0 && Sim.FirstApproved() ? Home.NewsGuide(Sim.ElapsedSeconds()) : FString();
if (!OnAir.IsEmpty())
    Text(OnAir,1432,249,17,Sage,1,false,410);
else if (Review && Sim.JobIndex()==0 && Sim.FirstApproved())
    Text(TEXT("First sale framed by the patio door"),1432,249,17,Sage,1,false,410);
else if (I==0 && RepeatRequest)
    Text(TEXT("Returning customer  /  Order ")+Digits(Sim.Tier()+1),1432,249,17,Sage,1,false,410);
Box(565,283,867,1,Rule);
const auto Line=[&](int LineIndex,const FString& Copy){
    Text(Copy,566,307+LineIndex*34.f,21,Type,0,false,844);
};
const auto& Offer=Accept ? NextBoard : Target;
const int OfferScore=!Accept ? Sim.RequiredScore() : StarterJob ? (EliJob ? 11000 : 18000) :
    Sim.Tier()==0 ? 20000 : 21000;
const FString OfferPlatform=Accept && StarterJob && !EliJob ? FString(TEXT("VX 90")) : DeskPlatform;
if (I==0)
{
    ReadMail|=CustomerBit;
    if (Review)
    {
        // Packing locks this edition's name. Keep its result separate from
        // the new offer, even when the referral changes the board family.
        Line(0,CurrentModel+TEXT(" (")+GB(Product.MemoryGB)+TEXT(") scored ")+Digits(Product.Score)+
            TEXT(" in Relay, ")+Digits(Product.Score-Sim.RequiredScore())+TEXT(" above the ")+
            Digits(Sim.RequiredScore())+TEXT(" target."));
        if (StarterJob)
        {
            Line(1,EliJob ? TEXT("It ran a full match in my old PC on slot power alone. No extra cable!") :
                TEXT("I took the hairpin at 1080p and the track markings were already there."));
            Line(2,EliJob ? TEXT("I gave Nora your name. Her racing PC has a spare lead for the 8 GB card.") :
                TEXT("Maya saw my lap. She needs a 16 GB VX 90 for Northline's demo PC."));
        }
        else
        {
            Line(1,Sim.Tier()==0 ? TEXT("I replayed the city demo. The camera took that first turn without a hitch.") :
                Sim.Tier()==1 ? TEXT("We ran two laps on the racing rig. The track textures stayed sharp both times.") :
                TEXT("We loaded our biggest showroom scene and walked through it in one take."));
            Line(2,Sim.Tier()==0 ? TEXT("Could you build a 24 GB version for the racing rig?") :
                Sim.Tier()==1 ? TEXT("One last build. Can you get the showroom PC up to 32 GB?") :
                TEXT("All three rigs are ready. Cedar College and Drift Animation want quotes."));
        }
        Line(3,StarterJob ? TEXT("Thanks, ")+DeskBuyer : FString(TEXT("Thanks, Maya")));
        // Dynamic tuning-aware feedback & personal record recognition (clears the offer box at y=459).
        if (!EliJob && (PersonalRecords.BestEfficiency>0.f || PersonalRecords.QuietestDBA>0.f))
        {
            const bool Quiet=PersonalRecords.QuietestDBA>0.f && PersonalRecords.QuietestDBA<=36.f;
            const FString TuneNote=Quiet ?
                FString::Printf(TEXT("Studio best: Whisper-quiet at %.1f dBA — barely audible under load."),PersonalRecords.QuietestDBA) :
                FString::Printf(TEXT("Studio best: %.2f FPS/W efficiency recorded across your builds."),PersonalRecords.BestEfficiency);
            Text(TuneNote,566,431,17,Sage,0,false,844);
        }
        else if (BonusEarnedUSD>0)
        {
            Text(FString::Printf(TEXT("Bonus logged: $%d total challenge bonuses earned."),BonusEarnedUSD),566,431,17,Sage,0,false,844);
        }
    }
    else if (StarterJob)
    {
        Line(0,EliJob ? TEXT("I'm keeping my old PC for game nights. It has no spare GPU power lead.") :
            TEXT("Eli sent me your way. Track textures pop in late when I race at 1080p."));
        Line(1,EliJob ? TEXT("Could you build a 4 GB VX 10 that runs within the slot's 75 W limit?") :
            TEXT("Could you build an 8 GB VX 10? I have a spare lead for the extra power."));
        Line(2,NeedsEquipment ? (Sim.Equipment().Has(Vectra::EquipBench) ?
            TEXT("Finish the equipment list in Workshop before you order the card parts.") :
            TEXT("Open Workshop on the desktop. Buy the test bench first, then the other gear.")) :
            TEXT("Run the city test in Relay. I'll pay when the courier picks it up."));
        Line(3,NeedsEquipment ? FString(TEXT("Please run Relay on the test PC before you ship. Thanks, Eli")) :
            TEXT("Thanks, ")+DeskBuyer);
    }
    else if (RepeatRequest)
    {
        const auto& LastBuild=Sim.JobBoard(Sim.JobIndex()-1);
        Line(0,TEXT("Your ")+PreviousEdition+TEXT(" (")+GB(LastBuild.MemoryGB)+
            (Sim.Tier()==1 ? TEXT(") smoothed out our city demo.") : TEXT(") kept our racing rig sharp.")));
        Line(1,TEXT("Can you build a ")+GB(Target.MemoryGB)+TEXT(" VX 90 for ")+
            (Sim.Tier()==1 ? TEXT("the racing rig's track textures?") : TEXT("our largest showroom scene?")));
        Line(2,TEXT("We need ")+Digits(Sim.RequiredScore())+TEXT(" in Relay, ")+
            Digits(Sim.RequiredScore()-LastBuild.Score)+TEXT(" points above the last card."));
        Line(3,TEXT("I'll pay at pickup. Thanks, Maya"));
    }
    else
    {
        Line(0,RetailStart ? TEXT("Nora sent me your way. Our city demo stutters at the first corner.") :
            TEXT("Our city demo stutters every time the camera rounds the first corner."));
        Line(1,TEXT("Could you build one ")+GB(Target.MemoryGB)+TEXT(" VX 90 and run the city test?"));
        Line(2,TEXT("Send the card to Northline. I'll pay when the courier collects it."));
        Line(3,TEXT("Thanks, Maya"));
    }
}
else if (I==1)
{
    Line(0,TEXT("For ")+GB(Target.MemoryGB)+TEXT(", use ")+Digits(Sim.Required(Vectra::MemoryItem))+
        TEXT(" modules of ")+GB(Target.PackageGB)+TEXT(" each."));
    Line(1,Sim.Required(Vectra::MemoryItem)==Sim.Catalog(Vectra::MemoryItem).Required ?
        TEXT("This build uses every memory position on the board.") :
        TEXT("Leave the other positions empty. Follow the marked pads on the mat."));
    Line(2,TEXT("They arrive on one tray. Fit each one separately before the heatsink."));
    Line(3,TEXT("Jon"));
}
else if (I==3 && FollowOn)
{
    Line(0,EliJob ? TEXT("Eli gave me your name — I heard your 4 GB card nailed game night.") :
        DeskBuyer+TEXT(" recommended your shop for my next build."));
    Line(1,TEXT("Could you build one ")+GB(Offer.MemoryGB)+TEXT(" ")+OfferPlatform+TEXT("?"));
    Line(2,TEXT("Target score is ")+Digits(OfferScore)+TEXT(" in Relay. I'll pay ")+
        Money(FTerms::UnitPrice(OfferScore))+TEXT(" when the courier collects it."));
    Line(3,TEXT("Thanks, ")+FString(NextSender));
}
else
{
    Line(0,Previews[2]); Line(1,TEXT("The driver leaves packages at the wooden front door in the living room."));
    Line(2,TEXT("Sending one out? Set the labeled box just inside and book pickup."));
    Line(3,TEXT("Ren")); return;
}
// An unaccepted follow-up quotes the new board, never the previous tray.
const int32 Modules=Offer.ChipsRequired();
const FString Heading=Accept && PendingModel[0] ? TEXT("Draft  /  ")+FString(UTF8_TO_TCHAR(PendingModel)) :
    FString(Accept ? (EliJob ? TEXT("Nora's offer") : TEXT("Northline offer")) :
    Review ? TEXT("Approved") : TEXT("Parts list"));
Round(564,459,869,194,5,Paper);
Text(Heading+TEXT("    /    ")+OfferPlatform+TEXT("    /    ")+GB(Offer.MemoryGB),585,478,22,Tints[I],0,true,545);
Readout(TEXT("Parts  ")+Money(Offer.CostUSD),1409,479,21,White,1);
Text(TEXT("1 PCB     /     1 GPU package     /     ")+Digits(Modules)+TEXT(" x ")+GB(Offer.PackageGB)+TEXT(" memory modules"),
    585,515,21,White,0,false,821);
Text(TEXT("1 heatsink     /     1 dual-fan shroud"),585,547,21,White,0,false,405);
Text(Digits(Offer.PowerWatts)+(Offer.PowerWatts<=75 ? TEXT(" W fits the 75 W slot") :
    TEXT(" W exceeds 75 W   /   Lead required")),1409,547,20,Sage,1,true,394);
Box(585,587,824,1,Rule);
Text(Digits(OfferScore)+TEXT(" points minimum"),585,606,20,BodyText,0,false,280);
Text(Money(FTerms::UnitPrice(Offer.Score))+(Paid && !Accept ? TEXT(" paid at pickup") : TEXT(" at pickup")),901,606,20,BodyText,0,false,245);
Text(Money(FTerms::Profit(Offer))+TEXT(" profit per card"),1409,606,20,Sage,1,true,215);
if (NeedsEquipment)
{
    const int32 GearDue=Sim.Equipment().Remaining();
    Text(TEXT("Setup left ")+Money(GearDue)+TEXT("   /   Cash after setup and parts ")+Money(Sim.Cash()-GearDue-Offer.CostUSD),
        565,676,21,Type,0,true,510);
    Text(TEXT("In Browser, choose 'Set up workshop' before checkout."),565,708,19,MutedUI,0,false,510);
}
else if (Sim.BuyerTesting())
    Text(DeskRecipient+TEXT(" is testing your card. Feedback in ")+
        Digits(FMath::CeilToInt32(Sim.EffectiveTransitDuration()-Sim.TransitSeconds()))+TEXT(" s."),
        565,692,20,Type,0,true,510);
else if (Accept || !Purchased)
{
    Text(TEXT("Cash ")+Money(Sim.Cash())+TEXT("   /   After parts ")+Money(Sim.Cash()-Offer.CostUSD),565,676,21,Type,0,true,510);
    Text(Accept && EliJob ? TEXT("Accept to unlock Quick fit. Pay at checkout.") :
        Accept && Offer.MemoryGB==32 ? TEXT("Accept to unlock bulk add in Circuit Supply.") :
        Accept ? TEXT("Accept to open Circuit Supply. Pay at checkout.") : TEXT("Order these parts from Circuit Supply in Browser."),
        565,708,19,MutedUI,0,false,510);
}
else Text(Review ? TEXT("Find both quotes in Orders.") : TEXT("Order details"),565,692,21,Type,0,true,480);
const bool Hot=Over(1100,675,333,57);
Round(1100,675,333,57,5,Hot ? Bright : Mint);
const FString Action=Accept ? TEXT("Accept ")+GB(Offer.MemoryGB)+TEXT(" build") :
    Sim.PairUnlocked() ? FString(TEXT("Review buyer offers")) : Paid ? FString(TEXT("View receipt")) : Purchased ? FString(TEXT("View order")) : FString(TEXT("Review parts list"));
Text(Action,1266,692,21,Ink,.5f,true,296);
if ((Hot && Click) || Pressed(EKeys::Enter))
{
    if (Accept)
    {
        if (!Sim.BeginNextOrder(Revision)) return;
        if(PendingModel[0])
        {
            auto Draft=Sim.Brand();
            FMemory::Memcpy(Draft.Models[Sim.Tier()],PendingModel,sizeof(PendingModel));
            Draft.Stripe[Sim.Tier()]=PendingFinish;
            if(Sim.SetBrand(Draft,Sim.Revision()))
            {
                FMemory::Memzero(PendingModel);
                PendingFinish=0;
            }
        }
        for(auto& Corners : ScrewOrder) Corners=0xe4;
        for(auto& Count : ScrewCount) Count=0;
        for(auto& Step : Prep) Step=0;
        for(auto& ReadyStencil : bStenciled) ReadyStencil=false;
        for(auto& Run : PlacedPads) Run={};
        bDriverPicked=bToolHeld=false; ToolCharge=0.f;
        ReflowDesign=INDEX_NONE;
        UpdateBrandStripe();
        bBuyerReplied=bExploded=bRigConnected=bTestLog=false;
        DriverStart=-1.; Gap=Turn=Tilt=0.f;
        ReadMail=(ReadMail&4)|1;
        DisplayedBench=DisplayedPieces=-1;
        ShopRow=0;
        ShowResultUntil=0.;
        RefreshParts(false);
        OpenPage(2,Vectra::UiConfirm);
        AllowClickAt=Clock+.52;
        if (ActiveSlot>=0) SaveProgress(true);
    }
    else OpenPage(Purchased ? 3 : 2);
}
