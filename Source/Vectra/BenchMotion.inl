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
// Fixed unzoomed base camera so resting parts on the mat stay anchored in world space during RMB Zoom.
const FRotator MatBaseAim(-60., Home.BayYaw(), 0.);
const FVector MatBaseEye = LabCenter + MatBaseAim.RotateVector(FVector(-87.5, 9.722, -1.65));
const FQuat MatBaseLens = MatBaseAim.Quaternion();
const double MatBaseFocal = 800. / FMath::Tan(FMath::DegreesToRadians(22.0));
const auto MatBaseRay = [&](FVector2D P)
{
    return MatBaseLens.RotateVector(FVector(MatBaseFocal, P.X - 800., 450. - P.Y));
};
const auto WorldOnGlass = [&](FVector WorldPos)
{
    const FVector V = Lens.UnrotateVector(WorldPos - Eye);
    return FVector2D(800. + V.Y * Focal / V.X, 450. - V.Z * Focal / V.X);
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
    !Click && !bHoldingPart && !bToolHeld &&
    !Pressed(EKeys::H) && !Pressed(EKeys::U) && !Pressed(EKeys::E) && !Pressed(EKeys::F) &&
    !Pressed(EKeys::One) && !Pressed(EKeys::Two) && !Pressed(EKeys::Three) &&
    !PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton);
bBenchEnterDown=PlayerOwner->IsInputKeyDown(ToolInput);
if (!bPartLatched) bBenchKeyPart=false;
const auto OverTray = [&](FVector2D P) { return BenchZoomAlpha<.025f && InPartBay(Sim,P); };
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
    if (Click && OverTray(TestPointer) && !(OnFilmTab37(Sim,TestPointer) && !AssemblyDefects[Lab.Selection()].bCoolerFilmRemoved)) bHoldingPart=true;
    if (bHoldingPart) { PartPointer=TestPointer; bDropPart=!bTestHeld; }
}
#endif
if (bPartLatched && Mouse && (!bBenchKeyPart || Click)) PartPointer=FVector2D(MX,MY);
const bool ControlClick = Click && !bHoldingPart && !bPartLatched && !bPadLatched;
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
    return Vectra::FitsBenchContact(Stage,Socket,Delta.X,Delta.Y) &&
        (!HandsOn || GuestMat() || Vectra::Bench39::OnSite(Stage,Socket,Delta.X,Delta.Y));
};
const bool Aligned = !Complete && OnContact(PartPointer,Seat,Fitted,PadIndex);
bool PlacePart = false;
const bool ReleasedOffSeat39=!Aligned && !Preparing && !Complete && !Pressed(EKeys::BackSpace) &&
    ((bPartLatched && Click) || (bHoldingPart && bDropPart)) && !OverTray(PartPointer);
if(ReleasedOffSeat39 && !bBenchGuide && !bAutomated)
{
    Cue(Vectra::UiMiss);
    ShowToast(NeedsChip ? FString(TEXT("Line up with memory socket "))+SocketID+TEXT(".") :
        Fitted==0 ? FString(TEXT("Centre the processor on the square solder field.")) :
        FString(TEXT("Centre the part over the board. Release inside the brackets.")),2.4f);
}
if (Preparing || Complete || Pressed(EKeys::BackSpace)) ReleasePart();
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

// Sleek CAD-style precision L-shaped corner brackets & obsidian-glass callout pills (GPU, M01, M02).
if (!NeedsStencil() && !Complete && !Preparing && (Fitted<=1 || InHand || (Mouse && OverTray(FVector2D(MX,MY)))))
{
    const bool Captured = InHand && Aligned;
    if(InHand)
    {
        const auto Mark40=OnGlass(Seat);
        if(!Captured)
        {
            const FVector2D Error40=Mark40-PartPointer;
            const auto Guide40=Error40.GetSafeNormal();
            const auto From40=Mark40-Guide40*FMath::Min(64.,Error40.Size());
            DrawLine(Left+From40.X*Scale,Top+From40.Y*Scale,Left+Mark40.X*Scale,Top+Mark40.Y*Scale,WarnAmber,1.3f*Scale);
        }
        const float CX40=FMath::Clamp(float(Mark40.X),112.f,1000.f);
        const float CY40=FMath::Clamp(float(Mark40.Y)+(NeedsChip ? 45.f : 106.f),99.f,746.f);
        Round(CX40-94,CY40,188,24,4,Graphite);
        const FString Site40=NeedsChip ? SocketID+TEXT("   ") : FString();
        Readout(Site40+(Captured ? (bBenchKeyPart ? ToolCaption+TEXT(" TO SEAT") :
            FString(bPartLatched ? TEXT("CLICK TO SEAT") : TEXT("RELEASE TO SEAT"))) : FString(TEXT("CENTER PART"))),
            CX40,CY40+5,14,Captured ? Signal : WarnAmber,.5f);
    }
    const FLinearColor IceWhite = Swatch(0xDCE4EC);
    const FLinearColor LimeActive = Swatch(0x76B900);
    const FLinearColor Mark = Captured ? LimeActive : IceWhite;
    const double FaceZ[] = {-1.41,-1.474,1.225,2.21};
    const FVector GuideCenter = Captured ? PadOrigin+FVector(0.,0.,FaceZ[Fitted]+SnapLift) : Seat;
    const double BorderWidth = NeedsChip ? .085 : .36;
    const FVector2D Border = Span+FVector2D(BorderWidth,BorderWidth);
    const double Stroke = NeedsChip ? .52 : .92;
    const double TickLen = NeedsChip ? .14 : .24;

    // Crisp 1.5px L-shaped corner hitmarker/CAD brackets with subtle 1px tick marks (zero muddy fill).
    const auto MarkEdge = [&](FVector A,FVector B,float Weight=1.5f)
    {
        const FVector2D Start = OnGlass(A);
        const FVector2D End = OnGlass(B);
        DrawLine(Left+float(Start.X)*Scale,Top+float(Start.Y)*Scale,
                 Left+float(End.X)*Scale,Top+float(End.Y)*Scale,Mark,Weight*Scale);
    };
    for (double SX : {-1.,1.})
        for (double SY : {-1.,1.})
        {
            const FVector A = GuideCenter + FVector(SX*Border.X,SY*Border.Y,0.);
            MarkEdge(A,A-FVector(SX*Stroke,0.,0.),1.5f);
            MarkEdge(A,A-FVector(0.,SY*Stroke,0.),1.5f);
            // Subtle precision CAD tick marks near each corner tip
            const FVector MidX = A - FVector(SX*(Stroke*0.58),0.,0.);
            const FVector MidY = A - FVector(0.,SY*(Stroke*0.58),0.);
            MarkEdge(MidX, MidX - FVector(0.,SY*TickLen,0.), 1.0f);
            MarkEdge(MidY, MidY - FVector(SX*TickLen,0.,0.), 1.0f);
        }

    // Compact obsidian-glass callout pill (#0E1115, 1px #2D353F border, 4px radius) for GPU & M01/M02
    if (Fitted==0 || NeedsChip)
    {
        const double Side = NeedsChip ? (PadOrigin.X>0. ? 1. : -1.) : 1.;
        const FVector2D Socket = OnGlass(GuideCenter);
        const FVector2D Anchor = OnGlass(GuideCenter + FVector(Side*Border.X, -Border.Y, 0.));
        const FVector2D Edge = OnGlass(FVector(Side*7.65, PadOrigin.Y, Seat.Z));
        const FVector2D Along = OnGlass(FVector(Side*7.65, PadOrigin.Y+1., Seat.Z)) - Edge;
        FVector2D Normal = FVector2D(-Along.Y, Along.X).GetSafeNormal();
        if (FVector2D::DotProduct(Normal, Edge-Socket)<0.) Normal = -Normal;
        const float PillW = NeedsChip ? 108.f : 96.f;
        const float PillH = 28.f;
        const double Offset = (PillW*0.5+8.)*FMath::Abs(Normal.X) + (PillH*0.5+8.)*FMath::Abs(Normal.Y) + 10.;
        const FVector2D Tag = Edge + Normal*Offset;
        const float TX = float(Tag.X), TY = float(Tag.Y);
        const float Nearness = InHand ? FMath::Clamp(1.f-float((PartPointer-Socket).Size())/148.f,0.f,1.f) : 0.f;
        const FLinearColor LeadCol = Mark.CopyWithNewOpacity(Captured ? 0.95f : 0.65f+0.30f*Nearness);

        // Delicate 1px hairline leader line + small glowing anchor dot at the socket corner
        DrawLine(Left+float(Anchor.X)*Scale,Top+float(Anchor.Y)*Scale,
                 Left+TX*Scale,Top+TY*Scale,LeadCol,1.0f*Scale);
        Round(float(Anchor.X)-4.5f,float(Anchor.Y)-4.5f,9.f,9.f,4.5f,Mark.CopyWithNewOpacity(0.28f));
        Round(float(Anchor.X)-2.f,float(Anchor.Y)-2.f,4.f,4.f,2.f,Mark);

        // Obsidian-glass pill body (#0E1115) with crisp 1px #2D353F border and 4px corner radius
        const FLinearColor ObsidianBg = Swatch(0x0E1115).CopyWithNewOpacity(0.94f);
        const FLinearColor ObsidianBorder = Swatch(0x2D353F);
        Round(TX-PillW*0.5f-1.f,TY-PillH*0.5f-1.f,PillW+2.f,PillH+2.f,5.f,ObsidianBorder);
        Round(TX-PillW*0.5f,TY-PillH*0.5f,PillW,PillH,4.f,ObsidianBg);
        if (NeedsChip)
        {
            Readout(SocketID,TX-27.f,TY-8.f,14.5f,Mark,.5f);
            Box(TX-4.f,TY-7.f,1.f,14.f,ObsidianBorder);
            Readout(SampleSpec.PackageGB==2 ? TEXT("+2 GB") : TEXT("+4 GB"),TX+25.f,TY-8.f,14.f,White,.5f);
        }
        else
        {
            Readout(TEXT("GPU"),TX-23.f,TY-8.f,14.5f,Mark,.5f);
            Box(TX-2.f,TY-7.f,1.f,14.f,ObsidianBorder);
            Readout(TEXT("DIE"),TX+22.f,TY-8.f,14.f,White,.5f);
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
    const double BaseZ[] = {.167,.17,-1.32,-.42};
    // Present the underside of the loose cooler. Rotate to its mating
    // orientation while carrying it to the socket.
    const auto TrayFace40=[&](int32 Type40){
        return Type40==2 ? Home.BayTurn()*FQuat(FVector::RightVector,UE_DOUBLE_PI) : Home.BayTurn();
    };
    const double TrayScale[] = {1.,LooseParts ? 1.35 : 2.65,.445,.445};
    if (LooseParts)
    {
        const auto StageLoose=[&](USceneComponent* Group,int Type,int Package)
        {
            // Project resting mat parts using the fixed unzoomed base camera so they stay
            // physically nailed to the ESD mat during Right-Click Zoom!
            const FVector Ray=MatBaseRay(MatSlot(Type,Package));
            const double Factor=TrayScale[Type];
            const FVector Location=MatBaseEye+Ray*((81.04-BaseZ[Type]*Factor-MatBaseEye.Z)/Ray.Z);
            const FTransform Target(TrayFace40(Type),Location,FVector(Factor));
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
    const double Travel = Snap ? 1. : Held ? Vectra::Bench39::Ease((1160.-PartPointer.X)/155.) : 0.;
    const double Size = FMath::Lerp(TrayScale[Step],Inspection.GetScale3D().X,Travel);
    const FQuat Facing = !Held ? TrayFace40(Step) : Snap || bReducedMotion ? Inspection.GetRotation() :
            FQuat::Slerp(TrayFace40(Step),Inspection.GetRotation(),Travel);
    FVector Pos;
    if (Snap)
    {
        Pos = Inspection.TransformPosition(PadOrigin+FVector(0.,0.,RestZ[Step]+SnapLift));
        DragAnchorWorldXY = FVector2D(Pos.X, Pos.Y);
        bHasDragAnchor = true;
    }
    else if (!Held)
    {
        // Resting active part stays anchored in fixed world space on the mat/tray even while RMB zooming.
        const FVector Ray = MatBaseRay(TrayCenter);
        const double Z = 81.04 - BaseZ[Step]*Size;
        Pos = MatBaseEye + Ray*((Z - MatBaseEye.Z)/Ray.Z);
        bHasDragAnchor = false;
    }
    else
    {
        // Dragged part stays cleanly anchored under the cursor raycast on the hover plane.
        const FVector2D P(FMath::Clamp(PartPointer.X,0.,1600.), FMath::Clamp(PartPointer.Y,0.,900.));
        const FVector Ray = ViewRay(P);
        const double Hover = RestZ[Step]+(Step<2 ? 3.5 : 4.5);
        const FVector LocalDirection = Inspection.InverseTransformVector(Ray);
        // The card can be viewed edge-on. Avoid a near-parallel intersection
            // lifting the part behind the camera as it crosses the board.
            const double Distance = LocalDirection.Z<-.001 && LocalEye.Z>Hover ? (Hover-LocalEye.Z)/LocalDirection.Z : -1.;
        const double AboveBoard = Eye.Z + Ray.Z*Distance;
        const double AboveMat = Step<2 ? 87. : 91.;
        const double Z = Distance>0. ? FMath::Max(AboveMat,AboveBoard) : AboveMat;
        Pos = Eye + Ray*((Z-Eye.Z)/Ray.Z);
        // Keep the projection attached to the pointer. A frame-based XY
        // limiter used to lag the release gate and snap after the zoom.
        const FVector Local40=Home.BayTurn().UnrotateVector(Pos-LabCenter);
        Pos=LabCenter+Home.BayTurn().RotateVector(FVector(FMath::Clamp(Local40.X,-36.,36.),
            FMath::Clamp(Local40.Y,-40.,46.),Local40.Z));
        DragAnchorWorldXY = FVector2D(Pos.X, Pos.Y);
        bHasDragAnchor = true;
    }
    USceneComponent* Piece = Step==0 ? GpuDie.Get() :
        Step==1 ? MemoryBanks[Lab.ChipsFitted()].Get() :
        Step==2 ? Cooler.Get() : Shroud.Get();
    const FTransform Desired(Facing,Pos,FVector(Size));
    if (!Piece->GetComponentTransform().Equals(Desired,1.e-8)) Piece->SetWorldTransform(Desired);
    if (!Piece->IsVisible()) Piece->SetVisibility(true,true);
};
