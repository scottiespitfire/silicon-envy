// Seated camera, 43.2 x 24.3 cm display. Every chart and current value is
// sampled from the same repeatable workload as the small screen in the room.
const auto& Spec=Lab.Board();
const bool Live=Sim.IsRunning();
const bool Ready=Sim.HasResult();
if (!Live && !Ready) { SetView(EView::Lab); return; }
const float P=Live?Sim.Progress():1.f;
const float Duration=Vectra::FCompanySimulation::BenchmarkSeconds;
const bool Pinned=Order.HasReference() && Order.Reference().MemoryGB==Spec.MemoryGB;
const bool CompareTrace=Order.HasReference() && !Pinned;
// Keep the secondary reading distinct by dash pattern as well as color.
const FLinearColor Shade=FMath::Lerp(SurfaceUI,Signal,.05f);
const FLinearColor TraceFill=FMath::Lerp(Graphite,Signal,.10f);
const auto Line=[&](float X,float Y,float X1,float Y1,FLinearColor C,float W=1.5f){
    DrawLine(Left+X*Scale,Top+Y*Scale,Left+X1*Scale,Top+Y1*Scale,C,W*Scale);
};
const auto Mark=[&](float X,float Y,float R,FLinearColor C){
    Round(X-R,Y-R,2*R,2*R,R,C);
};
Box(80,45,1440,810,Graphite);
Box(80,45,1440,81,SurfaceUI);
for(int I=0;I<3;++I) Line(123+I*10,97,136+I*10,74,I==1?ReadoutWhite:Signal,6);
Text(TEXT("Relay"),179,69,31,ReadoutWhite,0,true);
Box(280,70,1,30,Hairline);
Text(TEXT("Simulated card test"),305,73,25,ReadoutWhite,0,true,247);
const bool LogsHot=Over(1261,136,231,48);
Round(1261,136,231,48,5,LogsHot?Hairline:SurfaceUI);
Readout(TEXT("H"),1286,149,20,LogsHot?HoverLime:Signal);
Text(TEXT("Test history"),1388,148,21,LogsHot?HoverLime:White,.5f,true);
if ((LogsHot && Click) || Pressed(EKeys::H))
{
    bTestLog=true;
    LogLayout=Sim.WasTested(Lab.Selection()) || Sim.Tier()==0 ? Lab.Selection() : Sim.Tier()-1;
    Cue(Vectra::UiOpen);
    return;
}
Text(FString(UTF8_TO_TCHAR(Sim.Brand().Models[Lab.Selection()]))+TEXT("  /  ")+GB(Spec.MemoryGB),1292,74,22,ReadoutWhite,1,true,205);
Round(1323,65,151,40,8,Shade);
Mark(1345,85,9,TraceFill);
Mark(1345,85,4.5f,Signal);
Readout(Live?TEXT("LIVE"):TEXT("COMPLETE"),1364,75,20,Signal);
Box(80,125,1440,1,Hairline);
Box(1052,126,1,615,Hairline);

// Select a channel with the mouse or arrows. Keep axes and units stable
// across designs, even when a new run has only a few samples.
using FReading=Vectra::FBenchReading;
struct FChannel { const TCHAR* Label; const TCHAR* Unit; float Ceiling; float FReading::* Field; };
const FChannel Channels[]={
    {TEXT("Board power"),TEXT("W"),400,&FReading::Watts},
    {TEXT("GPU temperature"),TEXT("\u00B0C"),90,&FReading::Celsius},
    {TEXT("Frame rate"),TEXT("FPS"),180,&FReading::FPS},
    {TEXT("GPU load"),TEXT("%"),100,&FReading::Usage},
    {TEXT("Core clock"),TEXT("MHz"),3000,&FReading::ClockMHz},
    {TEXT("Fan speed"),TEXT("RPM"),3000,&FReading::FanRPM},
    {TEXT("VRAM in use"),TEXT("GB"),32,&FReading::VRAMGB}
};
constexpr int32 Count=UE_ARRAY_COUNT(Channels);
if (Pressed(EKeys::Down) || Pressed(EKeys::Right)) PlotIndex=(PlotIndex+1)%Count;
if (Pressed(EKeys::Up) || Pressed(EKeys::Left)) PlotIndex=(PlotIndex+Count-1)%Count;
for (int32 I=0;I<Count;++I)
    if (Click && Over(1075,194+I*75.f,419,66)) PlotIndex=I;
const auto& Plot=Channels[PlotIndex];
const auto Value=[](float N,int32 Index){
    return Index==6 || Index==1 ? FString::Printf(TEXT("%.1f"),N) : Digits(FMath::RoundToInt(N));
};
constexpr float X=190.f,Y=277.f,W=810.f,H=270.f;
// Keep the live readout moving even if the cursor rests on the graph.
const bool InspectTrace=!Live && Over(X,Y,W,H);
const float At=InspectTrace?FMath::Clamp((MX-X)/W,0.f,P):P;
const bool CanTune=Sim.JobIndex()>=1;
const Vectra::FGpuTuning BenchTune=CanTune ? ActiveTuning : Vectra::FGpuTuning::Stock();
const auto TunedAt=Vectra::ReadBenchmarkTuned(Spec,At,BenchTune);
const auto Reading=TunedAt.Reading;
// Keep these board readings on the same sample as the selected trace.
const auto Gauge=[&](float Center,const TCHAR* Label,int32 Index,bool Warn=false)
{
    const auto& Ch=Channels[Index];
    Readout(Label,Center,60,16,MutedUI,.5f);
    Readout(Value(Reading.*Ch.Field,Index)+TEXT(" ")+Ch.Unit,Center,84,22,Warn ? WarnAmber : ReadoutWhite,.5f);
};
for (float Divider : {566.f,722.f,878.f,1034.f}) Box(Divider,65,1,40,Hairline);
Gauge(644,TEXT("BOARD POWER"),0,TunedAt.Metrics.PowerUnstable);
Gauge(800,TEXT("GPU TEMP"),1,TunedAt.Metrics.ThermalThrottle);
Gauge(956,TEXT("CORE CLOCK"),4,TunedAt.Metrics.PowerUnstable);
const auto ScreenY=[&](float N){ return Y+H*(1.f-FMath::Clamp(N/Plot.Ceiling,0.f,1.f)); };
const auto Sample=[&](float T){return Vectra::ReadBenchmark(Spec,T,BenchTune).*Plot.Field;};
Text(Plot.Label,126,155,28,ReadoutWhite,0,true);
const FString Unit=FString(TEXT(" "))+Plot.Unit;
Readout(Value(Reading.*Plot.Field,PlotIndex)+Unit,123,191,55,Signal);
Box(815,164,1,66,Hairline);
Readout(InspectTrace?TEXT("CURSOR"):Live?TEXT("ELAPSED"):TEXT("DURATION"),1001,164,17,MutedUI,1);
Readout(FString::Printf(TEXT("%.2f s"),At*Duration),1001,194,32,ReadoutWhite,1);

// A filled time series, with absolute vertical scale and uniform 2 s divisions.
constexpr int32 Samples=270;
float Track[Samples+1];
int32 Last=FMath::Clamp(FMath::CeilToInt(P*Samples),0,Samples);
float MaxSample=0.f;
for (int32 I=0;I<=Last;++I)
{
    const float T=FMath::Min(I/float(Samples),P);
    const float N=Sample(T);
    Track[I]=ScreenY(N);
    MaxSample=FMath::Max(MaxSample,N);
    // Leave a fine gap between pairs of sample columns. A partial final
    // column stops at the live marker, even between sampling intervals.
    if (I>0 && (I%2==0 || I==Last))
    {
        const int32 Start=I%2==0 ? I-2 : I-1;
        const float XP=X+Start*(W/Samples);
        const float TopY=FMath::Max3(Track[Start],Track[I-1],Track[I])+2.f;
        const float Span=X+T*W-XP;
        if (Span>1.f && TopY<Y+H)
            Box(XP,TopY,Span-1.f,Y+H-TopY,TraceFill);
    }
}
for(int32 I=0;I<=4;++I)
{
    const float V=Y+I*.25f*H;
    Box(X,V,W,1,Hairline);
    Readout(Value(Plot.Ceiling*(1-I*.25f),PlotIndex),174,V-9,18,MutedUI,1);
}
for(int32 I=0;I<=6;++I)
{
    const float U=X+W*I/6.f;
    for (float V=Y;V<Y+H;V+=9.f) Box(U,V,1.25f,3,Hairline);
    Readout(FString::FromInt(2*I)+TEXT("s"),U,562,18,MutedUI,.5f);
}
// A different pinned board appears as a dashed line at identical elapsed
// times and on the same scale. Never show a future sample during a run.
if (CompareTrace)
{
    const auto& Reference=Order.Reference();
    const auto Ref=[&](float T){return Vectra::ReadBenchmark(Reference,T).*Plot.Field;};
    for(int32 I=0;I<Last;I+=5)
    {
        const float A=I/float(Samples), D=FMath::Min(P,(I+3)/float(Samples));
        Line(X+A*W,ScreenY(Ref(A)),X+D*W,ScreenY(Ref(D)),ReadoutWhite,1.8f);
    }
    Box(590,164,1,66,Hairline);
    for (int32 I=0;I<3;++I) Line(398+12*I,173,405+12*I,173,ReadoutWhite,2.f);
    Readout(TEXT("PIN  ")+GB(Reference.MemoryGB),556,164,17,ReadoutWhite,1);
    Readout(Value(Ref(At),PlotIndex)+Unit,556,197,26,ReadoutWhite,1);
}
Readout(TEXT("PEAK"),779,164,17,MutedUI,1);
Readout(Value(MaxSample,PlotIndex)+Unit,779,197,26,ReadoutWhite,1);
for(int32 I=1;I<=Last;++I)
    Line(X+(I-1)*(W/Samples),Track[I-1],X+W*FMath::Min(P,I/float(Samples)),Track[I],Signal,2.7f);
const float Needle=X+At*W, Level=ScreenY(Reading.*Plot.Field);
if (InspectTrace)
{
    for (float U=X;U<X+W;U+=9.f) Box(U,Level,3,1,MutedUI);
    for (float V=Y;V<Y+H;V+=9.f) Box(Needle,V,1,4,MutedUI);
}
else if (Live) Box(Needle,Y,1,H,MutedUI);
Mark(Needle,Level,11,Signal.CopyWithNewOpacity(.15f));
Mark(Needle,Level,7,Graphite); Mark(Needle,Level,4.5f,Signal);

if (CoopBot.bActive && CoopBot.bBuiltWithBot && !Live && Sim.MeetsSpec() && Vectra::ReadBenchmarkTuned(Spec,1.f,CanTune ? ActiveTuning : Vectra::FGpuTuning::Stock()).PassedSpec)
{
    Round(1075,136,176,48,5,FLinearColor(.08f,.18f,.12f,1.f));
    Readout(FString(TEXT("CO-OP  "))+FString(Vectra::FCoopBot::CastName(CoopBot.StyleId)).ToUpper(),1163,144,11,Signal,.5f);
    Readout(TEXT("BUILT TOGETHER"),1163,163,10,ReadoutWhite,.5f);
}
else
    Readout(InspectTrace?TEXT("SAMPLE"):Live?TEXT("TELEMETRY"):TEXT("FINAL SAMPLE"),1090,151,18,MutedUI);
for (int32 I=0;I<Count;++I)
{
    const auto& Ch=Channels[I];
    const float Row=194+I*75.f;
    const bool Active=I==PlotIndex, Hover=Over(1075,Row,419,66);
    const FLinearColor Accent=Hover ? HoverLime : Signal;
    Round(1075,Row,419,66,7,Active?Shade:Hover?Hairline:SurfaceUI);
    if (Active) Box(1075,Row+10,3,46,Accent);
    Text(Ch.Label,1093,Row+22,21,Active || Hover ? Accent : ReadoutWhite,0,Active,164);
    const auto MiniY=[&](float T){ return Row+46-38*(Vectra::ReadBenchmark(Spec,T,BenchTune).*Ch.Field)/Ch.Ceiling; };
    float Prev=MiniY(0.f);
    for (int32 J=1;J<=36;++J)
    {
        const float T0=(J-1)/36.f;
        if (T0>=P) break;
        const float T=FMath::Min(P,J/36.f), NextY=MiniY(T);
        Line(1265+76*T0,Prev,1265+76*T,NextY,Active || Hover ? Accent : MutedUI,1.6f);
        Prev=NextY;
    }
    if (Active || InspectTrace)
        Mark(1265+76*At,MiniY(At),3.f,Active || Hover ? Accent : ReadoutWhite);
    Readout(Value(Reading.*Ch.Field,I)+TEXT(" ")+Ch.Unit,1477,Row+22,21,Active || Hover ? Accent : ReadoutWhite,1);
}
Box(127,604,874,1,Hairline);
if (Live)
{
    const TCHAR* Phase=P<Vectra::BenchFlightStart ? TEXT("Warm-up") :
        P<Vectra::BenchPeakStart ? TEXT("City fly-through") : TEXT("Peak load");
    // A compact original procedural city preview. Advance its perspective
    // with simulated time, freeze the illustration when motion is reduced.
    const float Travel=bReducedMotion ? .3f : P;
    const FLinearColor CityLight(.13f,.77f,.66f), Street(.047f,.064f,.081f);
    const float CX=217.f, Horizon=645.f;
    Box(126,615,182,105,FLinearColor(.021f,.089f,.121f));
    for (int I=0;I<8;++I)
        Box(126,615+I*4,182,4,FLinearColor(.034f+.009f*I,.075f+.012f*I,.14f+.018f*I));
    Mark(CX+12,635,9,FLinearColor(1.f,.61f,.27f));
    for (int I=0;I<26;++I)
    {
        const int Ht=4+((I*47+I*I)%17);
        Box(126+I*7,Horizon-Ht,7,Ht+1,FLinearColor(.019f,.049f,.08f));
    }
    Box(126,Horizon,182,75,FLinearColor(.012f,.027f,.044f));
    for (int I=-2;I<=2;++I)
        Line(CX+I*3,Horizon,CX+I*35,719,I==0 ? Signal : CityLight,I==0 ? 1.2f : 1.8f);
    for (int I=0;I<9;++I)
    {
        const float Depth=FMath::Square((I+FMath::Frac(Travel*18.f))/9.f);
        const float Span=5+Depth*82;
        Box(CX-Span,Horizon+Depth*73,2*Span,1.4f,Street);
    }
    for (int Side : {-1,1})
        for (int I=0;I<8;++I)
        {
            const float T=(I+FMath::Frac(Travel*10.f))/8.f;
            const float Depth=T*T;
            const float Width=6.f+Depth*12.f;
            const float WallX=CX+Side*(7+Depth*65)-(Side==-1 ? Width : 0.f);
            const float Ground=Horizon+Depth*61;
            const float Height=8.f+Depth*49.f+T*(Side>0 ? 9.f : 4.f);
            Box(WallX,Ground-Height,Width,Height,FLinearColor(.016f,.037f,.059f));
            Box(WallX,Ground-Height,Width,1.2f,CityLight);
            for (int J=1;J<=4;++J)
                Box(WallX+Width*.17f,Ground-Height+J*Height*.18f,Width*.48f,1.1f,
                    J==2 ? FLinearColor(.94f,.52f,.16f) : FLinearColor(.11f,.34f,.43f));
        }
    Text(Phase,337,625,27,ReadoutWhite,0,true);
    if (Mode && Mode->bBotBenchAssist)
        Readout(TEXT("+25%  BENCH HELPER"),760,630,15,Signal,1);
    Readout(Value(Reading.FPS,2)+TEXT(" FPS    ")+Value(Reading.Celsius,1)+TEXT(" \u00B0C    ")+
        Value(Reading.FanRPM,5)+TEXT(" RPM"),337,664,20,MutedUI);
    Readout(FString::Printf(TEXT("%d%%"),FMath::FloorToInt(P*100)),1001,627,24,Signal,1);
    Box(337,706,663,6,Hairline); Box(337,706,663*P,6,Signal);
    for (float T : {Vectra::BenchFlightStart,Vectra::BenchPeakStart}) Box(335+663*T,704,4,10,Graphite);
}
else
{
    // Keep this comparison fixed at the end of both runs, even when the
    // pointer is inspecting another instant in the chart. Layout estimates
    // use each design's own parts, never the active order's paid basket.
    const VectraUI::FStudioUI ResultUI(Canvas,Left,Top,Scale);
    const auto ResultLine=[&](float MidY,FLinearColor Tint,const FString& Label,const FString& Points,
                              const FString& Power,const FString& Temp,const FString& PartsText,
                              const FString& NetText,bool Heading=false)
    {
        const float Size=Heading ? 17.f : 20.f;
        const int32 Weight=Heading ? 600 : 500;
        ResultUI.Type(Label,126,MidY,Size,Tint,600,0,106);
        ResultUI.Type(Points,333,MidY,Size,Tint,Weight,1,94);
        ResultUI.Type(Power,412,MidY,Size,Tint,Weight,1,74);
        ResultUI.Type(Temp,507,MidY,Size,Tint,Weight,1,89);
        ResultUI.Type(PartsText,594,MidY,Size,Tint,Weight,1,81);
        ResultUI.Type(NetText,692,MidY,Size,Tint,Weight,1,91);
    };
    ResultLine(622,StudioMuted,FString::Printf(TEXT("END %.0f s"),Duration),
               TEXT("SCORE"),TEXT("POWER"),TEXT("TEMP"),TEXT("PARTS"),TEXT("EST NET"),true);
    const auto ResultRow=[&](const FString& Label,float V,const Vectra::FBoardSpec& LayoutSpec,FLinearColor Tint,bool bStock=false)
    {
        const auto EndT=Vectra::ReadBenchmarkTuned(LayoutSpec,1.f,bStock ? Vectra::FGpuTuning::Stock() : BenchTune);
        const auto& End=EndT.Reading;
        ResultLine(V,Tint,Label,Digits(EndT.Metrics.TunedScore)+TEXT(" pts"),Value(End.Watts,0)+TEXT(" W"),
                   Value(End.Celsius,1)+TEXT(" \u00B0C"),Money(LayoutSpec.CostUSD),
                   Money(FTerms::Profit(LayoutSpec)));
        return EndT;
    };
    const auto NowEndT=ResultRow(TEXT("Now ")+GB(Spec.MemoryGB),652,Spec,StudioWhite);
    const auto NowEnd=NowEndT.Reading;
    // Record personal records & optional customer bonus challenges ONCE per completed benchmark run!
    if (CanTune && !GuestMat())
    {
        if (bEvalPendingAfterRun)
        {
            bEvalPendingAfterRun=false;
            const auto FlyT=Vectra::ReadBenchmarkTuned(Spec,Vectra::BenchFlightStart+.25f,LastTestedTuning);
            const auto PeakT=Vectra::ReadBenchmarkTuned(Spec,1.f,LastTestedTuning);
            if (PeakT.PassedSpec && Sim.MeetsSpec())
            {
                LastPassingTuning=LastTestedTuning;
                HasLastPassing=true;
                const uint8 Broken=PersonalRecords.TryUpdate(Sim.JobIndex(),FlyT.Reading.FPS,FlyT.Metrics.EfficiencyFPSW,PeakT.Metrics.NoiseDBA,Sim.ProjectedProfit(Lab.Selection()));
                const auto Chall=Vectra::ChallengeForJob(Sim.JobIndex());
                const bool GotBonus=Chall.bActive && ((PersonalRecords.ChallengeFlags & (1u<<Sim.JobIndex()))==0) &&
                    Vectra::EvaluateChallenge(Sim.JobIndex(),FlyT,PeakT);
                if (GotBonus)
                {
                    PersonalRecords.ChallengeFlags|=uint8(1u<<Sim.JobIndex());
                    PersonalRecords.Badges|=uint8(1u<<Chall.BadgeBit);
                    const int32 Room=165-Sim.TuningBonusSpent();
                    const int32 PayAmt=FMath::Min(Chall.BonusUSD,Room);
                    if (PayAmt>0 && Sim.CreditTuningBonus(PayAmt,Sim.Revision()))
                    {
                        BonusEarnedUSD=uint16(FMath::Min<int32>(165,BonusEarnedUSD+PayAmt));
                        ShowToast(FString::Printf(TEXT("BONUS: %s (+$%d paid to cash)!"),Chall.Title,PayAmt),4.0f);
                        if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPaid);
                    }
                    else
                    {
                        ShowToast(FString::Printf(TEXT("CHALLENGE MET: %s (bonus cap reached)"),Chall.Title),3.6f);
                        if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiReady);
                    }
                    if (CoopBot.bActive) CoopBot.TriggerWave(GetWorld()->GetTimeSeconds(),true);
                }
                else if (Broken)
                {
                    ShowToast(FString::Printf(TEXT("NEW RECORD: %.1f FPS  •  %.2f FPS/W  •  %.1f dBA!"),
                        FlyT.Reading.FPS,FlyT.Metrics.EfficiencyFPSW,PeakT.Metrics.NoiseDBA),3.6f);
                    if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiReady);
                    if (CoopBot.bActive) CoopBot.TriggerWave(GetWorld()->GetTimeSeconds(),true);
                }
                SaveProgress(true);
            }
        }
        // Compact interactive Tuning Lab strip right above bottom action bar!
        const bool Dirty=!ActiveTuning.IsStock() && (!HasLastPassing || !(ActiveTuning==LastPassingTuning));
        const bool HostTune=!GuestMat();
        const float TY=568.f;
        Round(124,TY,876,34,5,FLinearColor(.04f,.075f,.065f,.94f));
        const auto StepBtn=[&](float BX,const TCHAR* Label,bool Hot)
        {
            Round(BX,TY+4,24,26,4,Hot && HostTune ? Signal : Hairline);
            ResultUI.Type(Label,BX+12,TY+17,16,Hot && HostTune ? Ink : StudioWhite,700,.5f);
        };
        auto TuneChanged=false;
        ResultUI.Type(FString::Printf(TEXT("CLK %+d"),BenchTune.ClockOffsetMHz()),130,TY+17,12.5f,StudioWhite,600);
        const bool ClkDn=HostTune && Over(204,TY+4,24,26), ClkUp=HostTune && Over(231,TY+4,24,26);
        StepBtn(204,TEXT("-"),ClkDn); StepBtn(231,TEXT("+"),ClkUp);
        if (Click && ClkDn && ActiveTuning.ClockOffsetSteps>-4) { --ActiveTuning.ClockOffsetSteps; TuneChanged=true; }
        if (Click && ClkUp && ActiveTuning.ClockOffsetSteps<6)  { ++ActiveTuning.ClockOffsetSteps; TuneChanged=true; }

        ResultUI.Type(FString::Printf(TEXT("PL %d%%"),BenchTune.PowerLimitPct),263,TY+17,12.5f,StudioWhite,600);
        const bool PlDn=HostTune && Over(326,TY+4,24,26), PlUp=HostTune && Over(353,TY+4,24,26);
        StepBtn(326,TEXT("-"),PlDn); StepBtn(353,TEXT("+"),PlUp);
        if (Click && PlDn && ActiveTuning.PowerLimitPct>75)  { ActiveTuning.PowerLimitPct-=5; TuneChanged=true; }
        if (Click && PlUp && ActiveTuning.PowerLimitPct<115) { ActiveTuning.PowerLimitPct+=5; TuneChanged=true; }

        ResultUI.Type(FString::Printf(TEXT("FAN %+d%%"),BenchTune.FanBiasPct()),385,TY+17,12.5f,StudioWhite,600);
        const bool FnDn=HostTune && Over(456,TY+4,24,26), FnUp=HostTune && Over(483,TY+4,24,26);
        StepBtn(456,TEXT("-"),FnDn); StepBtn(483,TEXT("+"),FnUp);
        if (Click && FnDn && ActiveTuning.FanCurveSteps>-3) { --ActiveTuning.FanCurveSteps; TuneChanged=true; }
        if (Click && FnUp && ActiveTuning.FanCurveSteps<4)  { ++ActiveTuning.FanCurveSteps; TuneChanged=true; }

        const bool PasteHot=HostTune && Over(514,TY+4,78,26);
        Round(514,TY+4,78,26,4,ActiveTuning.Cooling ? Signal : SurfaceUI);
        ResultUI.Type(ActiveTuning.Cooling ? TEXT("HI-FLOW") : TEXT("STD PASTE"),553,TY+17,10.5f,ActiveTuning.Cooling ? Ink : StudioWhite,700,.5f);
        if (Click && PasteHot) { ActiveTuning.Cooling=1-ActiveTuning.Cooling; TuneChanged=true; }

        // One-click real tuning presets (replaces uncharged fake BINNED -$35 bypass).
        static const Vectra::FGpuTuning TunePresets[4]={{0,100,0,0},{3,95,-1,1},{3,95,-3,1},{6,115,3,1}};
        static const TCHAR* TunePresetNames[4]={TEXT("STOCK"),TEXT("ECO"),TEXT("QUIET"),TEXT("OC")};
        int32 PresetIdx=0;
        for (int32 PreIdx=0; PreIdx<4; ++PreIdx) if (ActiveTuning==TunePresets[PreIdx]) PresetIdx=PreIdx;
        const bool PreHot=HostTune && Over(598,TY+4,80,26);
        Round(598,TY+4,80,26,4,PresetIdx==0 ? SurfaceUI : FLinearColor(.16f,.42f,.58f,1.f));
        ResultUI.Type(FString::Printf(TEXT("P: %s"),TunePresetNames[PresetIdx]),638,TY+17,10.5f,StudioWhite,700,.5f);
        if (Click && PreHot)
        {
            const int32 NextPreset=(PresetIdx+1)%4;
            ActiveTuning=TunePresets[NextPreset];
            TuneChanged=true;
            ShowToast(FString::Printf(TEXT("Preset: %s (%+d MHz, PL %d%%, FAN %+d%%)"),
                TunePresetNames[NextPreset],ActiveTuning.ClockOffsetMHz(),ActiveTuning.PowerLimitPct,ActiveTuning.FanBiasPct()),2.4f);
        }

        const auto LivePeak=Vectra::ReadBenchmarkTuned(Spec,1.f,BenchTune);
        const auto EffCol=LivePeak.Metrics.PowerUnstable ? WarnAmber : Signal;
        ResultUI.Type(FString::Printf(TEXT("%.2fF/W %.1fdB"),LivePeak.Metrics.EfficiencyFPSW,LivePeak.Metrics.NoiseDBA),686,TY+17,11.5f,EffCol,600,0,132);
        if (Dirty && HostTune)
        {
            const bool RbHot=Over(834,TY+4,160,26);
            Round(834,TY+4,160,26,4,RbHot ? Signal : WarnAmber);
            ResultUI.Type(HasLastPassing ? TEXT("R  ROLLBACK") : TEXT("R  RESET STOCK"),914,TY+17,11.5f,Ink,700,.5f);
            if ((Click && RbHot) || Pressed(EKeys::R))
            {
                ActiveTuning=HasLastPassing ? LastPassingTuning : Vectra::FGpuTuning::Stock();
                TuneChanged=true;
                ShowToast(HasLastPassing ? TEXT("Restored last passing configuration!") : TEXT("Reset to stock settings!"),2.4f);
            }
        }
        else if (const auto Chall=Vectra::ChallengeForJob(Sim.JobIndex()); Chall.bActive)
        {
            const bool Won=(PersonalRecords.ChallengeFlags & (1u<<Sim.JobIndex()))!=0;
            Round(826,TY+4,168,26,4,Won ? FLinearColor(.12f,.30f,.18f,1.f) : FLinearColor(.24f,.19f,.06f,1.f));
            ResultUI.Type(Won ? FString::Printf(TEXT("BONUS PAID +$%d"),Chall.BonusUSD) :
                                FString::Printf(TEXT("%s +$%d"),Chall.GoalText,Chall.BonusUSD),
                          910,TY+17,10.5f,Won ? Signal : FLinearColor(.98f,.84f,.34f,1.f),700,.5f,160);
        }
        if (TuneChanged)
        {
            if (Vectra::ReadBenchmarkTuned(Spec,1.f,ActiveTuning).Metrics.PowerUnstable) Cue(Vectra::UiMiss);
            else Cue(Vectra::UiAdjust);
            SaveProgress(true);
        }
        // Instant Re-Run button gated on host authority + physical assembly state!
        const bool CanReRun=IsSecured() && (bRigConnected || bRiserSeated);
        const bool ReRunHot=CanReRun && Over(713,692,287,42);
        Round(713,692,287,42,5,ReRunHot ? Signal : FLinearColor(.10f,.18f,.14f,1.f));
        ResultUI.Type(GuestMat() ? TEXT("Space  Ask host to run") : TEXT("Space  Re-run tuned test"),
                      856,713,17,ReRunHot ? Ink : CanReRun ? Signal : StudioMuted,700,.5f,265);
        if (CanReRun && ((Click && ReRunHot) || Pressed(EKeys::SpaceBar)))
        {
            if (RequestMat(EMatOp::Test)) Cue(Vectra::UiConfirm);
            else if (Sim.StartBenchmark(Revision))
            {
                LastTestedTuning=ActiveTuning;
                bEvalPendingAfterRun=true;
                CoopBot.bBuiltWithBot=CoopBot.bActive;
                Cue(Vectra::UiConfirm);
            }
        }
    }
    if (CompareTrace)
    {
        const auto& Ref=Order.Reference();
        const auto PinEndT=ResultRow(TEXT("Pin ")+GB(Ref.MemoryGB),682,Ref,StudioMuted,true);
        const auto PinEnd=PinEndT.Reading;
        // Subtract the displayed readings to avoid a one-unit rounding mismatch.
        const int32 Watts=FMath::RoundToInt(NowEnd.Watts)-FMath::RoundToInt(PinEnd.Watts);
        const int32 Tenths=FMath::RoundToInt(NowEnd.Celsius*10.f)-FMath::RoundToInt(PinEnd.Celsius*10.f);
        const auto ChangeUSD=[](int32 Amount)
        {
            return FString(Amount<0 ? TEXT("-") : Amount>0 ? TEXT("+") : TEXT(""))+Money(FMath::Abs(Amount));
        };
        ResultLine(714,StudioWhite,TEXT("Change"),Signed(NowEndT.Metrics.TunedScore-PinEndT.Metrics.TunedScore)+TEXT(" pts"),
                   Signed(Watts)+TEXT(" W"),FString::Printf(TEXT("%+.1f \u00B0C"),Tenths*.1f),
                   ChangeUSD(Spec.CostUSD-Ref.CostUSD),ChangeUSD(FTerms::Profit(Spec)-FTerms::Profit(Ref)));
    }
    else
    {
        ResultUI.Body(Pinned ? TEXT("This card is the reference.") : TEXT("No reference pinned."),
                      126,686,21,StudioMuted);
        ResultUI.Body(Sim.Tier()>0 ? TEXT("Compare completed layouts in Test history.") :
                      TEXT("Only one layout is available for this order."),126,714,19,StudioMuted,0,562);
    }
    if (!Pinned)
    {
        const bool PinHot=Over(713,626,287,58);
        Round(713,626,287,58,5,PinHot?Hairline:SurfaceUI);
        ResultUI.Type(CompareTrace ? TEXT("M   Replace pin") : TEXT("M   Pin for this order"),
                      856,655,20,PinHot?StudioLime:StudioWhite,600,.5f,265);
        if ((Pressed(EKeys::M) || (PinHot && Click)) && (RequestMat(EMatOp::Pin) || Sim.Mount(Revision))) Cue(Vectra::UiPin);
    }
    else ResultUI.Type(TEXT("Pinned for this order"),856,655,20,StudioLime,600,.5f,279);
    if (!CanTune) ResultUI.Body(TEXT("Net uses each layout's own offer."),856,709,19,StudioMuted,.5f,287);
}
Box(80,741,1440,114,SurfaceUI);
Box(80,741,1440,1,Hairline);
const bool BenchHot=Over(114,762,256,72);
Readout(TEXT("B"),127,786,22,BenchHot?HoverLime:Signal);
Text(TEXT("Assembly bench"),160,786,22,BenchHot?HoverLime:ReadoutWhite,0,true);
if (Live)
    Text(Sim.Starter() ? TEXT("Simulated workload    /    VX 10") : TEXT("Simulated workload    /    VX 90"),802,788,20,MutedUI,.5f);
else
{
    const bool TunedPass=Sim.MeetsSpec() && (!CanTune || Vectra::ReadBenchmarkTuned(Spec,1.f,BenchTune).PassedSpec);
    const bool UnstableOC=CanTune && Vectra::ReadBenchmarkTuned(Spec,1.f,BenchTune).Metrics.PowerUnstable;
    const FString Summary=TunedPass ?
        TEXT("Pass   /   ")+Money(FTerms::UnitPrice(Lab.LastScore()))+TEXT(" at pickup   -   ")+
        Money(Sim.CartTotal())+TEXT(" parts   =   ")+Money(Sim.ProjectedProfit(Lab.Selection()))+TEXT(" projected profit") :
        UnstableOC ? TEXT("Unstable overclock   /   Reduce clock or raise power limit (R rollback)") :
        TEXT("Below spec   /   No offer   /   Need ")+GB(Sim.BoardAt(Sim.Tier()).MemoryGB)+TEXT(" and ")+Digits(Sim.RequiredScore())+TEXT(" pts");
    Text(Summary,794,759,25,TunedPass?Signal:WarnAmber,.5f,true,830);
    Text(!IsSecured() ? TEXT("Your test is on file. Fasten the cooler at the workbench before packing.") :
        UnstableOC ? TEXT("Unstable overclock — press R to roll back or lower CLK before shipping.") :
        TunedPass ? TEXT("Esc to stand. Press ")+Walker->Bindings.Label(EKeys::E)+TEXT(" at the mat to lock the design and lift the card for packing.") :
        TEXT("Return to the assembly bench and test the requested layout."),
        794,800,22,ReadoutWhite,.5f,false,852);
}
Readout(TEXT("ESC"),1311,787,20,Signal);
Text(TEXT("Stand up"),1473,786,22,ReadoutWhite,1,true);
if (Pressed(EKeys::B) || (BenchHot && Click)) { Cue(Vectra::UiBack); SetView(EView::Lab); }
return;
