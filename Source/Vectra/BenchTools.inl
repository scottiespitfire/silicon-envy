// The working tip of a tool is the cursor. All contact points use the same
// board projection as the chip tray, including a turned or pitched cradle.
bool ToolDown=PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton);
#if !UE_BUILD_SHIPPING
if (bTestPointer) ToolDown=bTestHeld;
#endif
if (!bToolHeld) bBenchKeyTool=false;
if (bDriverPicked && DriverStart<0. && (Pressed(EKeys::RightMouseButton) || Pressed(EKeys::BackSpace)))
{
    bDriverPicked=bToolHeld=false;
    Vectra::SetDriverAtRest(Office,true);
}
if (bToolHeld && !bBenchKeyTool && Pressed(EKeys::BackSpace))
{
    bToolHeld=false;
    ToolCharge=0.f;
}
if (Pressed(EKeys::RightMouseButton) || (!Mouse && !bBenchKeyTool) ||
    (bBenchKeyTool && (Click || !bBenchEnterDown || PlayerOwner->WasInputKeyJustReleased(ToolInput) ||
        Pressed(EKeys::BackSpace))))
{
    bBenchKeyTool=bToolHeld=false;
    ToolCharge=0.f;
}
const auto BeginStroke=[&](bool PointerStart)
{
    if (!PointerStart && !BenchEnter) return;
    bBenchKeyTool=BenchEnter;
    bToolHeld=true;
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
    Round(BX-1.f,BY-1.f,BW+2.f,BH+2.f,7.f,Hot ? Signal.CopyWithNewOpacity(0.75f) : GlassSpec.CopyWithNewOpacity(0.65f));
    Round(BX,BY,BW,BH,6.f,Hot ? BenchHover : GlassWell);
    Box(BX+6.f,BY,BW-12.f,1.f,Hot ? Signal.CopyWithNewOpacity(0.8f) : GlassSpec.CopyWithNewOpacity(0.55f));
    const float KW=KeyPill(Shortcut,BX+10.f,BY+10.f,24.f,false,Hot);
    const float GuideReserve=bToolBarShowGuide ? 106.f : 12.f;
    Text(Label,BX+18.f+KW,BY+12.f,17.f,ReadoutWhite,0.f,true,BW-KW-24.f-GuideReserve);
    if (bToolBarShowGuide)
    {
        Box(BX+BW-104.f,BY+10.f,1.f,24.f,GlassSpec.CopyWithNewOpacity(0.6f));
        const float GW=KeyPill(BenchBindings.BenchLabel(EKeys::H),BX+BW-94.f,BY+10.f,24.f,false,false);
        Text(TEXT("Guide"),BX+BW-86.f+GW,BY+12.f,16.f,GlassMicro,0.f,true,54.f);
    }
    PickupKind=Kind;
    return Hot;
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
            for (int32 I=0; I<ChipCount; ++I)
            {
                if (Run.Has(I)) continue;
                const FVector Contact=MemoryPad(I)+FVector(0.,0.,-1.37);
                if (!OnContact(FVector2D(MX,MY),Contact,1,I)) continue;
                PadTarget=I;
                Point=OnGlass(Contact);
                break;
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
    if (ToolCharge<1.f && (bBenchKeyTool ? Duration>0.f : ToolDown))
    {
        PickupPoint=bBenchKeyTool ? Point : FVector2D(MX,MY);
        return false;
    }
    const bool CompleteStroke=OverContact && (Duration==0.f || ToolCharge>=1.f);
    if (CompleteStroke) PickupKind=0;
    bToolHeld=false;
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
    // Deposit clean metallic silver solder-paste micro-dots onto GPU & VRAM BGA pad arrays.
    const int32 TotalArrays=1+ChipTotal;
    const float ProgressArrays=ToolCharge*float(TotalArrays);
    for (int I=-1; I<ChipTotal; ++I)
    {
        const int32 ArrIdx=I+1;
        const float ArrFrac=FMath::Clamp(ProgressArrays-float(ArrIdx),0.f,1.f);
        const auto Solder=OnGlass((I<0?FVector::ZeroVector:MemoryPad(I))+FVector(0.,0.,-1.67));
        const int W=I<0 ? 6 : 2;
        const int TotalRows=2*W+1;
        for(int J=-W;J<=W;J++)
            for(int K=-W;K<=W;K++)
            {
                const float RowT=float(J+W)/float(FMath::Max(1,TotalRows-1));
                const bool Deposited=ArrFrac>0.f && RowT<=ArrFrac;
                const FLinearColor DotCol=Deposited ? Swatch(0xDCE8EE) : BenchDim.CopyWithNewOpacity(.55f);
                Round(Solder.X+J*8-1.8f,Solder.Y+K*8-1.8f,3.6f,3.6f,1.8f,DotCol);
            }
    }
    // Precision solder-paste syringe nozzle tip following cursor (or current BGA array when holding Enter).
    const int32 CurArr=FMath::Clamp(FMath::FloorToInt(ProgressArrays),0,TotalArrays-1);
    const auto AutoTip=OnGlass((CurArr==0 ? FVector::ZeroVector : MemoryPad(CurArr-1))+FVector(0.,0.,-1.67));
    const FVector2D Tip=(bToolHeld && !bBenchKeyTool && Mouse) ? FVector2D(MX,MY) : AutoTip;
    // Sleek angled metallic syringe nozzle + calibrated barrel (replaces old full-board sliding paddle).
    DrawLine(Left+Tip.X*Scale,Top+Tip.Y*Scale,Left+(Tip.X+14.f)*Scale,Top+(Tip.Y-26.f)*Scale,Swatch(0xDCE4E7),3.0f*Scale);
    DrawLine(Left+(Tip.X+14.f)*Scale,Top+(Tip.Y-26.f)*Scale,Left+(Tip.X+42.f)*Scale,Top+(Tip.Y-76.f)*Scale,bToolHeld ? Signal : Swatch(0x283236),11.0f*Scale);
    DrawLine(Left+(Tip.X+22.f)*Scale,Top+(Tip.Y-40.f)*Scale,Left+(Tip.X+30.f)*Scale,Top+(Tip.Y-54.f)*Scale,Signal,11.5f*Scale);
    Round(Tip.X-3.f,Tip.Y-3.f,6.f,6.f,3.f,bToolHeld ? White : Signal);

    // Compact NVIDIA-styled solder paste instruction pill.
    Box(X-56,Y-74,376,44,Hairline);
    Box(X-55,Y-73,374,42,SurfaceUI);
    Box(X-55,Y-73,374*ToolCharge,2,Signal);
    Text(TEXT("Hold LMB / ")+ToolCaption+TEXT(" to dispense BGA solder dots"),X+132,Y-61,17,White,.5f,true,356);
    if (ToolCharge>=.985f)
    {
        if(!RequestMat(EMatOp::Stencil)) bStenciled[Design]=true;
        bToolHeld=false;
        ToolCharge=0.f;
        Cue(Vectra::UiConfirm);
    }
}
