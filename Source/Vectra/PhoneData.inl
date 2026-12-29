// Open-phone projection only. The company and its clock own all outcomes.
PState.Date=WalkTime.CalendarDate();
PState.Day=WalkTime.Day;
PState.NoticeApp=NoticeApp;
PState.CallCount=Inbox47.Count;
PState.Calls=Phone3D.Calls && PhoneTab==1 && Inbox47.Count>0;
PState.Incoming=Phone3D.Incoming!=0;
if(PState.Calls)
{
    const int32 Clip=Phone3D.SelectedCall;
    for(int32 I=0;I<Inbox47.Count;++I) if(Inbox47.Items[I]==Clip) PState.CallNumber=I+1;
    const auto& Entry=Vectra::LateShift47::Message(Clip);
    PState.Caller=UTF8_TO_TCHAR(Entry.Name);
    PState.Transcript=UTF8_TO_TCHAR(Entry.Transcript);
    PState.OnCall=Phone3D.CallPlaying==Clip;
    PState.Related54=Vectra::LateShift47::Related54(Inbox47,Clip);
    PState.Incoming=Phone3D.Incoming==Clip;
    if(Clip==93 && FirstAir47>=0.)
        PState.CallHint=FString::Printf(TEXT("Night Drive   /   Day %d at 18:00, 20:00 and 22:00. Tune to preset 2."),Vectra::WorldTime(FirstAir47).Day);
    else if(Clip==91)
        PState.CallHint=FString::Printf(TEXT("On air   /   A thank-you for %s"),UTF8_TO_TCHAR(Sim.SaleIssuer(Sim.JulesJob47())));
    else if((Clip==92 || Clip==94) && Sim.JulesAvailable47())
        PState.CallHint=TEXT("PC Mail   /   Open Jules's request to draft a quiet card for Night Drive.");
    else if((Clip==99 || Clip==100) && Sim.JulesLead47(Clip==99 ? 2 : 3))
        PState.CallHint=TEXT("PC Mail   /   A listener inquiry is ready. Review the offer before buying parts.");
    else PState.CallHint=TEXT("Voice archive   /   Arrows to browse. ")+WalkKeys.PhoneLabel(EKeys::Enter)+TEXT(" plays or ends a call.");
    if(JulesOpen)
    {
        const auto Talk=Vectra::Jules::Recall(Sim);
        PState.JulesClip=Clip;
        PState.JulesReduced=bReducedMotion;
        PState.JulesAnswer=Talk.Bit(Phone3D.JulesAnswer)==Phone3D.JulesTopic ? Phone3D.JulesAnswer : INDEX_NONE;
        PState.JulesQuestions[0]=Talk.Ask(0);
        PState.JulesQuestions[1]=Talk.Ask(1);
        if(bDialogue54 && LineKey54.StartsWith(TEXT("J")) && Phone3D.JulesAnswer>=0)
        {
            PState.Reply54=LinePCM54;
            PState.OnCall=true;
        }
        const double Age=FMath::Max(0.,WorldNow-(PState.Reply54 ? LineStart54 :
            PState.OnCall ? Phone3D.CallStarted : Phone3D.JulesOpened));
        // The handset redraws only when state changes. Cap idle paints at
        // 8 Hz and lip animation at 24 Hz, independent of game framerate.
        PState.JulesFrame=PState.OnCall ? int32(Age*24.) : bReducedMotion ? 0 : int32(Age*8.)*3;
        PState.JulesPose=JulesBehavior.IsSpeaking() ? 2 : JulesBehavior.Lean()>.14f ? 1 : 0;
        if(Phone3D.JulesAnswer>=0)
        {
            PState.JulesPose=Talk.Chapter==Vectra::Jules::EChapter::Miss ? 4 :
                Talk.Chapter==Vectra::Jules::EChapter::Request ? 0 : 3;
            PState.Transcript=PState.Reply54 ? FString(Vectra::Cast54::Caption(*LineKey54)) : Phone3D.JulesLine;
        }
    }
}
PState.Guided=bGuided36;
PState.Reply=EliReply36;
PState.ReplyPick=Phone3D.ReplyPick;
PState.BillPick=Phone3D.BillPick;
PState.EliActive=EliActive;
PState.EliDone=Sim.JobCount()>Vectra::BoardCount && !Sim.Foundry().Cards[0].Buyer && StarterDone;
PState.HasKeys=FounderProfile.Keys!=0;
PState.FirstName=UTF8_TO_TCHAR(FounderProfile.Name);
PState.Rent=Ledger36.Rent(WalkTime.Day);
PState.Utilities=Ledger36.Utilities(WalkTime.Day);
PState.NextBillDay=WalkTime.Day+(7-(WalkTime.Day-1)%7);
PState.Approved=Sim.ApprovedCount();
PState.Stars=Sim.Reputation(PState.Approved);
if (EliActive)
{
    const TCHAR* const Greetings[]={
        TEXT("Hey, how's the move? Miss you on game nights."),
        TEXT("Settled in yet? Think you can save my old PC?"),
        TEXT("How's the new place? I promised you a first sale.")};
    PState.EliMessage=Greetings[FounderProfile.Story];
}
else if (PState.EliDone)
{
    const int Referral40=Sim.ReferralFor(0);
    const bool Clean50=Sim.RatingFor(0)==5;
    const TCHAR* Recap50=Clean50 ?
        (EliReply36==2 ? TEXT("You were right to check the fit. It slid right in. We played till two.") :
        EliReply36==1 ? TEXT("You kept your promise. All five of us made it online Friday.") :
        TEXT("First Friday in months I could play instead of watching the stream.")) :
        TEXT("We got a few matches in. I left notes in your email for the next build.");
    PState.EliMessage=FString(Recap50)+(Referral40>=0 ?
        FString::Printf(TEXT(" I told Nora and %s about you."), UTF8_TO_TCHAR(Sim.BuyerName(0,Referral40))) :
        FString(TEXT(" Nora wants to talk about her racing PC.")));
}
if (WaitingEquipment.Held) PState.GearOrder=TEXT("In hand");
else if (GearReady && WaitingEquipment.Due>Sim.ElapsedSeconds())
    PState.GearOrder=FString::Printf(TEXT("At door + more in %d s"),FMath::CeilToInt32(WaitingEquipment.Due-Sim.ElapsedSeconds()));
else if (!WaitingEquipment.Mask && Sim.Equipment().BuildReady() && !Sim.Equipment().Complete())
    PState.GearOrder=TEXT("Bench ready / No printer");
if (LampAtDoor) PState.LampOrder=TEXT("At front door");
else if (Sim.SecondSpinSpent())
    PState.LampOrder=SpinPlace ? FString(TEXT("Collected")) : FString::Printf(TEXT("%d s"),FMath::CeilToInt32(SpinDue-Sim.ElapsedSeconds()));
else PState.LampOrder=TEXT("Not ordered");
if (Shipped)
{
    PState.Outbound=Sim.AtDestination() ? FString(TEXT("Review in PC Mail")) :
        Sim.BuyerTesting() ? FString(TEXT("Buyer testing")) :
        FString::Printf(TEXT("In transit   %d s"),FMath::CeilToInt32(Sim.CourierSeconds()-Sim.TransitSeconds()));
}
else if (Dispatch==EDispatch::Scheduled)
    PState.Outbound=FString::Printf(TEXT("Pickup in %d s"),FMath::CeilToInt32(Sim.PickupSecondsLeft()));
else PState.Outbound=Dispatch==EDispatch::Staged ? TEXT("Book at the parcel") : TEXT("No pickup booked");

if (NoticeApp==2) PState.Notice=TEXT("Delivery at your front door");
else if (NoticeApp==1 && Phone3D.Incoming)
    PState.Notice=FString(UTF8_TO_TCHAR(Vectra::LateShift47::Message(Phone3D.Incoming).Name))+TEXT("  /  Voice message");
else if (NoticeApp==1) PState.Notice=EliActive && !EliReply36 ? FString(TEXT("Eli sent you a message")) : PState.Sender+TEXT("   /   Mail on PC");
else if (NoticeApp==9) PState.Notice=TEXT("Apartment balance due");
else PState.Notice=Vectra::LocalNews::SkyGuide(WalkTime);

if (PhoneTab==7)
{
    PState.CalendarOffset=Phone3D.CalendarOffset;
    const auto SelectedDay=Vectra::WorldTime(WalkTime.Seconds+Phone3D.CalendarOffset*1440.*Vectra::SecondsPerMinute);
    PState.SelectedDate=SelectedDay.CalendarDate();
    PState.Forecast=FString::Printf(TEXT("%s   /   %d F   /   %s"),*SelectedDay.ClockText(),SelectedDay.TemperatureF(),Vectra::LocalNews::Conditions(SelectedDay));
    PState.Sky=Vectra::LocalNews::SkyGuide(SelectedDay);
    PState.News=Phone3D.CalendarOffset==0 ? Home.NewsGuide(Sim.ElapsedSeconds()) : FString();
    const int32 TotalDue=PState.Rent+PState.Utilities;
    PState.Housing=SelectedDay.Day==PState.NextBillDay ? FString(TEXT("New week   /   $25 posts today")) :
        TotalDue ? FString::Printf(TEXT("$%d due now   /   9  Apartment"),TotalDue) :
        FString::Printf(TEXT("Next $25 posts on day %d"),PState.NextBillDay);
}
if (PhoneTab==8)
{
    PState.Entries=Ledger36.Count;
    PState.Offset=FMath::Clamp(Phone3D.LedgerOffset,0,FMath::Max(0,PState.Entries-Vectra::PhoneLayout::VisibleEntries));
    for (int32 Row=0;Row<Vectra::PhoneLayout::VisibleEntries && Row+PState.Offset<PState.Entries;++Row)
    {
        const auto& Entry=Ledger36.Rows[Row+PState.Offset];
        PState.LedgerLine[Row]=UTF8_TO_TCHAR(Entry.Label());
        PState.LedgerDetail[Row]=FString::Printf(TEXT("Day %d    Balance $%d"),int32(Entry.Day),int32(Entry.Balance));
        PState.Delta[Row]=Entry.Delta;
        PState.CashAtEntry[Row]=Entry.Balance;
    }
}
if (PhoneTab==6 && bGuided36)
{
    if (!PState.HasKeys) PState.Tip=TEXT("Look on the plant carton for your keys.");
    else if (HasDelivery) PState.Tip=WalkKeys.Label(EKeys::E)+TEXT(" at the front door to collect a box.");
    else if (MovingDay) PState.Tip=WalkKeys.Label(EKeys::E)+TEXT(" at your PC, then open Mail.");
    else if (!Sim.Equipment().BuildReady() && (ReadMail&1)) PState.Tip=TEXT("Choose Workshop on the desktop.");
    else if (Dispatch==EDispatch::Packed && !Sim.Equipment().Has(Vectra::EquipPrinter))
        PState.Tip=TEXT("Order a label printer in Workshop on your PC.");
    else if (Kit==EKit::Empty && Sim.Equipment().BuildReady() && !WaitingEquipment.Mask)
        PState.Tip=TEXT("Open Browser on your PC to buy parts.");
    else PState.Tip=PState.NextStep;
}
