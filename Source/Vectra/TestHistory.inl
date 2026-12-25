// The benchmark is deterministic per layout. Re-sample its captured profile
// for cursor inspection only after that card has a completed test on file.
const auto Recorded=[&](int I){return I<Sim.Tier() || Sim.WasTested(I);};
const bool Current=Sim.Dispatch()==Vectra::EDispatch::Bench &&
    Sim.Kit()==Vectra::EKit::AtBench && (Sim.IsRunning() || Sim.HasResult());
const auto Hair=Swatch(0x2F393E);
const auto Cyan=Swatch(0x69CCDF);
const auto Gold=Swatch(0xFFBB64);
Box(80,45,1440,810,Graphite);
Box(80,45,1440,85,SurfaceUI);
Box(80,740,1440,115,SurfaceUI);
for (int I=0; I<3; ++I)
    DrawLine(Left+(118+I*10)*Scale,Top+97*Scale,Left+(131+I*10)*Scale,Top+74*Scale,
             I==1 ? White : Signal,5*Scale);
Text(TEXT("Relay"),178,69,31,White,0,true);
Box(277,70,1,33,Hair);
Text(TEXT("Test history"),307,75,24,White,0,true);
const int32 HistoryDesign=FMath::Clamp(LogLayout,0,Sim.Tier());
const FString LogIssuer(UTF8_TO_TCHAR(Sim.EditionSeller(HistoryDesign)));
Text((LogIssuer.IsEmpty() ? FString() : LogIssuer+TEXT("   /   "))+UTF8_TO_TCHAR(Sim.Brand().Models[HistoryDesign])+
    TEXT("   /   CITY FLY-THROUGH"),1474,75,19,MutedUI,1,true,825);
Box(80,130,382,610,SurfaceUI);
const VectraUI::FStudioUI HistoryUI(Canvas,Left,Top,Scale);
HistoryUI.Type(TEXT("LAST TEST BY LAYOUT"),119,158,18,StudioMuted);
HistoryUI.Type(Order.HasReference() ? TEXT("Pinned   ")+GB(Order.Reference().MemoryGB) :
    FString(TEXT("No reference pinned")),119,192,19,Order.HasReference() ? StudioLime : StudioMuted);
const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three};
for (int I=0;I<3;++I)
{
    const float Y=222.f+I*128;
    const bool Saved=Recorded(I), Selected=LogLayout==I && Saved;
    const bool Hot=Saved && Over(107,Y,334,112);
    const auto& Card=Sim.BoardAt(I);
    if (Selected || Hot) Round(107,Y,334,112,5,Hot ? Hair : Graphite);
    if (Selected) Box(107,Y+14,3,84,Signal);
    Text(Digits(I+1)+TEXT("   ")+GB(Card.MemoryGB),129,Y+20,25,Saved?White:MutedUI,0,true);
    if (Saved) Readout(Digits(Card.Score)+TEXT(" pts"),417,Y+22,20,White,1);
    const bool Approved=I<Sim.Tier() || (I==Sim.Tier() && Sim.AtDestination());
    Text(Approved ? TEXT("Buyer approved") : Saved ? TEXT("Meets spec") :
         I>Sim.Tier() ? TEXT("Locked") : TEXT("No runs yet"),129,Y+53,19,Approved?Signal:MutedUI);
    Text(Saved ? TEXT("Parts ")+Money(Card.CostUSD)+TEXT("   /   Est. net ")+Money(FTerms::Profit(Card)) :
        Card.PowerWatts<=75 ? FString(TEXT("Slot power only")) :
        Digits(Card.PowerWatts)+TEXT(" W needs a power lead"),129,Y+80,17,MutedUI,0,false,291);
    if ((Hot && Click) || (Saved && Pressed(Keys[I]))) {LogLayout=I; Cue(Vectra::UiCompare);}
}
Readout(TEXT("CURRENT BRIEF"),119,640,17,MutedUI);
Text(GB(Sim.BoardAt(Sim.Tier()).MemoryGB)+TEXT("    /    ")+Digits(Sim.RequiredScore())+TEXT(" pts minimum"),119,679,22,White,0,true);
const auto NextBenchHint=[&](const FString& ReadyText) -> FString
{
    return Sim.IsRunning() ? FString(TEXT("Return to the live run to watch the city test.")) :
        !Sim.Equipment().Complete() ? FString(TEXT("Finish buying equipment in Workshop on the home PC.")) :
        Sim.Kit()==Vectra::EKit::Empty ? FString(TEXT("Order the "))+GB(Sim.BoardAt(Sim.Tier()).MemoryGB)+TEXT(" parts in Circuit Supply on the home PC.") :
        Sim.Kit()==Vectra::EKit::Ordered ? FString(TEXT("Your parts are on the way to the front door.")) :
        Sim.Kit()==Vectra::EKit::Delivered ? FString(TEXT("Unpack the parts at the front door.")) :
        Sim.Kit()==Vectra::EKit::Stored ? FString(TEXT("Take the organizer from the shelf to the workbench.")) :
        Sim.Kit()==Vectra::EKit::Carried ? FString(TEXT("Set the organizer down at the workbench.")) :
        !Sim.Assembled() ? FString(TEXT("Fit the parts and secure the cooler at the workbench.")) :
        !IsSecured() ? FString(TEXT("Tighten all four screws before connecting the test rig.")) :
        bRiserSeated ? FString(TEXT("The riser is seated. Connect the extra power lead at the bench.")) :
        !bRigConnected ? FString(TEXT("Connect the PCIe riser to the card at the bench.")) :
        ReadyText;
};
if (!Recorded(LogLayout))
{
    const bool NeedsLead=Lab.Board().PowerWatts>75;
    Text(Sim.IsRunning() ? TEXT("Test in progress") : TEXT("No completed runs yet"),974,322,32,White,.5f,true);
    Text(NextBenchHint(TEXT("The rig is connected. Start the benchmark at the bench.")),974,389,22,White,.5f,false,884);
    Text(Digits(Lab.Board().PowerWatts)+(NeedsLead ? TEXT(" W exceeds the 75 W slot limit. The lead supplies extra power.") :
        TEXT(" W fits the 75 W slot limit. The riser supplies all the power.")),974,432,21,MutedUI,.5f,false,884);
}
else
{
    const auto& Card=Sim.BoardAt(LogLayout);
    constexpr float X=530, W=915, Y=297, H=249;
    // A parked pointer must not immediately undo F or an arrow step. The
    // bench resets these same coordinates on the next drag start.
    if (Over(X,Y,W,H) && (Click || MX!=PreviousX || MY!=PreviousY))
        LogPosition=FMath::Clamp((MX-X)/W,0.f,1.f);
    if (Mouse) { PreviousX=MX; PreviousY=MY; }
    if (Pressed(EKeys::Right)) LogPosition=FMath::Min(1.f,LogPosition+1.f/120.f);
    if (Pressed(EKeys::Left)) LogPosition=FMath::Max(0.f,LogPosition-1.f/120.f);
    const bool FindLow=Over(530,769,344,57);
    Round(530,769,344,57,5,FindLow ? Hair : Graphite);
    Text(TEXT("F    Lowest FPS in flight"),702,785,22,FindLow ? HoverLime : White,.5f,true);
    if ((FindLow && Click) || Pressed(EKeys::F))
    {
        LogPosition=Vectra::SlowestFlyby(Card);
        Cue(Vectra::UiNavigate);
    }
    const auto Reading=Vectra::ReadBenchmark(Card,LogPosition);
    Text(TEXT("Simulated card FPS"),X,175,26,White,0,true,275);
    Readout(FString::Printf(TEXT("%.1f FPS"),Reading.FPS),X,220,31,HoverLime);
    Text(TEXT("Memory in use"),845,175,26,White,0,true);
    Readout(FString::Printf(TEXT("%.1f / %d GB"),Reading.VRAMGB,Card.MemoryGB),845,220,29,Cyan);
    Text(TEXT("Cursor time"),1446,175,26,White,1,true);
    Readout(FString::Printf(TEXT("%.2f s"),LogPosition*Sim.BenchmarkSeconds),1446,219,30,White,1);
    Box(X,Y,W,H,SurfaceUI);
    for (int I=0;I<=4;++I) Box(X,Y+H*I*.25f,W,1,Hair);
    for (int I=0;I<=6;++I)
    {
        Box(X+W*I/6.f,Y,1,H,Hair);
        Readout(Digits(I*2)+TEXT("s"),X+W*I/6.f,Y+H+15,17,MutedUI,.5f);
    }
    // Locate the second texture event's low on the same 20 Hz samples as
    // the plot. The texture budget can stay full after the stall is over.
    const float TextureBudget=.96f*Card.MemoryGB;
    float TurnLowAt=0.f;
    auto TurnLow=Reading;
    const auto Trace=[&](float Vectra::FBenchReading::*Field,float Ceiling,FLinearColor Color)
    {
        float Prev=Y+H;
        for (int I=0;I<=240;++I)
        {
            const float T=I/240.f;
            const auto Sample=Vectra::ReadBenchmark(Card,T);
            const float Seconds=T*Sim.BenchmarkSeconds;
            if (Field==&Vectra::FBenchReading::FPS && Seconds>=7.13f && Seconds<=8.42f &&
                (TurnLowAt==0.f || Sample.FPS<TurnLow.FPS))
            {
                TurnLowAt=T;
                TurnLow=Sample;
            }
            const float Next=Y+H-H*FMath::Clamp(Sample.*Field/Ceiling,0.f,1.f);
            if (I) DrawLine(Left+(X+W*(I-1)/240.f)*Scale,Top+Prev*Scale,
                Left+(X+W*T)*Scale,Top+Next*Scale,Color,2.2f*Scale);
            Prev=Next;
        }
        const float Pos=Y+H-H*FMath::Clamp(Reading.*Field/Ceiling,0.f,1.f);
        Round(X+W*LogPosition-5,Pos-5,10,10,5,Color);
    };
    Box(X+W*LogPosition,Y,1.5f,H,MutedUI);
    Trace(&Vectra::FBenchReading::FPS,175.f,HoverLime);
    Trace(&Vectra::FBenchReading::VRAMGB,float(Card.MemoryGB),Cyan);
    const bool Stalled=TurnLow.VRAMGB>=TextureBudget;
    const float LowX=X+W*TurnLowAt;
    const float LowY=Y+H-H*FMath::Clamp(TurnLow.FPS/175.f,0.f,1.f);
    const auto MarkColor=Stalled ? Gold : MutedUI;
    HistoryUI.Type(FString::Printf(TEXT("TURN 2   /   %s   %.2f s   %.1f FPS"),
        Stalled ? TEXT("TEXTURE STALL") : TEXT("LOW"),TurnLowAt*Sim.BenchmarkSeconds,TurnLow.FPS),
        LowX,272,17,MarkColor,600,.5f,530);
    for (float DashY=286;DashY<LowY-7;DashY+=10) Box(LowX-1,DashY,2,5,MarkColor);
    Box(LowX-6,LowY-7,12,2,MarkColor);
    HistoryUI.Type(FString::Printf(TEXT("AT CURSOR    %.0f W    %.1f \u00B0C    %.0f MHz    %.0f RPM    %.0f%% load"),
            Reading.Watts,Reading.Celsius,Reading.ClockMHz,Reading.FanRPM,Reading.Usage),X,607,21,StudioWhite,500,0,W);
    // Compare the same instant of two completed runs. Never preview a
    // locked layout's score, and leave the player's comparison pin intact.
    const Vectra::FBoardSpec* Baseline=nullptr;
    const bool AgainstPin=Order.HasReference() && Order.Reference().MemoryGB!=Card.MemoryGB;
    if (AgainstPin) Baseline=&Order.Reference();
    else if (LogLayout>0 && Recorded(LogLayout-1)) Baseline=&Sim.BoardAt(LogLayout-1);
    else if (LogLayout<Sim.Tier() && Recorded(LogLayout+1)) Baseline=&Sim.BoardAt(LogLayout+1);
    if (Baseline)
    {
        const auto Prior=Vectra::ReadBenchmark(*Baseline,LogPosition);
        const auto DisplayDelta=[](float A,float B,float Precision=1.f)
        {
            return (FMath::RoundToInt(A*Precision)-FMath::RoundToInt(B*Precision))/Precision;
        };
        HistoryUI.Type(FString::Printf(TEXT("vs %s %d GB  %+.1f FPS  %+.1f GB  %+.0f W  %+.1f \u00B0C  %+.0f MHz  %+.0f RPM  %+.0f load pts"),
            AgainstPin ? TEXT("pin") : TEXT("saved"),Baseline->MemoryGB,
            DisplayDelta(Reading.FPS,Prior.FPS,10.f),DisplayDelta(Reading.VRAMGB,Prior.VRAMGB,10.f),
            DisplayDelta(Reading.Watts,Prior.Watts),DisplayDelta(Reading.Celsius,Prior.Celsius,10.f),
            DisplayDelta(Reading.ClockMHz,Prior.ClockMHz),DisplayDelta(Reading.FanRPM,Prior.FanRPM),
            DisplayDelta(Reading.Usage,Prior.Usage)),X,640,19,Cyan,500,0,W);
        // Compare each layout at its own catalog terms. A saved test is
        // not a receipt and only the current brief can ship.
        const auto ChangeUSD=[](int32 Amount)
        {
            return FString(Amount<0 ? TEXT("-") : Amount>0 ? TEXT("+") : TEXT(""))+Money(FMath::Abs(Amount));
        };
        HistoryUI.Type(GB(Card.MemoryGB)+TEXT(" vs ")+GB(Baseline->MemoryGB)+TEXT("    ")+
            Signed(Card.Score-Baseline->Score)+TEXT(" pts    Parts ")+ChangeUSD(Card.CostUSD-Baseline->CostUSD)+
            TEXT("    Est. net ")+ChangeUSD(FTerms::Profit(Card)-FTerms::Profit(*Baseline)),
            X,673,20,StudioWhite,500,0,W);
    }
    else if (Sim.Tier()==0)
    {
        Text(Sim.Starter() ?
            (Sim.CanBeginNextOrder() ? TEXT("Accept Nora's 8 GB offer in Mail to unlock Quick fit and compare turn 2.") :
                TEXT("After Eli approves, take Nora's 8 GB job in Mail to unlock Quick fit and compare turn 2.")) :
            TEXT("After buyer approval, take the 24 GB order in Mail and compare turn 2."),X,643,20,Cyan,0,false,W);
    }
    else
    {
        Text(NextBenchHint(TEXT("Run the benchmark on your ")+GB(Sim.BoardAt(Sim.Tier()).MemoryGB)+
            TEXT(" card to compare turn 2. Retesting is free.")),X,643,20,Cyan,0,false,W);
    }
    if(Baseline)
    {
        // Compare at the same instant even while inspecting another frame.
        const auto ReferenceLow=Vectra::ReadBenchmark(*Baseline,TurnLowAt);
        const float Gain=TurnLow.FPS-ReferenceLow.FPS;
        const float Draw=TurnLow.Watts-ReferenceLow.Watts;
        const float Heat=TurnLow.Celsius-ReferenceLow.Celsius;
        const FString Verdict=Stalled ? TEXT("Texture pressure. Compare a larger card at this turn.") :
            Gain>.05f && Heat>.05f ? TEXT("Faster but hotter. Check the fan RPM at peak load.") :
            Gain>.05f && Draw>.5f ? TEXT("Faster. Check the extra watts against the power budget.") :
            FMath::Abs(Gain)<=.05f ? TEXT("Same speed. Check net profit and peak power.") :
            Gain>0.f ? TEXT("Faster at equal or lower power. Check your net gain.") :
            Draw<0.f ? TEXT("Lower draw. Check the FPS tradeoff at this turn.") :
            TEXT("No speed gain. Compare parts cost before choosing.");
        Text(FString::Printf(TEXT("Same turn   %+.1f FPS   %+.0f W    /    %s"),Gain,Draw,*Verdict),
            X,726,18,StudioWhite,0,false,W);
    }
    const float At=LogPosition*Sim.BenchmarkSeconds;
    if (At>=3.87f && At<4.56f)
    {
        const float Before=Vectra::ReadBenchmark(Card,3.6f/Sim.BenchmarkSeconds).FPS;
        Text(FString::Printf(TEXT("Turn 1    %.1f to %.1f FPS    /    Loading new textures slows the card."),
            Before,Reading.FPS),X,696,20,MutedUI,0,false,W);
    }
    else
    {
        const float Before=Vectra::ReadBenchmark(Card,6.9f/Sim.BenchmarkSeconds).FPS;
        Text(FString::Printf(TEXT("Turn 2    %.1f to %.1f FPS    /    %s the %.1f GB texture budget."),
            Before,TurnLow.FPS,Stalled ? TEXT("Demand exceeded") : TEXT("The new textures fit within"),
            TextureBudget),X,696,20,MarkColor,0,false,W);
    }
    Text(Recorded(2) ? TEXT("1 - 3   Switch cards      Left / Right   Inspect") :
        Recorded(1) ? TEXT("1 / 2   Switch cards      Left / Right   Inspect") :
        TEXT("Left / Right    Inspect run"),914,786,19,MutedUI,0,false,365);
}
if (Current)
{
    const bool Hot=Over(119,769,280,57);
    Round(119,769,280,57,5,Hot?HoverLime:Signal);
    Text(Sim.IsRunning()?TEXT("Enter   Watch live run"):TEXT("Enter   Current result"),259,785,22,Ink,.5f,true,256);
    if ((Hot && Click) || Pressed(EKeys::Enter)) { bTestLog=false; Cue(Vectra::UiBack); }
}
Text(TEXT("Esc    Stand up"),1468,787,21,White,1,true);
