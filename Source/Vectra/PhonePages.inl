// SPhoneScreen::OnPaint, with the existing Slate drawing primitives.
const auto Section=[&](const FString& Name,float Y,FLinearColor Tint){
    Text(Name,23,Y,15,Tint,true,false,314);
};
const auto PairButtons=[&](const TCHAR* Prev,const TCHAR* Next,bool Before,bool After){
    Box(18,550,158,48,Before ? CardBg : Panel,1);
    Box(184,550,158,48,After ? CardBg : Panel,1);
    Text(Prev,97,562,14,Before ? Lime : Muted,true,true,145);
    Text(Next,263,562,14,After ? Lime : Muted,true,true,145);
};
const auto Reminder=[&](float Y,const FString& Caption,const FString& Detail){
    Box(18,Y,324,78,CardBg,1);
    Text(Caption,32,Y+5,14,Lime,true,false,294);
    BodyLines(Detail,32,Y+27,292,2,White,15);
};
if (Current.App==1)
{
    if(Current.Calls && Current.JulesClip)
    {
        Vectra::JulesPortrait::Paint(Geometry,Out,Layer+2,Current.JulesClip,Current.JulesFrame,
            Current.OnCall,Current.JulesReduced,Current.JulesPose,Current.Reply54.Get());
        Text(TEXT("JULES    /    NIGHT DRIVE"),20,282,13,Lime,true,false,233);
        Text(FString::Printf(TEXT("%d / %d"),Current.CallNumber,Current.CallCount),302,282,13,Body,true,true,71);
        BodyLines(Current.Transcript,21,306,318,4,White,15);
        for(int32 Q=0;Q<2;++Q)
        {
            const float Y=410.f+45.f*Q;
            const bool Selected=Current.JulesAnswer==Q;
            Box(18,Y,324,41,Selected ? CardSel : CardBg,1);
            Text(Q ? TEXT("Down") : TEXT("Up"),53,Y+8,13,Selected ? Lime : Body,true,true,57);
            Text(Current.JulesQuestions[Q],90,Y+8,14,Selected ? Lime : White,true,false,243);
        }
        Box(18,501,324,44,Current.OnCall ? Tomato : Lime,1);
        Text(Current.Reply54 ? TEXT("Play archive    /    Enter") : Current.OnCall ? TEXT("Stop playback    /    Enter") : TEXT("Play message    /    Enter"),
            180,510,15,Ink,true,true,298);
        PairButtons(TEXT("<   Previous"),TEXT("Next   >"),Current.CallCount>1,Current.CallCount>1);
    }
    else if(Current.Calls)
    {
        Section(FString::Printf(TEXT("%s    /    %d OF %d"),Current.OnCall ? TEXT("ON CALL") :
            Current.Incoming ? TEXT("NEW VOICEMAIL") : TEXT("VOICE ARCHIVE"),Current.CallNumber,Current.CallCount),124,Lime);
        Text(Current.Caller,22,155,20,White,true,false,312);
        Box(18,198,324,181,CardBg,1);
        Box(18,198,4,181,Current.OnCall ? Lime : Blue,2);
        BodyLines(Current.Transcript,32,209,292,6,White,16);
        if(Current.Related54)
        {
            Box(18,389,324,67,CardSel,1);
            Text(Current.Related54<=100 && Current.Related54!=96 && Current.Related54!=98 ?
                TEXT("What did you need?") : TEXT("How did it turn out?"),33,399,16,White,true,false,285);
            Text(TEXT("Down    /    Play related message"),33,427,13,Lime,false,false,285);
        }
        else BodyLines(Current.CallHint,24,390,312,3,Body,15);
        Box(18,475,324,62,Current.OnCall ? Tomato : Lime,1);
        Text(Current.OnCall ? TEXT("End call    /    Enter") : Current.Incoming ?
            TEXT("Answer    /    Enter") : TEXT("Play    /    Enter"),180,490,17,Ink,true,true,294);
        PairButtons(TEXT("<   Previous"),TEXT("Next   >"),Current.CallCount>1,Current.CallCount>1);
    }
    else if (Current.EliActive)
    {
        Section(TEXT("ELI   /   FRIDAY GAME NIGHT"),128,Lime);
        Box(18,160,312,118,CardBg,1);
        BodyLines(Current.EliMessage+TEXT(" My 2 GB card struggles. No spare cable."),32,166,284,4,White,16);
        Text(Current.Subject,22,288,17,White,true,false,318);
        Text(TEXT("VX 10   /   75 W slot   /   Relay"),22,319,15,Body,false,false,318);
        const TCHAR* Replies[]={TEXT("I'll build it. Count me in."),TEXT("Can I test the fit first?")};
        if (!Current.Reply)
        {
            Section(TEXT("OPTIONAL REPLY"),355,Muted);
            for(int32 I=0;I<2;++I)
            {
                const float Y=382.f+54.f*I;
                const bool Picked=I==Current.ReplyPick;
                Box(18,Y,324,50,Picked ? Lime : CardBg,1);
                Text(Replies[I],180,Y+12,15,Picked ? Ink : White,true,true,301);
            }
            Text(TEXT("Arrows choose   /   Enter sends"),180,499,15,Body,true,true,314);
        }
        else
        {
            Box(48,366,294,50,CardSel,1);
            Text(Replies[Current.Reply==1 ? 0 : 1],194,378,15,Lime,true,true,275);
            Box(18,428,302,85,CardBg,1);
            BodyLines(Current.Reply==1 ? TEXT("I'll save you a spot on the team. The details are in your email.") :
                TEXT("Sure. There's room for two slots. Please check the power draw too."),31,435,277,3,White,14);
        }
        Text(TEXT("NEXT STEP"),24,538,15,Lime,true,false,310);
        BodyLines(Current.NextStep,24,565,312,2,Body,15);
    }
    else
    {
        Section(TEXT("PC MAIL"),128,Lime);
        Box(18,156,324,101,CardBg,1);
        Text(Current.Sender,32,166,19,White,true,false,288);
        BodyLines(Current.Subject,32,198,288,2,Body,16);
        Reminder(271,TEXT("NOW"),Current.NextStep);
        if (Current.EliDone)
        {
            Section(TEXT("ELI   /   AFTER GAME NIGHT"),365,Lime);
            if(Current.Reply)
            {
                Box(48,402,294,47,CardSel,1);
                Text(Current.Reply==1 ? TEXT("I'll build it. Count me in.") : TEXT("Can I test the fit first?"),
                    195,412,15,Lime,true,true,275);
            }
            Box(18,462,324,131,CardBg,1);
            BodyLines(Current.EliMessage,32,472,296,5,White,15);
        }
    }
    if(Current.CallCount && Current.Feedback.IsEmpty())
    {
        Box(18,605,324,43,CardSel,1);
        Text(Current.Calls ? FString(TEXT("C    Back to messages")) :
            FString::Printf(TEXT("C    %s    /    %d"),Current.Incoming ? TEXT("New voice message") :
                TEXT("Calls"),Current.CallCount),180,614,15,Lime,true,true,304);
    }
    else if(Current.Guided && Current.Feedback.IsEmpty()) Text(TEXT("9   Apartment 3B lease"),180,615,15,Body,true,true,314);
}
else if (Current.App==2)
{
    const auto Shipment=[&](int32 Index,const FString& Name,const FString& Detail)
    {
        const float Y=128.f+Index*76.f;
        const bool Here=Detail.Contains(TEXT("door"));
        Box(18,Y,324,69,Here ? CardSel : CardBg,1);
        Box(18,Y,4,69,Here ? Lime : Rule,2);
        Text(Name,35,Y+7,13,Muted,true,false,290);
        Text(Detail,35,Y+29,17,Here ? Lime : White,true,false,290);
    };
    Shipment(0,TEXT("WORKSHOP"),Current.GearOrder);
    Shipment(1,TEXT("GPU PARTS"),Current.GpuOrder);
    Shipment(2,TEXT("GROCERIES"),Current.GroceryOrder);
    FString Slice=TEXT("No delivery scheduled");
    if (Current.PizzaState==1) Slice=FString::Printf(TEXT("Arriving in %d s"),Current.PizzaEta);
    else if (Current.PizzaState==2) Slice=TEXT("At front door");
    else if (Current.PizzaState==3) Slice=TEXT("In hand");
    else if (Current.PizzaState==4) Slice=FString::Printf(TEXT("%d slices left"),Current.PizzaSlices);
    else if (Current.PizzaState==5) Slice=TEXT("Empty box");
    Shipment(3,TEXT("CHERRY HILL SLICE"),Slice);
    Shipment(4,TEXT("SECONDSPIN"),Current.LampOrder);
    Shipment(5,TEXT("OUTGOING   /   ")+Current.Sender.ToUpper(),Current.Outbound);
    if(Current.Feedback.IsEmpty()) Text(Current.HasDelivery ? TEXT("Collect at the front door") : TEXT("Live tracking"),180,613,14,Body,true,true,310);
}
else if (Current.App==7)
{
    Section(Current.CalendarOffset ? TEXT("UPCOMING") : TEXT("TODAY"),124,Lime);
    Text(Current.SelectedDate,21,147,25,White,true,false,300);
    Text(Current.Forecast,22,191,15,Body,false,false,316);
    for (int32 I=0;I<7;++I)
    {
        const float X=19+I*46;
        const bool Picked=I==Current.CalendarOffset;
        Box(X,233,42,43,Picked ? Lime : CardBg,1);
        Text(FString::FromInt(Current.Day+I),X+21,242,14,Picked ? Ink : White,true,true,40);
    }
    Reminder(292,TEXT("APARTMENT 3B"),Current.Housing);
    Reminder(376,Current.News.IsEmpty() ? TEXT("BALCONY") : TEXT("LOCAL TV"),Current.News.IsEmpty() ? Current.Sky : Current.News);
    Reminder(460,TEXT("CURRENT REMINDER"),Current.HasDelivery ? FString(TEXT("Collect your delivery at the front door.")) : Current.NextStep);
    PairButtons(TEXT("< Earlier"),TEXT("Later >"),Current.CalendarOffset>0,Current.CalendarOffset<6);
    if(Current.Feedback.IsEmpty()) Text(TEXT("Arrows browse   /   Enter today"),180,616,13,Body,true,true,318);
}
else if (Current.App==8)
{
    Text(FString::Printf(TEXT("$%d"),Current.Cash),22,123,24,White,true,false,169);
    Text(TEXT("BALANCE"),22,165,12,Muted,true);
    Text(TEXT("REPUTATION"),194,122,12,Muted,true,false,146);
    Text(Current.Approved ? FString::Printf(TEXT("%d / 5 stars"),Current.Stars) : FString(TEXT("Unrated")),194,144,15,Gold,true,false,146);
    Text(FString::Printf(TEXT("%d approved"),Current.Approved),194,168,13,Body,false,false,146);
    Section(TEXT("TRANSACTIONS"),205,Lime);
    if (Current.Entries==0) BodyLines(TEXT("Payments and receipts will appear here."),23,255,302,2,Body);
    for(int32 I=0;I<PhoneLayout::VisibleEntries && Current.Offset+I<Current.Entries;++I)
    {
        const float Y=236+I*61;
        Box(19,Y,322,1,Rule,1);
        Text(Current.LedgerLine[I],22,Y+5,14,White,true,false,194);
        const int32 Amount=Current.Delta[I];
        Text(FString::Printf(TEXT("%s$%d"),Amount<0 ? TEXT("-") : Amount>0 ? TEXT("+") : TEXT(""),Amount ? FMath::Abs(Amount) : Current.CashAtEntry[I]),
            282,Y+5,15,Amount>0 ? Lime : Amount<0 ? Amber : Body,true,true,115);
        Text(Current.LedgerDetail[I],22,Y+29,13,Body,false,false,305);
    }
    PairButtons(TEXT("< Newer"),TEXT("Older >"),Current.Offset>0,Current.Offset+PhoneLayout::VisibleEntries<Current.Entries);
    if(Current.Feedback.IsEmpty()) Text(TEXT("Scroll history   /   Enter latest"),180,616,13,Body,true,true,318);
}
else if (Current.App==9)
{
    Section(TEXT("REN LEE   /   LANDLORD"),122,Lime);
    Text(TEXT("Welcome, ")+Current.FirstName+TEXT("!"),22,150,18,White,true,false,316);
    BodyLines(Current.HasKeys ? TEXT("Glad you have the keys. Your first week here is on us.") :
        TEXT("Your keys are on the plant box. The first week is on us."),23,185,312,2,Body,14);
    Box(19,241,322,1,Rule,1);
    Text(TEXT("CHERRY HILL FLATS   /   LEASE"),22,251,13,Amber,true,false,316);
    BodyLines(TEXT("From day 8, $20 rent and $5 utilities weekly. Balances carry over. No autopay or late fees."),22,270,316,3,Body,13);
    for(int32 I=0;I<2;++I)
    {
        const bool Picked=Current.BillPick==I;
        const int32 Due=I ? Current.Utilities : Current.Rent;
        const float Y=334+I*62;
        Box(18,Y,324,56,Picked ? CardSel : CardBg,1);
        Box(18,Y,4,56,Picked ? Lime : Rule,2);
        Text(I ? TEXT("U   Utilities") : TEXT("R   Rent"),33,Y+14,16,Picked ? Lime : White,true,false,184);
        Text(Due ? FString::Printf(TEXT("$%d due"),Due) : FString(TEXT("Covered")),277,Y+15,14,Due ? Amber : Body,true,true,120);
    }
    Text(FString::Printf(TEXT("Day %d    /    Next bill day %d"),Current.Day,Current.NextBillDay),180,465,13,Body,true,true,322);
    Text(FString::Printf(TEXT("$%d available after reserves"),Current.ShopBudget),180,493,13,Body,false,true,322);
    const int32 Due=Current.BillPick<0 ? 0 : Current.BillPick==0 ? Current.Rent : Current.Utilities;
    const bool CanPay=Due>0 && Due<=Current.ShopBudget;
    Box(18,528,324,62,CanPay ? Lime : CardBg,1);
    const FString PayText=Current.BillPick<0 ? FString(TEXT("Select rent or utilities")) :
        !Due ? FString(TEXT("Nothing due")) : !CanPay ? FString(TEXT("Insufficient funds")) :
        FString::Printf(TEXT("Enter   Pay %s $%d"),Current.BillPick==0 ? TEXT("rent") : TEXT("utilities"),Due);
    Text(PayText,180,546,15,CanPay ? Ink : Body,true,true,305);
}
