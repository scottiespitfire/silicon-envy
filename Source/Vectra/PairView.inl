// Orders after Maya's referral. A quote is a preview. Only the separate
// signature and pickup controls can change the company ledger.
{
    const auto& Jobs=Sim.Pairs();
    const int32 PairCash=Sim.Cash();
    const double PairNow=Sim.ElapsedSeconds();
    const bool PairBusy=Jobs.Active!=INDEX_NONE;
    const bool AwaitingPickup=Jobs.Ready(PairNow);
    const int32 PairCapacity=Jobs.MaxOrders-Jobs.Completed();
    const bool PairLimit=PairCapacity<=0;
    // At a run boundary the next pair is the pilot. Otherwise the quoted
    // pair is itself one of the remaining repeats. No future slots are held.
    const int32 RemainingRepeats=Jobs.RepeatsLeft();
    const int32 OptionalPairs=RemainingRepeats ? FMath::Min(RemainingRepeats,PairCapacity) :
        FMath::Max(0,FMath::Min(Jobs.CedarRun,PairCapacity)-1);
    const bool CompareFunding=OptionalPairs>0 && Jobs.Available(Vectra::PairCedar) && Jobs.Available(Vectra::PairJon);
    const FLinearColor PairSoft=Swatch(0xADB6BE);
    const FLinearColor PairGain=Swatch(0xB5E781);
    const FLinearColor PairTint=Swatch(0x202C20);
    const TCHAR* PairNames[]={TEXT("Cedar College"),TEXT("Drift Animation"),TEXT("Cedar with Jon's advance")};
    const FKey* PairKeys[]={&EKeys::One,&EKeys::Two,&EKeys::Three};
    const auto ModelTitle=[&](int32 LayoutIndex)
    {
        const FString Nickname(UTF8_TO_TCHAR(Sim.Brand().Models[LayoutIndex]));
        return (Nickname.IsEmpty() ? FString(TEXT("VX 90")) : Nickname)+TEXT("   /   ")+GB(Vectra::Boards[LayoutIndex].MemoryGB);
    };
    const FString PairCompany(UTF8_TO_TCHAR(Sim.Brand().Company));
    const bool ReceiptHot=Over(114,695,227,54);
    if ((Click && ReceiptHot) || Pressed(EKeys::R))
    {
        PairChoice=INDEX_NONE;
        bPairView=false;
        Cue(Vectra::UiBack);
        return;
    }
    if (!Jobs.Available(PairChoice)) PairChoice=INDEX_NONE;
    const bool PairClear=PairChoice!=INDEX_NONE && (Pressed(EKeys::BackSpace) || (Click && Over(1341,141,109,45)));
    if (PairClear) { PairChoice=INDEX_NONE; Cue(Vectra::UiBack); }

    Box(80,109,1440,685,Graphite);
    Text(TEXT("Pair contracts"),116,143,35,White,0,true);
    if (PersonalRecords.FastestFPS>0.f)
    {
        Round(374,145,432,36,5,FLinearColor(.07f,.14f,.10f,1.f));
        Text(FString::Printf(TEXT("BEST  %.1f FPS  •  %.2f FPS/W  •  %.1f dBA"),
            PersonalRecords.FastestFPS,PersonalRecords.BestEfficiency,PersonalRecords.QuietestDBA),
            590,153,15,PairGain,.5f,true,414);
    }
    else
        Text(PairCompany,806,149,24,PairSoft,1,true,386);
    Text(TEXT("One slot   /   A partner builds, checks and ships both cards."),117,182,20,PairSoft,0,false,688);
    Text(TEXT("Cash ")+Money(PairCash)+TEXT("     /     Parts reserve ")+Money(Sim.PartsReserve()),
        117,208,21,White,0,true,688);
    const FString RepeatCount=Digits(OptionalPairs)+(OptionalPairs==1 ? TEXT(" optional repeat") : TEXT(" optional repeats"));
    const FString CedarRunText=PairLimit ? FString(TEXT("All orders completed")) :
        PairBusy ? FString(TEXT("No automatic repeats")) :
        !OptionalPairs ? FString(TEXT("One pilot pair left before the order limit")) :
        RemainingRepeats ? RepeatCount+TEXT(" left") : TEXT("One pilot, then ")+RepeatCount;
    const auto RepeatTotals=[&](int32 FundingRoute)
    {
        const auto Quote=Sim.Quote44(FundingRoute);
        return RepeatCount+TEXT("    Net ")+Money(Quote.Profit*OptionalPairs)+TEXT("    Fees ")+Money(Quote.Fee*OptionalPairs);
    };
    const bool DriftWaiting=Jobs.Available(Vectra::PairDrift) && Jobs.FirstScreening();
    const FString DriftNote=PairLimit ? FString(TEXT("All orders completed")) :
        Jobs.Active==Vectra::PairDrift ? FString(TEXT("One pair for this screening")) :
        Jobs.FirstScreening() ? FString(TEXT("Held through the first Cedar run")) :
        Jobs.Available(Vectra::PairDrift) ? FString(TEXT("Next Cedar pilot closes this screening")) :
        PairCapacity<=(RemainingRepeats ? RemainingRepeats : Jobs.CedarRun) ? FString(TEXT("No new screening before the order limit")) :
        TEXT("New screening after ")+Digits(RemainingRepeats ? RemainingRepeats : Jobs.CedarRun)+
            (RemainingRepeats==1 ? TEXT(" more Cedar pair") : TEXT(" more Cedar pairs"));
    const FString RouteNotes[]={
        CompareFunding ? RepeatTotals(Vectra::PairCedar) : CedarRunText,
        DriftNote,
        CompareFunding ? RepeatTotals(Vectra::PairJon) : CedarRunText
    };
    const FString PairBriefs[]={
        TEXT("Stop-motion class    /    2 x 16 GB    /    18,000+ pts each"),
        TEXT("Final lighting pass    /    2 x 32 GB    /    21,000+ pts each"),
        TEXT("Jon covers ")+Money(Sim.Quote44(Vectra::PairJon).PartnerCost())+TEXT(" for a ")+Money(Sim.Quote44(Vectra::PairJon).Fee)+TEXT(" fee at pickup")
    };
    // Resolve selection before drawing any row. A number key and Enter in
    // the same frame may open the quote but cannot also sign it.
    const auto RouteTop=[](int32 I){return 239.f+145.f*I;};
    const auto OverRoute=[&](int32 I){return Over(114,RouteTop(I),692,130);};
    bool RoutePressed=false;
    for (int32 I=0;I<Vectra::PairCount && !PairClear;++I)
    {
        if (Jobs.Available(I) && ((Click && OverRoute(I)) || Pressed(*PairKeys[I])))
        {
            RoutePressed=true;
            if (PairChoice!=I) Cue(Vectra::UiNavigate);
            PairChoice=I;
            break;
        }
    }
    const auto StarText=[](int32 Stars)
    {
        FString Out;
        for (int32 S=0; S<5; ++S) Out.AppendChar(S<Stars ? TCHAR(0x2605) : TCHAR(0x2606));
        return Out;
    };
    const int32 CedarStars=FMath::Clamp(1+Jobs.CedarPaid/2+((PersonalRecords.ChallengeFlags & (1u<<2))!=0 ? 1 : 0),1,5);
    const int32 DriftStars=FMath::Clamp(1+Jobs.DriftPaid/2+((PersonalRecords.ChallengeFlags & (1u<<3))!=0 ? 1 : 0),1,5);
    const int32 JonStars=FMath::Clamp(1+Jobs.JonPaid+(Jobs.CedarPaid>=3 ? 1 : 0),1,5);
    const int32 JonRebate=(Jobs.CedarPaid>=5) ? 20 : (Jobs.CedarPaid>=3) ? 10 : 0;
    const int32 BuyerStars[3]={CedarStars,DriftStars,JonStars};
    for (int32 RouteIndex=0; RouteIndex<Vectra::PairCount; ++RouteIndex)
    {
        const float RouteY=RouteTop(RouteIndex);
        const bool OfferedNow=Jobs.Available(RouteIndex);
        const bool RouteHot=OfferedNow && OverRoute(RouteIndex);
        const bool Highlight=PairBusy ? Jobs.Active==RouteIndex : PairChoice==RouteIndex;
        const auto Offer=Sim.Quote44(RouteIndex);
        const int32 Missing=Offer.Upfront-PairCash;
        const bool Dim=!OfferedNow && !Highlight;
        Round(114,RouteY,692,130,4,Highlight ? PairTint : RouteHot ? Raised : Panel);
        if (Highlight) Box(114,RouteY+12,4,106,Signal);
        Round(136,RouteY+17,35,35,4,Highlight ? Signal : Graphite);
        Text(Digits(RouteIndex+1),153,RouteY+23,22,Highlight ? Ink : Dim ? MutedUI : White,.5f,true);
        Text(PairNames[RouteIndex],185,RouteY+21,26,Dim ? MutedUI : White,0,true,310);
        Text(StarText(BuyerStars[RouteIndex]),500,RouteY+24,18,Dim ? MutedUI : PairGain,0,true,110);
        Text(PairBriefs[RouteIndex],137,RouteY+62,21,Dim ? MutedUI : BodyText,0,false,461);
        Text(RouteNotes[RouteIndex],137,RouteY+94,20,Dim ? MutedUI : PairSoft,0,false,463);
        if (!Dim)
        {
            Text(TEXT("+")+Money(Offer.Profit)+TEXT(" net"),782,RouteY+21,25,PairGain,1,true,191);
            Text(Money(Offer.Upfront)+TEXT(" upfront"),782,RouteY+62,21,White,1,false,169);
        }
        const FString RouteStatus=PairBusy ? (Highlight ? (AwaitingPickup ? TEXT("Ready for pickup") : TEXT("In production")) : TEXT("Slot in use")) :
            !OfferedNow ? FString(TEXT("Closed")) : Missing>0 ? Money(Missing)+TEXT(" short") :
            Highlight ? FString(TEXT("Selected")) : FString(TEXT("Review quote"));
        Text(RouteStatus,782,RouteY+94,20,Dim ? MutedUI : OfferedNow && Missing>0 ? Amber :
            Highlight || RouteHot ? PairGain : White,1,true,174);
    }
    if (CompareFunding)
        Text(RemainingRepeats ? TEXT("Each signature books one pair. Stop or choose funding again after pickup.") :
             TEXT("Each signature books one pair. Cedar repeat totals exclude the pilot."),
             114,667,20,PairSoft,0,false,692);
    Round(114,695,227,54,4,ReceiptHot ? Raised : Panel);
    Text(TEXT("R    Maya's receipt"),227,710,22,White,.5f,true);
    Text(Digits(Jobs.CedarPaid)+TEXT(" Cedar    /    ")+Digits(Jobs.DriftPaid)+TEXT(" Drift    /    Pairs paid"),
        806,712,20,PairSoft,1,false,440);

    // The same ledger follows the signed job through calendar skips and reloads.
    // Never reconstruct a past cash balance from today's household spending.
    const bool IsPreview=PairChoice!=INDEX_NONE;
    const bool IsReceipt=!PairBusy && !IsPreview && Jobs.Last!=INDEX_NONE;
    const int32 DetailRoute=PairBusy ? Jobs.Active : IsPreview ? PairChoice : Jobs.Last;
    Round(844,137,642,628,5,Panel);
    const auto PairLine=[&](float LineY,const FString& Caption,const FString& Figure,FLinearColor Colour)
    {
        Text(Caption,879,LineY,22,PairSoft,0,false,360);
        Text(Figure,1450,LineY,23,Colour,1,true,198);
    };
    if (DetailRoute==INDEX_NONE)
    {
        Readout(TEXT("NORTHLINE   /   REFERRAL"),880,170,19,PairGain);
        Text(TEXT("Your approved designs"),878,207,33,White,0,true);
        Text(TEXT("Choose a quote on the left. Reviewing it is free."),879,257,22,PairSoft,0,false,571);
        for (int32 LayoutIndex=0;LayoutIndex<3;++LayoutIndex)
        {
            const float CardY=312.f+105.f*LayoutIndex;
            const auto& ApprovedCard=Vectra::Boards[LayoutIndex];
            Box(879,CardY,571,1,Rule);
            Text(ModelTitle(LayoutIndex),879,CardY+18,24,White,0,true,391);
            Text(Digits(ApprovedCard.Score)+TEXT(" pts"),1450,CardY+18,23,White,1,true,164);
            Text(LayoutIndex==0 ? TEXT("Cedar    /    680 W for both boards, within 700 W") :
                 LayoutIndex==1 ? TEXT("20 W over Cedar's limit and 840 pts short for Drift") :
                 TEXT("Drift    /    Clears the target by 10 points per card"),
                 879,CardY+57,21,LayoutIndex==1 ? Amber : PairSoft,0,false,571);
        }
        Box(879,627,571,1,Rule);
        Text(PairCash<Sim.Quote44(Vectra::PairCedar).Upfront ? TEXT("Short on cash? Review Jon's advance.") :
             TEXT("One pair per signature"),879,653,24,White,0,true,571);
        Text(TEXT("After 60 s, confirm pickup here to get paid."),879,699,22,PairSoft,0,false,571);
        return;
    }
    const auto Terms=Sim.Quote44(DetailRoute,IsReceipt);
    const bool Film=DetailRoute==Vectra::PairDrift;
    const bool Advance=DetailRoute==Vectra::PairJon;
    const bool Funded=IsPreview && Sim.CanSign44(DetailRoute);
    const int32 PairLow=PairCash-(IsPreview ? Terms.Upfront : 0);
    Readout(IsReceipt ? TEXT("LAST RECEIPT   /   PAID") : PairBusy ?
        (AwaitingPickup ? TEXT("PICKUP REQUIRED") : TEXT("PARTNER PRODUCTION")) : TEXT("QUOTE   /   ONE PAIR"),879,157,19,PairGain);
    if (IsPreview)
    {
        const bool ClearHot=Over(1341,141,109,45);
        Round(1341,141,109,45,4,ClearHot ? Raised : Graphite);
        Text(TEXT("Cancel"),1395,153,20,White,.5f,true);
    }
    Text(PairNames[DetailRoute],878,195,31,White,0,true,570);
    Text(ModelTitle(Terms.BoardIndex),879,241,23,BodyText,0,true,570);
    Text(Film ? TEXT("21,010 pts each   /   21,000 required") : TEXT("18,450 pts each   /   Both boards draw 680 W of 700 W"),
        879,276,20,PairSoft,0,false,570);
    // Live optional engineering target preview evaluated against player's current ActiveTuning.
    {
        const auto& PairSpec=Vectra::Boards[Terms.BoardIndex];
        const auto FlyP=Vectra::ReadBenchmarkTuned(PairSpec,Vectra::BenchFlightStart+.25f,ActiveTuning);
        const auto PeakP=Vectra::ReadBenchmarkTuned(PairSpec,1.f,ActiveTuning);
        const auto TrendNow=Vectra::CurrentMarketTrend(Sim.ElapsedSeconds());
        const int32 ClausePay=Vectra::TrendBonusUSD(TrendNow,Film,ActiveTuning.ClockOffsetSteps>0);
        const bool ClauseMet=Film ? (PeakP.PassedSpec && PeakP.Metrics.NoiseDBA<=39.5f)
                                  : (PeakP.PassedSpec && FlyP.Metrics.EfficiencyFPSW>=0.50f);
        Round(879,302,571,28,4,ClauseMet ? FLinearColor(.09f,.20f,.13f,1.f) : FLinearColor(.14f,.17f,.20f,1.f));
        const int32 Room=165-Sim.TuningBonusSpent();
        Text(Film ? FString::Printf(TEXT("WHISPER <=39.5 dBA  •  Now %.1f dBA  •  %s"),
                PeakP.Metrics.NoiseDBA,ClauseMet ? (Room>0 ? *FString::Printf(TEXT("MET (+$%d)"),FMath::Min(ClausePay,Room)) : TEXT("MET (MAXED)")) : TEXT("tune in Relay"))
                  : FString::Printf(TEXT("ECO >=0.50 FPS/W  •  Now %.2f FPS/W  •  %s"),
                FlyP.Metrics.EfficiencyFPSW,ClauseMet ? (Room>0 ? *FString::Printf(TEXT("MET (+$%d)"),FMath::Min(ClausePay,Room)) : TEXT("MET (MAXED)")) : TEXT("tune in Relay")),
            1164,307,13.5f,ClauseMet ? PairGain : PairSoft,.5f,true,552);
    }
    Box(879,338,571,1,Rule);
    PairLine(352,TEXT("Buyer pays for two cards"),Money(Terms.Sale),White);
    PairLine(386,Advance ? TEXT("Repay Jon for production") : (Terms.PartnerCost()<Jobs.Quote(DetailRoute).PartnerCost()?TEXT("Local check  /  $50 saved"):TEXT("Production and inspection")),TEXT("-")+Money(Terms.PartnerCost()),White);
    PairLine(420,Advance ? TEXT("Jon's fee at pickup") : TEXT("Financing fee"),
             Advance ? (JonRebate>0 ? FString::Printf(TEXT("-$%d (-$%d VIP)"),Terms.Fee,JonRebate) : TEXT("-")+Money(Terms.Fee)) : Money(0),White);
    PairLine(454,TEXT("Net profit"),TEXT("+")+Money(Terms.Profit),PairGain);
    Box(879,491,571,1,Rule);
    PairLine(510,IsReceipt ? TEXT("Credited to your account") : PairBusy ? TEXT("Cash now") :
             PairLow<0 ? TEXT("Shortfall") : TEXT("Cash after signing"),
             Money(IsReceipt ? Terms.Credit : FMath::Abs(PairLow)),PairLow<0 ? Amber : White);
    if (!IsPreview || Funded)
        PairLine(547,IsReceipt ? TEXT("Cash now") : TEXT("Cash after pickup"),Money(PairLow+(IsReceipt ? 0 : Terms.Credit)),White);
    const bool ActionHot=Over(879,690,571,55);
    if (IsReceipt)
    {
        Text(TEXT("The partner shipped both cards directly to the buyer."),879,607,22,White,0,true,571);
        Text(PairLimit ? TEXT("All orders completed.") : DriftWaiting ? TEXT("Drift is still open. Cedar repeats are optional.") :
            Jobs.Available(Vectra::PairDrift) ? TEXT("A new Drift screening is open for one pair.") :
            OptionalPairs ? TEXT("Select Cedar again to review the next repeat.") :
            TEXT("Choose another quote to use your open slot."),879,652,22,PairSoft,0,false,571);
        Text(TEXT("No further orders are booked."),879,699,21,PairSoft);
    }
    else if (PairBusy)
    {
        const double SecondsToGo=Jobs.Remaining(PairNow);
        Box(879,601,571,5,Raised);
        Box(879,601,571.f*float(1.-SecondsToGo/Jobs.Duration),5,Signal);
        Text(AwaitingPickup ? FString(TEXT("Ready. Confirm pickup here to ship directly.")) :
            TEXT("The partner is building and testing two cards.   ")+Digits(FMath::CeilToInt32(SecondsToGo))+TEXT(" s"),
            879,633,22,White,0,true,571);
        if (AwaitingPickup)
        {
            Round(879,690,571,55,4,ActionHot ? Bright : Signal);
            Text(TEXT("P    Confirm pickup    +")+Money(Terms.Credit),1165,705,24,Ink,.5f,true,530);
            if (((Click && ActionHot) || Pressed(EKeys::P)) && Sim.CollectPair(Revision))
            {
                // Award real tuning clause bonus if room remains in V31 bonus cap!
                const auto& CollectSpec=Vectra::Boards[Terms.BoardIndex];
                const auto& UseTune=HasLastPassing ? LastPassingTuning : ActiveTuning;
                const auto FlyC=Vectra::ReadBenchmarkTuned(CollectSpec,Vectra::BenchFlightStart+.25f,UseTune);
                const auto PeakC=Vectra::ReadBenchmarkTuned(CollectSpec,1.f,UseTune);
                const bool MetC=Film ? (PeakC.PassedSpec && PeakC.Metrics.NoiseDBA<=39.5f)
                                     : (PeakC.PassedSpec && FlyC.Metrics.EfficiencyFPSW>=0.50f);
                const int32 Award=Vectra::TrendBonusUSD(Vectra::CurrentMarketTrend(Sim.ElapsedSeconds()),Film,UseTune.ClockOffsetSteps>0);
                const int32 Rebate=Advance ? JonRebate : 0;
                const int32 Room=165-Sim.TuningBonusSpent();
                const int32 ClauseAmt=MetC ? Award : 0;
                const int32 TotalBonus=ClauseAmt+Rebate;
                if (TotalBonus>0 && Room>0)
                {
                    const int32 ClausePaid=FMath::Min(TotalBonus,Room);
                    if (Sim.CreditTuningBonus(ClausePaid,Sim.Revision()))
                    {
                        BonusEarnedUSD=uint16(FMath::Min<int32>(165,BonusEarnedUSD+ClausePaid));
                        if (MetC && Rebate>0)
                            ShowToast(FString::Printf(TEXT("%s + JON VIP! +$%d credited!"),Film ? TEXT("WHISPER") : TEXT("ECO"),ClausePaid),3.6f);
                        else
                            ShowToast(MetC
                                ? FString::Printf(TEXT("%s CLAUSE MET! +$%d bonus paid!"),Film ? TEXT("WHISPER") : TEXT("ECO"),ClausePaid)
                                : FString::Printf(TEXT("JON LOYALTY REBATE! +$%d credited!"),ClausePaid),3.6f);
                    }
                }
                PairChoice=INDEX_NONE;
                Cue(Payout);
            }
        }
        else Text(TEXT("You can leave. Return to Orders to confirm pickup."),879,706,22,PairSoft,0,false,571);
    }
    else if (Funded)
    {
        Text(PairCapacity==1 ? FString(TEXT("This is the last pair before the order limit.")) :
            Film ? FString(TEXT("One screening only. Cedar can wait.")) :
            DriftWaiting ? FString(TEXT("One Drift offer will be waiting after pickup.")) :
            Jobs.Available(Vectra::PairDrift) ? FString(TEXT("Signing closes the current Drift screening.")) : CedarRunText,
            879,597,22,White,0,true,571);
        Text(TEXT("Confirm pickup here after 60 s to receive ")+Money(Terms.Credit)+TEXT("."),879,640,21,PairSoft,0,false,571);
        Round(879,690,571,55,4,ActionHot ? Bright : Signal);
        Text(TEXT("Enter    Sign for one pair    /    ")+Money(Terms.Upfront)+TEXT(" now"),1165,705,23,Ink,.5f,true,530);
        if (!RoutePressed && ((Click && ActionHot) || Pressed(EKeys::Enter)) && Sim.StartPair(DetailRoute,Revision))
        {
            PairChoice=INDEX_NONE;
            Cue(BookedCue);
        }
    }
    else
    {
        Text(TEXT("Nothing charged. Your cash stays at ")+Money(PairCash)+TEXT("."),879,559,22,White,0,true,571);
        Text(Film && DriftWaiting && Sim.CanSign44(Vectra::PairCedar) ?
            TEXT("Try Cedar first. Drift will wait for pickup.") :
            TEXT("Review Jon's advance to start a Cedar pair for $0."),879,619,22,PairSoft,0,false,571);
        Round(879,690,571,55,4,Raised);
        Text(TEXT("Need ")+Money(FMath::Abs(PairLow))+TEXT(" more to sign"),1165,705,23,Amber,.5f,true,530);
    }
    return;
}
