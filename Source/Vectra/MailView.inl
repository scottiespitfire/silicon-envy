// Inbox and reading pane share the same message identities. The buyer's
// reply arrives only after delivery. Accepting the follow-up never checks out.
const auto MailWell=VectraUI::Swatch(0x111518);
const auto Paper=VectraUI::Swatch(0x191E23);
const auto Type=VectraUI::Swatch(0xC9D0D6);
const auto Sage=VectraUI::Swatch(0xACD675);
const bool FollowOn=Sim.CanBeginNextOrder();
const bool NeedsEquipment=!Purchased && !Sim.Equipment().BuildReady();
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
const bool RepeatRequest=!CustomBuyer && Sim.RepeatBuyer(MailJob,CustomBuyer) && !HasReply;
const TCHAR* const Address39[]={TEXT(""),TEXT("jae@inbox.example"),TEXT("sam@inbox.example"),TEXT("hana@inbox.example"),TEXT("quinn@inbox.example"),TEXT("dev@inbox.example"),TEXT("jules@nightdrive.example")};
const TCHAR* const Initial39[]={TEXT(""),TEXT("JP"),TEXT("SR"),TEXT("HC"),TEXT("QT"),TEXT("DS"),TEXT("J")};
const int32 MailRating=Sim.RatingFor(MailJob);
const FString BuyerFocus(UTF8_TO_TCHAR(Sim.BuyerBrief(MailJob,CustomBuyer)));
const FString PreviousEdition=RepeatRequest ? EditionForJob(Sim.JobIndex()-1) : FString();
const FString CustomerTitle=(CustomBuyer || (HasReply && MailRating<5)) ? (HasReply ?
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
const TCHAR* NextFirm=EliJob ? TEXT("Racing PC / new tier") : TEXT("Northline Retail");
const TCHAR* NextAddr=EliJob ? TEXT("nora@inbox.example") : TEXT("maya@northline.example");
const TCHAR* NextInitial=EliJob ? TEXT("N") : TEXT("MO");
const FString NextSubject=FollowOn ?
    (StarterJob && EliJob ? FString(TEXT("New offer  /  VX 10  /  8 GB for racing")) :
        TEXT("New offer  /  ")+FString(StarterJob ? TEXT("VX 90") : *DeskPlatform)+TEXT("  /  ")+GB(NextBoard.MemoryGB)) :
    FString();
// The four original threads keep their saved controls. Threads 4..8
// belong to buyer history. Radio letters use 9..11 and expire at checkout.
constexpr int32 RadioBase47=9;
constexpr int32 Guests47[]={Vectra::FEdition::Jules47,2,3};
int32 Visible47[]={0,1,2,0,0,0};
int32 RowCount=3;
if(Sim.JulesAvailable47()) Visible47[RowCount++]=RadioBase47;
for(int32 Guest47=1;Guest47<=2;++Guest47)
{
    const int32 Who47=Guests47[Guest47];
    if(Sim.JulesLead47(Who47) && (FollowOn || Who47!=CustomBuyer))
        Visible47[RowCount++]=RadioBase47+Guest47;
}
if(FollowOn) Visible47[RowCount++]=3;
const auto RowSlot47=[](int32 Id47){return Id47>=RadioBase47 ? Id47-RadioBase47+4 : Id47;};
// Compare letters for the same board. Radio drafts start with a zero bid.
// A saved bid belongs only to the active customer, never a different lead.
const bool Compare51=RowCount>3+int32(FollowOn);
const int32 CompareJob51=MailJob+int32(FollowOn);
const int32 CompareCost51=FollowOn ? Sim.NextPartsCost() : Sim.ProductCost(MailJob);
const auto Pickup51=[&](int32 Slot51)
{
    return Slot51>=4 ? Sim.QuoteFor(CompareJob51,Guests47[Slot51-4],0) : Sim.PriceFor(CompareJob51);
};
const auto VisibleRow47=[&](int32 Id47){
    for(int32 Pos47=0;Pos47<RowCount;++Pos47) if(Visible47[Pos47]==Id47) return Pos47;
    return -1;
};
const int32 ArchiveCount40=Sim.ApprovedCount();
const auto Result40=[&](int32 Job40)->FString
{
    const auto& Sold40=Sim.Foundry().Cards[Job40];
    if(Sim.RatingFor(Job40)==5 && !Sold40.Buyer)
    {
        static const TCHAR* const GameNight40[]={
            TEXT("Five of us made game night. First time in months I got to play instead of watch."),
            TEXT("My old tower lasted through overtime. I can keep it for another season."),
            TEXT("We won our first match with your card. I kept the box with your name on it.")};
        switch(Sim.JobBoard(Job40).MemoryGB)
        {
        case 4: return GameNight40[FounderProfile.Story];
        case 8: return TEXT("I saw the braking line before the hairpin at 1080p. Finally nailed that turn!");
        case 16: return TEXT("The city demo took the first turn without a hitch.");
        case 24: return TEXT("The track textures stayed sharp through both laps of the racing rig.");
        default: return TEXT("We loaded the largest showroom scene and walked through it in one take.");
        }
    }
    return FString(UTF8_TO_TCHAR(Sim.CustomerReview(Job40)));
};
const auto Follow40=[&](int32 Job40)->FString
{
    if(Sim.JulesHit47(Job40))
        return TEXT("+1 reputation (max 5)   /   Sam and Hana each raised their quote limit by $5.");
    if(Sim.Foundry().Cards[Job40].Buyer==Vectra::FEdition::Jules47)
        return Job40+2<Sim.JobCount() ? TEXT("No shoutout this time. Try my next request with a quieter fan curve.") :
            TEXT("No shoutout this time. Thanks for testing the studio card.");
    if(Job40+1==Sim.JobCount()) return TEXT("Series complete. Cedar College and Drift Animation are taking quotes.");
    const int32 Refer40=Sim.ReferralFor(Job40);
    const bool Again40=Sim.RepeatBuyer(Job40+1,Sim.Foundry().Cards[Job40].Buyer);
    if(Refer40>0)
        return FString(Again40 ? TEXT("Repeat buyer and referral to ") : TEXT("5 stars earned a referral to "))+
            UTF8_TO_TCHAR(Sim.BuyerName(Job40+1,Refer40))+TEXT(". +$5 quote limit per lead.");
    if(Again40) return TEXT("Repeat buyer. You can quote up to $5 more to this customer.");
    return TEXT("Approval opens the next tier. A 5-star review also earns a specialist referral.");
};
// Only an archived job's own marks and matching trace can explain its award.
// Avoid borrowing the status of a later test on the same board family.
const auto StabilityMail46=[&](int Job46)->FString
{
    if(Job46<0 || Job46>=int(UE_ARRAY_COUNT(Runs37.Shipped))) return TEXT("No Relay record for this job.");
    const int Marks46=Sim.CraftMarksForJob(Job46);
    if(Marks46&Vectra::Craft::Stable)
        return TEXT("Relay certified stability automatically. +")+Money(Vectra::Craft::Value(Vectra::Craft::Stable))+TEXT(" included.");
    const auto& Record46=Runs37.Shipped[Job46];
    if(Record46.Id && Record46.Job==Job46 && Record46.Passed)
    {
        using FBook46=Vectra::FRunBook37;
        const auto State46=Record46.Id==Runs37.Latest.Id && Record46.Job==Runs37.Latest.Job ?
            static_cast<FBook46::EQuality40>(Runs37.LastState40) :
            Record46.Id==Runs37.Previous.Id && Record46.Job==Runs37.Previous.Job ?
            static_cast<FBook46::EQuality40>(Runs37.PriorState40) : FBook46::Unknown40;
        if(State46!=FBook46::Unknown40)
            if(const char* Why46=FBook46::StabilityBlock46(Record46.Defects,true,Marks46,true,State46))
                return FString(TEXT("Score passed. No stability award   /   "))+UTF8_TO_TCHAR(Why46);
    }
    return TEXT("Score passed. No stability award recorded for this shipment.");
};
const bool ReadingHistory47=InboxRow>=4 && InboxRow<RadioBase47;
if(!bMailOpen && ReadingHistory47) InboxRow=0;
if(ArchiveCount40 && (Pressed(Walker->Bindings.AppKey(EKeys::H)) || (Click && !ReadingHistory47 &&
    (bMailOpen ? Over(298,615,163,48) : Over(330,126,266,58)))))
{
    const bool Leaving40=ReadingHistory47;
    InboxRow=Leaving40 ? 0 : 4+ArchiveCount40-1;
    bMailOpen=!Leaving40;
    // The archive's Back button occupies part of the original History hitbox.
    Click=false;
    Cue(Vectra::UiNavigate);
}
if(InboxRow>=4 && InboxRow<4+ArchiveCount40)
{
#include "MailHistory40.inl"
    return;
}
if (VisibleRow47(InboxRow)<0) InboxRow=0;
const TCHAR* Names[]={*DeskRecipient,TEXT("Jon Bell"),TEXT("Ren Lee"),NextSender,TEXT("Jules"),TEXT("Sam Rivera"),TEXT("Hana Cho")};
const TCHAR* Firms[]={CustomBuyer ? *BuyerFocus : StarterJob ? TEXT("PC gamer") : TEXT("Northline Retail"),TEXT("Circuit Supply   /   Tip"),TEXT("Cherry Hill Flats"),NextFirm,TEXT("Night Drive"),TEXT("Night Drive referral"),TEXT("Night Drive referral")};
const TCHAR* Addresses[]={CustomBuyer ? Address39[CustomBuyer] :
    StarterJob ? (EliJob ? TEXT("eli@inbox.example") : TEXT("nora@inbox.example")) :
    TEXT("maya@northline.example"),TEXT("jon@circuitsupply.example"),TEXT("ren@cherryhillflats.example"),NextAddr,Address39[6],Address39[2],Address39[3]};
const FString Subjects[]={CustomerTitle, TEXT("Guide to matching memory"), TEXT("Packages and pickups"), NextSubject,
    TEXT("A quiet GPU for Night Drive"),TEXT("An upgrade for my edit bay"),TEXT("A quiet home cinema PC")};
const FString Previews[]={CustomBuyer ? (HasReply ?
    Money(MailSale)+TEXT(" paid at pickup. Read my feedback on the ")+GB(MailCapacity)+TEXT(" card.") :
    FString(UTF8_TO_TCHAR(Sim.BuyerGoal(MailJob,CustomBuyer)))+TEXT(".")+
        TEXT(" My offer is ")+Money(Sim.PriceFor(MailJob))+TEXT(".")) : HasReply ? (StarterJob ?
    (EliJob ? TEXT("Here is my game-night review. You can now build an 8 GB card.") : TEXT("Here is my racing review. You can now build a 16 GB card.")) :
    Sim.Tier()==0 ? TEXT("First turn is smooth now. Approved and paid!") :
    Sim.Tier()==1 ? TEXT("The racing rig passed. Approved and paid!") :
    TEXT("The showroom build passed. Two buyers would like quotes.")) :
    RepeatRequest ? TEXT("Your ")+PreviousEdition+TEXT(" passed. Can we order a ")+GB(MailCapacity)+TEXT(" edition?") :
    EliJob ? TEXT("Our Friday game needs ")+GB(MailCapacity)+TEXT(" of video memory. My old card only has 2 GB.") :
    TEXT("One ")+DeskPlatform+TEXT(" with ")+Digits(Sim.Required(Vectra::MemoryItem))+TEXT(" memory modules. I'll pay ")+
        Money(Sim.PriceFor(MailJob))+TEXT(" at pickup."),
    TEXT("Each module adds ")+GB(Target.PackageGB)+TEXT(". Match the tray to the order capacity."),
    TEXT("Welcome to Cherry Hill Flats in Elkton, MD (21921)."),
    FollowOn ? (EliJob ? FString(TEXT("An 8 GB board for my racing PC. There's an optional $25 Relay challenge.")) :
        TEXT("Can you build a ")+GB(NextBoard.MemoryGB)+TEXT(" card for Northline?")) : FString(),
    TEXT("My mic picks up the fans. Can you build a card quiet enough to use on air?"),
    TEXT("Jules sent me your way. Can we fit a full timeline in memory?"),
    TEXT("I need the same quiet that Jules gets in the booth. Can you help?")};
const TCHAR* Initials[]={CustomBuyer ? Initial39[CustomBuyer] : StarterJob ? (EliJob ? TEXT("E") : TEXT("N")) : TEXT("MO"),TEXT("JB"),TEXT("RL"),NextInitial,Initial39[6],Initial39[2],Initial39[3]};
const FLinearColor Tints[]={VectraUI::Swatch(0xB4C8FF),Sage,VectraUI::Swatch(0xF5B883),VectraUI::Swatch(0xACD675),Sage,Sage,Sage};
const auto Avatar=[&](int32 I,float X,float Y)
{
    Round(X,Y,40,40,20,FMath::Lerp(Graphite,Tints[I],.10f));
    Text(Initials[I],X+20,Y+10,18,Tints[I],.5f,true);
};
const auto MailBit=[&](int I){return I>=3 ? 0 : (I ? 1<<I : int(CustomerBit));};
const auto MailTime=[&](int I)->FString {
    if (I>=3) return TEXT("Offer");
    if (I>0) return I==1 ? TEXT("09:15") : TEXT("08:30");
    if (HasReply) return Vectra::WorldTime(Sim.ElapsedSeconds()-Sim.TransitSeconds()+Sim.EffectiveTransitDuration()).ClockText();
    return Purchased ? TEXT("Locked") : TEXT("Draft");
};
// Decide navigation before painting. The click or Enter that opens a row
// belongs only to the inbox and cannot also start the next draft.
const bool Dense47=RowCount>4;
const bool Compact47=RowCount>=4;
const float RowPitch=Dense47 ? 390.f/RowCount : Compact47 ? 94.f : 120.f;
const float RowH=RowPitch-(Compact47 ? 4.f : 5.f);
bool Opened40=false;
if(bMailOpen && ((Click && Over(100,127,168,57)) || Pressed(EKeys::BackSpace)))
{
    bMailOpen=false;
    Cue(Vectra::UiBack);
}
else
{
    if(Pressed(EKeys::Up) || Pressed(EKeys::Down))
    {
        InboxRow=Visible47[(VisibleRow47(InboxRow)+(Pressed(EKeys::Down)?1:(RowCount-1)))%RowCount];
        if(bMailOpen) ReadMail|=MailBit(InboxRow);
    }
    for(int32 Row40=0;Row40<RowCount;++Row40)
    {
        if(!(Click && Over(98,213+Row40*RowPitch,bMailOpen ? 380.f : 1404.f,RowH)) &&
            !(!bMailOpen && InboxRow==Visible47[Row40] && Pressed(EKeys::Enter))) continue;
        InboxRow=Visible47[Row40];
        bMailOpen=Opened40=true;
        ReadMail|=MailBit(InboxRow);
        Cue(Vectra::UiOpen);
        break;
    }
}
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
}
else Text(TEXT("Inbox"),122,143,28,White,0,true);
if(ArchiveCount40 && !bMailOpen)
{
    const bool HistoryHot40=Over(330,126,266,58);
    Round(330,126,266,58,5,HistoryHot40 ? Raised : Paper);
    Text(Walker->Bindings.AppLabel(EKeys::H)+TEXT("   Buyer history  /  ")+Digits(ArchiveCount40),463,144,21,Sage,.5f,true,241);
}
Text(Unread ? Digits(Unread)+TEXT(" unread") : FString(TEXT("All read")),Split-37,149,19,MutedUI,1);
Box(111,197,Split-144,1,Rule);
for (int32 Pos47=0;Pos47<RowCount;++Pos47)
{
    const int32 I=RowSlot47(Visible47[Pos47]);
    const float Y=213+Pos47*RowPitch;
    const bool Hover=Over(98,Y,Split-116,RowH), Chosen=Visible47[Pos47]==InboxRow;
    const bool Fresh=MailBit(I)!=0 && (ReadMail&MailBit(I))==0;
    if (Hover || Chosen) Round(98,Y,Split-116,RowH,5,Hover?Raised:Paper);
    if (Chosen) Box(98,Y+10,3,RowH-20,Mint);
    if (Fresh) Round(112,Y+RowH*.30f,7,7,3.5,Mint);
    Avatar(I,129,Y+(bMailOpen ? 10 : (RowH-40.f)*.5f));
    const float NameY47=Y+(Dense47 ? 7 : bMailOpen ? 10 : Compact47 ? 18 : 29);
    Text(Names[I],184,NameY47,21,White,0,Fresh || Chosen || I>=4,171);
    Readout(MailTime(I),Split-40,NameY47,17,I>=3 ? Sage : MutedUI,1);
    if(!Dense47 || !bMailOpen)
        Text(Firms[I],184,NameY47+(Dense47 ? 25 : 27),17,Tints[I],0,false,205);
    const bool QuoteRow51=Compare51 && (I>=3 || (I==0 && !Purchased));
    FString Comparison51;
    if(QuoteRow51)
    {
        const int32 PickupAmount51=Pickup51(I);
        const int32 Who51=I>=4 ? Guests47[I-4] : I==0 ? CustomBuyer : 0;
        const FString Margin51=Money(PickupAmount51-CompareCost51)+TEXT(" after parts");
        const bool Race51=!Who51 && Sim.JobBoard(CompareJob51).MemoryGB==8 && Sim.Capacity(CompareJob51)==8;
        if(bMailOpen)
        {
            const FString Hook51=Who51==Vectra::FEdition::Jules47 ? FString(TEXT("Airplay")) :
                Race51 ? FString(TEXT("+$25 goal")) : GB(Sim.Capacity(CompareJob51));
            Comparison51=Margin51+TEXT("   /   ")+Hook51;
        }
        else
        {
            const FString Goal51=Who51==Vectra::FEdition::Jules47 ? FString(TEXT("Meet the studio noise target for two leads")) :
                Race51 ? FString(TEXT("Optional $25 for the efficient racing lap")) :
                FString(UTF8_TO_TCHAR(Sim.BuyerGoal(CompareJob51,Who51)));
            Comparison51=Money(PickupAmount51)+TEXT(" pickup   -   ")+Money(CompareCost51)+TEXT(" parts   =   ")+
                Margin51+TEXT("     /     ")+Goal51;
        }
    }
    if (bMailOpen)
        Text(QuoteRow51 ? Comparison51 : Subjects[I],Dense47 ? 184 : 131,Y+(Dense47 ? 33 : Compact47 ? 62 : 76),18,I>=4 ? Sage : Fresh ? White : Type,0,Fresh,Dense47 ? 272 : 320);
    else
    {
        Text(Subjects[I],408,NameY47,22,I>=4 ? Sage : White,0,Fresh,838);
        Text(QuoteRow51 ? Comparison51 : Previews[I],408,NameY47+(Dense47 ? 26 : 32),19,QuoteRow51 ? Type : MutedUI,0,false,870);
    }
}
// The full inbox is a product history. A saved draft belongs only to the
// next job, including while the shipped edition is still in transit.
if (!bMailOpen)
{
    Box(122,606,1356,1,Rule);
    Text(Compare51 ? TEXT("Compare offers before awards. Draft for free. Parts checkout locks your buyer.") :
        ArchiveCount40 ? TEXT("Open an approved build to read the correspondence") : TEXT("Select a message and press Enter. Parts checkout confirms your buyer."),124,624,21,Type,0,true,1090);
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
        const bool OldHot40=Approved && Over(X,655,StepWidth-16,109);
        if(OldHot40)
        {
            Round(X-4,655,StepWidth-10,111,5,Raised);
            if(Click) { InboxRow=4+Job; bMailOpen=true; Cue(Vectra::UiOpen); }
        }
        Round(X,663,StepWidth-16,3,1,Approved ? Mint : Offered ? Sage : Active ? White : Rule);
        Text(FString(Buyer)+TEXT("  /  ")+GB(Sim.Capacity(Job)),X,677,20,Color,0,true,StepWidth-19);
        if (Active || Approved || Drafted)
            Text(Drafted ? FString(UTF8_TO_TCHAR(PendingModel)) : EditionForJob(Job),
                X,706,20,White,0,false,StepWidth-19);
        Text(Approved ? TEXT("Approved") : Active ? (Sim.BuyerTesting() ? TEXT("Buyer testing") :
            Paid ? TEXT("In transit") : Purchased ? TEXT("Committed") : TEXT("Draft")) :
            Offered ? (Drafted ? TEXT("Offer with draft") : TEXT("New offer")) :
            Drafted ? TEXT("Draft saved") : TEXT("Locked"),X,736,17,Color,0,false,StepWidth-19);
    }
    return;
}
// The reading pane keeps only the compact family summary.
Box(122,606,324,1,Rule);
Text(TEXT("Customer builds"),124,629,20,Type,0,true,160);
if(ArchiveCount40)
{
    const bool OpenHistory40=Over(298,615,163,48);
    Round(298,615,163,48,5,OpenHistory40 ? Raised : Paper);
    Text(Walker->Bindings.AppLabel(EKeys::H)+TEXT("   History"),380,628,19,Sage,.5f,true,147);
}
for (int I=0; I<3; ++I)
{
    const float X=126+I*113.f;
    const bool Done=I<Sim.Tier() || (I==Sim.Tier() && HasReply);
    const bool Current=I==Sim.Tier() && !Done;
    const bool Available=I==Sim.Tier()+1 && FollowOn;
    const auto Color=Done || Available ? Sage : Current ? White : MutedUI;
    Round(X,675,96,3,1,Done ? Mint : Available ? Sage : Current ? White : Rule);
    Text(GB(Sim.Capacity(MailJob-Sim.Tier()+I)),X,692,21,Color,0,true);
    Text(Done ? TEXT("Approved") : Current ? (Purchased ? TEXT("Confirmed") : TEXT("Draft")) : Available ? TEXT("New offer") : TEXT("Locked"),X,723,17,Color,0,false,99);
}
Box(495,109,1,685,Rule);
const int I=RowSlot47(InboxRow);
const bool RadioLetter47=I>=4;
const int32 RadioBuyer47=RadioLetter47 ? Guests47[I-4] : CustomBuyer;
const bool Studio47=RadioBuyer47==Vectra::FEdition::Jules47 && (I==0 || RadioLetter47);
const bool Review=I==0 && HasReply;
const bool Accept=(I>=3 || I==0) && FollowOn;
Text(Subjects[I],564,157,29,White,0,true,850);
Avatar(I,565,216);
Text(FString(TEXT("From   "))+Names[I],622,214,21,White,0,true,388);
Text(Addresses[I],622,242,17,MutedUI,0,false,389);
Text(MailTime(I),1432,224,18,MutedUI,1);
const TCHAR* Role46=I==1 ? TEXT("Supplier advice   /   Circuit Supply") :
    I==2 ? TEXT("Property manager   /   Cherry Hill Flats") :
    I==4 ? TEXT("Night Drive   /   Studio commission") :
    RadioLetter47 ? TEXT("Night Drive referral   /   +$5 quote limit") :
    I==3 ? TEXT("New customer offer   /   No commitment") :
    Review ? TEXT("Customer feedback   /   Paid at pickup") :
    Purchased ? TEXT("Confirmed customer   /   Parts ordered") :
    Sim.RepeatBuyer(MailJob,CustomBuyer) ? TEXT("Repeat buyer   /   +$5 quote limit") :
    Sim.ReferredBuyer(MailJob,CustomBuyer) ? TEXT("Referral   /   +$5 quote limit") :
    TEXT("Parts checkout confirms the job");
Text(Role46,1432,249,17,Sage,1,false,405);
Box(565,283,867,1,Rule);
const auto Line=[&](int LineIndex,const FString& Copy){
    Text(Copy,566,307+LineIndex*34.f,21,Type,0,false,844);
};
const bool PreviewNext40=I>=3 && FollowOn;
const int32 OfferJob=MailJob+int32(PreviewNext40);
const auto& Offer=Sim.JobBoard(OfferJob);
const int32 OfferCapacity=Sim.Capacity(OfferJob);
const int32 OfferCost=PreviewNext40 ? CompareCost51 : Sim.ProductCost(OfferJob);
const int32 OfferPayment=PreviewNext40 || RadioLetter47 ? Pickup51(I) :
    Sim.PriceFor(OfferJob)+(Paid ? Sim.CraftPremium(OfferJob) : Sim.CertifiedPremium());
const int OfferScore=!PreviewNext40 ? Sim.RequiredScore() : StarterJob ? (EliJob ? 11000 : 18000) :
    Sim.Tier()==0 ? 20000 : 21000;
const FString OfferPlatform=PreviewNext40 && StarterJob && !EliJob ? FString(TEXT("VX 90")) : DeskPlatform;
// The referral and accepted job show the same terms. Challenge money is
// credited by Relay on a passing run, never added to the pickup quote.
const auto NoraBrief=[&]()
{
    Line(0,TEXT("At 1080p the braking line pops in too late at the hairpin. I need a smoother turn."));
    Line(1,TEXT("My PC has the extra power lead for the ")+GB(OfferCapacity)+TEXT(" VX 10. Can you test it?"));
    if (OfferCapacity!=8)
    {
        Line(2,TEXT("My optional $25 efficiency test is for the 8 GB version only."));
        Line(3,TEXT("A regular pass is enough for the sale. Thanks, Nora"));
        return;
    }
    Line(2,TEXT("Optional $25 for a passing run at 60+ FPS through the whole turn (7.10-8.40 s)"));
    Line(3,TEXT("and 115 W max under peak load. Paid once, separately from pickup. Thanks, Nora"));
};
if(Studio47 && !Review)
{
    if(!RadioLetter47) ReadMail|=CustomerBit;
    Line(0,TEXT("I host Night Drive. My mic picks up the studio PC between tracks."));
    Line(1,TEXT("Could you build me a card with ")+GB(OfferCapacity)+TEXT("? I need ")+Digits(OfferScore)+TEXT(" points in Relay."));
    Line(2,TEXT("Earn Stable and Quiet. Finish below ")+Digits(Sim.JulesLimit47(OfferJob))+TEXT(" RPM for airplay and two leads."));
    Line(3,TEXT("I'll pay ")+Money(OfferPayment)+TEXT(" at pickup. Hear my call in Phone > Messages.   /   Jules"));
}
else if(RadioLetter47 || (I==0 && !Review && Sim.RadioReferral47(MailJob,CustomBuyer)))
{
    if(I==0) ReadMail|=CustomerBit;
    Line(0,Previews[RadioBuyer47==2 ? 5 : 6]);
    Line(1,TEXT("Can you fit ")+GB(OfferCapacity)+TEXT(" on the card and score ")+Digits(OfferScore)+TEXT(" in Relay?"));
    Line(2,TEXT("My priority   /   ")+FString(UTF8_TO_TCHAR(Sim.BuyerGoal(OfferJob,RadioBuyer47))));
    Line(3,TEXT("My offer is ")+Money(OfferPayment)+(RadioBuyer47==2 ?
        (Sim.Team44().Hired ? TEXT(". My edit still needs a card.   /   Sam") :
         TEXT(". Need a hand in the garage someday?   /   Sam")) :
        TEXT(". My call is in Phone > Messages.   /   Hana")));
}
else if (I==0)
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
        Line(1,Result40(MailJob));
        if(Sim.JulesHit47(MailJob))
            Line(2,TEXT("Catch your shoutout on Night Drive the next day at 18:00, 20:00 or 22:00."));
        else if(FollowOn && CustomBuyer==1 && Sim.TurnFPS41(MailJob)>0)
            Line(2,FString::Printf(TEXT("Hairpin low   %d FPS   /   Target %d+   /   %s   /   $%d in awards"),
                Sim.TurnFPS41(MailJob),Sim.TurnGoal41(MailJob),
                (Sim.CraftMarksForJob(MailJob)&Vectra::Craft::Stable) ? TEXT("Stable") : TEXT("Missing Stable"),
                Sim.CraftPremium(MailJob)));
        else
            Line(2,TEXT("Paid ")+Money(MailSale)+TEXT(" at pickup, including ")+Money(Sim.CraftPremium(MailJob))+
                TEXT(" in awards. Thanks, ")+DeskRecipient);
        Box(565,408,867,1,Rule);
        Text(TEXT("FOUNDRY   +2 pts   /   ")+Follow40(MailJob),566,422,18,Sage,0,true,855);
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
        NoraBrief();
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
        Line(0,Sim.Tier()==0 ? TEXT("Our city demo stutters every time the camera rounds the first corner.") :
            Sim.Tier()==1 ? TEXT("Our racing rig needs more texture memory for the track.") :
            TEXT("Our showroom PC needs to load a larger scene."));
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
    Line(3,TEXT("Jon   /   Circuit Supply. This is a parts guide for your current build."));
    const bool CatalogHot40=Over(1100,675,333,57);
    Round(1100,675,333,57,5,CatalogHot40 ? Bright : Mint);
    Text(TEXT("Enter   Open catalog"),1266,692,21,Ink,.5f,true,296);
    Text(Purchased ? DeskRecipient+TEXT("'s order is in Orders.") :
        DeskRecipient+TEXT("'s request is in Mail. Checkout confirms the job."),565,692,20,MutedUI,0,false,502);
    if(!Opened40 && ((CatalogHot40 && Click) || Pressed(EKeys::Enter)))
    {
        OpenPage(2);
        AllowClickAt=Clock+.52;
    }
    return;
}
else if (I==3 && FollowOn && EliJob)
{
    NoraBrief();
}
else if (I==3 && FollowOn)
{
    Line(0,!StarterJob && !CustomBuyer ? TEXT("Our next PC is ready for an upgrade. Can you build another card?") : TEXT("Your latest approval caught our eye. Northline has a new project."));
    Line(1,TEXT("Could you build one ")+GB(OfferCapacity)+TEXT(" ")+OfferPlatform+TEXT("?"));
    Line(2,TEXT("Target score is ")+Digits(OfferScore)+TEXT(" in Relay. I'll pay ")+
        Money(OfferPayment)+TEXT(" when the courier collects it."));
    Line(3,TEXT("Thanks, ")+FString(NextSender));
}
else
{
    Line(0,Previews[2]); Line(1,TEXT("The driver leaves packages at the wooden front door in the living room."));
    Line(2,TEXT("Sending one out? Set the labeled box just inside and book pickup."));
    Line(3,TEXT("Ren"));
    Text(TEXT("Backspace   Return to inbox"),565,692,19,MutedUI,0,false,502);
    return;
}
// An unaccepted follow-up quotes the new board, never the previous tray.
const int32 Modules=OfferCapacity/Offer.PackageGB;
const FString Heading=PreviewNext40 && PendingModel[0] ? TEXT("Draft  /  ")+FString(UTF8_TO_TCHAR(PendingModel)) :
    FString(PreviewNext40 ? TEXT("New offer") : Review ? TEXT("Approved") : Purchased ? TEXT("Confirmed") : TEXT("Editable draft"));
Round(564,459,869,194,5,Paper);
int32 PickBrief52=INDEX_NONE;
int32 DefaultBrief53=INDEX_NONE;
FString DraftName53;
const bool HasBrief52=Review && Accept && Sim.Lead52(0)>=0;
if(HasBrief52)
{
    // Keep the paid receipt separate from prices that have not been earned.
    Text(TEXT("Paid   /   ")+GB(MailCapacity)+TEXT("   /   ")+Money(MailSale)+TEXT(" pickup   -   ")+
        Money(OfferCost)+TEXT(" parts   =   ")+Money(MailSale-OfferCost)+TEXT(" profit"),585,473,21,White,0,true,820);
    Box(585,505,824,1,Rule);
    Text(TEXT("Choose a draft   /   Free until checkout"),585,516,18,Sage,0,true,430);
    Text(TEXT("Quote"),1129,516,18,MutedUI,1);
    Text(TEXT("Parts"),1240,516,18,MutedUI,1);
    Text(TEXT("Before awards"),1409,516,18,MutedUI,1);
    const TCHAR* const Kits52[]={TEXT("Triple fan"),TEXT("Fast core"),TEXT("Edit bay"),
        TEXT("Efficient + 3 fans"),TEXT("+40 MHz margin"),TEXT("Reference")};
    for(int32 Slot52=0;Slot52<2;++Slot52)
    {
        const auto Brief52=Sim.PreviewBrief52(Slot52);
        const float Top52=547.f+49.f*Slot52;
        if(Brief52.Buyer<0)
        {
            Text(MailRating==5 ? TEXT("Checkout locks your choice. Edit the parts and price in Foundry.") :
                TEXT("For five stars, earn three assembly marks and meet the buyer's goal in a stable test."),
                585,Top52+10,18,MutedUI,0,false,820);
            break;
        }
        // Enter and the primary button agree with the highlighted row. Hover
        // alone must not redirect keyboard input or bypass affordability.
        const FString Name53(UTF8_TO_TCHAR(Sim.BuyerName(CompareJob51,Brief52.Buyer)));
        if(Brief52.Affordable && DefaultBrief53==INDEX_NONE)
        {
            DefaultBrief53=Slot52;
            DraftName53=Name53;
        }
        const bool Default53=DefaultBrief53==Slot52;
        const bool Hover52=Over(576,Top52,846,43);
        Round(576,Top52,846,43,4,Default53 || (Hover52 && Brief52.Affordable) ? Raised : MailWell);
        if(Default53) Box(576,Top52+4,3,35,Mint);
        const FString Label52=Digits(Slot52+1)+TEXT("   ")+Name53+
            (Brief52.Repeat ? TEXT("   /   Repeat") : TEXT("   /   Referral"));
        Text(Label52,586,Top52+11,19,White,0,true,230);
        if(!Brief52.Affordable)
        {
            Text(TEXT("Outside parts budget"),1409,Top52+11,19,MutedUI,1,false,537);
            continue;
        }
        Text(GB(Brief52.GB)+TEXT("   /   ")+Kits52[Brief52.Buyer],827,Top52+11,18,Type,0,false,216);
        Text(Money(Brief52.Pickup),1129,Top52+11,20,White,1);
        Text(Money(Brief52.PartsUSD),1240,Top52+11,20,Type,1);
        Text(Money(Brief52.Margin()),1409,Top52+11,20,Sage,1,true);
        if(!Opened40 && Clock>=AllowClickAt && ((Click && Hover52) ||
            (!Click && DeskPress46(Slot52 ? EKeys::Two : EKeys::One)))) PickBrief52=Slot52;
    }
}
else
{
Text(Heading+TEXT("    /    ")+OfferPlatform+TEXT("    /    ")+GB(OfferCapacity),585,478,22,Tints[I],0,true,545);
Readout(TEXT("Parts  ")+Money(OfferCost),1409,479,21,White,1);
Text(TEXT("1 PCB     /     1 GPU package     /     ")+Digits(Modules)+TEXT(" x ")+GB(Offer.PackageGB)+TEXT(" memory modules"),
    585,515,21,White,0,false,821);
Text(TEXT("1 heatsink   /   ")+Digits(Sim.Foundry().Fans(OfferJob))+(Sim.Foundry().Fans(OfferJob)==1 ? TEXT(" fan   /   ") : TEXT(" fans   /   "))+
    UTF8_TO_TCHAR(Vectra::FEdition::Compound(Sim.Foundry().Cards[OfferJob].Interface)),585,547,21,White,0,false,405);
Text(Digits(Offer.PowerWatts)+(Offer.PowerWatts<=75 ? TEXT(" W fits the 75 W slot") :
    TEXT(" W exceeds 75 W   /   Lead required")),1409,547,20,Sage,1,true,394);
Box(585,575,824,1,Rule);
Text(Digits(OfferScore)+TEXT(" points minimum"),585,583,20,BodyText,0,false,280);
Text(Money(OfferPayment)+(Paid && !PreviewNext40 ? TEXT(" paid at pickup") : TEXT(" at pickup")),901,583,20,BodyText,0,false,245);
Text(Money(OfferPayment-OfferCost)+TEXT(" profit per card"),1409,583,20,Sage,1,true,215);
const FString RelayStatus46=Review && Sim.JulesHit47(MailJob) ?
    FString(TEXT("Night Drive   /   Replay the shoutout after the show in Phone > Messages.")) :
    Review && CustomBuyer==1 && Sim.TurnFPS41(MailJob)>0 ?
    FString::Printf(TEXT("Hairpin low   %d FPS   /   Jae wanted %d+   /   %s"),Sim.TurnFPS41(MailJob),
        Sim.TurnGoal41(MailJob),(Sim.CraftMarksForJob(MailJob)&Vectra::Craft::Stable) ? TEXT("Stable certified") : TEXT("Missing Stable")) :
    Studio47 && !Review ?
    FString(Sim.Foundry().Fans(OfferJob)==3 ? TEXT("Three fans fitted in this design. Test the Quiet curve and check final RPM.") :
        Purchased && !RadioLetter47 ? TEXT("Keep the fitted fans. Try the Quiet curve in Relay and check final RPM.") :
        TEXT("Draft options   /   Try a third fan in Foundry or test the Quiet curve in Relay.")) :
    Paid && !PreviewNext40 ? StabilityMail46(MailJob) :
    RadioLetter47 ? FString(TEXT("Jules's referral adds $5 to my quote limit. Adjust the price in Foundry.")) :
    I==0 && EliJob && !Review && !Purchased ?
    FString(TEXT("Your first build   /   Set up the bench, order the parts, then test on slot power.")) :
    FString(TEXT("Relay automatically certifies eligible stable runs. No signature needed."));
Text(RelayStatus46,585,616,18,Studio47 ? Sage : BodyText,0,Studio47,820);
}
// Workshop tracks equipment even after the last payment. Keep the supplier
// tip and the desktop Browser available to anyone who wants to shop early.
const bool FirstRequest=I==0 && !Purchased;
const bool ShowWorkshop=FirstRequest && (NeedsEquipment || PendingTools46);
const bool GearAtDoor=ShowWorkshop && WaitingEquipment.Ready(Sim.ElapsedSeconds())!=0;
const bool TrackParts=I==0 && Inbound;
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
    Text(Walker->Bindings.AppLabel(EKeys::P)+TEXT("   View installation photo"),699,709,17,PhotoHot39?Bright:Sage,0,false,351);
    if((Click && PhotoHot39) || Pressed(Walker->Bindings.AppKey(EKeys::P)))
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
    Text(RadioLetter47 ? TEXT("Checkout locks your buyer. Drafting costs nothing.") :
        Accept && EliJob ? TEXT("Quick Fit opens with this tier. Choose a buyer before checkout.") :
        I==0 && StarterJob && !EliJob && !CustomBuyer && !Accept ?
            TEXT("Quick Fit unlocked. Approval opens the 16 GB tier.") :
        Accept && OfferCapacity==32 ? TEXT("This tier unlocks bulk add. Checkout locks your buyer.") :
        Accept ? TEXT("Start a draft. Choose a buyer before checkout.") : TEXT("F opens Foundry in the shop. Checkout locks your buyer."),
        565,708,19,MutedUI,0,false,510);
}
else Text(Review ? TEXT("Find both quotes in Orders.") : TEXT("Order details"),565,692,21,Type,0,true,480);
const bool Hot=Over(1100,675,333,57);
Round(1100,675,333,57,5,Hot ? Bright : Mint);
if(DefaultBrief53!=INDEX_NONE)
    Text(FString(TEXT("Standard build   /   Open "))+NextSender+TEXT("'s offer"),1266,657,16,MutedUI,.5f,false,324);
else if(Accept && Review)
    Text(Compare51 ? TEXT("Compare offers on the left") : TEXT("Next offer   /   No payment"),1266,657,16,MutedUI,.5f,false,310);
const FString Action=RadioLetter47 ? TEXT("Enter   Draft for ")+FString(Names[I]) :
    DefaultBrief53!=INDEX_NONE ? TEXT("Enter   Draft for ")+DraftName53 :
    Accept ? TEXT("Enter   Draft ")+GB(NextBoard.MemoryGB)+TEXT(" for ")+NextSender :
    ShowWorkshop ? FString(NeedsEquipment ? TEXT("Enter   Open Workshop") :
        GearAtDoor ? TEXT("Enter   View setup") : TEXT("Enter   Track equipment")) :
    FirstRequest ? FString(TEXT("Enter   Browse parts")) : TrackParts ? FString(TEXT("Enter   Track parts")) :
    Sim.PairUnlocked() ? FString(TEXT("Enter   Review buyer offers")) : Paid ? FString(TEXT("Enter   View receipt")) : Purchased ? FString(TEXT("Enter   View order")) : FString(TEXT("Enter   Review parts list"));
Text(Action,1266,692,21,Ink,.5f,true,296);
const bool Primary53=Click ? Hot : Pressed(EKeys::Enter);
if (!Opened40 && (PickBrief52!=INDEX_NONE || Primary53))
{
    if(HasBrief52)
    {
        if(Clock<AllowClickAt || Pressed(EKeys::Up) || Pressed(EKeys::Down)) return;
        if(PickBrief52==INDEX_NONE) PickBrief52=DefaultBrief53;
        if(Pressed(EKeys::Enter) && PickBrief52!=DefaultBrief53) return;
    }
    if(RadioLetter47)
    {
        if(!Sim.DraftMail47(RadioBuyer47,Revision))
        {
            Cue(Vectra::UiMiss);
            ShowToast(TEXT("This draft leaves too little for parts. Try a lower-cost blueprint."),3.f);
            return;
        }
        if(!Accept)
        {
            ReadMail|=CustomerBit;
            InboxRow=0;
            OpenPage(2,Vectra::UiConfirm);
            AllowClickAt=Clock+.52;
            if(ActiveSlot>=0) SaveProgress(true);
            return;
        }
    }
    if (Accept)
    {
        if (PickBrief52!=INDEX_NONE)
        {
            if(!Sim.DraftBrief52(PickBrief52,Revision)) { Cue(Vectra::UiMiss); return; }
        }
        else if (!RadioLetter47 && !Sim.BeginNextOrder(Revision)) return;
        ResetJobTune40();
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
        InboxRow=0;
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
