// Service desk. Approval owns the card identity, the field clock and the
// settlement. Neither selecting a row nor painting the room's PC mutates it.
using ECase41=Vectra::EService41;
const FStudioUI Desk41(Canvas,Left,Top,Scale);
const auto Brass41=Swatch(0xFFC37A);
const auto Slate41=Swatch(0x202D30);
const auto Focus41=Swatch(0x243620);
const auto Count41=Sim.ApprovedCount();
const auto NeedsWork41=[](ECase41 Case){
    return Case==ECase41::Claim || Case==ECase41::Inspected;
};
const auto Status41=[](ECase41 Case)->const TCHAR* {
    switch(Case)
    {
        case ECase41::Claim: return TEXT("Return requested");
        case ECase41::Inspected: return TEXT("Awaiting decision");
        case ECase41::Repaired: return TEXT("Repaired");
        case ECase41::Exchange: return TEXT("Exchanged");
        case ECase41::Healthy: return TEXT("Healthy");
        default: return TEXT("In use");
    }
};
const auto Owner41=[&](int32 J){
    return FString(UTF8_TO_TCHAR(Sim.BuyerName(J,Sim.Foundry().Cards[J].Buyer)));
};
const auto Time41=[](double Seconds){
    const int S=FMath::Max(0,FMath::CeilToInt32(Seconds));
    return FString::Printf(TEXT("%d:%02d"),S/60,S%60);
};
const auto Back41=Over(1295,68,192,50);
if((Click && Back41) || Pressed(EKeys::BackSpace))
{
    bServiceDesk41=false;
    OpenPage(0);
    return;
}
int32 Job41=FMath::Clamp(ServiceJob41,0,FMath::Max(0,Count41-1));
int32 Pick41=FMath::Clamp(ServiceChoice41,0,1);
const float ButtonX41=1154, ButtonY41=741, ButtonW41=320, ButtonH41=58;
const bool ActionHot41=Over(ButtonX41,ButtonY41,ButtonW41,ButtonH41);
const auto OptionX41=[](int I){return 576.f+I*458.f;};
const auto OptionHot41=[&](int I){return Over(OptionX41(I),536,440,122);};
const auto RowY41=[](int J){return 182.f+J*107.f;};
const auto RowHot41=[&](int J){return Over(106,RowY41(J),402,95);};
if(Count41 && bAcceptKeys)
{
    // One input path per frame. In particular a row change plus Enter must
    // never approve work on the newly selected card.
    const FKey Keys41[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
    const FKey Pad41[]={EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive};
    int32 Target41=INDEX_NONE;
    for(int J=0;J<Count41;++J)
        if((Click && RowHot41(J)) || Pressed(Keys41[J]) || Pressed(Pad41[J])) {Target41=J;break;}
    if(Pressed(EKeys::Up) || Pressed(EKeys::Down))
        Target41=(Job41+Count41+(Pressed(EKeys::Up) ? -1 : 1))%Count41;
    const ECase41 Before41=Sim.ServiceStage41(Job41);
    if(Target41!=INDEX_NONE)
    {
        Job41=ServiceJob41=Target41;
        Pick41=ServiceChoice41=0;
        Cue(Vectra::UiNavigate);
    }
    else if(Before41==ECase41::Inspected &&
        ((Click && (OptionHot41(0) || OptionHot41(1))) || Pressed(EKeys::Left) || Pressed(EKeys::Right)))
    {
        Pick41=ServiceChoice41=Click ? int(OptionHot41(1)) : int(Pressed(EKeys::Right));
        Cue(Vectra::UiAdjust);
    }
    else if(Clock>=AllowClickAt && NeedsWork41(Before41) && !bSaveFailed && ReturnJob45==INDEX_NONE)
    {
        const bool Inspect41=Before41==ECase41::Claim;
        if((Click && ActionHot41) || Pressed(Inspect41 ? EKeys::I : EKeys::Enter))
        {
            const bool Changed41=Inspect41 ? Sim.Inspect41(Job41,Revision) : Sim.Resolve41(Job41,Pick41==0,Revision);
            if(Changed41)
            {
                if(!Inspect41 && ReturnShown45==Job41) ResetReturn45();
                Pick41=ServiceChoice41=0;
                AllowClickAt=Clock+.46;
                const bool Saved41=ActiveSlot<0 || SaveProgress(true);
                Cue(!Saved41 ? Vectra::UiMiss : Inspect41 ? Vectra::UiInstrument : Vectra::UiConfirm);
            }
            else Cue(Vectra::UiMiss);
        }
    }
}

int32 Open41=0;
for(int J=0;J<Count41;++J) Open41+=int(NeedsWork41(Sim.ServiceStage41(J)));
Desk41.Rect(80,45,1440,810,StudioInk);
Desk41.Rect(80,45,1440,96,StudioPanel);
Desk41.Rect(80,140,1440,1,StudioRule);
Desk41.Logo(112,68,50,true);
Desk41.Type(TEXT("Service desk"),181,93,32,StudioWhite,700,0,321);
Desk41.Type(TEXT("OPEN RETURNS"),568,75,16,StudioMuted);
Desk41.Type(Digits(Open41),568,107,25,Open41 ? Brass41 : StudioWhite);
Desk41.Type(TEXT("REPUTATION"),776,75,16,StudioMuted);
Desk41.Type(Count41 ? Digits(Sim.Reputation(Count41))+TEXT(" / 5") : FString(TEXT("Unrated")),776,107,24,StudioWhite);
Desk41.Type(TEXT("COMPANY CASH"),1010,75,16,StudioMuted);
Desk41.Type(Money(Sim.Cash()),1010,107,25,StudioWhite,500,0,257);
Desk41.Chip(1295,68,192,50,Back41 ? StudioRule : Slate41,5);
Desk41.Type(TEXT("Esc  Desktop"),1391,93,20,Back41 ? StudioLime : StudioWhite,600,.5f,171);
if(!Count41)
{
    Desk41.Type(TEXT("CUSTOMER CARDS"),163,248,20,StudioLime);
    Desk41.Type(TEXT("No approved builds yet"),163,312,42,StudioWhite,700);
    Desk41.Body(TEXT("Ship a card and wait for the buyer to approve it. Its service record will appear here."),
        163,377,24,StudioBody,0,1240);
    const TCHAR* Steps41[]={TEXT("Check reliability"),TEXT("Inspect a return"),TEXT("Resolve the issue")};
    const TCHAR* Detail41[]={TEXT("Heat, build quality and workload"),TEXT("Read the fault report for free."),TEXT("Pay for a repair or use a partner")};
    const TCHAR* Tail41[]={TEXT("shape the risk of a return."),TEXT("An open case costs two stars."),TEXT("exchange for a lower rating.")};
    for(int I=0;I<3;++I)
    {
        const float X=163+432*I;
        Desk41.Rect(X,463,390,2,StudioRule);
        Desk41.Type(Digits(I+1),X,512,24,StudioLime);
        Desk41.Type(Steps41[I],X+43,512,24,StudioWhite,600,0,346);
        Desk41.Body(Detail41[I],X,570,20,StudioBody,0,390);
        Desk41.Body(Tail41[I],X,600,20,StudioBody,0,390);
    }
    const bool MailHot41=Over(163,700,312,60);
    Desk41.Chip(163,700,312,60,MailHot41 ? Bright : StudioLime,8);
    Desk41.Type(TEXT("M   Open PC Mail"),319,730,22,StudioInk,700,.5f);
    if((MailHot41 && Click) || Pressed(EKeys::M)) { bServiceDesk41=false; OpenPage(1); }
    return;
}

Desk41.Rect(80,141,451,714,StudioPanel);
Desk41.Type(TEXT("APPROVED BUILDS"),122,162,17,StudioMuted);
Desk41.Type(Digits(Count41),491,162,17,StudioWhite,600,1);
for(int J=0;J<Count41;++J)
{
    const auto Case=Sim.ServiceStage41(J);
    const float Y=RowY41(J);
    const bool Active=J==Job41;
    Desk41.Chip(106,Y,402,95,Active ? Focus41 : RowHot41(J) ? StudioRule : StudioInk,6);
    if(Active) Desk41.Rect(106,Y+9,4,77,StudioLime);
    Desk41.Type(Digits(J+1),128,Y+28,21,Active ? StudioLime : StudioMuted);
    Desk41.Type(Owner41(J),163,Y+28,23,StudioWhite,600,0,225);
    Desk41.Type(GB(Sim.Capacity(J)),490,Y+28,20,StudioBody,500,1,95);
    Desk41.Body(Status41(Case),163,Y+64,20,NeedsWork41(Case) ? Brass41 : StudioBody,0,218);
    Desk41.Type(Case==ECase41::Waiting ? Time41(Sim.ServiceSeconds41(J)) :
        Digits(Sim.RatingFor(J))+TEXT(" / 5"),490,Y+64,19,StudioMuted,500,1,99);
}
Desk41.Rect(122,734,368,1,StudioRule);
Desk41.Type(TEXT("UP / DOWN   Select a build"),122,765,18,StudioWhite,600,0,369);
Desk41.Body(NeedsWork41(Sim.ServiceStage41(Job41)) ? TEXT("Middle shelf by the front door.") :
    TEXT("One field check per approved card."),122,802,19,StudioMuted,0,369);

const auto& Card41=Sim.Foundry().Cards[Job41];
const auto Case41=Sim.ServiceStage41(Job41);
const bool Pending41=Case41==ECase41::Waiting;
const bool Inspectable41=Case41==ECase41::Claim;
const bool Quoted41=Case41==ECase41::Inspected;
const bool Paid41=Case41==ECase41::Repaired;
const bool Swapped41=Case41==ECase41::Exchange;
const bool Closed41=Paid41 || Swapped41;
const bool Evidence41=Card41.Temp || Card41.Watts;
const int Rating41=Sim.RatingFor(Job41);
const int Risk41=Sim.Reliability41(Job41);
const int Cost41=Sim.ServiceCost41(Job41);
const int Budget41=FMath::Max(0,Sim.GroceryBudget());
const int Price41=Pick41 ? 0 : Cost41;
const int Bill41=int(Sim.Service().Bill[Job41]);
const int Net41=Sim.DealNet(Job41)-Bill41;
const auto Tint41=NeedsWork41(Case41) ? Brass41 : StudioLime;
const double Age41=Sim.ServiceAge41(Job41), Check41=Sim.ServiceInterval41(Job41);
Desk41.Type(FString::Printf(TEXT("CARD  %02d    /    %s"),Job41+1,*GB(Sim.Capacity(Job41))),576,180,18,StudioMuted);
Desk41.Type(Status41(Case41),1474,180,21,Tint41,700,1,388);
Desk41.Type(Owner41(Job41)+TEXT("   /   ")+Vectra::Keepsake39::Model(Sim,Job41),576,225,31,StudioWhite,700,0,896);
Desk41.Body(UTF8_TO_TCHAR(Sim.BuyerBrief(Job41,Card41.Buyer)),576,265,21,StudioBody,0,520);
Desk41.Type(Digits(Rating41)+TEXT(" / 5 buyer stars"),1474,265,20,Tint41,600,1,343);

Desk41.Rect(576,296,898,114,StudioPanel);
Desk41.Type(TEXT("RELIABILITY AT SALE"),597,322,16,StudioMuted,600,0,215);
Desk41.Type(Evidence41 ? Digits(Risk41)+TEXT(" / 100") : FString(TEXT("No data")),597,360,25,
    Risk41<70 ? Brass41 : StudioWhite,600,0,204);
if(Evidence41)
{
    Desk41.Rect(597,386,194,5,StudioRule);
    Desk41.Rect(597,386,1.94f*Risk41,5,Risk41<70 ? Brass41 : StudioLime);
    Desk41.Rect(732,380,2,16,StudioWhite);
}
Desk41.Type(TEXT("TIME IN USE"),841,322,16,StudioMuted);
Desk41.Type(FString::Printf(TEXT("%.1f h"),Age41/(60.*Vectra::SecondsPerMinute)),841,360,25,StudioWhite,500,0,158);
Desk41.Type(TEXT("GAME HOURS"),841,388,15,StudioMuted);
Desk41.Type(TEXT("RELAY HEAT"),1038,322,16,StudioMuted);
Desk41.Type(Card41.Temp ? Digits(Card41.Temp)+TEXT(" \u00B0C") : FString(TEXT("--")),1038,360,25,
    Card41.Temp>72 ? Brass41 : StudioWhite,500,0,142);
Desk41.Type(Card41.Watts ? Digits(Card41.Watts)+TEXT(" W peak") : FString(TEXT("No reading")),1038,388,16,
    Card41.Watts>Sim.JobBoard(Job41).PowerWatts ? Brass41 : StudioMuted,500,0,180);
Desk41.Type(TEXT("NET AFTER SERVICE"),1452,322,16,StudioMuted,600,1,211);
Desk41.Type((Net41<0 ? FString(TEXT("-")) : FString())+Money(FMath::Abs(Net41)),1452,360,25,StudioWhite,500,1,207);
Desk41.Body(Money(Bill41)+TEXT(" paid for service"),1452,388,17,StudioMuted,1,220);
Desk41.Rect(576,699,898,1,StudioRule);

const auto Action41=[&](const FString& Caption,bool Enabled){
    Desk41.Chip(ButtonX41,ButtonY41,ButtonW41,ButtonH41,
        !Enabled ? StudioRule : ActionHot41 ? Bright : StudioLime,7);
    Desk41.Type(Caption,1314,770,21,Enabled ? StudioInk : StudioMuted,700,.5f,295);
};
const int Original41=Sim.OriginalRating41(Job41);
const FString Review41(UTF8_TO_TCHAR(Sim.CustomerReview(Job41)));
if(Quoted41)
{
    Desk41.Type(TEXT("INSPECTION REPORT"),576,445,17,Brass41);
    Desk41.Type(TEXT("LEFT / RIGHT   Choose service"),1474,445,17,StudioMuted,600,1,387);
    Desk41.Body(UTF8_TO_TCHAR(Sim.ServiceFault41(Job41)),576,490,25,StudioWhite,0,893);
    int Votes41=0;
    for(int J=0;J<Count41;++J) if(J!=Job41) Votes41+=Sim.RatingFor(J);
    for(int I=0;I<2;++I)
    {
        const bool Selected41=I==Pick41;
        const float X=OptionX41(I);
        const auto Edge41=Selected41 ? StudioLime : OptionHot41(I) ? StudioWhite : StudioRule;
        const int Stars41=Original41-I;
        const int Rep41=(Votes41+Stars41+Count41/2)/Count41;
        Desk41.Field(X,536,440,122,Edge41,Selected41 ? Focus41 : StudioPanel,Selected41);
        Desk41.Type(I ? TEXT("Partner exchange") : TEXT("Repair original"),X+20,565,22,
            Selected41 ? StudioLime : StudioWhite,700,0,280);
        Desk41.Type(Money(I ? 0 : Cost41),X+418,565,23,StudioWhite,600,1,102);
        Desk41.Body(I ? TEXT("Forfeit repeat business from this order.") :
            TEXT("Restore the original buyer rating."),X+20,601,19,StudioBody,0,400);
        Desk41.Type(FString::Printf(TEXT("Buyer %d/5    Reputation %d/5"),Stars41,Rep41),
            X+20,634,18,StudioWhite,500,0,390);
    }
    const bool Affordable41=Price41<=Budget41;
    Desk41.Body(Affordable41 ? (Pick41 ? TEXT("The partner exchange closes this return at no charge.") :
        TEXT("Confirm here or carry the card from the middle shelf to your workbench.")) :
        TEXT("Repair would use reserved cash. Choose a partner exchange or return later."),
        576,679,19,Affordable41 ? StudioMuted : Brass41,0,895);
    Desk41.Type(Money(Budget41)+TEXT(" available after reserves"),576,752,20,StudioWhite,600,0,542);
    if(Affordable41)
        Desk41.Body(TEXT("Balance after service   ")+Money(Sim.Cash()-Price41),576,787,20,StudioBody,0,542);
    else
        Desk41.Body(Money(Price41-Budget41)+TEXT(" more needed for repair"),576,787,20,Brass41,0,542);
    Action41(!Affordable41 ? FString(TEXT("Insufficient funds")) : Pick41 ?
        FString(TEXT("Enter   Exchange free")) : FString(TEXT("Enter   Pay "))+Money(Cost41)+TEXT(" to repair"),Affordable41);
}
else
{
    Desk41.Type(Inspectable41 ? TEXT("RETURN REQUEST") : Closed41 ? TEXT("CUSTOMER FOLLOW-UP") : TEXT("CUSTOMER REVIEW"),
        576,451,18,Tint41);
    Desk41.Body(Review41,576,490,23,StudioWhite,0,898);
    Desk41.Rect(576,529,898,1,StudioRule);
    if(Inspectable41)
    {
        Desk41.Type(TEXT("Inspection required"),576,575,26,StudioWhite,700);
        Desk41.Body(TEXT("Inspect here for free or take this card from the middle shelf by the front door."),
            576,616,21,StudioBody,0,890);
        Desk41.Body((Walker ? Walker->Bindings.Label(EKeys::E) : FString(TEXT("E")))+
            TEXT("   Pick up the card, then use it at your workbench to inspect and repair."),
            576,653,21,StudioMuted,0,890);
        Desk41.Type(FString::Printf(TEXT("Buyer rating   %d/5 to %d/5"),Original41,Rating41),576,749,22,Brass41);
        Desk41.Body(TEXT("Two stars lost while the case is open."),576,786,20,StudioBody,0,528);
        Action41(TEXT("I   Inspect return"),true);
    }
    else if(Closed41)
    {
        Desk41.Type(TEXT("INSPECTION REPORT"),576,567,17,StudioMuted);
        Desk41.Body(UTF8_TO_TCHAR(Sim.ServiceFault41(Job41)),576,605,22,StudioBody,0,894);
        Desk41.Body(Swapped41 ? TEXT("Partner supplied a replacement. The buyer will not place a repeat order.") :
            TEXT("The buyer kept the original card and restored its initial rating."),
            576,647,21,StudioWhite,0,894);
        Desk41.Type(TEXT("CLOSED   /   ")+Money(Bill41)+TEXT(" charged"),576,751,23,StudioLime,700,0,487);
        Desk41.Body(TEXT("Original sale unchanged. No further service due."),576,786,20,StudioMuted,0,539);
        Desk41.Type(FString::Printf(TEXT("Buyer   %d/5 to %d/5"),Original41-2,Rating41),1474,769,21,StudioWhite,600,1,322);
    }
    else
    {
        Desk41.Type(Pending41 ? TEXT("Field check in ")+Time41(Sim.ServiceSeconds41(Job41)) :
            FString(TEXT("Field check complete")),576,572,26,StudioWhite,700,0,610);
        Desk41.Type(TEXT("Check interval   ")+Time41(Check41),1474,572,18,StudioMuted,500,1,285);
        const float Progress41=Check41>0. ? FMath::Clamp(float(Age41/Check41),0.f,1.f) : 0.f;
        Desk41.Rect(576,606,898,6,StudioRule);
        Desk41.Rect(576,606,898*Progress41,6,StudioLime);
        Desk41.Body(!Evidence41 ? TEXT("No heat or power readings were archived for this card.") :
            TEXT("The buyer's workload, heat, power and build quality determine reliability. Below 70 triggers a return."),
            576,652,20,StudioBody,0,898);
        Desk41.Type(Pending41 ? TEXT("Monitoring in use") : TEXT("No return required"),576,750,23,StudioLime,600,0,520);
        Desk41.Body(Pending41 ? TEXT("You can keep working while the card is in use.") :
            TEXT("The card passed its field check. No action needed."),576,788,20,StudioMuted,0,570);
        if(Card41.Buyer==1 && Sim.TurnFPS41(Job41))
        {
            Desk41.Type(TEXT("RELAY   /   TURN LOW"),1474,747,16,StudioMuted,600,1);
            Desk41.Type(FString::Printf(TEXT("%d FPS   /   %d required"),Sim.TurnFPS41(Job41),Sim.TurnGoal41(Job41)),
                1474,787,20,StudioWhite,600,1,321);
        }
    }
}
