// The board sits 1.9 cm below the cradle. Work on the actual charred
// regulator, including after a pan, pivot, or change of field of view.
using FStage41=Vectra::FBenchService41;
const FVector Stage41(FStage41::X,FStage41::Y,FStage41::Z);
const auto At41=OnGlass(Stage41);
const auto Contact41=Inspection.TransformPosition(Stage41);
const int32 Cost41=Sim.RepairPrice41();
const bool Stale41=Service41.Active() && !Service41.Matches(Design,Revision,Cost41);
const bool Cancel41=Pressed(EKeys::BackSpace) || (Service41.Active() && ControlClick && Over(1154,558,382,40));
const bool Abort41=Stale41 || Cancel41 || Chosen!=INDEX_NONE || bRigConnected || bRiserSeated || Securing;
const bool Review41=Service41.Confirming;
if(Abort41)
{
    Service41={};
    if(Stale41) ShowToast(TEXT("Quote changed. Review the price before restarting."),2.5f);
    else if(Cancel41) Cue(Vectra::UiBack);
}
ToolBarY=494.f;
bool Aligned41=false;
if(!Abort41 && !Review41)
{
    if(!Service41.Active())
    {
        const bool Pick41=PickupBay(1,TEXT("Lift with hot air"),BenchBindings.bToggleTools ? ToolCaption : TEXT("HOLD ")+ToolCaption);
        if(((ControlClick && Pick41) || BenchEnter) && Service41.Begin(Design,Revision,Cost41,BenchEnter))
        {
            bDragging=false;
            Cue(Vectra::UiAdjust);
        }
    }
    if(Service41.Holding())
    {
        PickupKind=1;
        PickupPoint=Service41.Keyboard ? At41 : FVector2D(MX,MY);
        Aligned41=Service41.Keyboard;
        if(!Service41.Keyboard && Mouse && MX>=0 && MX<1070 && MY>=90 && MY<790)
        {
            const FVector Ray41=Inspection.InverseTransformVector(ViewRay(PickupPoint));
            if(Ray41.Z<-.001 && LocalEye.Z>Stage41.Z)
            {
                const FVector Delta41=LocalEye+Ray41*((Stage41.Z-LocalEye.Z)/Ray41.Z)-Stage41;
                Aligned41=FStage41::Contact(Delta41.X,Delta41.Y);
            }
        }
        const bool Down41=Service41.Keyboard ?
            (BenchBindings.bToggleTools ? (BenchEnter || !Pressed(EKeys::Enter)) : bBenchEnterDown) : ToolDown;
        const bool ReadyBefore41=Service41.Ready();
        const bool Heating41=Down41 && Aligned41 && !ReadyBefore41;
        if(Heating41 && !bReflowHeatActive && !bMuted) Vectra::PlayReflow(GetWorld(),Contact41,Home.Contacts);
        Service41.Stroke(Down41,Aligned41,Dt);
        if(!ReadyBefore41 && Service41.Ready()) Cue(Vectra::UiAdjust);
        if(Service41.Confirming && !bMuted) Vectra::PlayAssembly(GetWorld(),2,true,0.f,&Contact41);
        bReflowHeatActive=Heating41 && !Service41.Ready();
    }
}
bToolHeld=Service41.Holding();
bBenchKeyTool=bToolHeld && Service41.Keyboard;
if(!bToolHeld) bReflowHeatActive=false;
ToolCharge=float(Service41.Seconds/FStage41::Dwell);

const bool ReviewNow41=Service41.Confirming;
const auto Tint41=ReviewNow41 || Service41.Ready() ? Signal : Aligned41 ? ReadoutWhite : WarnAmber;
const double Size41=FMath::Clamp((OnGlass(Stage41+FVector(0.,1.12,0.))-At41).Size(),22.,76.);
for(int Side41:{-1,1}) for(int End41:{-1,1})
{
    const double X41=At41.X+Side41*Size41,Y41=At41.Y+End41*Size41;
    StrokeBench(X41,Y41,X41-Side41*11,Y41,Tint41,2.f);
    StrokeBench(X41,Y41,X41,Y41-End41*11,Tint41,2.f);
}
if(bToolHeld)
{
    const double BarY41=At41.Y+Size41+8.;
    Round(At41.X-64,BarY41,128,26,4,Graphite);
    MicroLabel(Service41.Ready() ? (BenchBindings.bToggleTools && Service41.Keyboard ? TEXT("TAP AGAIN") : TEXT("RELEASE")) : Aligned41 ? TEXT("HOLD STEADY") : TEXT("ALIGN NOZZLE"),
        At41.X,BarY41+5,Tint41,.5f,11.f);
    Box(At41.X-61,BarY41+22,122.f*ToolCharge,2,Signal);
}
GlassPanel(1138,267,414,208,WarnAmber,false,true,.96f);
MicroLabel(TEXT("POWER DELIVERY   /   VRM"),1156,284,WarnAmber,0.f,12.f);
Text(TEXT("Power stage"),1156,309,24,ReadoutWhite,0,true,236);
Readout(FString::Printf(TEXT("$%d"),Cost41),1534,309,24,Signal,1.f);
Text(Cost41<18 ? TEXT("Supplier assistance included") : TEXT("Replacement part, charged on approval"),
    1156,346,15,GlassMicro,0,false,378);
Box(1156,374,378,1,Hairline);
Text(ReviewNow41 ? TEXT("Fit the replacement and pay?") : Service41.Ready() ? TEXT("Lift the wand to review the price.") :
    bToolHeld ? TEXT("Hold the nozzle on the marked stage.") : TEXT("Drag the wand to the burnt stage."),
    1156,386,17,ReadoutWhite,0,true,378);
Text(ReviewNow41 ? TEXT("Refit the cooler and run Relay again.") : TEXT("Keep steady until green, then release."),
    1156,413,15,GlassMicro,0,false,378);
SegBar(1156,450,378,6,16,ToolCharge,Signal);
if(Service41.Active())
{
    const bool BackHot41=Over(1154,558,382,40);
    Round(1154,558,382,40,5,BackHot41 ? BenchHover : GlassWell);
    Text(CancelCaption+TEXT("   Cancel service"),1345,568,16,ReadoutWhite,.5f,true,354);
}
if(bToolHeld)
{
    Round(1154,494,382,46,6,GlassWell);
    Text(Service41.Keyboard && BenchBindings.bToggleTools ?
        (Service41.Ready() ? ToolCaption+TEXT("   Review") : ToolCaption+TEXT("   Stop heating")) :
        Service41.Ready() ? FString(TEXT("Release to review")) : Service41.Keyboard ? TEXT("Keep holding ")+ToolCaption :
        TEXT("Hold ")+BenchBindings.Label(EKeys::LeftMouseButton)+TEXT(" on the target"),1345,507,17,Tint41,.5f,true,364);
}
if(ReviewNow41)
{
    const FString Pay41=FString::Printf(TEXT("Fit replacement   $%d"),Cost41);
    const bool Click41=BenchKey(1154,494,382,EKeys::Enter,*Pay41,true);
    // Never commit on the frame that finished the hold. The model guards
    // funds, the physical slot, and the captured revision a second time.
    if(Review41 && (Click41 || BenchEnter))
    {
        const unsigned Expected41=Service41.QuotedRevision;
        if(Service41.Confirm(Design,Revision,Cost41) && Sim.ReplacePower41(Design,Expected41))
        {
            bVrmScorched[Design]=false;
            ResetBenchFailure();
            if(!bMuted) Vectra::PlayAssembly(GetWorld(),2,false,0.f,&Contact41);
            ShowToast(TEXT("Power stage fitted. Check contact, refit the cooler and retest."),3.6f);
            if(ActiveSlot>=0) SaveProgress(true);
        }
        else ShowToast(TEXT("Replacement declined. Check funds and the current quote."),3.f);
        ToolCharge=0.f;
        UpdateCard();
        ShowBenchTool(0,{});
        return;
    }
}
