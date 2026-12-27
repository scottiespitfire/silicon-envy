// The working tip of a tool is the cursor. All contact points use the same
// board projection as the chip tray, including a turned or pitched cradle.
bool ToolDown=PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton) ||
    (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetPressedMouseButtons().Contains(EKeys::LeftMouseButton));
#if !UE_BUILD_SHIPPING
if (bTestPointer) ToolDown=bTestHeld;
#endif
if (!bToolHeld) { bBenchKeyTool=false; bPadLatched=false; }
if (bDriverPicked && DriverStart<0. && Pressed(EKeys::BackSpace))
{
    bDriverPicked=bToolHeld=false;
    bPadLatched=false;
    Vectra::SetDriverAtRest(Office,true);
}
if (bToolHeld && !bBenchKeyTool && Pressed(EKeys::BackSpace))
{
    bToolHeld=false;
    bPadLatched=false;
    ToolCharge=0.f;
}
if ((!Mouse && !bBenchKeyTool && !ToolDown) ||
    (bBenchKeyTool && (Click || !bBenchEnterDown || PlayerOwner->WasInputKeyJustReleased(ToolInput) ||
        Pressed(EKeys::BackSpace))))
{
    bBenchKeyTool=bToolHeld=false;
    bPadLatched=false;
    ToolCharge=0.f;
}
const auto BeginStroke=[&](bool PointerStart)
{
    if (!PointerStart && !BenchEnter) return;
    bBenchKeyTool=BenchEnter;
    bToolHeld=true;
    bPadLatched=false;
    PadPickOrigin=FVector2D(MX,MY);
    ToolCharge=0.f;
    bDragging=false;
};
// The active tool can leave its dock. All other tools stay on the mat.
#include "BenchDocks.inl"
int32 PickupKind=0;
FVector2D PickupPoint=FVector2D::ZeroVector;
float ToolBarY=522.f;
bool bToolBarShowGuide=false;
const auto PickupBay=[&](int32 Kind,const FString& Label,const FString& Shortcut)
{
    const bool Picked=Kind==4 ? bDriverPicked : bToolHeld;
    const auto& Dock=ToolDocks[Kind];
    const bool Hot=!Picked && BenchZoomAlpha<.025f && Over(Dock.X-Dock.HalfWidth,Dock.Y-Dock.HalfHeight,
        2.*Dock.HalfWidth,2.*Dock.HalfHeight);
    if (!Picked && BenchZoomAlpha<.025f)
    {
        for (int SX : {-1,1}) for (int SY : {-1,1})
        {
            const float X=float(Dock.X+SX*Dock.HalfWidth), Y=float(Dock.Y+SY*Dock.HalfHeight);
            StrokeBench(X,Y,X-SX*14,Y,Hot ? White : Signal,2);
            StrokeBench(X,Y,X,Y-SY*14,Hot ? White : Signal,2);
        }
    }
    const float BX=1154.f, BY=ToolBarY, BW=382.f, BH=44.f;
    const bool CardHot=Over(BX,BY,bToolBarShowGuide ? BW-104.f : BW,BH);
    const bool Return40=Picked && !bBenchKeyTool && (Kind==1 || Kind==3 || Kind==4);
    if(Return40 && ControlClick && CardHot && Kind!=4)
    {
        bToolHeld=bHadPrevPasteUV=bReflowHeatActive=false;
        ToolCharge=0.f;
        Cue(Vectra::UiBack);
    }
    const bool AnyHot=Hot || CardHot;
    Round(BX-1.f,BY-1.f,BW+2.f,BH+2.f,7.f,AnyHot ? Signal.CopyWithNewOpacity(0.75f) : GlassSpec.CopyWithNewOpacity(0.65f));
    Round(BX,BY,BW,BH,6.f,AnyHot ? BenchHover : GlassWell);
    Box(BX+6.f,BY,BW-12.f,1.f,AnyHot ? Signal.CopyWithNewOpacity(0.8f) : GlassSpec.CopyWithNewOpacity(0.55f));
    const float KW=KeyPill(Return40 ? CancelCaption : Shortcut,BX+10.f,BY+10.f,24.f,false,AnyHot);
    const float GuideReserve=bToolBarShowGuide ? 106.f : 12.f;
    Text(Return40 ? FString(TEXT("Return tool")) : Label,BX+18.f+KW,BY+12.f,17.f,ReadoutWhite,0.f,true,BW-KW-24.f-GuideReserve);
    if (bToolBarShowGuide)
    {
        Box(BX+BW-104.f,BY+10.f,1.f,24.f,GlassSpec.CopyWithNewOpacity(0.6f));
        const float GW=KeyPill(BenchBindings.BenchLabel(EKeys::H),BX+BW-94.f,BY+10.f,24.f,false,false);
        Text(TEXT("Guide"),BX+BW-86.f+GW,BY+12.f,16.f,GlassMicro,0.f,true,54.f);
    }
    PickupKind=Kind;
    return AnyHot && (!Picked || Kind==4);
};
int32 PadTarget=INDEX_NONE;
Vectra::Bench39::FPadPick PadPick39;
const auto UseTool=[&](int Kind,FVector2D Point,const FString& Label,float Duration)
{
    const FString Shortcut=Duration>0.f ? TEXT("HOLD ")+ToolCaption : ToolCaption;
    const bool Hot=PickupBay(Kind,Label,Shortcut);
    BeginStroke(Hot && ControlClick);
    // A projected square can span two memory sites. Use the same physical
    // footprint that accepted this module, now at the top of its package.
    if (Kind==2)
    {
        const auto& Run=PlacedPads[Design];
        if (bBenchKeyTool) PadTarget=Run.Next(ChipCount);
        else if (bToolHeld)
        {
            const FVector LocalRay=Inspection.InverseTransformVector(ViewRay(FVector2D(MX,MY)));
            if (LocalRay.Z<-.001 && LocalEye.Z>-1.31)
            {
                const FVector Hit=LocalEye+LocalRay*((-1.31-LocalEye.Z)/LocalRay.Z);
                for (int32 I=0; I<ChipCount; ++I)
                {
                    const FVector Delta=Hit-MemoryPad(I);
                    PadPick39.Consider(I,Delta.X,Delta.Y,Run.Has(I));
                }
                PadTarget=PadPick39.Target();
                if (PadPick39.Nearest>=0)
                    Point=OnGlass(MemoryPad(PadPick39.Nearest)+FVector(0.,0.,-1.31));
            }
        }
    }
    const bool OverContact=Kind==2 ? PadTarget!=INDEX_NONE :
        (bBenchKeyTool || Over(Point.X-48,Point.Y-48,96,96));
    const bool Lead39=Kind==5 || Kind==6;
    const auto Tint=bToolHeld && OverContact ? White : PadPick39.Nearest>=0 && !OverContact ? WarnAmber : StudioLime;
    for(int A : {-1,1}) for(int B : {-1,1})
    {
        const float X=Point.X+A*25, Y=Point.Y+B*25;
        StrokeBench(X,Y,X-A*10,Y,Tint,2);
        StrokeBench(X,Y,X,Y-B*10,Tint,2);
    }
    if (!bToolHeld) return false;
    // Allow slightly jittery mouse holds & smooth click-progress instead of dropping to zero.
    if ((bBenchKeyTool || ToolDown) && OverContact && Duration>0.f) ToolCharge+=FMath::Min(Dt,.08f)/Duration;
    else if (!OverContact && ToolCharge>0.f) ToolCharge=FMath::Max(0.f,ToolCharge-FMath::Min(Dt,.08f)*0.6f);
    if (ToolCharge>0.f)
    {
        Box(Point.X-41,Point.Y+37,82,6,Graphite);
        Box(Point.X-40,Point.Y+38,80*FMath::Min(1.f,ToolCharge),4,StudioLime);
    }
    if (Lead39 && !bBenchKeyTool && OverContact)
    {
        Round(Point.X-68,Point.Y-56,136,23,5,Graphite);
        MicroLabel(bPadLatched ? TEXT("CLICK TO SEAT") : TEXT("RELEASE TO SEAT"),Point.X,Point.Y-50,Signal,.5f,11.f);
    }
    if ((Kind==2 || Lead39) && !bBenchKeyTool)
    {
        // Both loose leads and pads accept a drag or two separate clicks.
        const auto Drop39=Vectra::Bench39::Drop(bPadLatched,ToolDown,Click,
            (FVector2D(MX,MY)-PadPickOrigin).SizeSquared(),OverContact);
        if (Drop39==Vectra::Bench39::EDrop::Latch) bPadLatched=true;
        if (Drop39==Vectra::Bench39::EDrop::Carry || Drop39==Vectra::Bench39::EDrop::Latch)
        {
            PickupPoint=FVector2D(MX,MY);
            return false;
        }
        const bool CompleteStroke=Drop39==Vectra::Bench39::EDrop::Seat;
        if (!CompleteStroke)
        {
            Cue(Vectra::UiMiss);
            ShowToast(Lead39 ? (Kind==5 ? TEXT("Align the riser with the gold edge.") : TEXT("Align the power plug with the upper socket.")) :
                PadPick39.Between() ? TEXT("Between chips. Aim at one cross.") :
                PadPick39.Taken ? TEXT("Pad already fitted. Click the pad itself to lift it.") :
                TEXT("Aim at a memory chip marked with a cross."),2.3f);
        }
        if (CompleteStroke) PickupKind=0;
        bToolHeld=false;
        bPadLatched=false;
        ToolCharge=0.f;
        return CompleteStroke;
    }
    if (ToolCharge<1.f && (bBenchKeyTool ? Duration>0.f : ToolDown))
    {
        PickupPoint=bBenchKeyTool ? Point : FVector2D(MX,MY);
        return false;
    }
    const bool CompleteStroke=OverContact && (Duration==0.f || ToolCharge>=1.f);
    if (CompleteStroke) PickupKind=0;
    bToolHeld=false;
    bPadLatched=false;
    ToolCharge=0.f;
    return CompleteStroke;
};
const bool StencilNow=NeedsStencil();
if (StencilNow)
{
    const auto Screen46=OnGlass(FVector(0.,0.,-1.67));
    const FVector2D Center(FMath::Clamp(Screen46.X,201.,896.),FMath::Clamp(Screen46.Y,304.,640.));
    const bool Start40=Over(Center.X-187.,Center.Y-112.,380.,224.) && ControlClick && !bToolHeld;
    BeginStroke(Start40);
    constexpr float Track40=float(Vectra::Bench39::FGesture40::TrackHalf);
    if (bBenchKeyTool) ToolCharge=FMath::Min(1.f,ToolCharge+FMath::Min(Dt,.08f)/.65f);
    else if (bToolHeld)
    {
        ToolCharge=Mouse ? Gesture40.Sweep46(MX,MY,Center.X,Center.Y,Start40) : -1.f;
        if(ToolCharge<0.f || (!ToolDown && ToolCharge<.985f))
        {
            ShowToast(ToolCharge<0.f ? TEXT("Off the stencil. Start a fresh pass along the track.") :
                TEXT("Incomplete pass. Drag from one stop to the other."),2.1f);
            bToolHeld=false;
            ToolCharge=0.f;
        }
    }
    const FVector2D TrackCenter46=bToolHeld && !bBenchKeyTool ? FVector2D(Gesture40.TrackX,Gesture40.TrackY) : Center;
    const float X=TrackCenter46.X-132, Y=TrackCenter46.Y-122;
    // Stroke width drives deposition. Either direction can start a pass.
    if(!bBenchKeyTool)
    {
        const float GuideY40=TrackCenter46.Y+53.f;
        const float GuideX40=TrackCenter46.X-Track40;
        StrokeBench(GuideX40,GuideY40,TrackCenter46.X+Track40,GuideY40,ReadoutWhite.CopyWithNewOpacity(.56f),2.f);
        if(bToolHeld) StrokeBench(GuideX40+Gesture40.StrokeLeft*2.*Track40,GuideY40,
            GuideX40+Gesture40.StrokeRight*2.*Track40,GuideY40,Signal,4.f);
        for(int Direction40:{-1,1})
        {
            const float Edge40=TrackCenter46.X+Direction40*Track40;
            StrokeBench(Edge40,GuideY40-13.f,Edge40,GuideY40+13.f,Signal,3.f);
            for(int Side40:{-1,1})
                StrokeBench(Edge40-Direction40*7,GuideY40,Edge40-Direction40*16,GuideY40+Side40*6,Signal,2.f);
        }
        if(bToolHeld)
        {
            const float Handle46=FMath::Clamp(MX,GuideX40,GuideX40+2.f*Track40);
            Round(Handle46-4,GuideY40-12,8,24,3,ReadoutWhite);
        }
    }
    // Each pass covers one fifth of the GPU or one VRAM footprint. The
    // physical silver rows share these progress intervals in BenchStencil.
    const double Pass=double(ToolCharge)*(5.+ChipTotal);
    const int32 Current=FMath::Clamp(FMath::FloorToInt(Pass),0,4+ChipTotal);
    const double T=Pass-Current;
    const int32 Bank=Current-5;
    const double Across=(Current%2 ? 1.-T : T)*2.-1.;
    const FVector Nozzle=Bank<0 ? FVector((Current-2)*1.04,Across*2.466,.19) :
        MemoryPad(Bank)+FVector(Bank<4 ? 0. : Across*.849,Bank<4 ? Across*.849 : 0.,.19);
    PickupKind=3;
    // The tip follows the same row as the deposited dots on either input path.
    PickupPoint=OnGlass((bReducedMotion ? FVector(0.,0.,.19) : Nozzle)+FVector(0.,0.,-1.9));
    SyringePlungerPress=bToolHeld ? ToolCharge : 0.f;

    // Clean obsidian-glass BGA solder prompt card with integrated progress bar & percentage.
    const float CardX=X-58.f, CardY=Y-88.f, CardW=382.f, CardH=56.f;
    Round(CardX-1.f,CardY-1.f,CardW+2.f,CardH+2.f,6.f,Swatch(0x2D353F));
    Round(CardX,CardY,CardW,CardH,5.f,Swatch(0x0E1115).CopyWithNewOpacity(0.94f));
    Text(bBenchKeyTool ? TEXT("Assisted stencil pass") : bToolHeld && ToolCharge<.02f ?
        TEXT("Move along the rail to print") : TEXT("Drag across both stops to print solder"),
        CardX+14.f,CardY+10.f,15.5f,White,0.f,true,302.f);
    Readout(FString::Printf(TEXT("%d%%"),FMath::RoundToInt(ToolCharge*100.f)),CardX+CardW-14.f,CardY+11.f,14.5f,Signal,1.f);
    Round(CardX+14.f,CardY+37.f,CardW-28.f,7.f,3.5f,GlassBase);
    if (ToolCharge>0.01f)
        Round(CardX+14.f,CardY+37.f,(CardW-28.f)*FMath::Clamp(ToolCharge,0.f,1.f),7.f,3.5f,Signal);
    if (ToolCharge>=.985f)
    {
        if(!RequestMat(EMatOp::Stencil)) bStenciled[Design]=true;
        bToolHeld=false;
        SyringePlungerPress=0.f;
        ToolCharge=0.f;
        Cue(Vectra::UiConfirm);
    }
}
