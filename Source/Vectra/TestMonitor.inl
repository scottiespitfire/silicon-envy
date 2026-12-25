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
const float P=Live ? Sim.Progress() : Failed ? FMath::Clamp(BenchFailProgress,0.05f,1.f) : 1.f;
const bool Pinned=Order.HasReference() && Order.Reference().MemoryGB==Spec.MemoryGB;
const bool CompareTrace=Order.HasReference() && !Pinned && !PreTestReady;
const FLinearColor TraceFill=FMath::Lerp(GlassBase,Signal,.11f);
const FLinearColor FailFill=FMath::Lerp(GlassBase,FaultRed,.15f);
const auto Line=[&](float X,float Y,float X1,float Y1,FLinearColor C,float W=1.5f){
    DrawLine(Left+X*Scale,Top+Y*Scale,Left+X1*Scale,Top+Y1*Scale,C,W*Scale);
};
const auto Mark=[&](float X,float Y,float R,FLinearColor C){
    Round(X-R,Y-R,2*R,2*R,R,C);
};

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
MicroLabel(TEXT("SIMULATED CARD TEST"),274,73,GlassMicro,0.f,12.f);

// Board spec pill + [H] History keycap + ONE unified status badge (no duplicate fault tags)
const FString BoardTag=FString(UTF8_TO_TCHAR(Sim.Brand().Models[ActiveDesign]))+TEXT("  \u2022  ")+GB(Spec.MemoryGB);
Round(948,60,168,38,6,GlassWell);
Text(BoardTag,1032,70,16,ReadoutWhite,.5f,true,154);

const bool LogsHot=Over(1128,60,192,38);
Round(1128,60,192,38,6,LogsHot ? Swatch(0x1E252D) : GlassWell);
Box(1134,60,180,1,LogsHot ? Signal.CopyWithNewOpacity(0.75f) : GlassSpec.CopyWithNewOpacity(0.5f));
const float HistKW=KeyPill(TEXT("H"),1138,67,23.f,false,LogsHot);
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
const FLinearColor BadgeCol=Failed || VrmScorched ? FaultRed : PreTestReady ? HoverLime : Signal;
const FLinearColor BadgeBg=Failed || VrmScorched ? FMath::Lerp(GlassWell,FaultRed,.18f) : FMath::Lerp(GlassWell,Signal,.10f);
const TCHAR* BadgeLabel=Live ? TEXT("LIVE") :
    bShortedState ? TEXT("SHORTED") :
    bScorchedState ? TEXT("SCORCHED") :
    Failed ? TEXT("CRASHED") :
    PreTestReady ? TEXT("PRE-TEST") : TEXT("COMPLETE");
Round(1332,60,164,38,6,BadgeBg);
Box(1338,60,152,1,BadgeCol.CopyWithNewOpacity(0.55f));
Mark(1354,79,7.5f,BadgeCol.CopyWithNewOpacity(0.22f));
Mark(1354,79,4.f,BadgeCol);
MicroLabel(BadgeLabel,1372,73,BadgeCol,0.f,12.5f);

// 7 telemetry channels (4 bold primary stat tiles + 3 compact secondary selector pills)
using FReading=Vectra::FBenchReading;
struct FChannel { const TCHAR* Label; const TCHAR* ShortLabel; const TCHAR* Unit; float Ceiling; float FReading::* Field; };
const FChannel Channels[]={
    {TEXT("BOARD POWER"),TEXT("POWER"),TEXT("W"),450,&FReading::Watts},
    {TEXT("GPU TEMP"),TEXT("GPU TEMP"),TEXT("\u00B0C"),110,&FReading::Celsius},
    {TEXT("FPS"),TEXT("FPS"),TEXT("FPS"),180,&FReading::FPS},
    {TEXT("GPU LOAD"),TEXT("LOAD"),TEXT("%"),100,&FReading::Usage},
    {TEXT("CORE CLOCK"),TEXT("CORE CLOCK"),TEXT("MHz"),3200,&FReading::ClockMHz},
    {TEXT("FAN SPEED"),TEXT("FAN SPEED"),TEXT("RPM"),3600,&FReading::FanRPM},
    {TEXT("VRAM IN USE"),TEXT("VRAM"),TEXT("GB"),32,&FReading::VRAMGB}
};
constexpr int32 Count=UE_ARRAY_COUNT(Channels);
if (Pressed(EKeys::Down) || Pressed(EKeys::Right)) PlotIndex=(PlotIndex+1)%Count;
if (Pressed(EKeys::Up) || Pressed(EKeys::Left)) PlotIndex=(PlotIndex+Count-1)%Count;

const auto Value=[](float N,int32 Index){
    return Index==6 || Index==1 ? FString::Printf(TEXT("%.1f"),N) : Digits(FMath::RoundToInt(N));
};

// -------------------------------------------------------------------------
// Left Top: Clean Telemetry Waveform Card (X=104..1024, Y=128..452)
// -------------------------------------------------------------------------
GlassPanel(104,128,920,324,Failed || VrmScorched ? FaultRed : Signal,false,true,0.96f);

constexpr float X=174.f, W=824.f;
const float Y=220.f, H=198.f;
const bool InspectTrace=!Live && Over(X,Y,W,H);
const float At=InspectTrace ? FMath::Clamp((MX-X)/W,0.f,P) : P;
const Vectra::FGpuTuning BenchTune=Live ? LastTestedTuning : ActiveTuning;
const auto TunedAt=Vectra::ReadBenchmarkTuned(Spec,At,BenchTune,SQ,TuneCfg,ActiveDef);
const auto Reading=TunedAt.Reading;
const auto& Plot=Channels[PlotIndex];

const auto ScreenY=[&](float N){ return Y+H*(1.f-FMath::Clamp(N/Plot.Ceiling,0.f,1.f)); };
const auto Sample=[&](float T){ return Vectra::ReadBenchmark(Spec,T,BenchTune,SQ,TuneCfg,ActiveDef).*Plot.Field; };

// Waveform header: Micro-label + Oversized Hero Numeral (42px Bold tabular) + Peak & Time wells
MicroLabel(Plot.Label,126,144,GlassMicro,0.f,12.f);
const FString Unit=FString(TEXT(" "))+Plot.Unit;
HeroNum(Value(Reading.*Plot.Field,PlotIndex)+Unit,126,162,42.f,Failed ? FaultRed : Signal);

// Sample the time series
constexpr int32 Samples=270;
float Track[Samples+1];
const int32 Last=FMath::Clamp(FMath::CeilToInt(P*Samples),0,Samples);
float MaxSample=0.f;
for (int32 I=0;I<=Last;++I)
{
    const float T=FMath::Min(I/float(Samples),P);
    const float N=Sample(T);
    Track[I]=ScreenY(N);
    MaxSample=FMath::Max(MaxSample,N);
}

// Recessed header mini-wells: [PIN] + PEAK + TIME (no duplicate LM SHORT fault spam)
if (CompareTrace)
{
    const auto& Reference=Order.Reference();
    const auto Ref=[&](float T){ return Vectra::ReadBenchmark(Reference,T).*Plot.Field; };
    MetricWell(556,142,140,56,6.f);
    MicroLabel(TEXT("PIN  ")+GB(Reference.MemoryGB),682,152,ReadoutWhite,1.f,11.f);
    Readout(Value(Ref(At),PlotIndex)+Unit,682,172,19,ReadoutWhite,1);
}
MetricWell(708,142,140,56,6.f);
MicroLabel(PreTestReady ? TEXT("EST PEAK") : TEXT("PEAK"),834,152,GlassMicro,1.f,11.f);
Readout(Value(MaxSample,PlotIndex)+Unit,834,172,19,ReadoutWhite,1);

MetricWell(860,142,140,56,6.f);
MicroLabel(InspectTrace ? TEXT("CURSOR") : PreTestReady ? TEXT("PREVIEW") : Live ? TEXT("ELAPSED") : Failed ? TEXT("FAULT AT") : TEXT("DURATION"),
    986,152,GlassMicro,1.f,11.f);
Readout(FString::Printf(TEXT("%.2f s"),At*Duration),986,172,19,Failed ? FaultRed : ReadoutWhite,1);

// Recessed waveform plot well
Round(X-4,Y-4,W+8,H+8,6,GlassBase);
for (int32 I=0;I<=Last;++I)
{
    const float T=FMath::Min(I/float(Samples),P);
    if (!PreTestReady && I>0 && (I%2==0 || I==Last))
    {
        const int32 Start=I%2==0 ? I-2 : I-1;
        const float XP=X+Start*(W/Samples);
        const float TopY=FMath::Max3(Track[Start],Track[I-1],Track[I])+2.f;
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
    const auto& Reference=Order.Reference();
    const auto Ref=[&](float T){ return Vectra::ReadBenchmark(Reference,T).*Plot.Field; };
    for(int32 I=0;I<Last;I+=5)
    {
        const float A=I/float(Samples), D=FMath::Min(P,(I+3)/float(Samples));
        Line(X+A*W,ScreenY(Ref(A)),X+D*W,ScreenY(Ref(D)),ReadoutWhite,1.8f);
    }
}
const FLinearColor TraceCol=Failed ? FaultRed : (PreTestReady ? Signal.CopyWithNewOpacity(.78f) : Signal);
for(int32 I=1;I<=Last;++I)
{
    if (PreTestReady && (I%4)==0) continue;
    Line(X+(I-1)*(W/Samples),Track[I-1],X+W*FMath::Min(P,I/float(Samples)),Track[I],TraceCol,2.5f);
}
const float Needle=X+At*W, Level=ScreenY(Reading.*Plot.Field);
if (InspectTrace)
{
    for (float U=X;U<X+W;U+=9.f) Box(U,Level,3,1,GlassMicro);
    for (float V=Y;V<Y+H;V+=9.f) Box(Needle,V,1,4,GlassMicro);
}
else if (Live) Box(Needle,Y,1,H,GlassMicro);
Mark(Needle,Level,11,TraceCol.CopyWithNewOpacity(.18f));
Mark(Needle,Level,6.5f,GlassBase); Mark(Needle,Level,4.f,TraceCol);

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
    HeroNum(Value(Reading.*Ch.Field,ChIdx),TX+18.f,TY+42.f,36.f,ValCol);
    MicroLabel(Ch.Unit,TX+18.f,TY+92.f,GlassMicro,0.f,11.5f);

    // Recessed sparkline well on right side of tile
    const float SX=TX+276.f, SY=TY+20.f, SW=158.f, SH=86.f;
    MetricWell(SX,SY,SW,SH,6.f);
    const auto MiniY=[&](float T){ return SY+SH-10.f-(SH-20.f)*FMath::Clamp((Vectra::ReadBenchmark(Spec,T,BenchTune,SQ,TuneCfg,ActiveDef).*Ch.Field)/Ch.Ceiling,0.f,1.f); };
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
    Readout(Value(Reading.*Ch.Field,ChIdx)+TEXT(" ")+Ch.Unit,PX+12,PY+23,16,Active ? Signal : ReadoutWhite);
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
        const uint32 TickHash=bCrashedBox ? 0x5A17u : uint32(FMath::FloorToInt(GetWorld()->GetTimeSeconds()*26.f));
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
if (Live)
{
    GlassPanel(104,468,920,260,Signal,true,true,0.96f);
    const TCHAR* Phase=P<Vectra::BenchFlightStart ? TEXT("Warm-Up") :
        P<Vectra::BenchPeakStart ? TEXT("City Fly-Through") : TEXT("Peak Load");
    DrawCityPreview(120,492,280,162,P,TunedAt.Metrics.ArtifactLevel,false,false,TunedAt.Metrics.ThermalThrottle);
    MicroLabel(TEXT("ACTIVE BENCHMARK PHASE"),424,494,GlassMicro,0.f,11.5f);
    Text(Phase,424,514,24,ReadoutWhite,0,true);
    if (TunedAt.Metrics.ArtifactLevel>0.15f)
        MicroLabel(TEXT("INSTABILITY DETECTED"),1004,494,FaultRed,1.f,12.f);
    else if (TunedAt.Metrics.ThermalThrottle)
        MicroLabel(TEXT("THERMAL THROTTLE"),1004,494,WarnAmber,1.f,12.f);
    else if (Mode && Mode->bBotBenchAssist)
        MicroLabel(TEXT("+25% BENCH HELPER"),1004,494,Signal,1.f,12.f);
    HeroNum(FString::Printf(TEXT("%d%%"),FMath::FloorToInt(P*100)),1004,512,38.f,Signal,1.f);
    SegBar(424,578,580,10,12,P,TunedAt.Metrics.ArtifactLevel>0.2f ? FaultRed : Signal);
    MetricWell(424,606,580,50,6.f);
    MicroLabel(TEXT("FRAME RATE"),440,614,GlassMicro,0.f,10.5f);
    MicroLabel(TEXT("GPU TEMP"),634,614,GlassMicro,0.f,10.5f);
    MicroLabel(TEXT("FAN SPEED"),828,614,GlassMicro,0.f,10.5f);
    Readout(Value(Reading.FPS,2)+TEXT(" FPS"),440,631,17,ReadoutWhite);
    Readout(Value(Reading.Celsius,1)+TEXT(" \u00B0C"),634,631,17,ReadoutWhite);
    Readout(Value(Reading.FanRPM,5)+TEXT(" RPM"),828,631,17,ReadoutWhite);
}
else
{
    const bool HostTune=!GuestMat();
    const bool LeftHeld=Mouse && PlayerOwner && PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton);
    if (!LeftHeld) TuningDragSlider=INDEX_NONE;

    // Record personal records & optional customer bonus challenges ONCE per completed clean benchmark run.
    if (Ready && !Failed && !GuestMat() && bEvalPendingAfterRun)
    {
        bEvalPendingAfterRun=false;
        const auto FlyT=Vectra::ReadBenchmarkTuned(Spec,Vectra::BenchFlightStart+.25f,LastTestedTuning,SQ,TuneCfg,ActiveDef);
        const auto PeakT=Vectra::ReadBenchmarkTuned(Spec,1.f,LastTestedTuning,SQ,TuneCfg,ActiveDef);
        if (Sim.GetOrder().Lab.LastScore()!=PeakT.Metrics.TunedScore)
            Sim.OverrideBenchmarkScore(PeakT.Metrics.TunedScore);
        if (PeakT.PassedSpec && Sim.MeetsSpec())
        {
            LastPassingTuning=LastTestedTuning;
            HasLastPassing=true;
            const uint8 Broken=PersonalRecords.TryUpdate(Sim.JobIndex(),FlyT.Reading.FPS,FlyT.Metrics.EfficiencyFPSW,PeakT.Metrics.NoiseDBA,Sim.ProjectedProfit(ActiveDesign));
            const auto Chall=Vectra::ChallengeForJob(Sim.JobIndex());
            const bool GotBonus=Sim.JobIndex()>=1 && Chall.bActive && ((PersonalRecords.ChallengeFlags & (1u<<Sim.JobIndex()))==0) &&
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
            else if (Broken && Sim.JobIndex()>=1)
            {
                ShowToast(FString::Printf(TEXT("NEW RECORD: %.1f FPS  \u2022  %.2f FPS/W  \u2022  %.1f dBA!"),
                    FlyT.Reading.FPS,FlyT.Metrics.EfficiencyFPSW,PeakT.Metrics.NoiseDBA),3.6f);
                if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiReady);
                if (CoopBot.bActive) CoopBot.TriggerWave(GetWorld()->GetTimeSeconds(),true);
            }
            SaveProgress(true);
        }
    }

    // Spacious Dark-Glass Tuning Strip (16px padding on all sides: X=104..1024, Y=468..728)
    const float PX=104.f, PY=468.f, PW=920.f, PH=260.f;
    const float Pad=16.f;
    GlassPanel(PX,PY,PW,PH,Signal,true,true,0.96f);

    // Header bar (Y = PY+16 .. PY+50)
    MicroLabel(TEXT("TUNING"),PX+Pad,PY+Pad+10.f,Signal,0.f,13.f);

    const bool InspectHot=Over(PX+106.f,PY+Pad,252.f,32.f);
    Round(PX+106.f,PY+Pad,252.f,32.f,5.f,InspectHot ? Swatch(0x232B34) : GlassWell);
    const float InsKW=KeyPill(TEXT("I"),PX+114.f,PY+Pad+5.f,21.f,false,InspectHot);
    if ((Click && InspectHot) || Pressed(EKeys::I)) { bInspectSilicon=!bInspectSilicon; Cue(Vectra::UiAdjust); }
    if (bInspectSilicon)
    {
        const TCHAR* Tier=SQ>=1.08f ? TEXT("GOLDEN") : SQ>=0.98f ? TEXT("STANDARD") : TEXT("BELOW AVG");
        const FLinearColor SqCol=SQ>=1.08f ? Signal : SQ>=0.98f ? ReadoutWhite : WarnAmber;
        MicroLabel(FString::Printf(TEXT("DIE %.2fX  %s"),SQ,Tier),PX+122.f+InsKW,PY+Pad+10.f,SqCol,0.f,11.5f);
    }
    else
        MicroLabel(TEXT("SILICON LOTTERY"),PX+122.f+InsKW,PY+Pad+10.f,GlassMicro,0.f,11.5f);

    bool TuneChanged=false;
    const auto LivePeak=Vectra::ReadBenchmarkTuned(Spec,1.f,ActiveTuning,SQ,TuneCfg,ActiveDef);
    const FLinearColor RiskCol=LivePeak.Metrics.FailReason==Vectra::EBenchFailReason::ScorchedVRM ? FaultRed :
        LivePeak.Metrics.PowerUnstable ? FaultRed :
        LivePeak.Metrics.ThermalThrottle ? WarnAmber : Signal;
    const TCHAR* RiskText=LivePeak.Metrics.FailReason==Vectra::EBenchFailReason::ScorchedVRM ? TEXT("VRM DANGER") :
        LivePeak.Metrics.PowerUnstable ? TEXT("UNSTABLE") :
        LivePeak.Metrics.ThermalThrottle ? TEXT("THROTTLE") : TEXT("STABLE");
    Round(PX+372.f,PY+Pad,278.f,32.f,5.f,GlassWell);
    MicroLabel(FString::Printf(TEXT("EST %s PTS  \u2022  %s"),*Digits(LivePeak.Metrics.TunedScore),RiskText),
        PX+511.f,PY+Pad+10.f,RiskCol,.5f,11.5f);

    const bool PasteHot=HostTune && Over(PX+664.f,PY+Pad,110.f,32.f);
    Round(PX+664.f,PY+Pad,110.f,32.f,5.f,ActiveTuning.Cooling ? Signal : (PasteHot ? Swatch(0x232B34) : GlassWell));
    MicroLabel(ActiveTuning.Cooling ? TEXT("HI-FLOW") : TEXT("STD PASTE"),PX+719.f,PY+Pad+10.f,ActiveTuning.Cooling ? GlassBase : ReadoutWhite,.5f,11.5f);
    if (Click && PasteHot) { ActiveTuning.Cooling=1-ActiveTuning.Cooling; TuneChanged=true; }

    const bool ResetHot=HostTune && Over(PX+786.f,PY+Pad,118.f,32.f);
    const bool ShowReset=!ActiveTuning.IsStock() || Failed || VrmScorched;
    Round(PX+786.f,PY+Pad,118.f,32.f,5.f,ResetHot ? Signal : (ShowReset ? FMath::Lerp(GlassWell,WarnAmber,0.28f) : GlassWell));
    const float RstKW=KeyPill(TEXT("R"),PX+794.f,PY+Pad+5.f,21.f,ResetHot,ResetHot);
    MicroLabel(VrmScorched ? TEXT("REPAIR") : TEXT("RESET"),PX+802.f+RstKW,PY+Pad+10.f,ResetHot ? GlassBase : (ShowReset ? WarnAmber : GlassMicro),0.f,11.5f);
    if (HostTune && ((Click && ResetHot) || Pressed(EKeys::R)))
    {
        ActiveTuning=(HasLastPassing && !VrmScorched) ? LastPassingTuning : Vectra::FGpuTuning::Stock();
        if (ActiveDesign>=0 && ActiveDesign<Vectra::BoardCount) bVrmScorched[ActiveDesign]=false;
        ResetBenchFailure();
        TuneChanged=true;
        ShowToast(VrmScorched ? TEXT("VRM fault cleared & tuning reset to stock.") : TEXT("Tuning reset."),2.4f);
    }

    Box(PX+Pad,PY+60.f,PW-2.f*Pad,1.f,GlassSpec.CopyWithNewOpacity(0.55f));
    Box(PX+PW*.5f,PY+72.f,1.f,PH-88.f,GlassSpec.CopyWithNewOpacity(0.45f));

    // Helper for spacious dark-glass tuning slider
    const auto DrawSlider=[&](int32 SliderId,float SX,float SY,float SW,const TCHAR* Label,const FString& ValStr,
                              int32 CurStep,int32 MinStep,int32 MaxStep,int32& OutStep,bool bWarn)
    {
        MetricWell(SX,SY,SW,78.f,6.f);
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
        if (Click && DnHot && CurStep>MinStep) { OutStep=CurStep-1; TuneChanged=true; }
        if (Click && UpHot && CurStep<MaxStep) { OutStep=CurStep+1; TuneChanged=true; }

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
    const float FX=Col2X+14.f, FY=Row2Y+12.f, FW=ColW-28.f;
    const auto CurFan=ActiveTuning.FanCurveMode();
    Text(TEXT("Fan Curve"),FX,FY,16.f,ReadoutWhite,0.f,true,150.f);
    Readout(FString::Printf(TEXT("%s RPM"),*Digits(FMath::RoundToInt(LivePeak.Reading.FanRPM))),FX+FW,FY,17.f,Signal,1.f);
    const TCHAR* FanNames[3]={TEXT("Quiet"),TEXT("Balanced"),TEXT("Aggressive")};
    const Vectra::EFanCurveMode FanModes[3]={Vectra::EFanCurveMode::Quiet,Vectra::EFanCurveMode::Balanced,Vectra::EFanCurveMode::Aggressive};
    const float SegW=(FW-12.f)/3.f;
    for (int32 K=0;K<3;++K)
    {
        const float SegX=FX+K*(SegW+6.f), SegY=Row2Y+40.f;
        const bool Selected=CurFan==FanModes[K];
        const bool Hot=HostTune && Over(SegX,SegY,SegW,26.f);
        Round(SegX,SegY,SegW,26.f,5.f,Selected ? Signal : (Hot ? Swatch(0x28323C) : GlassBase));
        if (!Selected) Box(SegX+4.f,SegY,SegW-8.f,1.f,GlassSpec.CopyWithNewOpacity(0.45f));
        MicroLabel(FanNames[K],SegX+SegW*.5f,SegY+7.f,Selected ? GlassBase : (Hot ? HoverLime : ReadoutWhite),.5f,11.5f);
        if (Click && Hot && !Selected)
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
const bool HighlightBench=bShortedState;
Round(104,776,220,48,7,HighlightBench ? (BenchHot ? HoverLime : Signal) : (BenchHot ? Swatch(0x222A33) : GlassWell));
Box(112,776,204,1,HighlightBench ? FLinearColor(1,1,1,0.35f) : (BenchHot ? Signal.CopyWithNewOpacity(0.75f) : GlassSpec.CopyWithNewOpacity(0.6f)));
const float BKW=KeyPill(TEXT("B"),116,788,24.f,HighlightBench,BenchHot);
Text(TEXT("Return to Bench"),126+BKW,791,17,HighlightBench ? GlassBase : (BenchHot ? HoverLime : ReadoutWhite),0,true,165);
if (Pressed(EKeys::B) || (BenchHot && Click)) { TuningDragSlider=INDEX_NONE; Cue(Vectra::UiBack); SetView(EView::Lab); }

// Center: ONE authoritative status readout (zero duplicate warnings)
if (Live)
{
    Text(Sim.Starter() ? TEXT("Simulated Workload  \u2022  VX 10") : TEXT("Simulated Workload  \u2022  VX 90"),354,776,19,ReadoutWhite,0,true,580);
    MicroLabel(TEXT("SAMPLING 12 S THERMAL & CLOCK TELEMETRY"),354,808,GlassMicro,0.f,11.5f);
}
else if (Failed || VrmScorched)
{
    // Compact visual fault preview thumbnail + single concise fault title & action
    DrawCityPreview(344,764,116,72,BenchFailProgress,1.f,true,bScorchedState,false);
    Text(bShortedState ? TEXT("Liquid Metal Short-Circuit") :
         bScorchedState ? TEXT("Scorched VRM Failure (>102 \u00B0C)") :
                          TEXT("Driver Timeout / Instability"),
         478,770,20,FaultRed,0,true,520);
    Text(bShortedState ? TEXT("Return to Bench [B], lift cooler [U], and apply Barrier Tape.") :
         bScorchedState ? TEXT("Press [R] to repair VRM & reset tuning, or rework at bench.") :
                          TEXT("Lower clocks or raise Fan Curve above, then press [SPACE] to re-run."),
         478,804,15,ReadoutWhite,0,false,530);
}
else if (PreTestReady)
{
    Text(TEXT("Ready for Relay  \u2022  Target ")+Digits(Sim.RequiredScore())+TEXT(" PTS"),354,774,20,Signal,0,true,580);
    Text(GB(Sim.BoardAt(Sim.Tier()).MemoryGB)+TEXT(" VRAM required  \u2022  Tune sliders above or run benchmark."),
         354,806,15,GlassMicro,0,false,580);
}
else
{
    const auto FinalCheck=Vectra::ReadBenchmarkTuned(Spec,1.f,LastTestedTuning,SQ,TuneCfg,ActiveDef);
    const int32 FinalScore=Lab.LastScore()>0 ? Lab.LastScore() : FinalCheck.Metrics.TunedScore;
    const int32 InstalledVRAM=ActiveDef.bColdSolderJoint ? FinalCheck.Metrics.EffectiveVramGB : Lab.InstalledMemoryGB();
    const int32 RequiredVRAM=Sim.BoardAt(Sim.Tier()).MemoryGB;
    const bool VramMet=InstalledVRAM>=RequiredVRAM;
    const bool ScoreMet=FinalScore>=Sim.RequiredScore();
    const bool CleanRun=FinalCheck.Metrics.FailReason==Vectra::EBenchFailReason::None && !FinalCheck.Metrics.PowerUnstable && !VrmScorched;
    const bool TunedPass=Sim.MeetsSpec() && VramMet && ScoreMet && CleanRun;

    const FString Headline=TunedPass ?
        Digits(FinalScore)+TEXT(" PTS  \u2022  PASS  \u2022  +")+Money(Sim.ProjectedProfit(ActiveDesign))+TEXT(" NET") :
        !VramMet ?
        FString::Printf(TEXT("%d GB Installed  \u2022  Order Needs %d GB"),InstalledVRAM,RequiredVRAM) :
        Digits(FinalScore)+TEXT(" PTS  \u2022  Need ")+Digits(Sim.RequiredScore())+TEXT(" PTS");
    Text(Headline,354,772,20,TunedPass ? Signal : WarnAmber,0,true,500);
    Text(!IsSecured() ? TEXT("Fasten the cooler at the workbench before packing.") :
         TunedPass ? TEXT("Press [ESC] to stand, then [")+Walker->Bindings.Label(EKeys::E)+TEXT("] at the mat to pack.") :
         !VramMet ? TEXT("Return to Bench [B] and install the requested VRAM layout.") :
         TEXT("Boost clocks & Power Limit above (< 92 \u00B0C) and re-run."),
         354,806,15,GlassMicro,0,false,500);

    // Compact [M] Pin toggle pill beside result summary
    if (!Pinned)
    {
        const bool PinHot=Over(872,780,148,40);
        Round(872,780,148,40,6,PinHot ? Swatch(0x222A33) : GlassWell);
        const float PKW=KeyPill(TEXT("M"),882,789,22.f,false,PinHot);
        Text(CompareTrace ? TEXT("Re-Pin") : TEXT("Pin Run"),890+PKW,791,15,PinHot ? HoverLime : ReadoutWhite,0,true,84);
        if ((Pressed(EKeys::M) || (PinHot && Click)) && (RequestMat(EMatOp::Pin) || Sim.Mount(Revision))) Cue(Vectra::UiPin);
    }
    else
    {
        Round(872,780,148,40,6,FMath::Lerp(GlassWell,Signal,0.12f));
        MicroLabel(TEXT("PINNED"),946,794,Signal,.5f,12.f);
    }
}

// Right: Primary Action CTA ([R] Repair VRM or [SPACE] Run Relay) + [ESC] Stand Up
const bool CanRun=!Live && IsSecured() && (bRigConnected || bRiserSeated) && !VrmScorched;
if (VrmScorched)
{
    const bool RepHot=!GuestMat() && Over(1044,776,264,48);
    Round(1044,776,264,48,7,RepHot ? FaultRed : FMath::Lerp(GlassWell,FaultRed,0.28f));
    Box(1052,776,248,1,FaultRed.CopyWithNewOpacity(0.75f));
    const float RKW=KeyPill(TEXT("R"),1058,788,24.f,false,RepHot);
    Text(TEXT("Repair VRM"),1068+RKW,791,18,ReadoutWhite,0,true,190);
    if (!GuestMat() && Click && RepHot)
    {
        ActiveTuning=Vectra::FGpuTuning::Stock();
        if (ActiveDesign>=0 && ActiveDesign<Vectra::BoardCount) bVrmScorched[ActiveDesign]=false;
        ResetBenchFailure();
        Cue(Vectra::UiAdjust);
        SaveProgress(true);
        ShowToast(TEXT("VRM fault cleared & tuning reset to stock."),2.4f);
    }
}
else if (!Live)
{
    const bool RunHot=CanRun && Over(1044,776,264,48);
    Round(1044,776,264,48,7,RunHot ? HoverLime : CanRun ? Signal : GlassWell);
    if (CanRun) Box(1052,776,248,1,FLinearColor(1,1,1,0.35f));
    const float SKW=KeyPill(TEXT("SPACE"),1056,788,24.f,CanRun,RunHot);
    const FString RunLbl=GuestMat() ? TEXT("Ask Host to Run") :
        PreTestReady ? TEXT("Run Relay") : TEXT("Re-Run Relay");
    Text(RunLbl,1066+SKW,791,17,CanRun ? GlassBase : GlassMicro,0,true,175);
    if (CanRun && ((Click && RunHot) || Pressed(EKeys::SpaceBar)))
    {
        TuningDragSlider=INDEX_NONE;
        if (RequestMat(EMatOp::Test)) Cue(Vectra::UiConfirm);
        else if (Sim.StartBenchmark(Revision))
        {
            ResetBenchFailure();
            LastTestedTuning=ActiveTuning;
            bEvalPendingAfterRun=true;
            CoopBot.bBuiltWithBot=CoopBot.bActive;
            Cue(Vectra::UiConfirm);
        }
    }
}

Round(1324,776,172,48,7,GlassWell);
Box(1332,776,156,1,GlassSpec.CopyWithNewOpacity(0.55f));
const float EKW=KeyPill(TEXT("ESC"),1336,788,24.f,false,false);
Text(TEXT("Stand Up"),1346+EKW,791,17,ReadoutWhite,0,true,100);
return;
