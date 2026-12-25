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
    Round(1138,522,414,46,4,Hot ? BenchHover : Graphite);
    Text(Label,1151,534,19,White,0,true,264);
    Text(Shortcut,1537,535,17,Signal,1,true,115);
    PickupKind=Kind;
    return Hot;
};
int32 PadTarget=INDEX_NONE;
const auto UseTool=[&](int Kind,FVector2D Point,const FString& Label,float Duration)
{
    const FString Shortcut=Duration>0.f ? TEXT("Hold ")+ToolCaption : ToolCaption+TEXT(" to seat");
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
    if ((bBenchKeyTool || ToolDown) && OverContact && Duration>0.f) ToolCharge+=FMath::Min(Dt,.08f)/Duration;
    if (!OverContact) ToolCharge=0.f;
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
    const bool Pick=Over(X-45,Y-30,120,300);
    BeginStroke(Pick && ControlClick);
    if (bBenchKeyTool) ToolCharge=FMath::Min(1.f,ToolCharge+FMath::Min(Dt,.08f)/.65f);
    else if (bToolHeld)
    {
        if (!ToolDown || MY<Y-40 || MY>Y+284) { bToolHeld=false; ToolCharge=0.f; }
        else ToolCharge=FMath::Clamp(float(MX-X)/264.f,0.f,1.f);
    }
    Round(X-9,Y-7,282,258,4,Swatch(0x3F5356).CopyWithNewOpacity(.46f));
    for (int I=-1; I<ChipTotal; ++I)
    {
        const auto Solder=OnGlass((I<0?FVector::ZeroVector:MemoryPad(I))+FVector(0.,0.,-1.67));
        const int W=I<0 ? 8 : 2;
        for(int J=-W;J<=W;J++)
            for(int K=-W;K<=W;K++)
                Box(Solder.X+J*7-1,Solder.Y+K*7-1,3,3,Solder.X+J*7<X+264*ToolCharge ? White : BenchDim);
    }
    const float Blade=X+264*ToolCharge;
    Box(Blade-6,Y,12,244,Swatch(0xBCC8CB));
    Round(Blade-19,Y+65,38,114,8,Pick || bToolHeld ? White : StudioLime);
    for (int J=0;J<4;++J) Box(Blade-8,Y+107+J*10,16,3,Ink);
    Round(X-73,Y-69,410,46,4,Graphite);
    Text(TEXT("Slide dispenser right or hold ")+ToolCaption,X+132,Y-56,20,White,.5f,true,390);
    if (ToolCharge>=.985f)
    {
        if(!RequestMat(EMatOp::Stencil)) bStenciled[Design]=true;
        bToolHeld=false;
        ToolCharge=0.f;
        Cue(Vectra::UiConfirm);
    }
}
