// Part pickup and board-space placement in the constrained 1600 x 900 lab.
// Use the same pose as UpdateCard, including input received this frame.
const FTransform Inspection = BenchPose();
const FVector Eye = ViewCamera->GetActorLocation();
const FQuat Lens = ViewCamera->GetActorQuat();
const double Focal = 800. / FMath::Tan(FMath::DegreesToRadians(
    double(ViewCamera->GetCameraComponent()->FieldOfView) * .5));
const auto ViewRay = [&](FVector2D P)
{
    return Lens.RotateVector(FVector(Focal,P.X-800.,450.-P.Y));
};
const auto OnGlass = [&](FVector Local)
{
    const FVector V = Lens.UnrotateVector(Inspection.TransformPosition(Local)-Eye);
    return FVector2D(800.+V.Y*Focal/V.X,450.-V.Z*Focal/V.X);
};
const bool LooseParts=Sim.Starter();
const auto& BenchBindings=Walker->Bindings;
const FKey& ToolInput=BenchBindings.Bench(EKeys::Enter);
const FString ToolCaption=BenchBindings.BenchLabel(EKeys::Enter);
const FString CancelCaption=BenchBindings.BenchLabel(EKeys::BackSpace);
// One fresh press per operation. A sustained press can only finish the
// stroke it began, even when the next operation uses the same tool.
const bool BenchEnter=Pressed(EKeys::Enter) &&
    (!bBenchEnterDown || PlayerOwner->WasInputKeyJustReleased(ToolInput)) &&
    !bBenchGuide && !bDragging && !Pressed(EKeys::BackSpace) &&
    !Click && !bHoldingPart && !bToolHeld && !Pressed(EKeys::RightMouseButton) &&
    !Pressed(EKeys::H) && !Pressed(EKeys::U) && !Pressed(EKeys::E) && !Pressed(EKeys::F) &&
    !Pressed(EKeys::One) && !Pressed(EKeys::Two) && !Pressed(EKeys::Three) &&
    !PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton);
bBenchEnterDown=PlayerOwner->IsInputKeyDown(ToolInput);
if (!bPartLatched) bBenchKeyPart=false;
const auto OverTray = [&](FVector2D P) { return InPartBay(Sim,P); };
const auto ReleasePart = [&]()
{
    bHoldingPart=false;
    bDropPart=false;
    bPartLatched=false;
    bBenchKeyPart=false;
};
// Slate records the actual release point. Synthetic pointer tests bypass
// Slate and supply the same coordinates and release flags.
#if !UE_BUILD_SHIPPING
if (bTestPointer && !NeedsStencil() && !Preparing && !Complete && !bPartLatched && !CoolerFilmBlocksDrag())
{
    if (Click && OverTray(TestPointer)) bHoldingPart=true;
    if (bHoldingPart) { PartPointer=TestPointer; bDropPart=!bTestHeld; }
}
#endif
if (bPartLatched && Mouse && (!bBenchKeyPart || Click)) PartPointer=FVector2D(MX,MY);
const bool ControlClick = Click && !bHoldingPart && !bPartLatched;
const bool NeedsChip = Fitted==1;
const FLinearColor SocketTint(.127f,.738f,.645f);
const int32 PadIndex = Lab.ChipsFitted();
const FString SocketID = NeedsChip ? FString::Printf(TEXT("M%02d"),PadIndex+1) : FString();
const FVector PadOrigin = NeedsChip ? MemoryPad(PadIndex) : FVector::ZeroVector;
const double SeatHeight[] = {-1.74,-1.73,-1.41,1.28,0.};
const FVector Seat = PadOrigin + FVector(0.,0.,SeatHeight[Fitted]);
const bool PickByKey=BenchEnter && !bPartLatched && !NeedsStencil() && !Preparing && !Complete && !CoolerFilmBlocksDrag();
if (PickByKey) bBenchKeyPart=bPartLatched=true;
if (bBenchKeyPart && !Click) PartPointer=OnGlass(Seat);
const FVector2D Extents[] = {{3.,3.},{.905,1.135},{5.65,14.85},{6.,15.},{0.,0.}};
const FVector2D Span = NeedsChip && PadIndex>=4 ? FVector2D(1.135,.905) : Extents[Fitted];

// A pointer ray in board space meets the actual footprint plane, even
// when the long edge points at the camera or the cradle has been tilted.
const FVector LocalEye = Inspection.InverseTransformPosition(Eye);
const auto OnContact = [&](FVector2D Pointer,FVector Target,int Stage,int Socket)
{
    if (Pointer.X<0. || Pointer.X>=1070. || Pointer.Y<0. || Pointer.Y>=799.) return false;
    const FVector LocalRay=Inspection.InverseTransformVector(ViewRay(Pointer));
    if (LocalRay.Z>=-.001 || LocalEye.Z<=Target.Z) return false;
    const FVector Delta=LocalEye+LocalRay*((Target.Z-LocalEye.Z)/LocalRay.Z)-Target;
    return Vectra::FitsBenchContact(Stage,Socket,Delta.X,Delta.Y);
};
const bool Aligned = !Complete && OnContact(PartPointer,Seat,Fitted,PadIndex);
bool PlacePart = false;
if (Preparing || Complete || Pressed(EKeys::RightMouseButton) || Pressed(EKeys::BackSpace)) ReleasePart();
else if (bPartLatched && (Click || (BenchEnter && !PickByKey)))
{
    PlacePart=Aligned;
    ReleasePart();
}
else if (bHoldingPart && bDropPart)
{
    const bool Latch = OverTray(PartPointer);
    PlacePart=Aligned;
    ReleasePart();
    bPartLatched=Latch;
}
const bool InHand = bHoldingPart || bPartLatched;
const bool PlacedByPointer = PlacePart;

// Enter the same settling curve as RefreshParts at the current hover
// height. Small memory chips travel the last two millimeters on release.
const double LeadIn = NeedsChip ? .23 : .20;
const double RemainingDrop = 1. - LeadIn/.27;
const double SnapLift = bReducedMotion ? 0. : (Fitted<2 ? 3.5 : 4.5) *
    RemainingDrop*RemainingDrop*(3.-2.*RemainingDrop);

// Always indicate the exact next memory footprint. Move guides to the
// upper face of the piece once attached to the cursor over its socket.
if (!NeedsStencil() && !Complete && !Preparing && (Fitted<=1 || InHand || (Mouse && OverTray(FVector2D(MX,MY)))))
{
    const bool Captured = InHand && Aligned;
    const FLinearColor Mark = Captured ? White : NeedsChip ? SocketTint : Signal;
    const double FaceZ[] = {-1.41,-1.474,1.225,2.21};
    const FVector GuideCenter = Captured ? PadOrigin+FVector(0.,0.,FaceZ[Fitted]+SnapLift) : Seat;
    const double BorderWidth = NeedsChip ? .105 : .50;
    const FVector2D Border = Span+FVector2D(BorderWidth,BorderWidth);
    const double Stroke = NeedsChip ? .56 : .92;
    const auto MarkEdge = [&](FVector A,FVector B)
    {
        const FVector2D Start = OnGlass(A);
        const FVector2D End = OnGlass(B);
        const float X = Left+float(Start.X)*Scale, Y = Top+float(Start.Y)*Scale;
        const float U = Left+float(End.X)*Scale, V = Top+float(End.Y)*Scale;
        DrawLine(X,Y,U,V,FLinearColor(.006f,.015f,.018f),(NeedsChip?5.5f:4.f)*Scale);
        DrawLine(X,Y,U,V,Mark,(NeedsChip?2.6f:2.f)*Scale);
    };
    for (double SX : {-1.,1.})
        for (double SY : {-1.,1.})
        {
            const FVector A = GuideCenter + FVector(SX*Border.X,SY*Border.Y,0.);
            MarkEdge(A,A-FVector(SX*Stroke,0.,0.));
            MarkEdge(A,A-FVector(0.,SY*Stroke,0.));
        }
    if (NeedsChip)
    {
        // Project the nearest long PCB edge, including clearance for the
        // connector. Keep the entire horizontal caption beyond that edge
        // at any cradle angle. The lead runs away from the GPU package.
        const double Side=PadOrigin.X>0. ? 1. : -1.;
        const FVector2D Socket=OnGlass(GuideCenter);
        const FVector2D Start=OnGlass(GuideCenter+FVector(Side*Border.X,0.,0.));
        const FVector2D Edge=OnGlass(FVector(Side*7.65,PadOrigin.Y,Seat.Z));
        const FVector2D Along=OnGlass(FVector(Side*7.65,PadOrigin.Y+1.,Seat.Z))-Edge;
        FVector2D Normal=FVector2D(-Along.Y,Along.X).GetSafeNormal();
        if (FVector2D::DotProduct(Normal,Edge-Socket)<0.) Normal=-Normal;
        const double Offset=66.*FMath::Abs(Normal.X)+18.*FMath::Abs(Normal.Y)+11.;
        const FVector2D Tag=Edge+Normal*Offset;
        const float TX=float(Tag.X), TY=float(Tag.Y);
        const float Nearness=InHand ? FMath::Clamp(1.f-float((PartPointer-Socket).Size())/148.f,0.f,1.f) : 0.f;
        const FLinearColor Lead=Mark.CopyWithNewOpacity(Captured ? 1.f : .62f+.38f*Nearness);
        DrawLine(Left+float(Start.X)*Scale,Top+float(Start.Y)*Scale,Left+TX*Scale,Top+TY*Scale,Lead,1.5f*Scale);
        Round(TX-66,TY-18,132,36,5,Graphite);
        Readout(SocketID,TX-34,TY-10,20,Mark,.5f);
        Box(TX-6,TY-9,1,18,Hairline);
        Readout(SampleSpec.PackageGB==2 ? TEXT("+2 GB") : TEXT("+4 GB"),TX+29,TY-10,19,White,.5f);

        // Registration ticks close in as the real part approaches. Keep
        // them fixed with reduced motion. Alignment still uses OnContact.
        const double Space=bReducedMotion ? .24 : .12+.32*(1.-Nearness);
        for (double Sign : {-1.,1.})
        {
            const FVector Tick=GuideCenter+FVector(0.,Sign*(Border.Y+Space),0.);
            MarkEdge(Tick,Tick+FVector(0.,Sign*.24,0.));
        }
    }
}

// The starter mat lays out the real parts in assembly order. Only the
// currently requested component can move. Retail keeps the rotating tray.
const auto PresentPart = [&]()
{
    const int32 Step = Sim.Fitted();
    if (Step>=4 || PreparingBoard()) return;
    const FVector2D TrayCenter=LooseParts ? MatSlot(Step,Lab.ChipsFitted()) : FVector2D(1345.,405.);
    const double BaseZ[] = {.167,.17,-1.76,-.42};
    const double TrayScale[] = {1.,LooseParts ? 1.35 : 2.65,.445,.445};
    if (LooseParts)
    {
        const auto StageLoose=[&](USceneComponent* Group,int Type,int Package)
        {
            const FVector Ray=ViewRay(MatSlot(Type,Package));
            const double Factor=TrayScale[Type];
            const FVector Location=Eye+Ray*((81.04-BaseZ[Type]*Factor-Eye.Z)/Ray.Z);
            const FTransform Target(Home.BayTurn(),Location,FVector(Factor));
            if (!Group->GetComponentTransform().Equals(Target,1.e-8)) Group->SetWorldTransform(Target);
            if (!Group->IsVisible()) Group->SetVisibility(true,true);
        };
        if (Step<=1)
            for(int I=Step==0 ? 0 : Lab.ChipsFitted()+1; I<Lab.ChipsRequired(); ++I)
                StageLoose(MemoryBanks[I],1,I);
        if (Step<2) StageLoose(Cooler,2,0);
        if (Step<3) StageLoose(Shroud,3,0);
    }
    const bool Held = bHoldingPart || bPartLatched;
    const bool Snap = Held && Aligned;
    const double RestZ[] = {-1.9,-1.9,0.,1.7};
    const double Travel = Held ? FMath::Clamp((1160.-PartPointer.X)/155.,0.,1.) : 0.;
    const double Size = FMath::Lerp(TrayScale[Step],Inspection.GetScale3D().X,Travel);
    const FQuat Facing = Held ? Inspection.GetRotation() : Home.BayTurn();
    FVector Pos;
    if (Snap)
    {
        Pos = Inspection.TransformPosition(PadOrigin+FVector(0.,0.,RestZ[Step]+SnapLift));
    }
    else
    {
        // Keep the piece above both the sloped board and the flat mat.
        // At extreme cursor positions the ray can miss the board entirely.
        const FVector2D P = Held ? FVector2D(FMath::Clamp(PartPointer.X,0.,1600.),
                                             FMath::Clamp(PartPointer.Y,0.,900.)) : TrayCenter;
        const FVector Ray = ViewRay(P);
        double Z = 81.04-BaseZ[Step]*Size;
        if (Held)
        {
            const double Hover = RestZ[Step]+(Step<2 ? 3.5 : 4.5);
            const FVector LocalDirection = Inspection.InverseTransformVector(Ray);
            const double Distance = (Hover-LocalEye.Z)/LocalDirection.Z;
            const double AboveBoard = Eye.Z + Ray.Z*Distance;
            const double AboveMat = Step<2 ? 87. : 91.;
            Z = FMath::Max(AboveMat,AboveBoard);
        }
        Pos = Eye + Ray*((Z-Eye.Z)/Ray.Z);
    }
    USceneComponent* Piece = Step==0 ? GpuDie.Get() :
        Step==1 ? MemoryBanks[Lab.ChipsFitted()].Get() :
        Step==2 ? Cooler.Get() : Shroud.Get();
    const FTransform Desired(Facing,Pos,FVector(Size));
    if (!Piece->GetComponentTransform().Equals(Desired,1.e-8)) Piece->SetWorldTransform(Desired);
    if (!Piece->IsVisible()) Piece->SetVisibility(true,true);
};
