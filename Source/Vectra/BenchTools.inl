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
    const bool Hot=!Picked && Over(Dock.X-Dock.HalfWidth,Dock.Y-Dock.HalfHeight,
        2.*Dock.HalfWidth,2.*Dock.HalfHeight);
    if (!Picked)
    {
        for (int SX : {-1,1}) for (int SY : {-1,1})
        {
            const float X=float(Dock.X+SX*Dock.HalfWidth), Y=float(Dock.Y+SY*Dock.HalfHeight);
            StrokeBench(X,Y,X-SX*14,Y,Hot ? White : Signal,2);
            StrokeBench(X,Y,X,Y-SY*14,Hot ? White : Signal,2);
        }
    }
    const float BX=1154.f, BY=ToolBarY, BW=382.f, BH=44.f;
    const bool CardHot=!Picked && Over(BX,BY,BW,BH);
    const bool AnyHot=Hot || CardHot;
    Round(BX-1.f,BY-1.f,BW+2.f,BH+2.f,7.f,AnyHot ? Signal.CopyWithNewOpacity(0.75f) : GlassSpec.CopyWithNewOpacity(0.65f));
    Round(BX,BY,BW,BH,6.f,AnyHot ? BenchHover : GlassWell);
    Box(BX+6.f,BY,BW-12.f,1.f,AnyHot ? Signal.CopyWithNewOpacity(0.8f) : GlassSpec.CopyWithNewOpacity(0.55f));
    const float KW=KeyPill(Shortcut,BX+10.f,BY+10.f,24.f,false,AnyHot);
    const float GuideReserve=bToolBarShowGuide ? 106.f : 12.f;
    Text(Label,BX+18.f+KW,BY+12.f,17.f,ReadoutWhite,0.f,true,BW-KW-24.f-GuideReserve);
    if (bToolBarShowGuide)
    {
        Box(BX+BW-104.f,BY+10.f,1.f,24.f,GlassSpec.CopyWithNewOpacity(0.6f));
        const float GW=KeyPill(BenchBindings.BenchLabel(EKeys::H),BX+BW-94.f,BY+10.f,24.f,false,false);
        Text(TEXT("Guide"),BX+BW-86.f+GW,BY+12.f,16.f,GlassMicro,0.f,true,54.f);
    }
    PickupKind=Kind;
    return AnyHot;
};
int32 PadTarget=INDEX_NONE;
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
                double BestDist=1.e9;
                for (int32 I=0; I<ChipCount; ++I)
                {
                    // Include occupied sockets in the nearest-site decision.
                    // A drop between two modules must never jump to the empty one.
                    const FVector PadPos=MemoryPad(I);
                    const double DX=Hit.X-PadPos.X;
                    const double DY=Hit.Y-PadPos.Y;
                    const double ShortAxis=I<4 ? DX : DY;
                    const double LongAxis=I<4 ? DY : DX;
                    // Allow free off-center/crooked drops within a generous window around each VRAM bank.
                    if (FMath::Abs(ShortAxis)<=1.35 && FMath::Abs(LongAxis)<=1.55)
                    {
                        const double D2=DX*DX+DY*DY;
                        if (FMath::Abs(D2-BestDist)<.26) PadTarget=INDEX_NONE;
                        else if (D2<BestDist)
                        {
                            BestDist=D2;
                            PadTarget=Run.Has(I) ? INDEX_NONE : I;
                            Point=OnGlass(PadPos+FVector(0.,0.,-1.31));
                        }
                    }
                }
            }
        }
    }
    const bool OverContact=Kind==2 ? PadTarget!=INDEX_NONE :
        (bBenchKeyTool || Over(Point.X-48,Point.Y-48,96,96));
    const auto Tint=bToolHeld && OverContact ? White : StudioLime;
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
    if (Kind==2 && !bBenchKeyTool)
    {
        // Support BOTH click-to-pick + click-to-place AND hold-to-drag for thermal pads!
        if (!bPadLatched)
        {
            if (ToolDown)
            {
                PickupPoint=FVector2D(MX,MY);
                return false;
            }
            // Mouse released: if cursor barely moved from pickup point, latch the pad in tweezers
            // so a quick click on a placed pad or dock does NOT immediately re-drop it!
            if ((FVector2D(MX,MY)-PadPickOrigin).Size()<=14.)
            {
                bPadLatched=true;
                PickupPoint=FVector2D(MX,MY);
                return false;
            }
            // Otherwise the player dragged & released: drop right at the release cursor offset!
        }
        else
        {
            // Latched in tweezers: keep following cursor until the player clicks LMB to place!
            if (!Click)
            {
                PickupPoint=FVector2D(MX,MY);
                return false;
            }
        }
        const bool CompleteStroke=OverContact;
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
    const auto Center=OnGlass(FVector(0.,0.,-1.67));
    const float X=Center.X-132, Y=Center.Y-122;
    const bool OverBoard=Over(X-55,Y-45,380,330);
    BeginStroke(OverBoard && ControlClick);
    if (bBenchKeyTool) ToolCharge=FMath::Min(1.f,ToolCharge+FMath::Min(Dt,.08f)/.65f);
    else if (bToolHeld)
    {
        if (!ToolDown) { bToolHeld=false; }
        else if (OverBoard) ToolCharge=FMath::Min(1.f,ToolCharge+FMath::Min(Dt,.08f)/.95f);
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
    PickupPoint=(bToolHeld && !bBenchKeyTool && Mouse) ? FVector2D(MX,MY) :
        OnGlass((bReducedMotion ? FVector(0.,0.,.19) : Nozzle)+FVector(0.,0.,-1.9));
    SyringePlungerPress=bToolHeld ? ToolCharge : 0.f;

    // Clean obsidian-glass BGA solder prompt card with integrated progress bar & percentage.
    const float CardX=X-58.f, CardY=Y-88.f, CardW=382.f, CardH=56.f;
    Round(CardX-1.f,CardY-1.f,CardW+2.f,CardH+2.f,6.f,Swatch(0x2D353F));
    Round(CardX,CardY,CardW,CardH,5.f,Swatch(0x0E1115).CopyWithNewOpacity(0.94f));
    Text(TEXT("Hold LMB / ")+ToolCaption+TEXT(" to dispense BGA solder dots"),CardX+14.f,CardY+10.f,15.5f,White,0.f,true,302.f);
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
