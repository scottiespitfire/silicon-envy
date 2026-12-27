// Inbox and reading pane share the same message identities. The buyer's
// reply arrives only after delivery. Accepting the follow-up never checks out.
const auto MailWell=VectraUI::Swatch(0x111518);
const auto Paper=VectraUI::Swatch(0x191E23);
const auto Type=VectraUI::Swatch(0xC9D0D6);
const auto Sage=VectraUI::Swatch(0xACD675);
const bool FollowOn=Sim.CanBeginNextOrder();
const bool NeedsEquipment=EliJob && !Purchased && !Sim.Equipment().BuildReady();
const auto& NextBoard=Sim.NextBoard();
// Job numbers continue across the VX 10 / VX 90 handoff. Edition slots
// restart at zero, and the first two names live in FirstEdition after that.
const int32 RetailStart=Sim.JobCount()-Vectra::BoardCount;
const auto EditionForJob=[&](int32 Job)->FString
{
    if (Job<RetailStart) return FString(UTF8_TO_TCHAR(Sim.FirstEdition().Models[Job]));
    return FString(UTF8_TO_TCHAR(Sim.Brand().Models[Job-RetailStart]));
};
const int32 MailJob=Sim.JobIndex();
const int32 MailCapacity=Sim.Capacity(MailJob);
const int32 MailSale=Sim.PriceFor(MailJob)+Sim.CraftPremium(MailJob);
const int32 PreviousBuyer=MailJob ? Sim.Foundry().Cards[MailJob-1].Buyer : 0;
const bool RepeatRequest=!CustomBuyer && !PreviousBuyer && !StarterJob && Sim.Tier()>0 && !HasReply;
const FString PriorName=MailJob ? FString(UTF8_TO_TCHAR(Sim.BuyerName(MailJob-1,PreviousBuyer))) : FString();
const TCHAR* const Address39[]={TEXT(""),TEXT("jae@inbox.example"),TEXT("sam@inbox.example"),TEXT("hana@inbox.example"),TEXT("quinn@inbox.example"),TEXT("dev@inbox.example")};
const TCHAR* const Initial39[]={TEXT(""),TEXT("JP"),TEXT("SR"),TEXT("HC"),TEXT("QT"),TEXT("DS")};
const int32 MailRating=Sim.RatingFor(MailJob);
const FString BuyerFocus(UTF8_TO_TCHAR(Sim.BuyerBrief(MailJob,CustomBuyer)));
const FString PreviousEdition=RepeatRequest ? EditionForJob(Sim.JobIndex()-1) : FString();
const FString CustomerTitle=CustomBuyer ? (HasReply ?
    TEXT("Approved  /  ")+GB(MailCapacity)+TEXT("  /  ")+Digits(MailRating)+TEXT(" of 5 stars") :
    BuyerFocus+TEXT("  /  ")+GB(MailCapacity)+TEXT(" request")) : HasReply ?
    (StarterJob ? FString(EliJob ? TEXT("Approved - game night is back!") : TEXT("Approved - clean lap at 1080p!")) :
        GB(MailCapacity)+(Sim.Tier()==0 ? TEXT(" passed the city test") :
            Sim.Tier()==1 ? TEXT(" passed on the racing rig") : TEXT(" ready for the showroom"))) :
    RepeatRequest ? TEXT("Reorder  /  ")+GB(MailCapacity)+(Sim.Tier()==1 ? TEXT(" for racing") : TEXT(" for the showroom")) :
    DeskPlatform+TEXT("  /  ")+GB(MailCapacity)+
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
const TCHAR* Firms[]={CustomBuyer ? *BuyerFocus : StarterJob ? TEXT("PC gamer") : TEXT("Northline Retail"),TEXT("Supplier tip - Circuit Supply"),TEXT("Cherry Hill Flats"),NextFirm};
const TCHAR* Addresses[]={CustomBuyer ? Address39[CustomBuyer] :
    StarterJob ? (EliJob ? TEXT("eli@inbox.example") : TEXT("nora@inbox.example")) :
    TEXT("maya@northline.example"),TEXT("jon@circuitsupply.example"),TEXT("ren@cherryhillflats.example"),NextAddr};
const FString Subjects[]={CustomerTitle, TEXT("Tip: Matching memory modules"), TEXT("Packages and pickups"), NextSubject};
const FString Previews[]={CustomBuyer ? (HasReply ?
    Money(MailSale)+TEXT(" paid at pickup. Read my feedback on the ")+GB(MailCapacity)+TEXT(" card.") :
    FString(UTF8_TO_TCHAR(Sim.BuyerGoal(MailJob,CustomBuyer)))+TEXT(".")+
        TEXT(" My offer is ")+Money(Sim.PriceFor(MailJob))+TEXT(".")) : HasReply ? (StarterJob ?
    (EliJob ? TEXT("We got the whole squad back together. I gave Nora your name.") : TEXT("I could see the braking line in time. Maya wants a demo card.")) :
    Sim.Tier()==0 ? TEXT("First turn is smooth now. Approved and paid!") :
    Sim.Tier()==1 ? TEXT("The racing rig passed. Approved and paid!") :
    TEXT("All three machines passed. Two buyers would like quotes.")) :
    RepeatRequest ? TEXT("Your ")+PreviousEdition+TEXT(" passed. Can we order a ")+GB(MailCapacity)+TEXT(" edition?") :
    EliJob ? TEXT("Our Friday game needs ")+GB(Sim.JobBoard(MailJob).MemoryGB)+TEXT(" of video memory. My old card only has 2 GB.") :
    TEXT("One ")+DeskPlatform+TEXT(" with ")+Digits(Sim.Required(Vectra::MemoryItem))+TEXT(" memory modules. I'll pay ")+
        Money(Sim.PriceFor(MailJob))+TEXT(" at pickup."),
    TEXT("Guide: Each module adds ")+GB(Target.PackageGB)+TEXT(". Match the tray to the order capacity."),
    TEXT("Welcome to Cherry Hill Flats in Elkton, MD (21921)."),
    FollowOn ? (EliJob ? DeskBuyer+TEXT(" sent me. I need an 8 GB racing card. There's an optional $25 bonus.") :
        TEXT("Referred by ")+DeskBuyer+TEXT(" — ready to order ")+GB(NextBoard.MemoryGB)+TEXT(".")) : FString()};
const TCHAR* Initials[]={CustomBuyer ? Initial39[CustomBuyer] : StarterJob ? (EliJob ? TEXT("E") : TEXT("N")) : TEXT("MO"),TEXT("JB"),TEXT("RL"),NextInitial};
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
        const int32 Customer=Sim.Foundry().Cards[Job].Buyer;
        const FString Buyer(UTF8_TO_TCHAR(Sim.BuyerName(Job,Customer)));
        const auto Color=Approved || Offered ? Sage : Active ? White : MutedUI;
        Round(X,663,StepWidth-16,3,1,Approved ? Mint : Offered ? Sage : Active ? White : Rule);
        Text(FString(Buyer)+TEXT("  /  ")+GB(Sim.Capacity(Job)),X,677,20,Color,0,true,StepWidth-19);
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
Text(StarterJob ? TEXT("First customers") : TEXT("Customer builds"),124,629,20,Type,0,true);
for (int I=0; I<3; ++I)
{
    const float X=126+I*113.f;
    const bool Done=I<Sim.Tier() || (I==Sim.Tier() && HasReply);
    const bool Current=I==Sim.Tier() && !Done;
    const bool Available=I==Sim.Tier()+1 && FollowOn;
    const auto Color=Done || Available ? Sage : Current ? White : MutedUI;
    Round(X,675,96,3,1,Done ? Mint : Available ? Sage : Current ? White : Rule);
    Text(GB(Sim.Capacity(MailJob-Sim.Tier()+I)),X,692,21,Color,0,true);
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
const int32 OfferJob=MailJob+int32(Accept);
const auto& Offer=Sim.JobBoard(OfferJob);
const int32 OfferCapacity=Sim.Capacity(OfferJob);
const int32 OfferCost=Sim.ProductCost(OfferJob);
const int32 OfferPayment=Sim.PriceFor(OfferJob)+Sim.CraftPremium(OfferJob);
const int OfferScore=!Accept ? Sim.RequiredScore() : StarterJob ? (EliJob ? 11000 : 18000) :
    Sim.Tier()==0 ? 20000 : 21000;
const FString OfferPlatform=Accept && StarterJob && !EliJob ? FString(TEXT("VX 90")) : DeskPlatform;
// The referral and accepted job show the same terms. Challenge money is
// credited by Relay on a passing run, never added to the pickup quote.
const auto NoraBrief=[&](const FString& Referrer)
{
    Line(0,Referrer+TEXT(" sent me. At 1080p the braking line pops in too late at the hairpin."));
    Line(1,TEXT("My PC has the extra power lead for the ")+GB(OfferCapacity)+TEXT(" VX 10. Can you test it?"));
    if (OfferCapacity!=8)
    {
        Line(2,TEXT("My optional $25 efficiency test is for the 8 GB version only."));
        Line(3,TEXT("A regular pass is enough for the sale and Maya's referral. Thanks, Nora"));
        return;
    }
    Line(2,TEXT("Optional $25 for a passing run at 60+ FPS through the whole turn (7.10-8.40 s)"));
    Line(3,TEXT("and 115 W max under peak load. Paid once, separately from pickup. Thanks, Nora"));
};
if (I==0)
{
    ReadMail|=CustomerBit;
    if (Review)
    {
        // Packing locks this edition's name. Keep its result separate from
        // the new offer, even when the referral changes the board family.
        const auto& SoldRun=Runs37.Shipped[MailJob];
        const bool HasSoldRun=SoldRun.Id && SoldRun.Job==MailJob && SoldRun.Passed;
        const int32 SoldScore=HasSoldRun ? SoldRun.Score : (Sim.BuildSpec().Score ? Sim.BuildSpec().Score : Product.Score);
        Line(0,TEXT("Your ")+CurrentModel+TEXT(" (")+GB(MailCapacity)+TEXT(") scored ")+Digits(SoldScore)+
            TEXT(" in Relay. I needed ")+Digits(Sim.RequiredScore())+TEXT("."));
        if (CustomBuyer)
        {
            Line(1,FString(UTF8_TO_TCHAR(Sim.CustomerReview(MailJob))));
            Line(2,Digits(MailRating)+TEXT(" of 5 stars. Paid ")+Money(MailSale)+TEXT(" at pickup, including ")+
                Money(Sim.CraftPremium(MailJob))+TEXT(" for workmanship."));
        }
        else if (StarterJob)
        {
            static const TCHAR* const GameNight[]={
                TEXT("Five of us made game night. First time in months I got to play instead of watch."),
                TEXT("My old tower lasted through overtime. I can keep it for another season."),
                TEXT("We won our first match with your card. I kept the box with your name on it.")};
            Line(1,MailRating<5 ? FString(UTF8_TO_TCHAR(Sim.CustomerReview(MailJob))) : EliJob ? GameNight[FounderProfile.Story] :
                TEXT("I saw the braking line before the hairpin at 1080p. Finally nailed that turn!"));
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
        Line(3,(StarterJob || CustomBuyer) ? TEXT("Thanks, ")+DeskBuyer : FString(TEXT("Thanks, Maya")));
        // Dynamic tuning-aware feedback & personal record recognition (clears the offer box at y=459).
        if (StarterJob && !EliJob && !CustomBuyer)
        {
            const bool PaidInRelay=(PersonalRecords.ChallengeFlags & (1u<<MailJob))!=0;
            const FString Detail=HasSoldRun ?
                FString::Printf(TEXT("Hairpin low %.2f FPS   /   Peak %.2f W     "),SoldRun.Hairpin,SoldRun.PeakWatts) : FString();
            Text(Detail+(PaidInRelay ? TEXT("$25 paid in Relay, separate from pickup.") :
                TEXT("Base test passed. Maya's offer is open.")),566,431,17,Sage,0,false,844);
        }
        else if (!EliJob && (PersonalRecords.BestEfficiency>0.f || PersonalRecords.QuietestDBA>0.f))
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
    else if (CustomBuyer)
    {
        const TCHAR* const Stories39[]={TEXT(""),TEXT("Can you keep the last turn smooth when the whole grid is in frame?"),
            TEXT("The edit bay keeps dropping frames when I scrub a full timeline."),
            TEXT("My home cinema PC sits beside the couch. I hear it in every quiet scene."),
            TEXT("I want to push this card after work. Leave me room on the core clock."),
            TEXT("We need the same kit in every store and enough margin on each unit.")};
        Line(0,Stories39[CustomBuyer]);
        Line(1,TEXT("Please build ")+GB(MailCapacity)+TEXT(" and score at least ")+Digits(Sim.RequiredScore())+TEXT(" in Relay."));
        Line(2,TEXT("My priority   /   ")+FString(UTF8_TO_TCHAR(Sim.BuyerGoal(MailJob,CustomBuyer))));
        Line(3,TEXT("I'll pay ")+Money(Sim.PriceFor(MailJob))+TEXT(" at pickup, plus earned bonuses. Thanks, ")+DeskBuyer);
    }
    else if (EliJob)
    {
        static const TCHAR* const FirstNote[]={
            TEXT("can we get the whole crew back online this Friday?"),
            TEXT("you said my old PC still had a few good years in it."),
            TEXT("I promised I'd be your first paying customer. I'm in.")};
        Line(0,FString(UTF8_TO_TCHAR(FounderProfile.Name))+TEXT(", ")+FirstNote[FounderProfile.Story]);
        Line(1,TEXT("My 2 GB card drops me before the match starts. Could you build a ")+GB(MailCapacity)+TEXT(" VX 10?"));
        Line(2,TEXT("No spare lead here. Can you test it in Relay on slot power alone?"));
        Line(3,TEXT("I'll pay ")+Money(Sim.PriceFor(MailJob))+TEXT(" at pickup, plus any bonuses. Thanks, Eli"));
    }
    else if (StarterJob)
    {
        NoraBrief(FString(PriorName));
    }
    else if (RepeatRequest)
    {
        const int32 LastScore=Sim.Foundry().Cards[MailJob-1].Score;
        Line(0,TEXT("Your ")+PreviousEdition+TEXT(" (")+GB(Sim.Capacity(MailJob-1))+
            (Sim.Tier()==1 ? TEXT(") smoothed out our city demo.") : TEXT(") kept our racing rig sharp.")));
        Line(1,TEXT("Can you build a ")+GB(MailCapacity)+TEXT(" VX 90 for ")+
            (Sim.Tier()==1 ? TEXT("the racing rig's track textures?") : TEXT("our largest showroom scene?")));
        Line(2,TEXT("We need ")+Digits(Sim.RequiredScore())+TEXT(" in Relay. The last card scored ")+
            Digits(LastScore ? LastScore : Sim.JobBoard(MailJob-1).Score)+TEXT("."));
        Line(3,TEXT("I'll pay at pickup. Thanks, Maya"));
    }
    else
    {
        Line(0,RetailStart ? FString(PriorName)+TEXT(" sent me your way. Our demo stutters at the first corner.") :
            TEXT("Our city demo stutters every time the camera rounds the first corner."));
        Line(1,TEXT("Could you build one ")+GB(MailCapacity)+TEXT(" VX 90 and run the city test?"));
        Line(2,TEXT("Send the card to Northline. I'll pay when the courier collects it."));
        Line(3,TEXT("Thanks, Maya"));
    }
}
else if (I==1)
{
    Line(0,TEXT("For ")+GB(MailCapacity)+TEXT(", use ")+Digits(Sim.Required(Vectra::MemoryItem))+
        TEXT(" modules of ")+GB(Target.PackageGB)+TEXT(" each."));
    Line(1,Sim.Required(Vectra::MemoryItem)>=Sim.Catalog(Vectra::MemoryItem).Required ?
        TEXT("This build uses every memory position on the board.") :
        TEXT("Leave the other positions empty. Follow the marked pads on the mat."));
    Line(2,TEXT("They arrive on one tray. Fit each one separately before the heatsink."));
    Line(3,TEXT("Jon"));
}
else if (I==3 && FollowOn && EliJob)
{
    NoraBrief(DeskBuyer);
}
else if (I==3 && FollowOn)
{
    Line(0,DeskBuyer+TEXT(" recommended your shop for my next build."));
    Line(1,TEXT("Could you build one ")+GB(OfferCapacity)+TEXT(" ")+OfferPlatform+TEXT("?"));
    Line(2,TEXT("Target score is ")+Digits(OfferScore)+TEXT(" in Relay. I'll pay ")+
        Money(OfferPayment)+TEXT(" when the courier collects it."));
    Line(3,TEXT("Thanks, ")+FString(NextSender));
}
else
{
    Line(0,Previews[2]); Line(1,TEXT("The driver leaves packages at the wooden front door in the living room."));
    Line(2,TEXT("Sending one out? Set the labeled box just inside and book pickup."));
    Line(3,TEXT("Ren")); return;
}
// An unaccepted follow-up quotes the new board, never the previous tray.
const int32 Modules=OfferCapacity/Offer.PackageGB;
const FString Heading=Accept && PendingModel[0] ? TEXT("Draft  /  ")+FString(UTF8_TO_TCHAR(PendingModel)) :
    FString(Accept ? (EliJob ? TEXT("Nora's offer") : TEXT("Northline offer")) :
    Review ? TEXT("Approved") : TEXT("Parts list"));
Round(564,459,869,194,5,Paper);
Text(Heading+TEXT("    /    ")+OfferPlatform+TEXT("    /    ")+GB(OfferCapacity),585,478,22,Tints[I],0,true,545);
Readout(TEXT("Parts  ")+Money(OfferCost),1409,479,21,White,1);
Text(TEXT("1 PCB     /     1 GPU package     /     ")+Digits(Modules)+TEXT(" x ")+GB(Offer.PackageGB)+TEXT(" memory modules"),
    585,515,21,White,0,false,821);
Text(TEXT("1 heatsink     /     ")+Digits(Sim.Foundry().Fans(OfferJob))+(Sim.Foundry().Fans(OfferJob)==1 ? TEXT(" fan") : TEXT(" fans")),585,547,21,White,0,false,405);
Text(Digits(Offer.PowerWatts)+(Offer.PowerWatts<=75 ? TEXT(" W fits the 75 W slot") :
    TEXT(" W exceeds 75 W   /   Lead required")),1409,547,20,Sage,1,true,394);
Box(585,587,824,1,Rule);
Text(Digits(OfferScore)+TEXT(" points minimum"),585,606,20,BodyText,0,false,280);
Text(Money(OfferPayment)+(Paid && !Accept ? TEXT(" paid at pickup") : TEXT(" at pickup")),901,606,20,BodyText,0,false,245);
Text(Money(Sim.DealNet(OfferJob))+TEXT(" profit per card"),1409,606,20,Sage,1,true,215);
// Workshop tracks equipment even after the last payment. Keep the supplier
// tip and the desktop Browser available to anyone who wants to shop early.
const bool FirstRequest=I==0 && EliJob && !Purchased;
const bool ShowWorkshop=FirstRequest && (NeedsEquipment || WaitingEquipment.Mask!=0);
const bool GearAtDoor=ShowWorkshop && WaitingEquipment.Ready(Sim.ElapsedSeconds())!=0;
const bool TrackParts=I==0 && EliJob && Inbound;
if(Review)
{
    const bool PhotoHot39=Over(564,668,508,72);
    Round(564,668,508,72,5,PhotoHot39 ? Raised : Paper);
    if(auto* Thumb39=VectraUI::CustomerSnapshot(Vectra::Keepsake39::Photo(Sim,MailJob));Thumb39 && Thumb39->GetResource())
    {
        FCanvasTileItem Tile39(FVector2D(Left+574*Scale,Top+674*Scale),Thumb39->GetResource(),FVector2D(106*Scale,60*Scale),FLinearColor::White);
        Tile39.BlendMode=SE_BLEND_Opaque; Canvas->DrawItem(Tile39);
    }
    Text(TEXT("Setup photo   /   ")+Digits(MailRating)+TEXT(" of 5 stars"),699,680,19,White,0,true,349);
    Text(TEXT("P   Open photo and build records"),699,709,17,PhotoHot39?Bright:Sage,0,false,351);
    if((Click && PhotoHot39) || Pressed(EKeys::P))
    {
        bAlbum39=true; AlbumJob39=MailJob; Cue(Vectra::UiReview); return;
    }
}
else if (NeedsEquipment)
{
    const int32 GearDue=Sim.Equipment().Remaining();
    Text(TEXT("Setup left ")+Money(GearDue)+TEXT("   /   Cash after setup and parts ")+Money(Sim.Cash()-GearDue-OfferCost),
        565,676,21,Type,0,true,510);
    Text(!FirstRequest ? TEXT("In Browser, choose 'Set up workshop' before checkout.") :
        !Sim.Equipment().Has(Vectra::EquipBench) ? TEXT("Start with the test bench in Workshop.") :
        GearAtDoor ? TEXT("Boxes at the door. More gear in Workshop.") :
        TEXT("Order the remaining gear in Workshop."),565,708,19,MutedUI,0,false,510);
}
else if (ShowWorkshop)
{
    const bool HoldingGear=WaitingEquipment.Held!=0;
    Text(HoldingGear ? FString(TEXT("Equipment in hand")) : GearAtDoor ? FString(TEXT("Equipment at the front door")) :
        TEXT("Equipment arriving in ")+Digits(FMath::CeilToInt32(WaitingEquipment.Due-Sim.ElapsedSeconds()))+TEXT(" s"),
        565,676,21,Type,0,true,510);
    Text(HoldingGear ? TEXT("Check Workshop for placement controls.") :
        GearAtDoor ? TEXT("Press ")+Walker->Bindings.Label(EKeys::E)+TEXT(" at the door to carry the boxes.") :
        FString(TEXT("Workshop tracks each delivery.")),565,708,19,MutedUI,0,false,510);
}
else if (TrackParts)
{
    Text(OrderNotice,565,676,21,Type,0,true,510);
    Text(Kit==EKit::Delivered ? TEXT("Press ")+Walker->Bindings.Label(EKeys::E)+TEXT(" at the door to unpack.") :
        FString(TEXT("See Orders for delivery updates.")),565,708,19,MutedUI,0,false,510);
}
else if (Sim.BuyerTesting())
    Text(DeskRecipient+TEXT(" is testing your card. Feedback in ")+
        Digits(FMath::CeilToInt32(Sim.EffectiveTransitDuration()-Sim.TransitSeconds()))+TEXT(" s."),
        565,692,20,Type,0,true,510);
else if (Accept || !Purchased)
{
    Text(TEXT("Cash ")+Money(Sim.Cash())+TEXT("   /   After parts ")+Money(Sim.Cash()-OfferCost),565,676,21,Type,0,true,510);
    Text(Accept && EliJob ? TEXT("Accept to unlock Quick Fit. A pass earns Maya's referral.") :
        I==0 && StarterJob && !EliJob && !CustomBuyer && !Accept ?
            TEXT("Quick Fit unlocked. A base pass earns Maya's referral.") :
        Accept && OfferCapacity==32 ? TEXT("Accept to unlock bulk add in Circuit Supply.") :
        Accept ? TEXT("Accept to open Circuit Supply. Pay at checkout.") : TEXT("Order these parts from Circuit Supply in Browser."),
        565,708,19,MutedUI,0,false,510);
}
else Text(Review ? TEXT("Find both quotes in Orders.") : TEXT("Order details"),565,692,21,Type,0,true,480);
const bool Hot=Over(1100,675,333,57);
Round(1100,675,333,57,5,Hot ? Bright : Mint);
const FString Action=Accept ? TEXT("Accept ")+GB(OfferCapacity)+TEXT(" build") :
    ShowWorkshop ? FString(NeedsEquipment ? TEXT("Enter   Open Workshop") :
        GearAtDoor ? TEXT("Enter   View setup") : TEXT("Enter   Track equipment")) :
    FirstRequest ? FString(TEXT("Enter   Browse parts")) : TrackParts ? FString(TEXT("Enter   Track parts")) :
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
    else if (ShowWorkshop)
    {
        OpenPage(8);
        // A double-click at the shared edge must not order the printer.
        AllowClickAt=Clock+.52;
    }
    else OpenPage(Purchased ? 3 : 2);
}
