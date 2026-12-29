// Relay archive. The graph only uses FRun37 inputs, never a live assembly
// or the stock catalog. One solid trace and one dashed trace share a clock.
using FHistoryRun = Vectra::FRun37;
const VectraUI::FStudioUI HistoryUI(Canvas,Left,Top,Scale);
const auto Contrast=Swatch(0x98CCDF);
const auto Attention=Swatch(0xFFC37A);
const auto HistoryRule=Swatch(0x344346);
const auto HistoryGrid=Swatch(0x283638);
const bool CanReturn=Sim.Dispatch()==Vectra::EDispatch::Bench && Sim.Kit()==Vectra::EKit::AtBench &&
    (Sim.IsRunning() || Sim.HasResult() || BenchFailState!=Vectra::EBenchFailReason::None || ReadyRig37());
const bool Personal=Sim.JobCount()>Vectra::BoardCount;
const int32 RunSlots=4+FMath::Min(5,Sim.JobCount());
const FHistoryRun* Attempts[9]={&Runs37.Latest,&Runs37.Previous,&Runs37.Pin};
for(int32 I=3; I<RunSlots-1; ++I) Attempts[I]=&Runs37.Shipped[I-3];
Attempts[RunSlots-1]=&Runs37.Best40;
const auto Client=[&](const FHistoryRun& R)->FString
{
    if(R.Product.Buyer) return FString(UTF8_TO_TCHAR(Vectra::FEdition::Contact(R.Product.Buyer)));
    if(Personal && R.Job<2) return R.Job ? TEXT("Nora") : TEXT("Eli");
    return TEXT("Northline");
};
const auto RunName=[&](const FHistoryRun& R){
    return Client(R)+TEXT("   ")+GB(R.Spec.MemoryGB)+TEXT("   #")+Digits(R.Id);
};
const auto ShippedRun=[&](const FHistoryRun& R){
    return R.Id && R.Job>=0 && R.Job<5 && Runs37.Shipped[R.Job].Id==R.Id;
};
const auto RunVerdict=[](const FHistoryRun& R)->FString{
    return R.FaultTick>=0 ? FString::Printf(TEXT("STOP %.2f s"),float(R.FaultTick)/Vectra::BenchRunHz) :
        R.Passed ? FString(TEXT("PASS")) : FString(TEXT("FAIL"));
};
// Both entry routes initialise LogLayout to a catalog tier (0..2). Keep
// that value intact for automatic comparison. Manual choices are local to
// this page, and must never be used as a card or save-file index.
constexpr int32 ChosenRow=100;
const FKey HistoryKeys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
    EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
const FKey NumericKeys[]={EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,
    EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
// One row formula for the label, highlight and click target. Keep the
// ninth row clear of the bottom navigation at all viewport sizes.
const auto RowTop46=[](int32 I){ return 190.f+63.f*I; };
int32 PrimaryIndex=INDEX_NONE;
for(int32 I=0;I<RunSlots;++I)
{
    if(!Attempts[I]->Id) continue;
    if(PrimaryIndex==INDEX_NONE) PrimaryIndex=I;
    if((Click && Over(103,RowTop46(I),337,58)) || Pressed(HistoryKeys[I]) || Pressed(NumericKeys[I]))
    {
        LogLayout=ChosenRow+I;
        Cue(Vectra::UiCompare);
    }
}
const FHistoryRun* Primary=PrimaryIndex==INDEX_NONE ? nullptr : Attempts[PrimaryIndex];
int32 CompareIndex=INDEX_NONE;
if(Primary)
{
    const auto Candidate=[&](int32 I) {
        return I>=0 && I<RunSlots && Attempts[I]->Id && Attempts[I]->Id!=Primary->Id;
    };
    if(LogLayout>=ChosenRow)
    {
        if(Candidate(LogLayout-ChosenRow)) CompareIndex=LogLayout-ChosenRow;
    }
    else
    {
        // Compare consecutive tunes first. At a customer handoff use
        // the actual shipped card, even if a different attempt was pinned.
        if(Runs37.BestCertified50() && Candidate(RunSlots-1) && Runs37.Best40.Job==Primary->Job) CompareIndex=RunSlots-1;
        else if(Candidate(1) && Runs37.Previous.Job==Primary->Job) CompareIndex=1;
        else if(Candidate(2) && Runs37.Pin.Job==Primary->Job) CompareIndex=2;
        else if(Primary->Job>0 && Candidate(Primary->Job+2)) CompareIndex=Primary->Job+2;
        else if(Candidate(2)) CompareIndex=2;
        else if(Candidate(1)) CompareIndex=1;
    }
}
const FHistoryRun* ReferenceRun=CompareIndex==INDEX_NONE ? nullptr : Attempts[CompareIndex];
HistoryUI.Rect(80,45,1440,810,Graphite);
HistoryUI.Rect(80,45,1440,84,SurfaceUI);
HistoryUI.Rect(80,130,382,610,SurfaceUI);
HistoryUI.Rect(80,741,1440,114,SurfaceUI);
for(int I=0;I<3;++I) HistoryUI.Line(116+I*10,99,129+I*10,73,I==1?White:Signal,5);
HistoryUI.Type(TEXT("Relay"),172,87,31,White,700);
HistoryUI.Rect(289,69,1,36,HistoryRule);
HistoryUI.Type(TEXT("Test history"),316,87,25,White);
HistoryUI.Type(Sim.IsRunning() ? TEXT("LIVE TEST IN PROGRESS   /   SAVED RUNS ONLY") :
    TEXT("CITY CIRCUIT    /    LEFT + RIGHT   Inspect one sample"),1480,87,18,StudioMuted,600,1,825);
HistoryUI.Type(TEXT("COMPARE WITH LATEST"),117,158,19,StudioMuted);
for(int32 I=0;I<RunSlots;++I)
{
    const float Y=RowTop46(I);
    const auto& R=*Attempts[I];
    const bool Have=R.Id>0;
    const bool Selected=I==PrimaryIndex || I==CompareIndex;
    const bool Hot=Have && Over(103,Y,337,58);
    const auto Accent=I==PrimaryIndex ? Signal : Contrast;
    if(Selected || Hot) Round(103,Y,337,58,5,Hot ? HistoryRule : Graphite);
    if(Selected) HistoryUI.Rect(103,Y+7,4,49,Accent);
    const bool NoArchive=!Have && ((I==2 && Order.HasReference()) ||
        (I>=3 && ((I-3)<Sim.JobIndex() || (I-3==Sim.JobIndex() && Order.IsShipped()))) ||
        (I==0 && (Sim.HasResult() || Sim.WasTested(Sim.Tier()) || Sim.JobIndex()>0)));
    const FString Label=I==RunSlots-1 ? FString(Have && !Runs37.BestCertified50() ? TEXT("Legacy reference") : TEXT("Best certified net")) : I==0 ? FString(TEXT("Latest")) : I==1 ? FString(TEXT("Previous")) :
        I==2 ? FString(TEXT("Pinned")) : Have ? TEXT("Shipped   /   ")+Client(R) :
        FString::Printf(TEXT("Shipment %d"),I-2);
    HistoryUI.Type(Digits(I+1),120,Y+31,22,Selected ? Accent : StudioMuted);
    HistoryUI.Type(Label,150,Y+18,19,Have ? StudioWhite : StudioMuted,600,0,274);
    HistoryUI.Body(Have ? TEXT("#")+Digits(R.Id)+TEXT("    ")+GB(R.Spec.MemoryGB)+TEXT("    ")+RunVerdict(R) :
        I==RunSlots-1 ? FString(TEXT("No certified pass yet")) : NoArchive ? FString(TEXT("Older save, no trace")) : I>=3 ? FString(TEXT("Not shipped")) :
        I==2 ? FString(TEXT("No run pinned")) : FString(TEXT("No attempt saved")),
        150,Y+43,18,Have && !R.Passed ? Attention : Selected ? Accent : StudioMuted,0,275);
}
if(!Primary)
{
    const bool Archived=Order.HasReference() || Sim.JobIndex()>0 || Order.IsShipped() ||
        Sim.HasResult() || Sim.WasTested(Sim.Tier());
    HistoryUI.Type(Archived ? TEXT("No trace in this save") : Sim.IsRunning() ? TEXT("First test in progress") :
        TEXT("Ready for a first run"),986,326,33,StudioWhite,700,.5f,928);
    const FString Help=Sim.IsRunning() ? FString(TEXT("The test will appear here when it ends.")) :
        Sim.CanBeginNextOrder() ? FString(TEXT("Read your next offer in Mail on the home PC.")) :
        Sim.Dispatch()!=Vectra::EDispatch::Bench ? FString(TEXT("Check your shipment in Orders on the home PC.")) :
        !Sim.Equipment().BuildReady() ? FString(TEXT("Order equipment in Workshop on your home PC.")) :
        Sim.Kit()==Vectra::EKit::Empty ? TEXT("Order ")+GB(Sim.Capacity(Sim.JobIndex()))+TEXT(" parts in Circuit Supply on the home PC.") :
        Sim.Kit()==Vectra::EKit::Ordered ? FString(TEXT("Your parts are on the way to the front door.")) :
        Sim.Kit()==Vectra::EKit::Delivered ? FString(TEXT("Unpack the parts at the front door.")) :
        Sim.Kit()!=Vectra::EKit::AtBench ? FString(TEXT("Take the parts organizer to the workbench.")) :
        !Sim.Assembled() ? FString(TEXT("Fit the components at the workbench.")) :
        !IsSecured() ? FString(TEXT("Tighten all four cooler screws before connecting the rig.")) :
        !bRigConnected ? FString(bRiserSeated ? TEXT("Connect the auxiliary power lead at the bench.") :
            TEXT("Connect the PCIe riser at the bench.")) :
        FString(TEXT("Run Relay to record a trace. Retesting is free."));
    HistoryUI.Body(Help,986,390,24,StudioBody,.5f,935);
    HistoryUI.Type(TEXT("Current brief    ")+GB(Sim.Capacity(Sim.JobIndex()))+TEXT("    /    ")+
        Digits(Sim.RequiredScore())+TEXT(" pts minimum"),986,451,21,StudioMuted,500,.5f,905);
}
else
{
    constexpr float X=552.f,W=912.f,Y=232.f,H=204.f;
    constexpr int32 Ticks=Vectra::BenchRunTicks;
    constexpr int32 Hz=Vectra::BenchRunHz;
    constexpr int32 TurnStart=Vectra::HairpinFirstTick, TurnEnd=Vectra::HairpinLastTick;
    const auto LimitTick=[](const FHistoryRun& R){ return R.FaultTick>=0 ? R.FaultTick : Vectra::BenchRunTicks; };
    const int32 EndA=LimitTick(*Primary);
    auto& Replay39=RelayPanel39;
    const bool ChannelHot39=Over(424,769,101,57);
    if((ChannelHot39 && Click) || Pressed(EKeys::C))
    {
        Replay39.Channel=(Replay39.Channel+1)%6; Cue(Vectra::UiAdjust);
    }
    const TCHAR* Units39[]={TEXT("FPS"),TEXT("W"),TEXT("\u00B0C"),TEXT("RPM"),TEXT("\u00B0C"),TEXT("dBA")};
    const TCHAR* Fields39[]={TEXT("FPS"),TEXT("Watts"),TEXT("GPU"),TEXT("Fan"),TEXT("VRAM"),TEXT("Noise")};
    const auto Point39=[&](const Vectra::FTunedBenchResult& Value39){
        switch(Replay39.Channel) {
        case 1: return Value39.Reading.Watts;
        case 2: return Value39.Reading.Celsius;
        case 3: return Value39.Reading.FanRPM;
        case 4: return Value39.Metrics.VramTempC;
        case 5: return Value39.Metrics.NoiseDBA;
        default: return Value39.Reading.FPS;
        }
    };
    const TCHAR* Unit39=Units39[Replay39.Channel];
    const auto PlotX=[&](int32 T){ return X+W*float(T)/Ticks; };
    // Capture both traces once per draw at the same 20 Hz sample boundaries.
    // Never extend a failed attempt with synthetic zeros or a flat tail.
    float Rates[2][Ticks+1]{};
    float Highest=60.f;
    float Low39=1.e9f;
    int32 ArtCount39[2]{};
    int32 HairpinLow=INDEX_NONE;
    for(int32 Track=0;Track<(ReferenceRun ? 2 : 1);++Track)
    {
        const auto& R=Track ? *ReferenceRun : *Primary;
        const int32 End=LimitTick(R);
        for(int32 T=0;T<=End;++T)
        {
            const auto Point=R.Sample(float(T)/Ticks);
            Rates[Track][T]=Point39(Point);
            Highest=FMath::Max(Highest,Rates[Track][T]);
            if(Vectra::SignalCorruption39(Point)) ++ArtCount39[Track];
            if(!Track && T>=TurnStart && T<=TurnEnd && Point.Reading.FPS<Low39)
                { HairpinLow=T; Low39=Point.Reading.FPS; }
        }
    }
    const float Ceiling=20.f*FMath::CeilToFloat(Highest/20.f);
    const auto PlotY=[&](float FPS){return Y+H-H*FMath::Clamp(FPS/Ceiling,0.f,1.f);};
    if(Over(X,Y,W,H) && (Click || MX!=PreviousX || MY!=PreviousY))
    {
        Replay39.Playing=false;
        LogPosition=FMath::Clamp((MX-X)/W,0.f,1.f);
    }
    if(Mouse) {PreviousX=MX;PreviousY=MY;}
    int32 Cursor=FMath::Clamp(FMath::RoundToInt(LogPosition*Ticks),0,Ticks);
    const bool PlayHot39=Over(896,769,354,57);
    if(bReducedMotion || Pressed(EKeys::Left) || Pressed(EKeys::Right)) Replay39.Playing=false;
    if(Pressed(EKeys::P) || (PlayHot39 && Click))
    {
        if(bReducedMotion) Cursor=Cursor>=Ticks ? 0 : FMath::Min(Ticks,Cursor+Hz);
        else
        {
            Replay39.Playing=!Replay39.Playing;
            if(Cursor>=Ticks) Cursor=0;
            Replay39.Playback=GetWorld()->GetTimeSeconds()-double(Cursor)/Hz;
        }
        Cue(Vectra::UiNavigate);
    }
    if(Replay39.Playing)
    {
        Cursor=FMath::Clamp(FMath::FloorToInt(float((GetWorld()->GetTimeSeconds()-Replay39.Playback)*Hz)),0,Ticks);
        if(Cursor>=Ticks) Replay39.Playing=false;
    }
    if(Pressed(EKeys::Right)) Cursor=FMath::Min(Ticks,Cursor+1);
    if(Pressed(EKeys::Left)) Cursor=FMath::Max(0,Cursor-1);
    const bool JumpHot=Over(530,769,344,57);
    if((JumpHot && Click) || Pressed(EKeys::F))
    {
        Replay39.Playing=false;
        Cursor=HairpinLow!=INDEX_NONE && (Primary->FaultTick<0 || EndA>TurnEnd) ? HairpinLow : EndA;
        Cue(Vectra::UiNavigate);
    }
    LogPosition=float(Cursor)/Ticks;
    HistoryUI.Type(Unit39,490,163,23,StudioWhite,700);
    const auto Legend=[&](const FHistoryRun& R,float LX,bool IsMain)
    {
        const auto Accent=IsMain ? Signal : Contrast;
        if(IsMain) HistoryUI.Rect(LX,161,32,3,Accent);
        else for(int32 I=0;I<3;++I) HistoryUI.Rect(LX+I*12,161,8,3,Accent);
        HistoryUI.Type(RunName(R),LX+44,162,20,Accent,600,0,310);
        HistoryUI.Type(FString::Printf(TEXT("%+d / %+d MHz  %d%%  %d mV%s"),R.Tune.ClockOffsetMHz(),
            R.Tune.MemClockOffsetMHz(),int32(R.Tune.PowerLimitPct),-int(R.Tune.UnderSteps)*10,
            R.Tune.Fan40 ? TEXT("  custom fan") : TEXT("")),LX,193,16,StudioMuted,500,0,358);
    };
    Legend(*Primary,568,true);
    if(ReferenceRun) Legend(*ReferenceRun,970,false);
    HistoryUI.Type(FString::Printf(TEXT("%.2f s"),float(Cursor)/Hz),1470,165,23,White,600,1,136);
    HistoryUI.Rect(X,Y,W,H,SurfaceUI);
    HistoryUI.Rect(PlotX(TurnStart),Y,PlotX(TurnEnd)-PlotX(TurnStart),H,Swatch(0x27382B));
    for(int32 I=0;I<=4;++I)
    {
        const float Level=Ceiling*I/4.f;
        HistoryUI.Rect(X,PlotY(Level),W,1,HistoryRule);
        HistoryUI.Type(Digits(FMath::RoundToInt(Level)),X-12,PlotY(Level),16,StudioMuted,500,1,64);
    }
    for(int32 I=0;I<=6;++I)
    {
        const float TX=PlotX(I*Hz*2);
        HistoryUI.Rect(TX,Y,1,H,HistoryGrid);
        HistoryUI.Type(Digits(I*2)+TEXT("s"),TX,Y+H+20,16,StudioMuted,500,.5f,58);
    }
    HistoryUI.Type(TEXT("HAIRPIN"),(PlotX(TurnStart)+PlotX(TurnEnd))*.5f,Y-11,15,Signal,600,.5f,104);
    HistoryUI.Rect(PlotX(Cursor),Y,1.5f,H,StudioWhite);
    // Paint the dashed trace last so identical samples remain discernible.
    for(int32 Track=0;Track<(ReferenceRun ? 2 : 1);++Track)
    {
        const auto& R=Track ? *ReferenceRun : *Primary;
        const auto Accent=Track ? Contrast : Signal;
        const int32 End=LimitTick(R);
        for(int32 T=1;T<=End;++T)
            if(!Track || (T%5)<3) HistoryUI.Line(PlotX(T-1),PlotY(Rates[Track][T-1]),PlotX(T),PlotY(Rates[Track][T]),Accent,Track ? 2.f : 3.f);
        if(R.FaultTick>=0)
        {
            const float FX=PlotX(End), FY=PlotY(Rates[Track][End]);
            HistoryUI.Line(FX-6,FY-6,FX+6,FY+6,Attention,3);
            HistoryUI.Line(FX-6,FY+6,FX+6,FY-6,Attention,3);
        }
        if(Cursor<=End) Round(PlotX(Cursor)-5,PlotY(Rates[Track][Cursor])-5,10,10,5,Accent);
    }
    // Synchronized values at the cursor. A fault has no samples after its X.
    const auto AtCursor=[&](const FHistoryRun& R,float LX,FLinearColor Tint)
    {
        if(Cursor>LimitTick(R))
        {
            HistoryUI.Type(RunVerdict(R)+TEXT("   /   No further samples"),LX,488,17,Attention,600,0,475);
            return;
        }
        const auto Trace39=R.Sample(LogPosition);
        const auto& Reading=Trace39.Reading;
        HistoryUI.Type(Replay39.Channel<3 ?
            FString::Printf(TEXT("%.1f FPS   %.1f GB   %.1f W   %.1f \u00B0C"),
                Reading.FPS,Reading.VRAMGB,Reading.Watts,Reading.Celsius) :
            FString::Printf(TEXT("%.0f RPM   %.1f dBA   VRAM %.1f \u00B0C"),
                Reading.FanRPM,Trace39.Metrics.NoiseDBA,Trace39.Metrics.VramTempC),LX,488,18,Tint,600,0,475);
    };
    AtCursor(*Primary,500,Signal);
    if(ReferenceRun) AtCursor(*ReferenceRun,1001,Contrast);
    HistoryUI.Rect(494,508,985,1,HistoryRule);
    // "Net" already includes the craft premium. Challenge cash is posted
    // separately at test completion, even if another run is shipped later.
    constexpr float Ends[]={601,710,871,1005,1143,1296,1471};
    const TCHAR* Titles[]={TEXT("Run"),TEXT("Score"),TEXT("Turn low"),TEXT("Peak W"),TEXT("GPU end"),TEXT("Card net"),TEXT("Bonus paid")};
    for(int32 Col=0;Col<7;++Col)
        HistoryUI.Type(Titles[Col],Ends[Col],530,17,StudioMuted,600,1,Col ? Ends[Col]-Ends[Col-1]-9 : 104);
    const auto Row=[&](const FHistoryRun& R,float MidY,FLinearColor Tint)
    {
        const auto Field=[&](int32 Col,const FString& Value){
            HistoryUI.Type(Value,Ends[Col],MidY,20,Tint,600,1,Col ? Ends[Col]-Ends[Col-1]-8 : 103);
        };
        const bool Finished=R.FaultTick<0;
        const FString Blank(TEXT("--"));
        Field(0,TEXT("#")+Digits(R.Id));
        Field(1,Finished ? Digits(R.Score) : Blank);
        Field(2,Finished || R.FaultTick>TurnEnd ? FString::Printf(TEXT("%.2f FPS"),R.Hairpin) : Blank);
        Field(3,Finished ? FString::Printf(TEXT("%.2f"),R.PeakWatts) : Blank);
        Field(4,Finished ? FString::Printf(TEXT("%.1f \u00B0C"),R.Sample(1.f).Reading.Celsius) : Blank);
        Field(5,R.Passed ? FString::Printf(TEXT("%s$%d"),R.Net<0 ? TEXT("-") : TEXT(""),FMath::Abs(R.Net)) : Blank);
        // The paid flag has no timestamp. For archived attempts, require
        // an older receipt before asserting this one was a repeat.
        bool Earlier46=false;
        if(!R.Challenge && R.Job>=1 && R.Job<5 && (PersonalRecords.ChallengeFlags&(1u<<R.Job)))
        {
            Earlier46=R.Id==Runs37.Latest.Id && R.Job==Sim.JobIndex();
            for(int32 I46=0;I46<RunSlots && !Earlier46;++I46)
            {
                const auto& Paid46=*Attempts[I46];
                Earlier46=Paid46.Id>0 && Paid46.Id<R.Id && Paid46.Job==R.Job && Paid46.Challenge>0;
            }
        }
        Field(6,R.Challenge ? TEXT("+")+Money(R.Challenge) : Earlier46 ? FString(TEXT("Paid earlier")) : Blank);
    };
    Row(*Primary,561,Signal);
    if(ReferenceRun) Row(*ReferenceRun,593,Contrast);
    else HistoryUI.Body(TEXT("Select another saved run to compare on this scale."),500,593,19,StudioMuted,0,945);
    HistoryUI.Rect(494,615,985,1,HistoryRule);
    FString Insight;
    if(Primary->FaultTick>=0)
        Insight=RunVerdict(*Primary)+TEXT("   /   The trace stops at the fault. Missing readings are marked --.");
    else if(ReferenceRun && ReferenceRun->FaultTick>=0)
        Insight=TEXT("Reference stopped at ")+FString::Printf(TEXT("%.2f s. Only recorded measurements are shown."),float(ReferenceRun->FaultTick)/Hz);
    else if(ReferenceRun)
    {
        const auto EndTemp=[](const FHistoryRun& R){return R.Sample(1.f).Reading.Celsius;};
        Insight=FString::Printf(TEXT("Latest change    %+.2f FPS at turn low    %+.2f W peak    %+.1f \u00B0C end"),
            Primary->Hairpin-ReferenceRun->Hairpin,Primary->PeakWatts-ReferenceRun->PeakWatts,EndTemp(*Primary)-EndTemp(*ReferenceRun));
        if(Primary->Passed && ReferenceRun->Passed)
        {
            const int32 NetChange=Primary->Net-ReferenceRun->Net;
            Insight+=FString::Printf(TEXT("    %s$%d net"),NetChange<0 ? TEXT("-") : TEXT("+"),FMath::Abs(NetChange));
        }
    }
    else Insight=FString::Printf(TEXT("Run #%d    /    %d pts    /    %d required    /    %.1f W peak"),
        Primary->Id,Primary->Score,Primary->Target,Primary->PeakWatts);
    if(ReferenceRun && Cursor<=EndA && Cursor<=LimitTick(*ReferenceRun))
    {
        const auto A39=Primary->Sample(LogPosition);
        const auto B39=ReferenceRun->Sample(LogPosition);
        const FString FrameTime39=A39.Reading.FPS>=1.f && B39.Reading.FPS>=1.f ?
            FString::Printf(TEXT("%+.2f ms per frame"),1000.f/A39.Reading.FPS-1000.f/B39.Reading.FPS) :
            FString(TEXT("Frame time --"));
        Insight=FString::Printf(TEXT("vs #%d   %s %+.2f %s   /   %s   /   artifact samples %d vs %d"),
            ReferenceRun->Id,Fields39[Replay39.Channel],Point39(A39)-Point39(B39),Unit39,
            *FrameTime39,ArtCount39[0],ArtCount39[1]);
    }
    HistoryUI.Type(Insight,500,642,18,White,500,0,965);
    const bool NoraTest=Personal && Primary->Job==1 && Primary->Spec.MemoryGB==8;
    const FString Requirement=NoraTest ? FString(TEXT("Optional efficiency test    /    Stable lap, 60+ FPS through the hairpin and 115 W max at peak.")) :
        FString::Printf(TEXT("Run #%d    /    Target %d pts    /    Hairpin 7.10 to 8.40 s    /    Peak power 10 to 12 s"),Primary->Id,Primary->Target);
    const bool RecallBest40=Runs37.BestCertified50() && Runs37.Best40.Job==Sim.JobIndex() &&
        Runs37.Best40.Spec==Sim.GetOrder().Lab.Board() && ReadyRig37() && !Sim.IsRunning() && !GuestMat() &&
        Vectra::FRunBook37::SameDesign40(Runs37.Best40.Product,Sim.BuildSpec()) &&
        Runs37.Best40.SQ==CurrentSiliconQuality(Sim.GetOrder().Lab.Selection());
    const bool BestHot40=RecallBest40 && Over(496,660,971,31);
    if(BestHot40) Round(496,660,971,31,5,HistoryRule);
    HistoryUI.Body(Runs37.BestCertified50() ? FString::Printf(TEXT("Best certified #%d    $%d net    /    %+d core   %+d memory   %d%% power    %s"),
        Runs37.Best40.Id,Runs37.Best40.Net,Runs37.Best40.Tune.ClockOffsetMHz(),Runs37.Best40.Tune.MemClockOffsetMHz(),
        Runs37.Best40.Tune.PowerLimitPct,RecallBest40 ? *(Walker->Bindings.MonitorLabel(EKeys::V)+TEXT("   Load tuning")) : TEXT("")) :
        Runs37.Best40.Id ? FString(TEXT("Legacy reference only. Run Relay again for a certified comparison.")) : Requirement,500,675,19,StudioBody,0,970);
    using FHistoryBook46=Vectra::FRunBook37;
    const bool Latest46=Primary->Id==Runs37.Latest.Id;
    const bool Prior46=Primary->Id==Runs37.Previous.Id;
    const bool BestRun46=Primary->Id==Runs37.Best40.Id;
    const int StoredMarks46=ShippedRun(*Primary) ? Sim.CraftMarksForJob(Primary->Job) :
        Latest46 ? Runs37.Marks40 : Prior46 ? Runs37.PriorMarks40 : BestRun46 ? Runs37.BestMarks40 : -1;
    const bool HasMarks46=StoredMarks46>=0 && Vectra::Craft::Value(StoredMarks46)==Primary->Premium;
    const int Bits40=HasMarks46 ? StoredMarks46 : 0;
    const auto Changes40=ReferenceRun && Primary->Id==Runs37.Latest.Id ?
        Runs37.AwardChange40(*ReferenceRun) : Vectra::Craft::FAwardChange40{};
    const auto Mark40=[Bits40](int Bit){return Vectra::Craft::Value(Bits40 & Bit);};
    if(RecallBest40 && (Pressed(EKeys::V) || (BestHot40 && Click)))
    {
        ActiveTuning=Runs37.Best40.Tune;
        bTestLog=false; RelayPanel39={}; TuneFocus37=TuningDragSlider=INDEX_NONE;
        SaveProgress(true); Cue(Vectra::UiAdjust);
        const char* Repair40=Runs37.AwardChange40(Runs37.Best40).Repair();
        ShowToast(Repair40 ? FString(ANSI_TO_TCHAR(Repair40)) : FString::Printf(TEXT("Best profile loaded. %s to retest before shipping."),*RunLabel54),3.f);
        return;
    }
    HistoryUI.Body(Primary->Passed && (Bits40 || !Primary->Premium) ?
        FString::Printf(TEXT("Base $%d   /   Assembly $%d   Stable $%d   Speed $%d   Cool $%d   Quiet $%d    =    $%d net"),
            Primary->Net-Primary->Premium,Mark40(Vectra::Craft::Prep),Mark40(Vectra::Craft::Stable),
            Mark40(Vectra::Craft::Fast),Mark40(Vectra::Craft::Cool),Mark40(Vectra::Craft::Quiet),Primary->Net) :
        Primary->Passed ? FString::Printf(TEXT("%s net includes $%d awards. Challenge cash is separate."),
        ShippedRun(*Primary) ? TEXT("Shipped card") : TEXT("Projected card"),Primary->Premium) :
        FString(TEXT("This attempt did not pass. No card margin applies.")),500,701,18,StudioMuted,0,966);
    if(ReferenceRun && Changes40.Before!=Changes40.After)
    {
        FString Items40=FString::Printf(TEXT("vs #%d"),ReferenceRun->Id);
        Changes40.Each([&](int,const char* Award40,int Shift40)
        {
            Items40+=FString::Printf(TEXT("   %s %s$%d"),ANSI_TO_TCHAR(Award40),Shift40>0 ? TEXT("+") : TEXT("-"),FMath::Abs(Shift40));
        });
        HistoryUI.Body(Items40,500,726,17,Changes40.Delta()<0 ? Attention : Signal,0,966);
    }
    else if(Primary->Passed && HasMarks46)
    {
        const auto State46=Latest46 ? static_cast<FHistoryBook46::EQuality40>(Runs37.LastState40) :
            Prior46 ? static_cast<FHistoryBook46::EQuality40>(Runs37.PriorState40) :
            BestRun46 && Runs37.BestCertified50() ? FHistoryBook46::Stable40 : FHistoryBook46::Unknown40;
        const char* Why46=FHistoryBook46::StabilityBlock46(Primary->Defects,true,Bits40,true,State46);
        HistoryUI.Body((Bits40&Vectra::Craft::Stable) ? FString(TEXT("Relay certified stability automatically on this run.")) :
            Why46 && State46!=FHistoryBook46::Unknown40 ? FString(TEXT("No stability award   /   "))+UTF8_TO_TCHAR(Why46) :
            FString(TEXT("Score accepted. No stability award recorded.")),500,726,17,StudioMuted,0,966);
    }
    Round(530,769,344,57,5,JumpHot ? HistoryRule : Graphite);
    HistoryUI.Type(EndA<=TurnEnd ? Walker->Bindings.MonitorLabel(EKeys::F)+TEXT("   Jump to fault") : Walker->Bindings.MonitorLabel(EKeys::F)+TEXT("   Hairpin low"),702,797,21,JumpHot?HoverLime:White,600,.5f,318);
    Round(424,769,101,57,5,ChannelHot39 ? HistoryRule : Graphite);
    HistoryUI.Type(FString(Walker->Bindings.MonitorLabel(EKeys::C)+TEXT("   "))+Fields39[Replay39.Channel],475,797,17,
        ChannelHot39 ? HoverLime : White,600,.5f,91);
    Round(896,769,354,57,5,PlayHot39 ? HistoryRule : Graphite);
    HistoryUI.Type(bReducedMotion ? Walker->Bindings.MonitorLabel(EKeys::P)+TEXT("   Step one second") : Replay39.Playing ? Walker->Bindings.MonitorLabel(EKeys::P)+TEXT("   Pause replay") :
        Walker->Bindings.MonitorLabel(EKeys::P)+TEXT("   Play traces"),1073,797,21,PlayHot39 ? HoverLime : White,600,.5f,330);
}
if(CanReturn)
{
    const bool BackHot=Over(119,769,280,57);
    Round(119,769,280,57,5,BackHot?HoverLime:Signal);
    HistoryUI.Type(Sim.IsRunning() ? TEXT("Enter   Watch live") : TEXT("Enter   Relay"),259,797,21,Ink,600,.5f,250);
    if((BackHot && Click) || Pressed(EKeys::Enter))
    {
        bTestLog=false; RelayPanel39={};
        LogLayout=Sim.Tier();
        Cue(Vectra::UiBack);
    }
}
HistoryUI.Type(TEXT("Esc   Stand up"),1468,797,19,StudioWhite,600,1,209);
