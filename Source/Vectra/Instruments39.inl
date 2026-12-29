// Optional bench instruments. Only accessible from the seated solo monitor.
auto& Panel39=RelayPanel39;
const VectraUI::FStudioUI ScopeUI(Canvas,Left,Top,Scale);
const auto Blue39=Swatch(0x93C9F5);
const auto Amber39=Swatch(0xFFC272);
const auto Surface39=Swatch(0x172124);
const double Now39=GetWorld()->GetTimeSeconds();
const auto Action39=[&](float AX,float AY,float AW,float AH,const FString& Label39,
                       const FKey& ActionKey39,bool Primary39=false,bool Enabled39=true)
{
    const bool Hot39=Enabled39 && Over(AX,AY,AW,AH);
    const bool Filled39=Primary39 && Enabled39;
    Round(AX,AY,AW,AH,4,Filled39 ? (Hot39 ? HoverLime : Signal) : Hot39 ? StudioRule : StudioInk);
    ScopeUI.Type(Label39,AX+.5f*AW,AY+.5f*AH,18,Enabled39 ? (Filled39 ? StudioInk : StudioWhite) :
                 GlassMicro,600,.5f,AW-14.f);
    return Enabled39 && ((Click && Hot39) || (ActionKey39.IsValid() && Pressed(ActionKey39)));
};
ScopeUI.Rect(80,45,1440,810,StudioInk);
ScopeUI.Rect(80,45,1440,82,Surface39);
ScopeUI.Type(TEXT("Relay   /   Instruments"),115,86,26,StudioWhite,700);
ScopeUI.Type(GB(Spec.MemoryGB)+TEXT("   /   SIMULATED CARD"),1250,86,17,StudioMuted,500,1,495);
if(Action39(1280,62,212,48,Walker->Bindings.MonitorLabel(EKeys::D)+TEXT("   Back to Relay"),FKey()))
{
    Panel39={}; Cue(Vectra::UiBack); return;
}
if(Pressed(EKeys::B)) { Panel39={}; SetView(EView::Lab); return; }
if(Pressed(EKeys::H)) { Panel39={}; bTestLog=true; LogLayout=Sim.Tier(); return; }
const FKey Pages39[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
const TCHAR* Labels39[]={TEXT("1   Thermal image"),TEXT("2   Memory check"),TEXT("3   Extended stress"),TEXT("4   Fan + voltage")};
for(int I=0;I<4;++I)
{
    const float TX=106.f+I*350.f;
    const bool Active39=Panel39.Page==I+1;
    if(Action39(TX,139,338,51,Labels39[I],Pages39[I],false,!Panel39.Running) && !Active39)
    {
        Panel39={}; Panel39.Page=I+1; Cue(Vectra::UiNavigate);
    }
    if(Active39) ScopeUI.Rect(TX+20,187,298,3,Signal);
}
const int Page39=Panel39.Page;
ScopeUI.Rect(106,209,883,510,Surface39);
ScopeUI.Rect(1008,209,484,510,Surface39);
ScopeUI.Rect(80,740,1440,115,Surface39);
if(Action39(108,771,193,52,Walker->Bindings.MonitorLabel(EKeys::B)+TEXT("   Workbench"),FKey()))
{
    Panel39={}; SetView(EView::Lab); return;
}
const bool Curve39=Page39==4;
auto& Scan39=Panel39.Data;
const int Limit39=Vectra::FDiagnostics39::Limit(Page39);
const auto TraceX39=[](float T){return 160.f+T*774.f;};
if(Curve39)
{
    auto& Tune39=ActiveTuning;
    const auto Old39=Tune39;
    if(Pressed(EKeys::Tab))
        Panel39.Row=(Panel39.Row+(PlayerOwner->IsInputKeyDown(EKeys::LeftShift) ||
            PlayerOwner->IsInputKeyDown(EKeys::RightShift) ? 3 : 1))%4;
    if(Pressed(EKeys::Up)) Panel39.Row=(Panel39.Row+3)%4;
    if(Pressed(EKeys::Down)) Panel39.Row=(Panel39.Row+1)%4;
    if(!Click) Tune39.AdjustPoint(Panel39.Row,int(Pressed(EKeys::Right))-int(Pressed(EKeys::Left)));
    const Vectra::FGpuTuning* Restore39=nullptr;
    for(const auto* Saved39 : {&Runs37.Latest,&Runs37.Previous,&Runs37.Pin})
        if(!Restore39 && Saved39->Id && Saved39->Passed && Saved39->Job==Sim.JobIndex() && Saved39->Spec==Spec)
            Restore39=&Saved39->Tune;
    if(Action39(1015,771,214,52,Walker->Bindings.MonitorLabel(EKeys::L)+TEXT("   Last pass"),EKeys::L,false,Restore39!=nullptr)) Tune39=*Restore39;
    if(Action39(1242,771,240,52,Walker->Bindings.MonitorLabel(EKeys::R)+TEXT("   Restore stock"),EKeys::R)) Tune39=Vectra::FGpuTuning::Stock();
    ScopeUI.Body(TEXT("Insert selects a control. Use Left / Right or drag the three fan points."),331,785,18,StudioWhite,0,656);
    ScopeUI.Body(TEXT("Changes apply to your next run. L recalls a passing tune for this card."),331,812,17,StudioMuted,0,656);
    ScopeUI.Type(TEXT("FAN RESPONSE"),145,250,20,StudioWhite);
    ScopeUI.Type(Tune39.Fan40 ? TEXT("CUSTOM") : TEXT("TEMPLATE   /   MOVE A POINT TO APPLY"),946,250,17,
                 Tune39.Fan40 ? Signal : StudioMuted,600,1,552);
    const auto RPMY39=[](float RPM){return 586.f-(RPM-600.f)*.087f;};
    const auto RPMX39=[](int I){return 240.f+I*320.f;};
    const bool Holding39=Mouse && Down54(EKeys::LeftMouseButton);
    if(!Holding39) Panel39.Drag=INDEX_NONE;
    for(int I=0;I<=5;++I)
    {
        const float GY=RPMY39(600.f+600.f*I);
        ScopeUI.Rect(210,GY,723,1,StudioRule);
        ScopeUI.Type(Digits(600+600*I),197,GY,16,StudioMuted,500,1);
    }
    ScopeUI.Type(TEXT("RPM"),197,289,15,StudioMuted,600,1);
    if(Jules47)
        for(float U47=210.f;U47<930.f;U47+=15.f)
            ScopeUI.Rect(U47,RPMY39(float(QuietRPM47)),9.f,2.f,Amber39);
    for(int I=0;I<3;++I)
    {
        const float GX=RPMX39(I);
        const int OldRPM=FMath::RoundToInt(Tune39.CurveRPM(40.f+I*25.f));
        if(Click && Over(GX-35,305,70,297)) { Panel39.Drag=I; Panel39.Row=I+1; }
        if(Panel39.Drag==I && (Holding39 || Click))
            Tune39.AdjustPoint(I+1,FMath::Clamp(FMath::RoundToInt((586.f-MY)/8.7f)+6,6,36)-OldRPM/100);
        ScopeUI.Type(FString::Printf(TEXT("%d \u00B0C"),40+I*25),GX,619,19,Panel39.Row==I+1?Signal:StudioWhite,600,.5f);
    }
    const TCHAR* Controls39[]={TEXT("Undervolt"),TEXT("Fan at 40 \u00B0C"),TEXT("Fan at 65 \u00B0C"),TEXT("Fan at 90 \u00B0C")};
    for(int I=0;I<4;++I)
    {
        const float Y39=240.f+I*74.f;
        const bool Selected39=Panel39.Row==I;
        if(Selected39) ScopeUI.Rect(1024,Y39,3,52,Signal);
        ScopeUI.Type(Controls39[I],1044,Y39+25,17,Selected39 ? Signal : StudioWhite,600,0,155);
        const int Delta39=int(Action39(1424,Y39,46,50,TEXT("+"),FKey()))-
            int(Action39(1210,Y39,46,50,TEXT("-"),FKey()));
        if(Delta39) { Panel39.Row=I; Tune39.AdjustPoint(I,Delta39); }
        ScopeUI.Type(!I ? FString::Printf(TEXT("%d mV"),-int(Tune39.UnderSteps)*10) :
            FString::Printf(TEXT("%.0f RPM"),Tune39.CurveRPM(15.f+I*25.f)),1341,Y39+25,19,StudioWhite,600,.5f,155);
    }
    for(int I=0;I<3;++I)
    {
        const float GX=RPMX39(I), GY=RPMY39(Tune39.CurveRPM(40.f+I*25.f));
        if(I) ScopeUI.Line(RPMX39(I-1),RPMY39(Tune39.CurveRPM(15.f+I*25.f)),GX,GY,Signal,3);
        Mark(GX,GY,12,StudioInk); Mark(GX,GY,8,Panel39.Row==I+1 ? StudioWhite : Signal);
        if(Panel39.Row==I+1) Mark(GX,GY,4,StudioInk);
    }
    if(!Jules47)
        ScopeUI.Body(TEXT("Faster fans lower temperatures and add noise. RPM can only rise or hold steady."),145,675,19,StudioMuted,0,808);
    ScopeUI.Rect(1038,536,422,1,StudioRule);
    const auto Forecast39=Vectra::ReadBenchmarkTuned(Spec,1.f,Tune39,SQ,TuneCfg,ActiveDef);
    const auto& Reading39=Forecast39.Reading;
    if(Jules47)
    {
        ScopeUI.Type(QuietGoal47,145,664,19,Amber39,600,0,808);
        ScopeUI.Body(FString::Printf(TEXT("Estimated fan speed at the finish   %.0f RPM   /   Run Relay to verify."),Reading39.FanRPM),
                     145,693,17,Reading39.FanRPM>=QuietRPM47 ? Amber39 : StudioWhite,0,808);
    }
    ScopeUI.Type(TEXT("ESTIMATED   /   END OF LAP"),1042,562,16,StudioMuted);
    ScopeUI.Type(FString::Printf(TEXT("%.1f W    %.1f \u00B0C    %.1f dBA"),Reading39.Watts,Reading39.Celsius,
                 Forecast39.Metrics.NoiseDBA),1042,604,22,StudioWhite,600,0,422);
    ScopeUI.Body(Forecast39.Metrics.ClockUnstable ? TEXT("Clock unstable. Ease the undervolt or offsets.") :
        Forecast39.Metrics.PowerUnstable ? TEXT("Check assembly and temperature before testing.") :
        TEXT("Undervolting saves power but reduces clock margin."),1042,660,19,
        Forecast39.Metrics.PowerUnstable ? Amber39 : StudioMuted,0,418);
    if(Old39!=Tune39)
    {
        if(Panel39.Drag<0) { Cue(Vectra::UiAdjust); SaveProgress(true); }
        else NextSaveAt=0.;
    }
    return;
}

const bool CanProbe39=CanRun && !VrmScorched;
if(!CanProbe39) Panel39.Running=false;
if(Action39(1188,771,290,52,Panel39.Running ? RunLabel54+TEXT("   Stop") :
    CanProbe39 ? RunLabel54+TEXT("   Start check") : TEXT("Check rig first"),EKeys::SpaceBar,true,CanProbe39))
{
    Panel39.Running=!Panel39.Running;
    if(Panel39.Running) {Scan39={}; Panel39.Comparison52={}; Panel39.Start=Now39;}
    Cue(Vectra::UiInstrument);
}
if(Panel39.Running)
{
    Scan39.Advance(Page39,1+FMath::FloorToInt(float((Now39-Panel39.Start)*Vectra::BenchRunHz)),Spec,ActiveTuning,SQ,TuneCfg,ActiveDef);
    Panel39.FanRPM=Scan39.Last.Reading.FanRPM;
    Panel39.Load=Scan39.Last.Reading.Usage;
    if(Scan39.Stopped || Scan39.Ticks>=Limit39)
    {
        Panel39.Running=false;
        Cue(Scan39.Stopped || Scan39.Errors || Scan39.Artifacts || Scan39.Throttled ||
            ActiveDef.EffectiveColdMask() ? Vectra::UiMiss : Vectra::UiReady);
    }
}
const bool Sampled39=Scan39.Ticks>0;
const bool Done39=Scan39.Finished52(Page39);
const bool Issue39=Scan39.Stopped || Scan39.Errors || Scan39.Artifacts || Scan39.Throttled ||
    (Sampled39 && ActiveDef.EffectiveColdMask());
// Only replay completed checks and protection trips. A paused or manually
// stopped scan does not establish a baseline for a full load.
const bool CompareReady52=!CompanyVisit && CanProbe39 && !ActiveTuning.IsStock() &&
    !Panel39.Running && (Done39 || Scan39.Stopped);
auto& Stock52=Panel39.Comparison52;
if(CompareReady52 && Action39(959,771,209,52,Stock52.Ticks ? Walker->Bindings.MonitorLabel(EKeys::C)+TEXT("   Hide stock") :
    Walker->Bindings.MonitorLabel(EKeys::C)+TEXT("   Compare stock"),EKeys::C))
{
    Stock52=Stock52.Ticks ? Vectra::FStockProbe52{} :
        Vectra::FStockProbe52::Compare(Page39,Spec,SQ,TuneCfg,ActiveDef);
    Cue(Vectra::UiInstrument);
}
const auto Live39=Sampled39 ? Scan39.Last : Vectra::ReadBenchmarkTuned(Spec,0.f,ActiveTuning,SQ,TuneCfg,ActiveDef);
const auto& Read39=Live39.Reading;
const auto& M39=Live39.Metrics;
const int Banks39=Spec.ChipsRequired();
const float Fraction39=float(Scan39.Ticks)/Limit39;
const auto Heat39=[](float Temperature39){
    const float F39=FMath::Clamp((Temperature39-33.f)/71.f,0.f,1.f);
    return F39<.5f ? FMath::Lerp(Swatch(0x21345B),Swatch(0x4EB8B0),F39*2.f) :
          F39<.78f ? FMath::Lerp(Swatch(0x4EB8B0),Swatch(0xF8C368),(F39-.5f)/.28f) :
                     FMath::Lerp(Swatch(0xF8C368),Swatch(0xEC5743),(F39-.78f)/.22f);
};
const TCHAR* States39=Scan39.Stopped && !Scan39.Last.Metrics.EffectiveVramGB ? TEXT("MEMORY OFFLINE") : Scan39.Stopped ? TEXT("SAFETY STOP") : Panel39.Running ? TEXT("SCANNING") :
    Done39 ? (Issue39 ? TEXT("CHECK FINDINGS") : TEXT("CLEAR")) : Sampled39 ? TEXT("STOPPED") : TEXT("IDLE ESTIMATE");
ScopeUI.Type(States39,1040,249,22,Issue39 ? Amber39 : Signal,700);
ScopeUI.Type(FString::Printf(TEXT("%.1f / %d s"),Scan39.Ticks/20.f,Limit39/20),1460,249,18,StudioWhite,500,1);
ScopeUI.Rect(1040,279,420,5,StudioRule);
ScopeUI.Rect(1040,279,420*Fraction39,5,Issue39 ? Amber39 : Signal);
const auto Stat39=[&](int I,const TCHAR* Metric39,const FString& Result39,bool Alert39=false){
    ScopeUI.Type(Metric39,1040,323+I*46,18,StudioMuted);
    ScopeUI.Type(Result39,1460,323+I*46,20,Alert39 ? Amber39 : StudioWhite,600,1,213);
};
Stat39(0,TEXT("GPU / memory"),FString::Printf(TEXT("%.1f / %.1f \u00B0C"),Read39.Celsius,M39.VramTempC),M39.ThermalThrottle);
Stat39(1,TEXT("Fan / noise"),FString::Printf(TEXT("%.0f RPM / %.1f dBA"),Read39.FanRPM,M39.NoiseDBA));
Stat39(2,TEXT("Board power"),FString::Printf(TEXT("%.1f W"),Read39.Watts));
Stat39(3,TEXT("Artifact samples"),Digits(Scan39.Artifacts),Scan39.Artifacts>0);
Stat39(4,TEXT("Memory errors"),Page39==1 ? FString(TEXT("--")) : Digits(Scan39.Errors),Scan39.Errors>0);
Stat39(5,TEXT("Throttle time"),FString::Printf(TEXT("%.2f s"),Scan39.Throttled/20.f),Scan39.Throttled>0);
ScopeUI.Rect(1040,584,420,1,StudioRule);
const auto ProbeCue47=Sampled39 ? Vectra::BenchCue47(Live39,ActiveDef,ActiveTuning) : Vectra::EBenchCue47::None;
if(ProbeCue47!=Vectra::EBenchCue47::None)
{
    const auto ProbeCaption47=Vectra::BenchCaption47(ProbeCue47,Live39,ActiveDef,ActiveTuning);
    ScopeUI.Type(ANSI_TO_TCHAR(ProbeCaption47.Sound),1040,615,21,Amber39);
    ScopeUI.Body(ANSI_TO_TCHAR(ProbeCaption47.Action),1040,651,18,StudioWhite,0,420);
    ScopeUI.Type(TEXT("SIMULATED   /   PROTECTED LOAD"),1040,689,15,StudioMuted);
}
else
{
    ScopeUI.Type(TEXT("SIMULATED   /   PROTECTED LOAD"),1040,625,17,StudioMuted);
    ScopeUI.Body(TEXT("Only a full Relay lap certifies the card."),1040,665,19,StudioWhite,0,420);
}
#include "ProbeDisplay39.inl"
