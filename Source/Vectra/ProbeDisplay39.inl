// Thermal interpolation is a visualization of the simulated die and package
// temperatures. Use each fitted pad's coverage, rather than inventing sensors.
const auto PadQuality39=[&](int I){
    if(!PlacedPads[ActiveDesign].Has(I)) return ActiveDef.MissingVramPads ? 0.f : 1.f;
    const float Coverage=FMath::Clamp(.01f*PlacedPadCov[ActiveDesign][I],0.f,1.f);
    return PlacedPadOverhang[ActiveDesign][I] ? Coverage*.75f : Coverage;
};
int WorstPad39=0;
for(int I=1;I<Banks39;++I) if(PadQuality39(I)<PadQuality39(WorstPad39)) WorstPad39=I;
const int Bank39=ActiveDef.FirstColdBank();
const bool ColdCore39=(ActiveDef.ColdMask&1)!=0;
const auto OpenBank39=[&](int I){return (ActiveDef.EffectiveColdMask()&(2u<<I))!=0;};
const TCHAR* Head39=Page39==1 ? TEXT("THERMAL IMAGE") : Page39==2 ? TEXT("MEMORY   /   WRITE + VERIFY") :
    TEXT("EXTENDED STRESS   /   30 s");
ScopeUI.Type(Head39,141,248,20,StudioWhite);
if(Page39==1)
{
    ScopeUI.Type(TEXT("ESTIMATED PACKAGE TEMPERATURES"),956,248,15,StudioMuted,500,1,411);
    const auto BankX39=[](int I){return 236.f+(I%4)*205.f;};
    const auto BankY39=[](int I){return I<4 ? 346.f : 564.f;};
    float BankHeat39[8]{};
    for(int I=0;I<Banks39;++I)
    {
        const float Health=PadQuality39(I);
        BankHeat39[I]=OpenBank39(I) ? 34.f :
            FMath::Max(Read39.Celsius,M39.VramTempC-42.f*(Health-PadQuality39(WorstPad39)));
    }
    // Exponential roll-off around each hot area, over a quiet board baseline.
    for(int J=0;J<15;++J) for(int I=0;I<34;++I)
    {
        const float X39=140.f+24.f*I, Y39=281.f+23.f*J;
        const float CX39=X39+12.f, CY39=Y39+11.5f;
        const auto Blur39=[&](float HX,float HY,float C,float Radius){
            return 32.f+(C-32.f)*FMath::Exp(-(FMath::Square((CX39-HX)/Radius)+FMath::Square((CY39-HY)/(.65f*Radius))));
        };
        float C=Blur39(548,452,Read39.Celsius,176);
        for(int K=0;K<Banks39;++K)
            C=FMath::Max(C,Blur39(BankX39(K),BankY39(K),BankHeat39[K],105));
        ScopeUI.Rect(X39,Y39,24,23,Heat39(C));
    }
    for(int I=0;I<Banks39;++I)
    {
        const float CX39=BankX39(I),CY39=BankY39(I);
        Round(CX39-74,CY39-19,148,38,4,StudioInk);
        const auto BankLabel=OpenBank39(I) ? FString::Printf(TEXT("M%02d OFFLINE"),I+1) :
            FString::Printf(TEXT("M%02d   %.0f \u00B0C"),I+1,BankHeat39[I]);
        ScopeUI.Type(BankLabel,CX39,CY39,17,OpenBank39(I) || PadQuality39(I)<.80f ? Amber39 : StudioWhite,600,.5f,132);
    }
    Round(444,424,208,58,4,StudioInk);
    ScopeUI.Type(FString::Printf(TEXT("GPU  %.1f \u00B0C"),Read39.Celsius),548,453,22,StudioWhite,700,.5f,186);
    for(int I=0;I<60;++I) ScopeUI.Rect(233+I*10,667,10,10,Heat39(33+I*71.f/59.f));
    ScopeUI.Type(TEXT("33 \u00B0C"),216,672,16,StudioMuted,500,1);
    ScopeUI.Type(TEXT("104 \u00B0C"),851,672,16,StudioMuted);
}
else if(Page39==2)
{
    const TCHAR* Patterns39[]={TEXT("AA"),TEXT("55"),TEXT("Walking 1"),TEXT("Walking 0")};
    ScopeUI.Type(TEXT("4 PATTERNS   /   ")+GB(Spec.MemoryGB),951,249,17,StudioMuted,500,1);
    for(int I=0;I<4;++I)
    {
        const float GX=141.f+205.f*I;
        const float F=FMath::Clamp(4.f*Fraction39-I,0.f,1.f);
        ScopeUI.Type(Patterns39[I],GX,313,19,F>0 ? StudioWhite : StudioMuted);
        ScopeUI.Rect(GX,338,185,4,StudioRule);
        ScopeUI.Rect(GX,338,185*F,4,Signal);
    }
    for(int I=0;I<Banks39;++I)
    {
        const float GX=141.f+205.f*(I%4), GY=380.f+127.f*(I/4);
        const bool Error39=Scan39.Bad[I]>0;
        const bool Verified52=Scan39.Verified52(I,Page39);
        const bool Open52=OpenBank39(I);
        const FLinearColor Accent39=Error39 || Open52 ? Amber39 : Verified52 ? Signal : StudioWhite;
        ScopeUI.Rect(GX,GY,185,110,StudioInk);
        ScopeUI.Type(FString::Printf(TEXT("M%02d  /  %d GB"),I+1,Spec.PackageGB),GX+12,GY+23,17,StudioMuted);
        ScopeUI.Type(Open52 ? TEXT("OFFLINE") : Error39 ? TEXT("MISMATCH") :
            Verified52 ? TEXT("VERIFIED") : Scan39.Checked[I] ? TEXT("PARTIAL") :
            Scan39.Stopped ? TEXT("UNTESTED") : TEXT("WAITING"),GX+12,GY+56,20,Accent39,700);
        ScopeUI.Type(FString::Printf(TEXT("%d bad / %d"),Scan39.Bad[I],Scan39.Checked[I]),GX+12,GY+86,16,Accent39);
    }
    ScopeUI.Body(Scan39.FirstError ? FString::Printf(TEXT("First mismatch at %.2f s.   %s"),
        Scan39.FirstError/float(Vectra::BenchRunHz),Bank39 ? TEXT("Offline banks cannot return a test pattern.") :
        Scan39.HeatErrors52 && Scan39.TimingErrors52 ? TEXT("Both heat and timing errors detected.") :
        Scan39.HeatErrors52 ? TEXT("Memory overheated during readback.") : TEXT("Readback missed its timing window.")) :
        FString(TEXT("One sample word per bank every 50 ms. A stopped scan leaves untested words.")),
        142,666,19,StudioMuted,0,811);
}
else
{
    ScopeUI.Type(TEXT("GPU"),706,248,18,Signal); ScopeUI.Type(TEXT("MEMORY"),790,248,18,Blue39);
    const auto TempY39=[](float C){return 583.f-2.8f*(C-20.f);};
    for(int I=0;I<=5;++I)
    {
        const float GY=TempY39(20.f+20.f*I);
        ScopeUI.Rect(160,GY,774,1,StudioRule);
        ScopeUI.Type(Digits(20+20*I),152,GY,15,StudioMuted,500,1);
    }
    for(int I=0;I<=6;++I)
        ScopeUI.Type(Digits(I*5)+TEXT("s"),TraceX39(I/6.f),606,16,StudioMuted,500,.5f);
    for(int I=2;I<=Scan39.Ticks;++I)
    {
        const float GX=TraceX39(float(I-1)/Limit39), GX2=TraceX39(float(I)/Limit39);
        ScopeUI.Line(GX,TempY39(Scan39.Core[I-1]),GX2,TempY39(Scan39.Core[I]),Signal,2);
        if(I%8<6) ScopeUI.Line(GX,TempY39(Scan39.Memory[I-1]),GX2,TempY39(Scan39.Memory[I]),Blue39,2);
    }
    if(Scan39.FirstArtifact)
    {
        const float AX=TraceX39(float(Scan39.FirstArtifact)/Limit39);
        ScopeUI.Rect(AX,303,2,280,Amber39);
        ScopeUI.Type(FString::Printf(TEXT("First artifact  %.2f s"),Scan39.FirstArtifact/20.f),160,284,15,Amber39);
    }
    ScopeUI.Type(Sampled39 ? FString::Printf(TEXT("Peak   %.1f \u00B0C GPU    %.1f \u00B0C memory    %.1f W    %.0f RPM"),
        Scan39.PeakCore,Scan39.PeakMemory,Scan39.PeakW,Scan39.PeakRPM) :
        FString(TEXT("8 s warm-up   /   22 s sustained load   /   20 samples per second")),141,669,18,StudioWhite,500,0,817);
}

FString Advice39=Page39==1 ? TEXT("Check cooler contact and find hot memory packages.") :
    Page39==2 ? TEXT("Check each bank for readback errors under load.") :
    TEXT("Look for thermal throttling or artifacts after the cooler warms up.");
if(VrmScorched) Advice39=TEXT("Power stage offline. Unplug and lift the cooler to service the board.");
else if(!CanProbe39) Advice39=TEXT("Fasten all four screws and connect the leads at the workbench.");
else if(M39.Symptom==Vectra::EBenchSymptom::Spill) Advice39=TEXT("Remove the cooler and swab the conductive spill before testing.");
else if(ColdCore39) Advice39=TEXT("No processor contact. Lift the cooler and reheat the marked GPU joint.");
else if(Bank39)
{
    Advice39=FString::Printf(TEXT("Bank M%02d offline. Lift the cooler and select ! to rework just that joint."),Bank39);
}
else if(ActiveDef.bBoardScorch) Advice39=TEXT("Scorched joint. Lift the cooler and rework the red mark. Wear remains.");
else if(!ActiveDef.bCoolerFilmRemoved) Advice39=TEXT("Lift the cooler and remove the protective film.");
else if(!ActiveDef.bThermalPasteApplied || ActiveDef.ThermalPasteCoverage<.8f)
    Advice39=TEXT("Poor die contact. Spread fresh compound all the way to the corners.");
else if(ActiveDef.MissingVramPads)
{
    const int Missing52=PlacedPads[ActiveDesign].Next(Banks39);
    Advice39=Missing52>=0 && PlacedPads[ActiveDesign].Count()+ActiveDef.MissingVramPads==Banks39 ?
        FString::Printf(TEXT("Missing pad on M%02d. Lift the cooler and fit the pad."),Missing52+1) :
        FString(TEXT("Missing memory pad. Lift the cooler and inspect each bank."));
}
else if(ActiveDef.MisalignedVramPads)
{
    Advice39=TEXT("Pad overhang. Lift the cooler and check each pad edge.");
    for(int I=0;I<Banks39;++I)
        if(PlacedPads[ActiveDesign].Has(I) && PlacedPadOverhang[ActiveDesign][I])
        {
            Advice39=FString::Printf(TEXT("M%02d lifts the cooler. Recenter that pad first."),I+1);
            break;
        }
}
else if(PadQuality39(WorstPad39)<.8f)
    Advice39=FString::Printf(TEXT("Check pad M%02d. Lift the cooler and recenter the pad."),WorstPad39+1);
else if(Stock52.Clear(Page39) && Issue39)
    Advice39=TEXT("Stock passed this check. Try R in Relay before taking the card apart.");
else if(Scan39.HeatErrors52 || M39.VramOverheat)
    Advice39=TEXT("Memory heat limit. Inspect pads on page 1 and fans on page 4.");
else if(Scan39.TimingErrors52 || ActiveTuning.MemClockOffsetMHz()>M39.MaxStableMemMHz)
    Advice39=TEXT("Lower the memory offset in Relay, then verify the banks again.");
else if(M39.ClockUnstable)
    Advice39=ActiveTuning.UnderSteps ? TEXT("Ease the undervolt on page 4. Retest at the same core speed.") :
        TEXT("Reduce the core offset in Relay. Run the same check again.");
else if(Issue39) Advice39=TEXT("Cooling limit. Raise the hot fan point or lower the power limit.");
else if(Done39) Advice39=TEXT("Check complete. Return to Relay to test this setup against the buyer target.");
const float FooterWidth52=CompareReady52 ? 613.f : 829.f;
ScopeUI.Body(Advice39,328,782,20,Issue39 ? Amber39 : StudioWhite,0,FooterWidth52);
if(CompareReady52 && Stock52.Ticks)
{
    const TCHAR* Status52=Stock52.Stopped ? TEXT("safety stop") : Stock52.Clear(Page39) ? TEXT("clear") :
        Stock52.Errors ? TEXT("read errors") : Stock52.Throttled ? TEXT("throttled") : TEXT("artifacts");
    ScopeUI.Body(FString::Printf(TEXT("Stock estimate   /   %s   /   Peaks %.1f GPU, %.1f VRAM \u00B0C   /   %d errors"),
        Status52,Stock52.Core,Stock52.Memory,Stock52.Errors),328,813,17,Stock52.Clear(Page39) ? Signal : Amber39,0,FooterWidth52);
}
else ScopeUI.Body(CompareReady52 ? TEXT("Simulate the same check at stock. Your tune and lap stay saved.") :
    TEXT("Leaving stops the check. No payout or change to your saved lap."),328,813,17,StudioMuted,0,FooterWidth52);
