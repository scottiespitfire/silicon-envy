// Seated camera, 43.2 x 24.3 cm display. Every chart and current value is
// sampled from the same repeatable workload as the small screen in the room.
const auto& Spec=Lab.Board();
const int32 ActiveDesign=Lab.Selection();
const bool Live=Sim.IsRunning();
const bool Ready=Sim.HasResult();
const bool Failed=!Live && BenchFailState!=Vectra::EBenchFailReason::None;
const bool PreTestReady=!Live && !Ready && !Failed && Sim.Assembled() && (bRigConnected || bRiserSeated);
if (!Live && !Ready && !Failed && !PreTestReady) { SetView(EView::Lab); return; }

const float SQ=CurrentSiliconQuality(ActiveDesign);
const auto TuneCfg=GetBenchTuningConfig();
const auto ActiveDef=CurrentAssemblyDefects(ActiveDesign);
const bool VrmScorched=ActiveDesign>=0 && ActiveDesign<Vectra::BoardCount && bVrmScorched[ActiveDesign];
const float Duration=Vectra::FCompanySimulation::BenchmarkSeconds;
// Retain the tested board and tuning even while the sliders are changing.
// A migrated approval can exist without a recorded trace.
const auto& Run=Live ? Runs37.Active : Runs37.Latest;
const auto& Baseline=Runs37.Pin;
const bool Trace=Run.Id>0 && Run.Job==Sim.JobIndex() && Run.Spec==Spec &&
    (Live || Ready || Failed);
const bool Complete=Trace && !Live && !Failed && Run.FaultTick<0;
const float P=!Trace ? 0.f : Live ? Sim.Progress() : Run.FaultTick>=0 ?
    FMath::Clamp(float(Run.FaultTick)/Vectra::BenchRunTicks,0.f,1.f) : 1.f;
const bool Boot=Trace && Live && P*Duration<1.12f;
const bool Pinned=Trace && Baseline.Id==Run.Id;
const bool CompareTrace=Trace && Baseline.Id>0 && !Pinned && Baseline.FaultTick<0;
const bool Jae50=Sim.BuildSpec().Buyer==1 && ActiveDesign==Sim.Tier();
const bool Hairpin=Sim.JobIndex()==1 && Spec.MemoryGB==8;
const FString JaeGoal50=Jae50 ? FString::Printf(TEXT("Jae   /   Certified + %d FPS minimum through the turn"),Sim.TurnGoal41(Sim.JobIndex())) : FString();
const bool Jules47=Sim.BuildSpec().Buyer==Vectra::FEdition::Jules47 && ActiveDesign==Sim.Tier();
const int QuietRPM47=Jules47 ? Sim.JulesLimit47(Sim.JobIndex()) : 0;
const FString QuietGoal47=Jules47 ?
    FString::Printf(TEXT("Jules   /   Stable + Quiet   /   Finish below %d RPM"),QuietRPM47) : FString();
const bool CanRun=!Live && ReadyRig37();
const bool Throttle40=Complete && Runs37.LastState40==Vectra::FRunBook37::Throttled40;
const auto& Best40=Runs37.Best40;
const bool Same40=Runs37.BestCertified50() && Best40.Job==Sim.JobIndex() && Best40.Spec==Spec && Vectra::FRunBook37::SameDesign40(Best40.Product,TuneCfg.Product) && Best40.SQ==SQ;
const bool Better40=Same40 && Complete && Run.Passed && Best40.Net>Run.Net;
const bool AdjustHot40=Over(462,50,470,57);
const auto* Recall40=Same40 ? &Best40 : Sim.JobIndex()>0 ? &Runs37.Shipped[Sim.JobIndex()-1] : nullptr;
const bool Offer40=Recall40 && Recall40->Id && !Live && !GuestMat() && CanRun && !(Recall40->Tune==ActiveTuning);
if(Offer40 && (Pressed(EKeys::V) || (Click && AdjustHot40)))
{
    ActiveTuning=Recall40->Tune;
    TuningDragSlider=TuneFocus37=INDEX_NONE;
    Cue(Vectra::UiAdjust);
    SaveProgress(true);
    const char* BenchAdvice40=Same40 ? Runs37.AwardChange40(Best40).Repair() : nullptr;
    ShowToast(BenchAdvice40 ? FString(ANSI_TO_TCHAR(BenchAdvice40)) :
        FString(TEXT("Profile loaded. Run Relay to replace the measured result.")),3.f);
    return;
}
const FLinearColor TraceFill=FMath::Lerp(GlassBase,Signal,.11f);
const FLinearColor FailFill=FMath::Lerp(GlassBase,FaultRed,.15f);
const auto Line=[&](float X,float Y,float X1,float Y1,FLinearColor C,float W=1.5f){
    DrawLine(Left+X*Scale,Top+Y*Scale,Left+X1*Scale,Top+Y1*Scale,C,W*Scale);
};
const auto Mark=[&](float X,float Y,float R,FLinearColor C){
    Round(X-R,Y-R,2*R,2*R,R,C);
};
const bool ScopeHot39=Over(263,59,187,40);
if (!Live && !GuestMat() && (Pressed(EKeys::D) || (Click && !RelayPanel39.Page && ScopeHot39)))
{
    const bool Open39=!RelayPanel39.Page;
    RelayPanel39={};
    RelayPanel39.Page=Open39 ? 1 : 0;
    TuningDragSlider=TuneFocus37=INDEX_NONE;
    Cue(Open39 ? Vectra::UiInstrument : Vectra::UiBack);
}
if (RelayPanel39.Page && !Live && !GuestMat())
{
#include "Instruments39.inl"
    return;
}

// Outer dark-glass obsidian chassis (#0B0D0E base with subtle border)
Round(79,44,1442,812,9,GlassEdge);
Round(80,45,1440,810,8,GlassBase);

// Top Relay Header Bar (#13171C dark-glass with 1px specular top edge)
Round(80,45,1440,68,8,GlassCard);
Box(80,104,1440,9,GlassCard);
Box(88,45,1424,1,GlassSpec.CopyWithNewOpacity(0.9f));
Box(80,113,1440,1,GlassEdge);

for(int I=0;I<3;++I) Line(112+I*10,90,124+I*10,68,I==1?ReadoutWhite:Signal,5.5f);
Text(TEXT("Relay"),164,65,26,ReadoutWhite,0,true);
Box(254,66,1,26,GlassSpec.CopyWithNewOpacity(0.6f));
if (Live || GuestMat()) MicroLabel(TEXT("SIMULATED CARD TEST"),274,73,GlassMicro,0.f,12.f);
else
{
    Round(263,59,187,40,5,ScopeHot39 ? Swatch(0x243238) : GlassWell);
    KeyPill(Walker->Bindings.MonitorLabel(EKeys::D),273,67,23.f,false,ScopeHot39);
    Text(TEXT("Instruments"),312,70,16,ScopeHot39 ? HoverLime : ReadoutWhite,0,true,131);
}

// Board spec pill + [H] History keycap + ONE unified status badge (no duplicate fault tags)
const FString BoardTag=FString(UTF8_TO_TCHAR(Sim.Brand().Models[ActiveDesign]))+TEXT("  \u2022  ")+GB(Spec.MemoryGB);
Round(948,60,168,38,6,GlassWell);
Text(BoardTag,1032,70,16,ReadoutWhite,.5f,true,154);

const bool LogsHot=Over(1128,60,192,38);
Round(1128,60,192,38,6,LogsHot ? Swatch(0x1E252D) : GlassWell);
Box(1134,60,180,1,LogsHot ? Signal.CopyWithNewOpacity(0.75f) : GlassSpec.CopyWithNewOpacity(0.5f));
const float HistKW=KeyPill(Walker->Bindings.MonitorLabel(EKeys::H),1138,67,23.f,false,LogsHot);
Text(TEXT("Test History"),1148+HistKW,70,16,LogsHot ? HoverLime : ReadoutWhite,0,true,120);
if ((LogsHot && Click) || Pressed(EKeys::H))
{
    TuningDragSlider=INDEX_NONE;
    bTestLog=true;
    LogLayout=Sim.WasTested(ActiveDesign) || Sim.Tier()==0 ? ActiveDesign : Sim.Tier()-1;
    Cue(Vectra::UiOpen);
    return;
}

const bool bShortedState=BenchFailState==Vectra::EBenchFailReason::LiquidMetalShort;
const bool bScorchedState=(BenchFailState==Vectra::EBenchFailReason::ScorchedVRM || VrmScorched) && !bShortedState;
const bool Certified46=Complete && Run.Passed && (Runs37.Marks40&Vectra::Craft::Stable);
const FLinearColor BadgeCol=Failed || VrmScorched ? FaultRed : Complete && !Certified46 ? WarnAmber : Signal;
const FLinearColor BadgeBg=FMath::Lerp(GlassWell,BadgeCol,.13f);
const TCHAR* BadgeLabel=Boot ? TEXT("POWER ON") : Live ? TEXT("LIVE") :
    bShortedState ? TEXT("SHORTED") : bScorchedState ? TEXT("SCORCHED") :
    Failed ? TEXT("FAULT") : !Trace ? TEXT("IDLE") : Throttle40 ? TEXT("THROTTLED") : Certified46 ? TEXT("CERTIFIED") : Run.Passed ? TEXT("SCORE ONLY") : TEXT("BELOW SPEC");
Round(1332,60,164,38,6,BadgeBg);
Box(1338,60,152,1,BadgeCol.CopyWithNewOpacity(0.55f));
Mark(1354,79,7.5f,BadgeCol.CopyWithNewOpacity(0.22f));
Mark(1354,79,4.f,BadgeCol);
MicroLabel(BadgeLabel,1372,73,BadgeCol,0.f,12.5f);

// The header compares complete attempts, independent of the scrub position.
if(Offer40)
{
    Round(462,51,470,55,6,AdjustHot40 ? Swatch(0x28323C) : GlassWell);
    const auto& Profile40=*Recall40;
    Text(Same40 ? FString::Printf(TEXT("V   Best certified tuning   /   #%d   $%d net"),Profile40.Id,Profile40.Net) :
        Walker->Bindings.MonitorLabel(EKeys::V)+TEXT("   Try the previous card's tuning"),477,58,17,AdjustHot40 ? HoverLime : Signal,0,true,442);
    Text(FString::Printf(TEXT("Core %+d   /   Memory %+d MHz   /   %d%% power   /   Retest"),
        Profile40.Tune.ClockOffsetMHz(),Profile40.Tune.MemClockOffsetMHz(),Profile40.Tune.PowerLimitPct),
        477,83,15,ReadoutWhite,0,false,442);
}
else if(Trace && !Live && CanRun && !(Run.Tune==ActiveTuning))
{
    Text(FString::Printf(TEXT("Tuning edited   /   %s to test"),*RunLabel54),462,56,17,WarnAmber,0,true,469);
    Text(TEXT("The last measured result remains on record."),462,82,16,ReadoutWhite,0,false,469);
}
else if (CompareTrace && Complete)
{
    const auto LastReading=Run.Sample(1.f).Reading;
    const auto PinReading=Baseline.Sample(1.f).Reading;
    Text(FString::Printf(TEXT("vs pin %02d    %+d pts    /    %+d USD net"),
         Baseline.Id,Run.Score-Baseline.Score,Run.Net-Baseline.Net),462,56,17,ReadoutWhite,0,true,469);
    Text(FString::Printf(TEXT("%+.1f \u00B0C    /    %+.1f W peak    /    %+.1f FPS in turn"),
         LastReading.Celsius-PinReading.Celsius,Run.PeakWatts-Baseline.PeakWatts,
         Run.Hairpin-Baseline.Hairpin),462,82,16,ReadoutWhite,0,false,469);
}
else if(Complete)
{
    Text(FString::Printf(TEXT("%+d pts vs target    /    %s"),Run.Score-Run.Target,
        Run.Passed ? *FString::Printf(TEXT("Awards +$%d at pickup"),Run.Premium) :
        TEXT("Retest needed")),462,70,16,ReadoutWhite,0,true,470);
}

else if(Trace)
{
    const auto Temps40=Run.Sample(P);
    Text(FString::Printf(TEXT("GPU %.1f \u00B0C    /    VRAM %.1f \u00B0C"),Temps40.Reading.Celsius,Temps40.Metrics.VramTempC),
        462,69,18,Temps40.Metrics.VramOverheat ? WarnAmber : ReadoutWhite,0,true,470);
}
else
    Text(ActiveTuning.IsStock() ? TEXT("Factory settings   /   Run for a baseline") : TEXT("Custom settings   /   R restores stock"),
        462,69,17,ReadoutWhite,0,true,470);

// 7 telemetry channels (4 bold primary stat tiles + 3 compact secondary selector pills)
using FReading=Vectra::FBenchReading;
struct FChannel { const TCHAR* Label; const TCHAR* ShortLabel; const TCHAR* Unit; float Ceiling; float FReading::* Field; };
FChannel Channels[]={
    {TEXT("BOARD POWER"),TEXT("POWER"),TEXT("W"),float(FMath::Max(40,Spec.PowerWatts)),&FReading::Watts},
    {TEXT("GPU TEMP"),TEXT("GPU TEMP"),TEXT("\u00B0C"),110,&FReading::Celsius},
    {TEXT("FPS"),TEXT("FPS"),TEXT("FPS"),80,&FReading::FPS},
    {TEXT("GPU LOAD"),TEXT("LOAD"),TEXT("%"),100,&FReading::Usage},
    {TEXT("CORE CLOCK"),TEXT("CORE CLOCK"),TEXT("MHz"),float(Spec.BoostMHz),&FReading::ClockMHz},
    {TEXT("FAN SPEED"),TEXT("FAN SPEED"),TEXT("RPM"),1800,&FReading::FanRPM},
    {TEXT("VRAM IN USE"),TEXT("VRAM"),TEXT("GB"),float(Spec.MemoryGB),&FReading::VRAMGB}
};
constexpr int32 Count=UE_ARRAY_COUNT(Channels);
// The plot owns all arrows until Tab explicitly moves focus to a control.
// A mouse gesture, a live run or a guest view always returns to chart navigation.
if (Live || GuestMat() || Click || TuningDragSlider!=INDEX_NONE) TuneFocus37=INDEX_NONE;
else if (Pressed(EKeys::Tab))
{
    const bool ReverseTab37=PlayerOwner->IsInputKeyDown(EKeys::LeftShift) || PlayerOwner->IsInputKeyDown(EKeys::RightShift);
    TuneFocus37=(TuneFocus37+(ReverseTab37?5:2))%5-1;
}
const int32 Adjust37=int32(Pressed(EKeys::Right))-int32(Pressed(EKeys::Left));
if (Pressed(EKeys::Down) || (TuneFocus37==INDEX_NONE && Adjust37>0)) PlotIndex=(PlotIndex+1)%Count;
if (Pressed(EKeys::Up) || (TuneFocus37==INDEX_NONE && Adjust37<0)) PlotIndex=(PlotIndex+Count-1)%Count;

const auto Value=[](float N,int32 Index){
    return Index==6 || Index==1 ? FString::Printf(TEXT("%.1f"),N) : Digits(FMath::RoundToInt(N));
};

// -------------------------------------------------------------------------
// Left Top: Clean Telemetry Waveform Card (X=104..1024, Y=128..452)
// -------------------------------------------------------------------------
GlassPanel(104,128,920,324,Failed || VrmScorched ? FaultRed : Signal,false,true,0.96f);

constexpr float X=174.f, W=824.f;
const float Y=220.f, H=198.f;
const bool InspectTrace=Trace && !Live && Over(X,Y,W,H);
const float At=InspectTrace ? FMath::Clamp((MX-X)/W,0.f,P) : P;
const auto TunedAt=Trace ? Run.Sample(At) : Vectra::FTunedBenchResult{};
const auto Reading=TunedAt.Reading;
// The cursor follows the tested setup, even if the sliders have since moved.
// Scrubbing describes the sound without powering up the live audio voice.
const auto DeviceCue47=Vectra::BenchCue47(TunedAt,Run.Defects,Run.Tune);
const auto Caption47=Vectra::BenchCaption47(DeviceCue47,TunedAt,Run.Defects,Run.Tune);
const bool HasCue47=DeviceCue47!=Vectra::EBenchCue47::None;
const auto& Plot=Channels[PlotIndex];
constexpr int32 Samples=Vectra::BenchRunTicks;
const int32 Last=FMath::Clamp(FMath::CeilToInt(P*Samples),0,Samples);
FReading Track[Samples+1]{};
float PinValues[Samples+1]{};
float MaxSample=0.f;
for(int32 I=0;Trace && I<=Last;++I)
{
    const float T=FMath::Min(I/float(Samples),P);
    Track[I]=Run.Sample(T).Reading;
    for(auto& Channel:Channels)
        Channel.Ceiling=FMath::Max(Channel.Ceiling,Track[I].*Channel.Field);
    MaxSample=FMath::Max(MaxSample,Track[I].*Plot.Field);
    if(CompareTrace)
    {
        PinValues[I]=Baseline.Sample(T).Reading.*Plot.Field;
        Channels[PlotIndex].Ceiling=FMath::Max(Plot.Ceiling,PinValues[I]);
    }
}
for(int32 I:{0,2,4,5})
{
    const float Step=I==0 ? 20.f : I==2 ? 40.f : I==4 ? 400.f : 200.f;
    Channels[I].Ceiling=Step*FMath::CeilToFloat(Channels[I].Ceiling*1.08f/Step);
}
const auto ScreenY=[&](float N){ return Y+H*(1.f-FMath::Clamp(N/Plot.Ceiling,0.f,1.f)); };
const auto LevelAt=[&](int32 I){return ScreenY(Track[I].*Plot.Field);};
const FString Unit=FString(TEXT(" "))+Plot.Unit;
const FString Dash=TEXT("\u2014");
if(Complete)
{
    MicroLabel(FString::Printf(TEXT("LAST RUN  %02d   /   TARGET  %d"),Run.Id,Run.Target),126,144,GlassMicro,0.f,12.f);
    HeroNum(Digits(Run.Score)+TEXT(" PTS"),126,161,40.f,Run.Passed ? Signal : WarnAmber);
    MicroLabel(Plot.Label,400,151,GlassMicro,0.f,11.f);
    Readout(Value(Reading.*Plot.Field,PlotIndex)+Unit,400,172,18,ReadoutWhite);
}
else
{
    MicroLabel(Plot.Label,126,144,GlassMicro,0.f,12.f);
    HeroNum(Trace ? Value(Reading.*Plot.Field,PlotIndex)+Unit : Dash,126,162,42.f,Failed ? FaultRed : Signal);
}
// Recessed header mini-wells: [PIN] + PEAK + TIME (no duplicate LM SHORT fault spam)
if (CompareTrace)
{
    MetricWell(556,142,140,56,6.f);
    MicroLabel(FString::Printf(TEXT("PIN %02d  /  %d GB"),Baseline.Id,Baseline.Spec.MemoryGB),682,152,ReadoutWhite,1.f,11.f);
    Readout(Value(Baseline.Sample(At).Reading.*Plot.Field,PlotIndex)+Unit,682,172,19,ReadoutWhite,1);
}
MetricWell(708,142,140,56,6.f);
MicroLabel(TEXT("PEAK"),834,152,GlassMicro,1.f,11.f);
Readout(Trace ? Value(MaxSample,PlotIndex)+Unit : Dash,834,172,19,ReadoutWhite,1);

MetricWell(860,142,140,56,6.f);
MicroLabel(InspectTrace ? TEXT("CURSOR") : !Trace ? TEXT("TIME") : Live ? TEXT("ELAPSED") : Failed ? TEXT("FAULT AT") : TEXT("DURATION"),
    986,152,GlassMicro,1.f,11.f);
Readout(Trace ? FString::Printf(TEXT("%.2f s"),At*Duration) : Dash,986,172,19,Failed ? FaultRed : ReadoutWhite,1);

// Recessed waveform plot well
Round(X-4,Y-4,W+8,H+8,6,GlassBase);
for (int32 I=0;Trace && I<=Last;++I)
{
    const float T=FMath::Min(I/float(Samples),P);
    if (!PreTestReady && I>0 && (I%2==0 || I==Last))
    {
        const int32 Start=I%2==0 ? I-2 : I-1;
        const float XP=X+Start*(W/Samples);
        const float TopY=FMath::Max3(LevelAt(Start),LevelAt(I-1),LevelAt(I))+2.f;
        const float Span=X+T*W-XP;
        if (Span>1.f && TopY<Y+H)
            Box(XP,TopY,Span-1.f,Y+H-TopY,Failed ? FailFill : TraceFill);
    }
}
for(int32 I=0;I<=4;++I)
{
    const float V=Y+I*.25f*H;
    Box(X,V,W,1,GlassWell);
    MicroLabel(Value(Plot.Ceiling*(1-I*.25f),PlotIndex),160,V-6,GlassMicro,1.f,11.f);
}
if (PlotIndex==1)
{
    const float ThrY=ScreenY(TuneCfg.ThrottleStartTempC);
    const float CrY=ScreenY(TuneCfg.CrashTempC);
    for (float U=X;U<X+W;U+=10.f) Box(U,ThrY,5,1.2f,WarnAmber.CopyWithNewOpacity(.55f));
    for (float U=X;U<X+W;U+=10.f) Box(U,CrY,5,1.2f,FaultRed.CopyWithNewOpacity(.65f));
}
for(int32 I=0;I<=6;++I)
{
    const float U=X+W*I/6.f;
    for (float V=Y;V<Y+H;V+=10.f) Box(U,V,1.f,3,GlassWell);
    MicroLabel(FString::FromInt(2*I)+TEXT("S"),U,Y+H+12.f,GlassMicro,.5f,11.f);
}
if (CompareTrace)
{
    for(int32 I=0;I<Last;I+=5)
    {
        const int32 J=FMath::Min(I+3,Last);
        Line(X+W*I/Samples,ScreenY(PinValues[I]),X+W*FMath::Min(P,float(J)/Samples),ScreenY(PinValues[J]),ReadoutWhite,1.6f);
    }
}
if((Hairpin || Jae50) && Trace)
{
    const float A=X+W*Vectra::HairpinFirstTick/Samples, B=X+W*Vectra::HairpinLastTick/Samples;
    Box(A,Y,B-A,H,ReadoutWhite.CopyWithNewOpacity(.055f));
    Box(A,Y,B-A,2.f,GlassMicro);
    MicroLabel(TEXT("HAIRPIN"),(A+B)*.5f,Y+6,ReadoutWhite,.5f,11.f);
}
if(!Trace)
{
    Text(Ready ? TEXT("Saved result   /   No recorded trace") : TEXT("Waiting for power"),X+W*.5f,Y+65,26,ReadoutWhite,.5f,true,600);
    Text(CanRun ? TEXT("Power on to check memory and begin a 12-second run.") :
        TEXT("Check all four screws and the required leads at the bench."),X+W*.5f,Y+108,18,GlassMicro,.5f,false,720);
}
const FLinearColor TraceCol=Failed ? FaultRed : (PreTestReady ? Signal.CopyWithNewOpacity(.78f) : Signal);
for(int32 I=1;I<=Last;++I)
{
    Line(X+(I-1)*(W/Samples),LevelAt(I-1),X+W*FMath::Min(P,I/float(Samples)),LevelAt(I),TraceCol,2.5f);
}
const float Needle=X+At*W, Level=ScreenY(Reading.*Plot.Field);
if (InspectTrace)
{
    for (float U=X;U<X+W;U+=9.f) Box(U,Level,3,1,GlassMicro);
    for (float V=Y;V<Y+H;V+=9.f) Box(Needle,V,1,4,GlassMicro);
}
else if (Live) Box(Needle,Y,1,H,GlassMicro);
if(Trace) {
Mark(Needle,Level,11,TraceCol.CopyWithNewOpacity(.18f));
Mark(Needle,Level,6.5f,GlassBase); Mark(Needle,Level,4.f,TraceCol);
}

// -------------------------------------------------------------------------
// Right Column: 4 Bold Primary Stat Tiles (GPU TEMP, CORE CLOCK, FAN SPEED, FPS)
// + Compact Secondary Channel Strip (POWER, LOAD, VRAM)
// -------------------------------------------------------------------------
const int32 PrimaryIdx[4]={1, 4, 5, 2};
for (int32 TIdx=0; TIdx<4; ++TIdx)
{
    const int32 ChIdx=PrimaryIdx[TIdx];
    const auto& Ch=Channels[ChIdx];
    const float TY=128.f+TIdx*138.f;
    const float TX=1044.f, TW=452.f, TH=126.f;
    const bool Active=(ChIdx==PlotIndex);
    const bool Hover=Over(TX,TY,TW,TH);
    if (Click && Hover) PlotIndex=ChIdx;

    FLinearColor ValCol=ReadoutWhite;
    if (ChIdx==1) ValCol=Reading.Celsius>TuneCfg.CrashTempC ? FaultRed : (Reading.Celsius>=TuneCfg.ThrottleStartTempC ? WarnAmber : ReadoutWhite);
    else if (ChIdx==4) ValCol=TunedAt.Metrics.ClockUnstable ? FaultRed : (TunedAt.Metrics.ThermalThrottle ? WarnAmber : ReadoutWhite);
    else if (Active) ValCol=Signal;

    GlassPanel(TX,TY,TW,TH,Active ? Signal : GlassSpec,false,false,0.96f);
    if (Active) Box(TX,TY+10.f,3.f,TH-20.f,Hover ? HoverLime : Signal);
    else if (Hover) Box(TX,TY+10.f,2.f,TH-20.f,GlassSpec);

    MicroLabel(Ch.ShortLabel,TX+18.f,TY+16.f,Active ? Signal : GlassMicro,0.f,12.f);
    HeroNum(Trace ? Value(Reading.*Ch.Field,ChIdx) : Dash,TX+18.f,TY+42.f,36.f,ValCol);
    MicroLabel(Ch.Unit,TX+18.f,TY+92.f,GlassMicro,0.f,11.5f);
    if(HasCue47 && ChIdx==(DeviceCue47==Vectra::EBenchCue47::Buzz ? 4 : 5))
        Text(ANSI_TO_TCHAR(Caption47.Sound),TX+72.f,TY+88.f,17,WarnAmber,0,true,196);

    // Recessed sparkline well on right side of tile
    const float SX=TX+276.f, SY=TY+20.f, SW=158.f, SH=86.f;
    MetricWell(SX,SY,SW,SH,6.f);
    if(!Trace) continue;
    const auto MiniY=[&](float T){ return SY+SH-10.f-(SH-20.f)*FMath::Clamp((Track[FMath::Min(Last,FMath::RoundToInt(T*Samples))].*Ch.Field)/Ch.Ceiling,0.f,1.f); };
    float Prev=MiniY(0.f);
    const FLinearColor SparkCol=Failed ? FaultRed : (Active || Hover ? Signal : Swatch(0x5B6773));
    for (int32 J=1;J<=36;++J)
    {
        const float T0=(J-1)/36.f;
        if (T0>=P) break;
        const float T=FMath::Min(P,J/36.f), NextY=MiniY(T);
        Line(SX+10.f+(SW-20.f)*T0,Prev,SX+10.f+(SW-20.f)*T,NextY,SparkCol,Active ? 2.0f : 1.6f);
        Prev=NextY;
    }
    Mark(SX+10.f+(SW-20.f)*At,MiniY(At),3.5f,Active ? Signal : ReadoutWhite);
}

// Compact secondary channel selector strip (POWER | LOAD | VRAM) at Y=680..728
const int32 SecondaryIdx[3]={0, 3, 6};
for (int32 SIdx=0; SIdx<3; ++SIdx)
{
    const int32 ChIdx=SecondaryIdx[SIdx];
    const auto& Ch=Channels[ChIdx];
    const float PW=144.f;
    const float PX=1044.f+SIdx*(PW+10.f), PY=680.f, PH=48.f;
    const bool Active=(ChIdx==PlotIndex);
    const bool Hover=Over(PX,PY,PW,PH);
    if (Click && Hover) PlotIndex=ChIdx;
    Round(PX-1,PY-1,PW+2,PH+2,7,Active ? Signal.CopyWithNewOpacity(0.8f) : GlassEdge);
    Round(PX,PY,PW,PH,6,Active ? FMath::Lerp(GlassCard,Signal,0.10f) : (Hover ? Swatch(0x1B222A) : GlassCard));
    Box(PX+6,PY,PW-12,1,Active ? Signal : GlassSpec.CopyWithNewOpacity(0.5f));
    MicroLabel(Ch.ShortLabel,PX+12,PY+8,Active ? Signal : GlassMicro,0.f,10.5f);
    Readout(Trace ? Value(Reading.*Ch.Field,ChIdx)+TEXT(" ")+Ch.Unit : Dash,PX+12,PY+23,16,Active ? Signal : ReadoutWhite);
}

// Reusable procedural City fly-through renderer with live GPU artifact / instability glitches.
const auto DrawCityPreview=[&](float BX,float BY,float BW,float BH,float TravelP,float ArtLevel,bool bCrashedBox,bool bScorchedBox,bool bThrottleBox)
{
    const float SX=BW/182.f, SY=BH/105.f;
    const float Travel=bReducedMotion ? .3f : TravelP;
    const FLinearColor CityLight(.13f,.77f,.66f), Street(.047f,.064f,.081f);
    const float CX=BX+BW*.5f, Horizon=BY+BH*(30.f/105.f);
    Box(BX,BY,BW,BH,FLinearColor(.021f,.089f,.121f));
    for (int I=0;I<8;++I)
        Box(BX,BY+I*4.f*SY,BW,4.f*SY,FLinearColor(.034f+.009f*I,.075f+.012f*I,.14f+.018f*I));
    Mark(CX+12.f*SX,BY+20.f*SY,9.f*FMath::Min(SX,SY),FLinearColor(1.f,.61f,.27f));
    for (int I=0;I<26;++I)
    {
        const float Ht=(4+((I*47+I*I)%17))*SY;
        Box(BX+I*7.f*SX,Horizon-Ht,7.f*SX,Ht+1.f,FLinearColor(.019f,.049f,.08f));
    }
    Box(BX,Horizon,BW,BY+BH-Horizon,FLinearColor(.012f,.027f,.044f));
    for (int I=-2;I<=2;++I)
        Line(CX+I*3.f*SX,Horizon,CX+I*35.f*SX,BY+BH-1.f,I==0 ? Signal : CityLight,I==0 ? 1.2f : 1.8f);
    for (int I=0;I<9;++I)
    {
        const float Depth=FMath::Square((I+FMath::Frac(Travel*18.f))/9.f);
        const float Span=(5.f+Depth*82.f)*SX;
        Box(CX-Span,Horizon+Depth*73.f*SY,2.f*Span,1.4f*SY,Street);
    }
    for (int Side : {-1,1})
        for (int I=0;I<8;++I)
        {
            const float T=(I+FMath::Frac(Travel*10.f))/8.f;
            const float Depth=T*T;
            const float Width=(6.f+Depth*12.f)*SX;
            const float WallX=CX+Side*(7.f+Depth*65.f)*SX-(Side==-1 ? Width : 0.f);
            const float Ground=Horizon+Depth*61.f*SY;
            const float Height=(8.f+Depth*49.f+T*(Side>0 ? 9.f : 4.f))*SY;
            Box(WallX,Ground-Height,Width,Height,FLinearColor(.016f,.037f,.059f));
            Box(WallX,Ground-Height,Width,1.2f*SY,CityLight);
            for (int J=1;J<=4;++J)
                Box(WallX+Width*.17f,Ground-Height+J*Height*.18f,Width*.48f,1.1f*SY,
                    J==2 ? FLinearColor(.94f,.52f,.16f) : FLinearColor(.11f,.34f,.43f));
        }

    if (ArtLevel>0.02f || bCrashedBox)
    {
        const float Intensity=bCrashedBox ? 1.f : FMath::Clamp(ArtLevel,0.f,1.f);
        const uint32 TickHash=(bCrashedBox || bReducedMotion) ? 0x5A17u : uint32(FMath::FloorToInt(GetWorld()->GetTimeSeconds()*26.f));
        auto Hash=[](uint32 S){ S^=S>>16; S*=0x7feb352du; S^=S>>15; S*=0x846ca68bu; S^=S>>16; return (S&0xFFFFu)/65535.f; };
        const FLinearColor Magenta(1.f,.08f,.62f,.88f), Cyan(.0f,.94f,1.f,.85f), GlitchLime(.46f,.98f,.0f,.85f);
        const int32 Blocks=FMath::Clamp(int32(3+Intensity*14.f),3,18);
        for (int32 K=0;K<Blocks;++K)
        {
            const uint32 H0=TickHash*37u+uint32(K)*101u;
            const float GX=BX+Hash(H0)*BW*.84f;
            const float GY=BY+Hash(H0+1u)*BH*.88f;
            const float GW=FMath::Min(BX+BW-GX,(8.f+Hash(H0+2u)*34.f)*SX);
            const float GH=FMath::Min(BY+BH-GY,(2.5f+Hash(H0+3u)*7.f)*SY);
            const int32 Pick=(H0>>2)%4;
            const FLinearColor GC=Pick==0 ? Magenta : Pick==1 ? Cyan : Pick==2 ? GlitchLime : GlassBase;
            Box(GX,GY,GW,GH,GC);
        }
        const int32 Strips=FMath::Clamp(int32(1+Intensity*5.f),1,6);
        for (int32 K=0;K<Strips;++K)
        {
            const uint32 H1=TickHash*53u+uint32(K)*197u;
            const float SYPos=BY+Hash(H1)*(BH-3.f);
            Box(BX,SYPos,BW,1.8f*SY,(K&1) ? Magenta.CopyWithNewOpacity(.55f) : Cyan.CopyWithNewOpacity(.55f));
        }
        if (Intensity>0.35f)
        {
            const int32 Spikes=FMath::Clamp(int32(Intensity*5.f),1,5);
            for (int32 K=0;K<Spikes;++K)
            {
                const uint32 H2=TickHash*71u+uint32(K)*223u;
                const float X0=BX+Hash(H2)*BW, Y0=BY+Hash(H2+1u)*BH;
                const float X1=BX+Hash(H2+2u)*BW, Y1=BY+Hash(H2+3u)*BH;
                Line(X0,Y0,X1,Y1,(K&1) ? Cyan : Magenta,1.6f);
            }
        }
        if (bCrashedBox)
        {
            Box(BX,BY,BW,BH,FLinearColor(0.f,0.f,0.f,.46f));
            if (bShortedState)
            {
                for (int32 S=0; S<6; ++S)
                {
                    const float SX0=BX+BW*(.18f+.12f*S), SY0=BY+BH*.2f;
                    Line(SX0,SY0,SX0+12.f,SY0+22.f,FLinearColor(1.f,.95f,.45f),2.2f);
                    Line(SX0+12.f,SY0+22.f,SX0-6.f,SY0+48.f,FLinearColor(.55f,.92f,1.f),2.0f);
                }
            }
        }
        else if (Intensity>0.18f)
        {
            Box(BX+BW-78.f,BY+4.f,74.f,16.f,FaultRed.CopyWithNewOpacity(.88f));
            MicroLabel(TEXT("ARTIFACTS"),BX+BW-41.f,BY+6.f,ReadoutWhite,.5f,10.f);
        }
    }
    if (!bCrashedBox && bThrottleBox)
    {
        Box(BX+4.f,BY+4.f,82.f,16.f,WarnAmber.CopyWithNewOpacity(.90f));
        MicroLabel(TEXT("THROTTLING"),BX+45.f,BY+6.f,GlassBase,.5f,10.f);
    }
};

// -------------------------------------------------------------------------
// Left Bottom: Spacious Tuning Strip (16px padding) OR Live Workload Card (Y=468..728)
// -------------------------------------------------------------------------
if(Boot)
{
    GlassPanel(104,468,920,260,Signal,true,true,0.96f);
    const int32 Banks=Spec.ChipsRequired();
    const int32 Seen=bReducedMotion ? Banks : FMath::Min(Banks,1+FMath::FloorToInt(P*Duration*Banks/.90f));
    const int32 Detected=FMath::Min(Seen*Spec.PackageGB,TunedAt.Metrics.EffectiveVramGB);
    MicroLabel(TEXT("POWER ON   /   MEMORY CHECK"),139,508,Signal,0,14);
    HeroNum(FString::Printf(TEXT("%d / %d GB"),Detected,Spec.MemoryGB),139,548,45.f,ReadoutWhite);
    SegBar(139,634,842,10,Banks,float(Detected)/Spec.MemoryGB,Signal);
    Text(Seen==Banks && Detected<Spec.MemoryGB ? TEXT("Memory bank missing") : TEXT("Checking video memory"),139,666,18,ReadoutWhite,0,true);
}
else if (Live)
{
    GlassPanel(104,468,920,260,Signal,true,true,0.96f);
    const TCHAR* Phase=P<Vectra::BenchFlightStart ? TEXT("Warm-Up") :
        P<Vectra::BenchPeakStart ? TEXT("City Fly-Through") : TEXT("Peak Load");
    // Clock proximity is a headroom warning. Actual instability, solder and
    // thermal faults retain their original failure and artifact feedback.
    const bool Corrupt39=Vectra::SignalCorruption39(TunedAt);
    const bool NearLimit=!Corrupt39 && !TunedAt.Metrics.PowerUnstable;
    const float VisibleFault=Corrupt39 ? TunedAt.Metrics.ArtifactLevel : 0.f;
    DrawCityPreview(120,492,280,162,P,VisibleFault,false,false,TunedAt.Metrics.ThermalThrottle);
    MicroLabel(TEXT("ACTIVE BENCHMARK PHASE"),424,494,GlassMicro,0.f,11.5f);
    Text(Phase,424,514,24,ReadoutWhite,0,true);
    if (VisibleFault>0.15f)
        MicroLabel(TEXT("INSTABILITY DETECTED"),1004,494,FaultRed,1.f,12.f);
    else if (TunedAt.Metrics.ThermalThrottle)
        MicroLabel(TEXT("THERMAL THROTTLE"),1004,494,WarnAmber,1.f,12.f);
    else if (NearLimit && TunedAt.Metrics.ArtifactLevel>0.15f)
        MicroLabel(TEXT("NEAR CLOCK LIMIT"),1004,494,WarnAmber,1.f,12.f);
    else if (Mode && Mode->bBotBenchAssist)
        MicroLabel(TEXT("+25% BENCH HELPER"),1004,494,Signal,1.f,12.f);
    HeroNum(FString::Printf(TEXT("%d%%"),FMath::FloorToInt(P*100)),1004,512,38.f,Signal,1.f);
    SegBar(424,578,580,10,12,P,VisibleFault>0.2f ? FaultRed : Signal);
    MetricWell(424,606,580,50,6.f);
    MicroLabel(TEXT("FRAME RATE"),440,614,GlassMicro,0.f,10.5f);
    MicroLabel(TEXT("GPU TEMP"),634,614,GlassMicro,0.f,10.5f);
    MicroLabel(TEXT("FAN SPEED"),828,614,GlassMicro,0.f,10.5f);
    Readout(Value(Reading.FPS,2)+TEXT(" FPS"),440,631,17,ReadoutWhite);
    Readout(Value(Reading.Celsius,1)+TEXT(" \u00B0C"),634,631,17,ReadoutWhite);
    Readout(Value(Reading.FanRPM,5)+TEXT(" RPM"),828,631,17,ReadoutWhite);

    // Score only. Relay still verifies VRAM, stability and premiums at completion.
    if (FounderProfile.Story==0)
    {
        const auto Forecast=Run.Sample(1.f);
        MetricWell(120,670,884,40);
        Text(TEXT("GAMER  /  FINAL SCORE ESTIMATE"),136,684,12,GlassMicro,0,true,272);
        if (VrmScorched || Forecast.Metrics.PowerUnstable || Forecast.Metrics.FailReason!=Vectra::EBenchFailReason::None)
            Text(TEXT("Unstable run expected"),424,681,17,WarnAmber,0,true,564);
        else
        {
            const int32 BuyerTarget=Sim.RequiredScore();
            const int32 ScoreGap=Forecast.Metrics.TunedScore-BuyerTarget;
            const FString MarginText=ScoreGap==0 ? FString(TEXT("At buyer target")) :
                Digits(FMath::Abs(ScoreGap))+(ScoreGap>0 ? TEXT(" above buyer target") : TEXT(" below buyer target"));
            Text(Digits(Forecast.Metrics.TunedScore)+TEXT(" PTS"),424,681,17,ReadoutWhite,0,true,148);
            Text(MarginText+TEXT(" (")+Digits(BuyerTarget)+TEXT(")"),988,681,17,ScoreGap<0 ? WarnAmber : ReadoutWhite,1,true,400);
        }
    }
}
else
{
    const bool HostTune=!GuestMat();
    const bool LeftHeld=Mouse && PlayerOwner && Down54(EKeys::LeftMouseButton);
    if (!LeftHeld) TuningDragSlider=INDEX_NONE;

    // Spacious Dark-Glass Tuning Strip (16px padding on all sides: X=104..1024, Y=468..728)
    const float PX=104.f, PY=468.f, PW=920.f, PH=260.f;
    const float Pad=16.f;
    GlassPanel(PX,PY,PW,PH,Signal,true,true,0.96f);

    // Header bar (Y = PY+16 .. PY+50)
    MicroLabel(TEXT("TUNING"),PX+Pad,PY+Pad+10.f,Signal,0.f,13.f);

    const bool InspectHot=Over(PX+106.f,PY+Pad,252.f,32.f);
    Round(PX+106.f,PY+Pad,252.f,32.f,5.f,InspectHot ? Swatch(0x232B34) : GlassWell);
    const float InsKW=KeyPill(Walker->Bindings.MonitorLabel(EKeys::I),PX+114.f,PY+Pad+5.f,21.f,false,InspectHot);
    if ((Click && InspectHot) || Pressed(EKeys::I)) { bInspectSilicon=!bInspectSilicon; Cue(Vectra::UiAdjust);
        if(bInspectSilicon) ShowToast(TEXT("Each die has its own clock headroom. A higher grade tolerates more boost."),4.f); }
    if (bInspectSilicon)
    {
        const TCHAR* Tier=SQ>=1.08f ? TEXT("GOLDEN") : SQ>=0.98f ? TEXT("STANDARD") : TEXT("BELOW AVG");
        const FLinearColor SqCol=SQ>=1.08f ? Signal : SQ>=0.98f ? ReadoutWhite : WarnAmber;
        MicroLabel(FString::Printf(TEXT("DIE %.2fX  %s"),SQ,Tier),PX+122.f+InsKW,PY+Pad+10.f,SqCol,0.f,11.5f);
    }
    else
        MicroLabel(TEXT("DIE QUALITY"),PX+122.f+InsKW,PY+Pad+10.f,GlassMicro,0.f,11.5f);

    bool TuneChanged=false;
    const auto LivePeak=Vectra::ReadBenchmarkTuned(Spec,1.f,ActiveTuning,SQ,TuneCfg,ActiveDef);
    const FLinearColor RiskCol=LivePeak.Metrics.FailReason==Vectra::EBenchFailReason::ScorchedVRM ? FaultRed :
        (LivePeak.Metrics.PowerUnstable || LivePeak.Metrics.ClockUnstable || LivePeak.Metrics.FailReason!=Vectra::EBenchFailReason::None) ? FaultRed :
        LivePeak.Metrics.ThermalThrottle ? WarnAmber : Signal;
    const TCHAR* RiskText=LivePeak.Metrics.FailReason==Vectra::EBenchFailReason::ScorchedVRM ? TEXT("VRM DANGER") :
        (LivePeak.Metrics.PowerUnstable || LivePeak.Metrics.ClockUnstable || LivePeak.Metrics.FailReason!=Vectra::EBenchFailReason::None) ? TEXT("UNSTABLE") :
        LivePeak.Metrics.ThermalThrottle ? TEXT("THROTTLE") : TEXT("LOW RISK");
    Round(PX+372.f,PY+Pad,278.f,32.f,5.f,GlassWell);
    MicroLabel(FounderProfile.Story==0 ? FString::Printf(TEXT("EST %s PTS  \u2022  %s"),*Digits(LivePeak.Metrics.TunedScore),RiskText) : FString(TEXT("FORECAST   /   "))+RiskText,
        PX+511.f,PY+Pad+10.f,RiskCol,.5f,11.5f);

    const bool FixedMetal=ActiveDef.AppliedMetalFraction<0.f ? ActiveDef.bUseLiquidMetal : ActiveDef.AppliedMetalFraction>.5f;
    const bool PremiumCompound=TuneCfg.Product.Interface==1;
    const bool PasteHot=Over(PX+664.f,PY+Pad,110.f,32.f);
    Round(PX+664.f,PY+Pad,110.f,32.f,5.f,(FixedMetal || PremiumCompound || ActiveTuning.Cooling) ? Signal : (PasteHot ? Swatch(0x232B34) : GlassWell));
    MicroLabel(FixedMetal ? TEXT("LIQUID METAL") : (PremiumCompound || ActiveTuning.Cooling) ? TEXT("HI-FLOW") : TEXT("STD PASTE"),PX+719.f,PY+Pad+10.f,(FixedMetal || PremiumCompound || ActiveTuning.Cooling) ? GlassBase : ReadoutWhite,.5f,11.5f);
    if (Click && PasteHot && HostTune) ShowToast(TEXT("Fitted compound. Choose paste or liquid metal in Foundry / Blueprint / Contact before checkout."),3.f);

    const bool ResetHot=HostTune && Over(PX+786.f,PY+Pad,118.f,32.f);
    const bool ShowReset=!ActiveTuning.IsStock();
    Round(PX+786.f,PY+Pad,118.f,32.f,5.f,ResetHot ? Signal : (ShowReset ? FMath::Lerp(GlassWell,WarnAmber,0.28f) : GlassWell));
    const float RstKW=KeyPill(Walker->Bindings.MonitorLabel(EKeys::R),PX+794.f,PY+Pad+5.f,21.f,ResetHot,ResetHot);
    MicroLabel(TEXT("RESET"),PX+802.f+RstKW,PY+Pad+10.f,ResetHot ? GlassBase : (ShowReset ? WarnAmber : GlassMicro),0.f,11.5f);
    if (HostTune && ((Click && ResetHot) || Pressed(EKeys::R)))
    {
        ActiveTuning=Vectra::FGpuTuning::Stock();
        TuneChanged=true;
        ShowToast(TEXT("Stock tuning restored. Hardware is unchanged."),2.4f);
    }

    Box(PX+Pad,PY+60.f,PW-2.f*Pad,1.f,GlassSpec.CopyWithNewOpacity(0.55f));
    Box(PX+PW*.5f,PY+72.f,1.f,PH-88.f,GlassSpec.CopyWithNewOpacity(0.45f));

    if (HostTune)
        MicroLabel(TuneFocus37==INDEX_NONE ? TEXT("Insert  Tune card     /     Arrows  Change graph") :
            TEXT("Insert  Next     /     Shift+Insert  Back     /     Left / Right  Adjust     /     Up / Down  Graph"),
            PX+PW*.5f,PY+245.f,ReadoutWhite,.5f,11.5f);
    const auto TuneMarker37=[&](int32 Id,float SX,float SY,float SW){
        if (TuneFocus37!=Id) return;
        Box(SX,SY+7.f,3.f,64.f,Signal);
        Box(SX+SW-3.f,SY+7.f,3.f,64.f,Signal);
    };

    // Helper for spacious dark-glass tuning slider
    const auto DrawSlider=[&](int32 SliderId,float SX,float SY,float SW,const TCHAR* Label,const FString& ValStr,
                              int32 CurStep,int32 MinStep,int32 MaxStep,int32& OutStep,bool bWarn)
    {
        MetricWell(SX,SY,SW,78.f,6.f);
        TuneMarker37(SliderId,SX,SY,SW);
        const float IX=SX+14.f, IW=SW-28.f;
        Text(Label,IX,SY+12.f,16.f,ReadoutWhite,0.f,true,220.f);
        Readout(ValStr,IX+IW,SY+12.f,17.f,bWarn ? FaultRed : Signal,1.f);
        const float TrackY=SY+48.f;
        const float BtnW=24.f, BtnH=22.f;
        const bool DnHot=HostTune && Over(IX,TrackY-7.f,BtnW,BtnH);
        const bool UpHot=HostTune && Over(IX+IW-BtnW,TrackY-7.f,BtnW,BtnH);
        Round(IX,TrackY-7.f,BtnW,BtnH,4.f,DnHot ? Signal : KeycapTop);
        Readout(TEXT("-"),IX+BtnW*.5f,TrackY-3.f,15.f,DnHot ? GlassBase : ReadoutWhite,.5f);
        Round(IX+IW-BtnW,TrackY-7.f,BtnW,BtnH,4.f,UpHot ? Signal : KeycapTop);
        Readout(TEXT("+"),IX+IW-BtnW*.5f,TrackY-3.f,15.f,UpHot ? GlassBase : ReadoutWhite,.5f);
        const int32 Nudge37=Click ? int32(UpHot)-int32(DnHot) : TuneFocus37==SliderId ? Adjust37 : 0;
        if (HostTune && Nudge37 && CurStep+Nudge37>=MinStep && CurStep+Nudge37<=MaxStep)
        {
            OutStep=CurStep+Nudge37;
            TuneChanged=true;
        }

        const float BarX=IX+BtnW+10.f, BarW=IW-2.f*(BtnW+10.f);
        const bool TrackHot=HostTune && Over(BarX-4.f,TrackY-8.f,BarW+8.f,24.f);
        if (Click && TrackHot) TuningDragSlider=SliderId;
        if (TuningDragSlider==SliderId && LeftHeld && HostTune)
        {
            const float Alpha=FMath::Clamp((MX-BarX)/BarW,0.f,1.f);
            const int32 DragStep=FMath::Clamp(FMath::RoundToInt(MinStep+Alpha*(MaxStep-MinStep)),MinStep,MaxStep);
            if (DragStep!=CurStep) { OutStep=DragStep; TuneChanged=true; }
        }
        const float Frac=float(OutStep-MinStep)/float(FMath::Max(1,MaxStep-MinStep));
        Round(BarX,TrackY+2.f,BarW,5.f,2.5f,GlassBase);
        Round(BarX,TrackY+2.f,FMath::Max(4.f,BarW*Frac),5.f,2.5f,bWarn ? FaultRed : Signal);
        const float KnobX=BarX+BarW*Frac;
        Round(KnobX-6.f,TrackY-4.f,12.f,17.f,4.f,TrackHot || TuningDragSlider==SliderId ? HoverLime : ReadoutWhite);
    };

    const float ColW=(PW-3.f*Pad)*0.5f;
    const float Col1X=PX+Pad;
    const float Col2X=PX+PW*0.5f+Pad*0.5f;
    const float Row1Y=PY+74.f;
    const float Row2Y=PY+164.f;

    int32 CoreStep=ActiveTuning.ClockOffsetSteps;
    DrawSlider(0,Col1X,Row1Y,ColW,TEXT("Core Clock Offset"),
               FString::Printf(TEXT("%+d MHz"),ActiveTuning.ClockOffsetMHz()),
               CoreStep,-4,10,CoreStep,LivePeak.Metrics.ClockUnstable && ActiveTuning.ClockOffsetMHz()>LivePeak.Metrics.MaxStableCoreMHz);
    ActiveTuning.ClockOffsetSteps=int8_t(CoreStep);

    int32 MemStep=ActiveTuning.MemClockSteps;
    DrawSlider(1,Col2X,Row1Y,ColW,TEXT("Memory Clock Offset"),
               FString::Printf(TEXT("%+d MHz"),ActiveTuning.MemClockOffsetMHz()),
               MemStep,-4,10,MemStep,LivePeak.Metrics.ClockUnstable && ActiveTuning.MemClockOffsetMHz()>LivePeak.Metrics.MaxStableMemMHz);
    ActiveTuning.MemClockSteps=int8_t(MemStep);

    int32 PlStep=FMath::Clamp(int32(ActiveTuning.PowerLimitPct)/5,16,25);
    DrawSlider(2,Col1X,Row2Y,ColW,TEXT("Power Limit"),
               FString::Printf(TEXT("%d%%"),ActiveTuning.PowerLimitPct),
               PlStep,16,25,PlStep,LivePeak.Reading.Celsius>TuneCfg.CrashTempC);
    ActiveTuning.PowerLimitPct=int8_t(PlStep*5);

    // Row 2 Right: Fan Curve segmented control
    MetricWell(Col2X,Row2Y,ColW,78.f,6.f);
    TuneMarker37(3,Col2X,Row2Y,ColW);
    const float FX=Col2X+14.f, FY=Row2Y+12.f, FW=ColW-28.f;
    const auto CurFan=ActiveTuning.FanCurveMode();
    Text(ActiveTuning.Fan40 ? TEXT("Custom   /   D") : TEXT("Fan Curve"),FX,FY,16.f,ReadoutWhite,0.f,true,150.f);
    Readout(FString::Printf(TEXT("Est. %s RPM"),*Digits(FMath::RoundToInt(LivePeak.Reading.FanRPM))),FX+FW,FY,17.f,
        Jules47 && LivePeak.Reading.FanRPM>=QuietRPM47 ? WarnAmber : Signal,1.f);
    const TCHAR* FanNames[3]={TEXT("Quiet"),TEXT("Balanced"),TEXT("Aggressive")};
    const Vectra::EFanCurveMode FanModes[3]={Vectra::EFanCurveMode::Quiet,Vectra::EFanCurveMode::Balanced,Vectra::EFanCurveMode::Aggressive};
    const float SegW=(FW-12.f)/3.f;
    for (int32 K=0;K<3;++K)
    {
        const float SegX=FX+K*(SegW+6.f), SegY=Row2Y+40.f;
        const bool Selected=!ActiveTuning.Fan40 && CurFan==FanModes[K];
        const bool Hot=HostTune && Over(SegX,SegY,SegW,26.f);
        Round(SegX,SegY,SegW,26.f,5.f,Selected ? Signal : (Hot ? Swatch(0x28323C) : GlassBase));
        if (!Selected) Box(SegX+4.f,SegY,SegW-8.f,1.f,GlassSpec.CopyWithNewOpacity(0.45f));
        MicroLabel(FanNames[K],SegX+SegW*.5f,SegY+7.f,Selected ? GlassBase : (Hot ? HoverLime : ReadoutWhite),.5f,11.5f);
        if (!Selected && ((Click && Hot) || (HostTune && TuneFocus37==3 && Adjust37 && K==int32(CurFan)+Adjust37)))
        {
            ActiveTuning.SetFanCurveMode(FanModes[K]);
            TuneChanged=true;
        }
    }

    if (TuneChanged)
    {
        if (Vectra::ReadBenchmarkTuned(Spec,1.f,ActiveTuning,SQ,TuneCfg,ActiveDef).Metrics.PowerUnstable) Cue(Vectra::UiMiss);
        else Cue(Vectra::UiAdjust);
        SaveProgress(true);
    }
}

// -------------------------------------------------------------------------
// ONE Unified Bottom Status / Action Bar (Y=746..855)
// -------------------------------------------------------------------------
Round(80,746,1440,109,8,GlassCard);
Box(80,746,1440,10,GlassCard);
Box(80,746,1440,1,GlassSpec.CopyWithNewOpacity(0.85f));

// Left: Tactile [B] Return to Bench button
const bool BenchHot=Over(104,776,220,48);
const auto Symptom37=Failed && Trace ? Run.Sample(1.f).Metrics.Symptom : Vectra::EBenchSymptom::None;
const bool HighlightBench=bShortedState || bScorchedState || Symptom37==Vectra::EBenchSymptom::ProcessorContact ||
    Symptom37==Vectra::EBenchSymptom::MemoryContact ||
    (Symptom37==Vectra::EBenchSymptom::MemoryHeat && Vectra::FRunBook37::CheckPads40(Run)) ||
    Symptom37==Vectra::EBenchSymptom::CoolerContact || Symptom37==Vectra::EBenchSymptom::Spill;
const bool TurnPaid37=Hairpin && (PersonalRecords.ChallengeFlags&(1u<<1));
const FString TurnGoal37=!Hairpin ? FString() : TurnPaid37 ? FString(TEXT("Hairpin bonus already paid. Retests pay no extra.")) :
    TEXT("Optional +")+Money(Vectra::ChallengeForJob(1).BonusUSD)+TEXT("  \u2022  Hold 60+ FPS in turn  /  Peak 115 W max");
Round(104,776,220,48,7,HighlightBench ? (BenchHot ? HoverLime : Signal) : (BenchHot ? Swatch(0x222A33) : GlassWell));
Box(112,776,204,1,HighlightBench ? FLinearColor(1,1,1,0.35f) : (BenchHot ? Signal.CopyWithNewOpacity(0.75f) : GlassSpec.CopyWithNewOpacity(0.6f)));
const float BKW=KeyPill(Walker->Bindings.MonitorLabel(EKeys::B),116,788,24.f,HighlightBench,BenchHot);
Text(TEXT("Return to Bench"),126+BKW,791,17,HighlightBench ? GlassBase : (BenchHot ? HoverLime : ReadoutWhite),0,true,165);
if (Pressed(EKeys::B) || (BenchHot && Click)) { TuningDragSlider=INDEX_NONE; Cue(Vectra::UiBack); SetView(EView::Lab); return; }

// The lower bar stays operational while the player is reviewing a trace.
if(Live)
{
    Text(Jules47 ? QuietGoal47 : Jae50 ? JaeGoal50 : Boot ? TEXT("Power on   /   Checking the board") : Hairpin ?
        TEXT("Hairpin   /   7.10 to 8.40 seconds") : TEXT("Testing under load"),354,773,21,ReadoutWhite,0,true,656);
    if(HasCue47)
        Text(ANSI_TO_TCHAR(Caption47.Action),354,808,17,WarnAmber,0,true,650);
    else
        Text(Jae50 ? TEXT("Slowest frame from 7.10 to 8.40 seconds decides the review star.") : Hairpin ? TurnGoal37 :
             TEXT("Fans and clocks respond to the simulated workload."),354,808,16,GlassMicro,0,false,650);
}
else if(Failed || VrmScorched)
{
    const bool GuideHot46=Over(872,780,148,40);
    if(Pressed(EKeys::L) || (GuideHot46 && Click)) { bRelayGuide46=!bRelayGuide46; Cue(Vectra::UiInstrument); }
    Round(872,780,148,40,6,GuideHot46 ? Swatch(0x222A33) : GlassWell);
    Text(bRelayGuide46 ? Walker->Bindings.MonitorLabel(EKeys::L)+TEXT("  Hide help") : Walker->Bindings.MonitorLabel(EKeys::L)+TEXT("  Get help"),946,791,15,GuideHot46 ? HoverLime : ReadoutWhite,.5f,true,138);
    const FString Sensor46=BenchFailDetail.IsEmpty() ? FString(TEXT("Power rail offline")) : BenchFailDetail;
    // Offer symptom-specific advice for the actual trip, independent of cursor position.
    const bool Mount47=Symptom37==Vectra::EBenchSymptom::CoolerContact &&
        Run.Defects.bCoolerFilmRemoved && Run.Defects.MisalignedVramPads && !bScorchedState;
    Text(bRelayGuide46 && Mount47 ? FString(TEXT("Center the pads and reseat the cooler.")) :
         bRelayGuide46 && !BenchAdvice46.IsEmpty() ? BenchAdvice46 : Sensor46,
         354,768,23,FaultRed,0,true,505);
    FString Tip37=TEXT("Return to the bench to inspect the card.");
    if (HighlightBench)
    {
        const auto& Keys37=Walker->Bindings;
        Tip37=TEXT("At the mat   /   ")+Keys37.BenchLabel(EKeys::U)+TEXT("  Unplug, unscrew and lift the cooler   /   ")+
              Keys37.BenchLabel(EKeys::H)+TEXT("  Optional guide");
    }
    else if(Symptom37==Vectra::EBenchSymptom::MemoryHeat)
        Tip37=!Run.Tune.IsStock() ? FString(TEXT("R for stock, then Space to retest. D opens the thermal map.")) :
            TEXT("Check fan response in D. Try a faster curve or lower the power limit.");
    else if (Symptom37==Vectra::EBenchSymptom::ClockLimit)
        Tip37=TEXT("Try R for stock tuning, then Space to retest. No disassembly needed.");
    else if (Symptom37==Vectra::EBenchSymptom::CoreHeat)
        Tip37=TEXT("Try a faster fan curve or lower the power limit, then retest.");
    const bool MemoryCheck52=Symptom37==Vectra::EBenchSymptom::MemoryContact ||
        Symptom37==Vectra::EBenchSymptom::MemoryHeat ||
        (Symptom37==Vectra::EBenchSymptom::ClockLimit && Run.Tune.MemClockSteps>0);
    Text(bRelayGuide46 ? Tip37.Replace(TEXT("Space"),*RunLabel54).Replace(TEXT("R for stock"),*(Walker->Bindings.MonitorLabel(EKeys::R)+TEXT(" for stock"))).Replace(TEXT("D opens"),*(Walker->Bindings.MonitorLabel(EKeys::D)+TEXT(" opens"))) : MemoryCheck52 && !CompanyVisit ?
        FString::Printf(TEXT("%s   Instruments    /    2   Memory check    /    %s   Start"),*Walker->Bindings.MonitorLabel(EKeys::D),*RunLabel54) :
        FString(Walker->Bindings.MonitorLabel(EKeys::D)+TEXT("  Instruments    /    Review the trace before you retest.")),
        354,807,16,ReadoutWhite,0,false,505);
}
else if(!Complete)
{
    Text(Ready ? Digits(Lab.LastScore())+TEXT(" PTS   /   Saved score") :
        TEXT("Buyer target   /   ")+Digits(Sim.RequiredScore())+TEXT(" PTS"),354,771,21,ReadoutWhite,0,true,650);
    Text(Jules47 ? QuietGoal47 : Jae50 ? JaeGoal50 : Hairpin ? TurnGoal37 :
        TEXT("Power on to test memory, cooling and stability."),354,807,16,Jules47 ? Signal : GlassMicro,0,false,655);
}
else
{
    const auto EndReading=Run.Sample(1.f).Reading;
    const auto Changes40=Runs37.AwardChange40(Better40 ? Best40 : Runs37.Previous);
    const bool CompareLast40=!Better40 && Changes40.Before!=Changes40.After;
    const FString Verdict=Better40 ?
        FString::Printf(TEXT("$%d net   /   -$%d vs best certified"),Run.Net,Best40.Net-Run.Net) :
        CompareLast40 ? FString::Printf(TEXT("$%d net   /   %s$%d vs last test"),Run.Net,
            Changes40.Delta()<0 ? TEXT("-") : TEXT("+"),FMath::Abs(Changes40.Delta())) : Run.Passed ?
        (Run.Challenge>0 ? Money(Run.Challenge)+TEXT(" paid now   \u2022   ") : FString(Certified46 ? TEXT("CERTIFIED   /   ") : TEXT("SCORE ONLY   /   ")))+
        Money(Run.Net)+TEXT(" net") :
        TEXT("BELOW SPEC   /   Target ")+Digits(Run.Target)+TEXT(" pts");
    const FString ExtraPaid40=(Better40 || CompareLast40) && Run.Challenge ?
        TEXT("   /   ")+Money(Run.Challenge)+TEXT(" paid now") : FString();
    Text(Verdict+ExtraPaid40,346,756,21,Run.Passed && !Better40 && !Throttle40 && Changes40.Delta()>=0 ? Signal : WarnAmber,0,true,509);
    // At most four labels per line. The pin button starts at x872.
    FString BuildDelta40,TestDelta40;
    if(Better40 || CompareLast40)
    {
        Changes40.Each([&](int Bit,const char* Label40,int Shift40)
        {
            FString& Row40=(Bit&Vectra::Craft::Prep) ? BuildDelta40 : TestDelta40;
            if(!Row40.IsEmpty()) Row40+=TEXT("   ");
            Row40+=FString::Printf(TEXT("%s %s$%d"),ANSI_TO_TCHAR(Label40),Shift40>0 ? TEXT("+") : TEXT("-"),FMath::Abs(Shift40));
        });
    }
    const FString TurnReading=FString::Printf(TEXT("Turn %.2f FPS   /   Peak %.1f W"),Run.Hairpin,Run.PeakWatts);
    const FString Thermals=FString::Printf(TEXT("GPU %.1f   VRAM %.1f \u00B0C"),EndReading.Celsius,Run.Sample(1.f).Metrics.VramTempC);
    if(!BuildDelta40.IsEmpty())
        Text(BuildDelta40,346,TestDelta40.IsEmpty() ? 789 : 779,16,ReadoutWhite,0,false,514);
    if(!TestDelta40.IsEmpty())
        Text(TestDelta40,346,BuildDelta40.IsEmpty() ? 789 : 798,16,ReadoutWhite,0,false,514);
    if(BuildDelta40.IsEmpty() && TestDelta40.IsEmpty())
        Text(Jae50 || Hairpin ? TurnReading+TEXT("   /   ")+Thermals :
        FString::Printf(TEXT("GPU %.1f \u00B0C    VRAM %.1f \u00B0C    %.0f RPM    %.1f W"),
            EndReading.Celsius,Run.Sample(1.f).Metrics.VramTempC,EndReading.FanRPM,Run.PeakWatts),
        346,789,16,ReadoutWhite,0,false,514);
    const char* Repair40=Changes40.Repair();
    const FString Recovery40=Repair40 ? FString(ANSI_TO_TCHAR(Repair40)) :
        Same40 && Offer40 ? FString::Printf(TEXT("%s loads certified tuning. %s retests this card."),*Walker->Bindings.MonitorLabel(EKeys::V),*RunLabel54) :
        Same40 && Best40.Tune==ActiveTuning && !(Run.Tune==ActiveTuning) ? FString::Printf(TEXT("Certified tuning loaded. %s tests it for payout."),*RunLabel54) :
        FString(TEXT("The latest pass sets your payout. Retest to replace it."));
    const bool QuietMet47=Jules47 && Run.Passed && Sim.PriorityMet(Sim.JobIndex());
    const FString GoalResult47=!Jules47 || !Run.Passed ? QuietGoal47 :
        QuietMet47 ? FString(TEXT("Night Drive   /   Quiet verified. Ready to ship.")) :
        !Certified46 ? FString(TEXT("No shoutout yet. Resolve the stability issue and retest.")) :
        FString::Printf(TEXT("No shoutout yet. Try Quiet and retest under %d RPM."),QuietRPM47);
    const auto Sale53=Runs37.Shipment53(Sim);
    const int Turn50=Sale53.Turn;
    const int Stars50=Sale53.Stars;
    const auto Quality50=static_cast<Vectra::FRunBook37::EQuality40>(Runs37.LastState40);
    const bool JaeMiss50=Jae50 && Run.Passed && Turn50>0 && Turn50<Sim.TurnGoal41(Sim.JobIndex());
    Text(Run.Passed && !Certified46 ? FString(UTF8_TO_TCHAR(Sale53.Advice)) :
        JaeMiss50 && Spec.MemoryGB==4 ? TEXT("4 GB limits this turn. Consider more VRAM next time.") :
        JaeMiss50 ? TEXT("Turn below goal. Try a faster tune, then retest.") :
        Jules47 ? GoalResult47 : Better40 || (CompareLast40 && Repair40) ? Recovery40 :
        Throttle40 ? TEXT("Throttling costs stability and load bonuses. Try stock.") :
        Run.Passed && Spec.MemoryGB<8 ? FString::Printf(TEXT("$%d base + $%d craft. Load awards start at 8 GB."),Run.Net-Run.Premium,Run.Premium) :
        Hairpin && !Run.Challenge ? TurnGoal37 :
        Run.Passed ? TEXT("Stand up, then lift the card at the mat.") : TEXT("Adjust tuning or inspect your build."),
        346,818,16,(Run.Passed && !Certified46) || JaeMiss50 ? WarnAmber : Jules47 ? (QuietMet47 ? Signal : WarnAmber) : GlassMicro,0,false,514);
    if(Run.Passed)
    {
        const char* Reason46=Vectra::FRunBook37::StabilityBlock46(Run.Defects,true,Runs37.Marks40,true,Quality50);
        const FString StarsLine50=Jae50 && Turn50 ?
            FString::Printf(TEXT("Jae %d/5   /   Turn %d of %d FPS"),Stars50,Turn50,Sim.TurnGoal41(Sim.JobIndex())) :
            FString::Printf(TEXT("$%d pickup   /   $%d net   /   %d/5 est."),Sale53.Pickup,Sale53.Net(),Stars50);
        const FString Award50=Certified46 ? FString::Printf(TEXT("Automatic stability +$%d included"),Vectra::Craft::Value(Vectra::Craft::Stable)) :
            FString::Printf(TEXT("No $%d stability   /   %s"),Vectra::Craft::Value(Vectra::Craft::Stable),Reason46 ? UTF8_TO_TCHAR(Reason46) : TEXT("Retest to certify"));
        Text(StarsLine50+TEXT("   /   ")+Award50,346,837,14,Certified46 && !JaeMiss50 ? Signal : WarnAmber,0,true,689);
    }
    if (!Pinned)
    {
        const bool PinHot=Over(872,780,148,40);
        Round(872,780,148,40,6,PinHot ? Swatch(0x222A33) : GlassWell);
        const float PKW=KeyPill(Walker->Bindings.RelayLabel(EKeys::M),882,789,22.f,false,PinHot);
        Text(CompareTrace ? TEXT("Re-Pin") : TEXT("Pin Run"),890+PKW,791,15,PinHot ? HoverLime : ReadoutWhite,0,true,84);
        if(Pressed(EKeys::M) || (PinHot && Click))
        {
            if(RequestMat(EMatOp::Pin)) Cue(Vectra::UiPin);
            else if(Sim.Mount(Revision,true)) { Pin37(); Cue(Vectra::UiPin); }
        }
    }
    else
    {
        Round(872,780,148,40,6,FMath::Lerp(GlassWell,Signal,0.12f));
        MicroLabel(TEXT("PINNED"),946,794,Signal,.5f,12.f);
    }
}
if(!Live)
{
    const bool RunHot=CanRun && Over(1044,776,264,48);
    const bool PrimaryRun37=CanRun && !HighlightBench;
    Round(1044,776,264,48,7,PrimaryRun37 ? (RunHot ? HoverLime : Signal) : (RunHot ? Swatch(0x222A33) : GlassWell));
    if (PrimaryRun37) Box(1052,776,248,1,FLinearColor(1,1,1,0.35f));
    const float SKW=KeyPill(RunLabel54.ToUpper(),1056,788,24.f,PrimaryRun37,RunHot);
    const FString RunLbl=GuestMat() ? TEXT("Ask Host to Run") :
        !CanRun ? TEXT("Check rig") : PreTestReady ? TEXT("POWER ON") : TEXT("Re-Run Relay");
    Text(RunLbl,1066+SKW,791,17,PrimaryRun37 ? GlassBase : CanRun ? ReadoutWhite : GlassMicro,0,true,175);
    if (CanRun && ((Click && RunHot) || Pressed(EKeys::SpaceBar)))
    {
        TuningDragSlider=INDEX_NONE;
        if (RequestMat(EMatOp::Test)) Cue(Vectra::UiConfirm);
        else if (Sim.StartBenchmark(Revision))
        {
            ResetBenchFailure();
            LastTestedTuning=ActiveTuning;
            ArmRelay37();
            CoopBot.bBuiltWithBot=CoopBot.bActive;
            // Physical rocker feedback is emitted once by ArmRelay37.
        }
    }
}

const bool StandHot37=Over(1324,776,172,48);
Round(1324,776,172,48,7,StandHot37 ? Swatch(0x222A33) : GlassWell);
Box(1332,776,156,1,GlassSpec.CopyWithNewOpacity(0.55f));
const float EKW=KeyPill(TEXT("ESC"),1336,788,24.f,false,false);
Text(TEXT("Stand Up"),1346+EKW,791,17,StandHot37 ? HoverLime : ReadoutWhite,0,true,100);
if(Click && StandHot37) { TuningDragSlider=INDEX_NONE; if(!RequestMat(EMatOp::Stand)) SetView(EView::Walk); }
return;
