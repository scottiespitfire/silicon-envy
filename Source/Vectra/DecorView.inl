// A compact palette next to the actual apartment. The pawn stays put while
// the inspection camera frames each surface or follows a moved object.
if(Home.Painting())
{
    const bool Undo=Pressed(EKeys::R);
    const int Delta=Pressed(EKeys::Right) ? 1 : Pressed(EKeys::Left) ? -1 : 0;
    int Next=(Home.PaintIndex()+3+Delta)%3;
    for(int I=0;I<3;++I)
        if(Click && Over(60,310+I*65,280,54)) Next=I;
    if(Undo || Next!=Home.PaintIndex()) { Home.PickPaint(Next); Cue(Undo ? Vectra::UiBack : Vectra::UiAdjust); }

    // Project the actual wall into the viewport so every stroke tracks its
    // physical strip, even when the user's aspect ratio differs from 16:9.
    FVector2D Low,HighPoint;
    const FVector Origin=Office->GetActorLocation();
    if(GetWorld()->GetTimeSeconds()>=AllowClickAt && Home.FirstUnpainted()!=INDEX_NONE &&
       PlayerOwner->ProjectWorldLocationToScreen(Origin+Home.PaintEdge(false),Low) &&
       PlayerOwner->ProjectWorldLocationToScreen(Origin+Home.PaintEdge(true),HighPoint))
    {
        int Lane=INDEX_NONE;
        const bool Focus=bAutomated || FSlateApplication::Get().IsActive();
        if(Focus && PlayerOwner->IsInputKeyDown(EKeys::F)) Lane=Home.FirstUnpainted();
        if(Focus && Mouse && (Click || Down54(EKeys::LeftMouseButton)) &&
            MX>370 && MX*Scale+Left>=Low.X && MX*Scale+Left<HighPoint.X &&
            MY*Scale+Top>=HighPoint.Y && MY*Scale+Top<=Low.Y)
            Lane=FMath::FloorToInt(Home.Lanes*(MX*Scale+Left-Low.X)/(HighPoint.X-Low.X));
        if(Lane!=INDEX_NONE) Home.Roll(Lane,GetWorld()->GetDeltaSeconds());
    }
    const bool Ready=Home.FirstUnpainted()==INDEX_NONE;
    if(Ready && (Pressed(EKeys::Enter) || (Click && Over(60,654,280,54)))) { CloseDecor(true); return; }
    if(Click && Over(60,720,280,44)) { CloseDecor(false); return; }
    Round(40,207,320,578,12,SurfaceUI);
    Text(TEXT("Accent wall"),60,232,32,White,0,true);
    Text(TEXT("BEDROOM   /   WINDOW"),60,275,16,MutedUI,0,true);
    for(int I=0;I<3;++I)
    {
        const float Y=310+65*I;
        const bool On=I==Home.PaintIndex();
        Round(60,Y,280,54,6,On ? Lime : Over(60,Y,280,54) ? MutedUI : Hairline);
        Round(61,Y+1,278,52,5,Graphite);
        Round(72,Y+9,42,36,4,Home.DecorTint(0,I));
        Text(Home.DecorName(0,I),130,Y+15,22,On ? Lime : White,0,true);
    }
    const int Done=Home.PaintPercent();
    Text(TEXT("Coverage"),60,521,21,White);
    Readout(FString::FromInt(Done)+TEXT("%"),340,521,21,Lime,1.f);
    Round(60,557,280,6,3,Hairline);
    if(Done>0) Round(60,557,2.8f*Done,6,3,Lime);
    Text(Ready ? TEXT("Ready for inspection") : (TEXT("Hold ")+Walker->Bindings.Label(EKeys::LeftMouseButton)+TEXT(" on a strip")),60,578,21,White,0,true,280);
    Text(Ready ? Walker->Bindings.BuildLabel(EKeys::R)+TEXT("   Start over") : TEXT("Hold F to roll   /   ")+Walker->Bindings.BuildLabel(EKeys::R)+TEXT(" to reset"),60,611,19,MutedUI,0,false,280);
    Round(60,654,280,54,6,Ready ? Lime : Hairline);
    Text(Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT("   Keep paint"),200,669,22,Ready ? Graphite : MutedUI,.5f,true);
    Text(TEXT("Esc   Cancel"),200,730,21,Over(60,720,280,44) ? Lime : White,.5f);
    return;
}
if (bTVDecor)
{
    // Keep the sightline from the sofa clear. Preview only the support,
    // leaving the current channel, power and normal furniture inputs alone.
    const bool TVStandHot=Over(451,798,171,48);
    const bool TVWallHot=Over(630,798,193,48);
    const bool TVUndoHot=Over(860,798,108,48);
    const bool TVCancelHot=Over(983,798,156,48);
    const bool TVApplyHot=Over(1151,798,184,48);
    if (Click && TVCancelHot) { CloseDecor(false); return; }
    if (Pressed(EKeys::Enter) || (Click && TVApplyHot)) { CloseDecor(true); return; }
    if (Pressed(EKeys::Z) || (Click && TVUndoHot))
    {
        if (Home.CanUndoDecor()) Home.UndoDecor();
    }
    else if (Pressed(EKeys::Tab) || (Home.OnStand() ? Pressed(EKeys::Right) : Pressed(EKeys::Left)) ||
        (Click && (Home.OnStand() ? TVWallHot : TVStandHot)))
        Home.PreviewTV();

    const FStudioUI TVUI(Canvas,Left,Top,Scale);
    TVUI.Chip(248,782,1104,80,StudioInk.CopyWithNewOpacity(.96f),10);
    TVUI.Type(TEXT("TV placement"),273,810,21,StudioWhite,700,0,162);
    TVUI.Type(Walker->Bindings.BuildLabel(EKeys::Left)+TEXT(" / ")+Walker->Bindings.BuildLabel(EKeys::Right),273,834,17,StudioMuted,500,0,162);
    const auto TVChoice=[&](float X,float Width,const TCHAR* Label,bool Chosen,bool Hot)
    {
        TVUI.Field(X,798,Width,48,Chosen ? StudioLime : Hot ? StudioMuted : StudioRule,
            Hot ? StudioRule : StudioPanel,Chosen);
        if (Chosen)
        {
            TVUI.Line(X+15,822,X+20,827,StudioLime,2.5f);
            TVUI.Line(X+20,827,X+30,816,StudioLime,2.5f);
        }
        TVUI.Type(Label,X+Width*.5f+8,822,20,Chosen ? StudioLime : StudioWhite,600,.5f,Width-60);
    };
    TVChoice(451,171,TEXT("Stand"),Home.OnStand(),TVStandHot);
    TVChoice(630,193,TEXT("Wall mount"),!Home.OnStand(),TVWallHot);
    TVUI.Rect(841,802,1,40,StudioRule);
    if (TVUndoHot && Home.CanUndoDecor()) TVUI.Rect(860,798,108,48,StudioRule);
    TVUI.Type((Walker->Bindings.Build(EKeys::Z)==EKeys::Z ? FString(TEXT("Ctrl+Z Undo")) : Walker->Bindings.BuildLabel(EKeys::Z)+TEXT(" Undo")),914,822,16,Home.CanUndoDecor() ? StudioWhite : StudioMuted,600,.5f,98);
    if (TVCancelHot) TVUI.Rect(983,798,156,48,StudioRule);
    TVUI.Type(TEXT("Esc  Cancel"),1061,822,19,StudioWhite,600,.5f,144);
    TVUI.Chip(1151,798,184,48,TVApplyHot ? HoverLime : StudioLime,7);
    TVUI.Type(Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT("  Apply"),1243,822,20,StudioInk,700,.5f,164);
    return;
}
static_assert(Vectra::FHomeControls::DecorRows==12);
constexpr const TCHAR* DecorLabels[]={
    TEXT("Wall paint"),TEXT("Wallpaper"),TEXT("Ceiling"),TEXT("Cabinets"),
    TEXT("Rug"),TEXT("Framed print"),TEXT("Basil"),TEXT("Paperbacks"),
    TEXT("Home desk"),TEXT("Floorboards"),TEXT("Office chair"),TEXT("Workstation")
};
constexpr const TCHAR* DecorPlaces[]={
    TEXT("Living room and bedroom"),TEXT("Behind the sofa and bed"),TEXT("Living room and bedroom"),
    TEXT("Upper and lower cabinets"),TEXT("Rug placement"),TEXT("Bedroom divider wall"),
    TEXT("Plant placement"),TEXT("Book placement"),TEXT("Computer and printer"),
    TEXT("Both rooms"),TEXT("Office chair"),TEXT("Bench and test equipment")
};
const auto DecorY=[](int32 I){return 177.f+49.f*I+(I>=5 ? 24.f : 0.f);};
const bool CancelOver=Over(55,782,166,56), ApplyOver=Over(233,782,209,56);
const bool ClearOver=Over(343,52,99,46);
const bool UndoOver=Over(237,52,104,46);
const auto StillPacked=[&](int32 Row){
    if(Row==Home.RugRow) return !Home.MoveInReady(2);
    if(Row==5 || Row==7) return !Home.MoveInReady(5);
    if(Row==6) return !Home.MoveInReady(6);
    return Row==Home.ChairRow && !Home.MoveInReady(3);
};
const bool CanTurn=!StillPacked(Home.DecorRow()) && (Home.DecorRow()==Home.RugRow || Home.DecorRow()==6 || Home.DecorRow()==7);
const bool RotateOver=CanTurn && Over(481,788,110,55);
const bool BayPick=Home.bHasBench && Over(238,DecorY(Home.BenchRow)-23,67,46);
const bool PickOver=Over(219,DecorY(Home.RugRow)-23,65,46);
const bool DeskPick=Over(238,DecorY(Home.DeskRow)-23,67,46);
const bool SeatMove=bMoveDesk || bMoveChair || bMoveSofa || bMoveConsole;
const double RugHalfX=bMoveDesk ? 40. : bMoveConsole ? WorkshopMovement::ConsoleHalfX : bMoveBay ? 40. : bMoveChair ? 33.5 : bMoveSofa ? 37. : 101.;
const double RugHalfY=bMoveDesk ? 90. : bMoveConsole ? WorkshopMovement::ConsoleHalfY : bMoveBay ? 95. : bMoveChair ? 33. : bMoveSofa ? 77. : 117.12;
// Deproject in viewport pixels. The room origin can be offset from the world.
const auto RugCenter=[](const FVector& Pose){return FVector(Pose.X,Pose.Y,1.);};
const auto RugPoint=[](const FVector& Pose,const FVector& Local)
{
    return FRotator(0.,Pose.Z,0.).RotateVector(Local)+FVector(Pose.X,Pose.Y,1.);
};
const auto RugFloor=[&](FVector& Point)
{
    FVector RayStart,RayDir;
    if (!Mouse || !PlayerOwner->DeprojectScreenPositionToWorld(Left+MX*Scale,Top+MY*Scale,RayStart,RayDir) ||
        RayDir.Z>=-.001) return false;
    RayStart-=Office->GetActorLocation();
    const double Range=(1.-RayStart.Z)/RayDir.Z;
    if (Range<0. || Range>2400.) return false;
    Point=RayStart+RayDir*Range;
    Point.Z=1.;
    return !Point.ContainsNaN();
};
const auto RugFits=[](const FVector& Pose){return Vectra::FitsRug(Pose.X,Pose.Y,Pose.Z);};
const auto KeepRug=[&](FVector Pose)
{
    if (!RugFits(Pose)) return;
    Home.StageRug(Pose);
    RugPreview=RugDraft();
    ApplyRug(RugPreview);
    bRugMove=bRugEye=false;
    Cue(Vectra::UiConfirm);
};
if (bRugMove)
{
    const bool InstallingBench=bMoveBay && Home.Installing();
    const bool MovingStation=bMoveDesk || bMoveBay || bMoveChair;
    // Once a draft has edits, drops join the batch until Apply. A clean
    // draft also supports instant placement without a second confirmation.
    const bool SingleDrop=!InstallingBench && PendingCarton==INDEX_NONE && !Home.CanUndoDecor();
    const bool DirectKey=Pressed(EKeys::Enter) &&
        (PlayerOwner->IsInputKeyDown(EKeys::LeftControl) || PlayerOwner->IsInputKeyDown(EKeys::RightControl));
    const float MoveHelpHeight=(MovingStation || bMoveConsole) ? 320.f : 252.f;
    const bool OnHelp=Over(32,40,352,MoveHelpHeight);
    const bool RoomHot=MovingStation && Over(46,245,324,35);
    const bool OnBar=Over(361,793,878,69);
    const bool CancelMove=Over(374,804,147,46);
    const bool PlaceMove=Over(1052,804,174,46);
    if (Pressed(EKeys::Z) || (Click && CancelMove))
    {
        if (InstallingBench || PendingCarton!=INDEX_NONE) { CloseDecor(false); return; }
        Home.bFloatingBay=false;
        if(SeatMove) Home.ShowSeats(Home.Seating());
        bMoveDesk=bMoveConsole=bMoveSofa=bMoveChair=bMoveBay=bRugMove=bRugEye=false;
        SyncWorkshop();
        RugPreview=RugDraft();
        ApplyRug(RugPreview);
        Cue(Vectra::UiBack);
        return;
    }
    const bool Fine=PlayerOwner->IsInputKeyDown(EKeys::LeftShift) || PlayerOwner->IsInputKeyDown(EKeys::RightShift);
    const bool Freehand=PlayerOwner->IsInputKeyDown(EKeys::LeftAlt) || PlayerOwner->IsInputKeyDown(EKeys::RightAlt);
    if (Pressed(EKeys::G)) bRugGrid=!bRugGrid;
    const bool Snap=bRugGrid && !Freehand;
    const bool SwitchRoom=((!SeatMove || bMoveDesk || bMoveChair) && (Pressed(EKeys::M) || Pressed(EKeys::Tab))) || (Click && RoomHot);
    const bool TuckHot=bMoveChair && Over(46,286,324,33);
    auto AlignedChair=Home.Seating();
    if(bMoveChair) WorkshopMovement::AlignChair(AlignedChair,Home.DeskOffset().X);
    const FVector TuckPose(AlignedChair.ChairX,AlignedChair.ChairY,AlignedChair.ChairYaw);
    const bool Aligned=bMoveChair && TuckPose.Equals(RugPreview,.001);
    const bool Tuck=bMoveChair && (Pressed(EKeys::T) || (Click && TuckHot));
    const bool EyeView=Pressed(EKeys::F);
    const int OrbitStep=Pressed(EKeys::D) ? 1 : Pressed(EKeys::A) ? -1 : 0;
    if (Tuck)
    {
        RugPreview=TuckPose;
        bRugNorth=RugPreview.Y>220.;
        bRugEye=false;
        RugGrip=FVector::ZeroVector;
    }
    else if (SwitchRoom)
    {
        bRugNorth=!bRugNorth;
        bRugEye=false;
        // Carry the whole station across with its local grip and angle.
        // For a rug only the camera crosses rooms.
        if (MovingStation) RugPreview.Y+=bRugNorth ? 460. : -460.;
    }
    if (EyeView) bRugEye=!bRugEye;
    if (OrbitStep) RugOrbit=FMath::UnwindDegrees(RugOrbit+OrbitStep*(Fine ? 3. : 15.));
    const bool CameraEdit=Tuck || SwitchRoom || EyeView || OrbitStep!=0;
    const int TurnStep=(Pressed(EKeys::MouseScrollUp) || Pressed(EKeys::E)) ? 1 :
        (Pressed(EKeys::MouseScrollDown) || Pressed(EKeys::Q)) ? -1 : 0;
    const int Along=Pressed(EKeys::Up) ? 1 : Pressed(EKeys::Down) ? -1 : 0;
    const int Across=Pressed(EKeys::Right) ? 1 : Pressed(EKeys::Left) ? -1 : 0;
    const FVector2D Pointer(MX,MY);
    const bool PointerMoved=Mouse && Clock>=AllowClickAt && (((SeatMove || InstallingBench) && RugMouse.X<0.) ? Click : !Pointer.Equals(RugMouse,.01));
    if (Mouse) RugMouse=Pointer;
    FVector Hit=FVector::ZeroVector;
    const bool OnFloor=!OnBar && !OnHelp && RugFloor(Hit);
    const bool Follow=PointerMoved && OnFloor && !CameraEdit && !Along && !Across;
    const bool Adjusted=Tuck || TurnStep || Along || Across || Follow || (SwitchRoom && MovingStation);
    if (Adjusted)
    {
        // Grip stays in rug-local space. A keyboard nudge or camera change
        // must survive a stationary pointer, even on the next frame.
        FVector PivotPoint=Follow ? Hit : RugPoint(RugPreview,RugGrip);
        const double Yaw=FMath::UnwindDegrees(RugPreview.Z+TurnStep*(Fine ? 1. : 15.));
        const double StepCm=Fine || Freehand ? 1. : 10.;
        PivotPoint+=FRotator(0.,ViewCamera->GetActorRotation().Yaw,0.).RotateVector(FVector(Along,Across,0.)*StepCm);
        FVector Center=PivotPoint-FRotator(0.,Yaw,0.).RotateVector(RugGrip);
        if (Snap && (Follow || Along || Across))
        {
            Center.X=FMath::GridSnap(Center.X,StepCm);
            Center.Y=FMath::GridSnap(Center.Y,StepCm);
        }
        RugPreview=FVector(Center.X,Center.Y,Yaw);
        if(bMoveBay)
        {
            Home.bFloatingBay=true;
            Home.FloatingBay=RugPreview;
            SyncWorkshop();
        }
        else if(!SeatMove) ApplyRug(RugPreview);
    }
    const FVector PawnPosition=Walker->EyeLocation()-Office->GetActorLocation();
    auto Seating=Home.Seating();
    if(SeatMove)
    {
        if(bMoveDesk)
        {
            Seating.CustomDesk=true;
            Seating.DeskX=RugPreview.X;
            Seating.DeskY=RugPreview.Y;
            Seating.DeskYaw=RugPreview.Z;
        }
        else if(bMoveConsole)
        {
            Seating.ConsoleX=RugPreview.X;
            Seating.ConsoleY=RugPreview.Y;
            Seating.ConsoleYaw=RugPreview.Z;
        }
        else if(bMoveSofa)
        {
            Seating.X=RugPreview.X;
            Seating.Y=RugPreview.Y;
            Seating.Yaw=RugPreview.Z;
        }
        else if(Seating.CustomChair || !RugPreview.Equals(
            FVector(Home.DeskOffset().X-80.5,(Home.LayoutPreview()&Home.ChairOut) ? -1. : -131.,0.),.01))
        {
            Seating.CustomChair=true;
            Seating.ChairX=RugPreview.X;
            Seating.ChairY=RugPreview.Y;
            Seating.ChairYaw=RugPreview.Z;
        }
    }
    // A second tuck press places without moving the pointer across the floor.
    const bool DirectDrop=SingleDrop && (DirectKey || (Click && (OnFloor || PlaceMove))) && !Tuck;
    const bool PlaceRequested=Tuck ? Aligned : !(MovingStation && SwitchRoom) &&
        (Pressed(EKeys::Enter) || (Click && (OnFloor || PlaceMove)));
    if ((SeatMove || bMoveBay) && (Adjusted || PlaceRequested))
    {
        if (SeatMove)
        {
            Home.ShowSeats(Seating);
            if(bMoveDesk) SyncWorkshop();
        }
        Home.SetBayOccupant(PawnPosition);
        SeatBlock=Home.LiveRoomIssue(Seating,Home.LayoutPreview(),bMoveBay ? RugPreview : Home.BayPose(),
            Home.bHasBench,&PawnPosition);
    }
    const TCHAR* Obstacle=(SeatMove || bMoveBay) ? SeatBlock : nullptr;
    const bool Fits=(SeatMove || bMoveBay) ? !Obstacle : RugFits(RugPreview);
    if (Fits && PlaceRequested)
    {
        if(bMoveBay)
        {
            Home.MoveBay(RugPreview);
            if(!Home.PlacementIssue().IsEmpty()) return;
            // A boxed purchase finishes here. CloseDecor owns the delivery
            // transaction and its single confirmation sound.
            if (InstallingBench) { CloseDecor(true); return; }
            bMoveBay=bRugMove=bRugEye=false;
            SyncWorkshop();
            Cue(Vectra::UiConfirm);
        }
        else if(SeatMove)
        {
            Home.PlaceSeat(Seating);
            if(!Home.PlacementIssue().IsEmpty() || Home.Seating()!=Seating) return;
            bMoveDesk=bMoveConsole=bMoveSofa=bMoveChair=bRugMove=bRugEye=false;
            Cue(Vectra::UiConfirm);
        }
        else KeepRug(RugPreview);
        if(DirectDrop && !bRugMove) Home.MarkDirectDrop54();
        if((DirectDrop || PendingCarton!=INDEX_NONE) && !bRugMove) CloseDecor(true);
        return;
    }
    const auto Outline=Fits ? HoverLime : WarnAmber;
    const auto ProjectFloor=[&](FVector P,FVector2D& Screen)
    {
        return PlayerOwner->ProjectWorldLocationToScreen(P+Office->GetActorLocation(),Screen);
    };
    if (Snap && !bRugEye && !bMoveDesk && !bMoveBay && !bMoveConsole)
    {
        const FVector Base(FMath::GridSnap(RugPreview.X,10.),FMath::GridSnap(RugPreview.Y,10.),1.);
        for (int I=-2;I<=2;++I) for (int J=-2;J<=2;++J)
        {
            FVector2D Dot;
            if (ProjectFloor(Base+FVector(I*10.,J*10.,0.),Dot))
                Box(float((Dot.X-Left)/Scale)-1,float((Dot.Y-Top)/Scale)-1,2,2,White.CopyWithNewOpacity(.65f));
        }
    }
    // Match the work surface under the cursor. Floor projection made
    // the outline look too small and put the grid on top of the keyboard.
    const double BorderHeight=bMoveDesk || bMoveBay ? 74. : bMoveConsole ? 77. : 0.;
    FVector2D Corners[4];
    bool Seen[4];
    for (int I=0;I<4;++I)
        Seen[I]=ProjectFloor(RugPoint(RugPreview,FVector(I==1 || I==2 ? RugHalfX : -RugHalfX,
            I>=2 ? RugHalfY : -RugHalfY,BorderHeight)),Corners[I]);
    for (int I=0;I<4;++I)
    {
        const int J=(I+1)%4;
        if (Seen[I] && Seen[J])
            DrawLine(Corners[I].X,Corners[I].Y,Corners[J].X,Corners[J].Y,Outline,2.f*Scale);
    }
    Round(32,40,352,MoveHelpHeight,5,Graphite.CopyWithNewOpacity(.94f));
    Text(InstallingBench ? TEXT("Install bench") : bMoveDesk ? TEXT("Move desk") : bMoveConsole ? TEXT("Move cabinet") : bMoveSofa ? TEXT("Move sofa") : bMoveChair ? TEXT("Move chair") : bMoveBay ? TEXT("Move bench") : TEXT("Move rug"),53,56,26,White,0,true,207);
    Readout(FString::Printf(TEXT("%.0f deg"),RugPreview.Z),364,60,20,Outline,1);
    const FString RugHints[]={TEXT("Mouse or ")+Vectra::PlacementDirections54(Walker->Bindings)+TEXT("   Move"),Walker->Bindings.PointerLabel()+TEXT(" or ")+Walker->Bindings.BuildLabel(EKeys::Q)+TEXT(" / ")+Walker->Bindings.BuildLabel(EKeys::E)+TEXT("    Rotate"),
        TEXT("Shift    Fine       Alt    Freehand"),Freehand ? TEXT("Freehand   /   Alt held") :
        !bRugGrid ? Walker->Bindings.BuildLabel(EKeys::G)+TEXT("    Grid off") : Fine ? Walker->Bindings.BuildLabel(EKeys::G)+TEXT("    Grid on   /   1 cm") : Walker->Bindings.BuildLabel(EKeys::G)+TEXT("    Grid on   /   10 cm"),
        TEXT("A / D    Orbit       F    Switch view"),(SeatMove || bMoveBay) ? (PendingCarton!=INDEX_NONE ? Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT(" places it here") : SingleDrop ? Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT(" adds to a group") : TEXT("Apply to keep the group")) : bRugNorth ? Walker->Bindings.BuildLabel(EKeys::M)+TEXT("    View living room") : Walker->Bindings.BuildLabel(EKeys::M)+TEXT("    View bedroom")};
    for (int I=0;I<(MovingStation ? 5 : 6);++I) Text(RugHints[I],53,99+31*I,19,MutedUI,0,false,312);
    if (MovingStation)
    {
        Round(46,245,324,35,4,RoomHot ? HoverLime : Hairline);
        Text(bRugNorth ? Walker->Bindings.BuildLabel(EKeys::M)+TEXT("   Move to living room") : Walker->Bindings.BuildLabel(EKeys::M)+TEXT("   Move to bedroom"),
            53,251,19,RoomHot ? Graphite : Lime,0,true,312);
        if(bMoveChair)
        {
            Round(46,286,324,33,4,TuckHot ? HoverLime : Hairline);
            Text(Aligned && Fits ? TEXT("T   Place under desk") : TEXT("T   Tuck under desk"),
                53,292,19,TuckHot ? Graphite : Lime,0,true,312);
        }
        else Text(InstallingBench ? Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT(" installs the bench here.") :
            bMoveDesk ? TEXT("PC and printer move with the desk.") : TEXT("The card and tools stay on the bench."),
            53,294,18,White,0,true,312);
        Text(InstallingBench ? TEXT("Esc keeps it in the box.") :
            bMoveDesk ? TEXT("Move the chair separately.") : PendingCarton!=INDEX_NONE ? Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT(" places it here.") : SingleDrop ? Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT(" adds to a group.") : TEXT("Apply to keep the group."),
            53,322,18,MutedUI,0,false,312);
    }
    else if (bMoveConsole)
    {
        Box(53,285,310,1,Hairline);
        Text(Home.OnStand() ? TEXT("TV and radio move with the cabinet.") : TEXT("Radio moves. TV stays on the wall."),
            53,297,19,White,0,true,312);
        Text(TEXT("On foot, aim at the TV and press ")+Walker->Bindings.Label(EKeys::B)+TEXT(" to remount."),
            53,324,18,MutedUI,0,false,312);
    }
    Round(361,793,878,69,5,Graphite);
    Round(374,804,147,46,4,CancelMove?Hairline:SurfaceUI);
    Text(TEXT("Esc   Cancel"),447,817,19,White,.5f,true);
    const FString DropHint=SingleDrop ?
        Vectra::PlacementDropHint54(Walker->Bindings) :
        (InstallingBench ? TEXT("Choose a clear spot to install") :
        PendingCarton!=INDEX_NONE ? TEXT("Choose a clear spot to place") : TEXT("Stage here, then Apply the group"));
    Text(Obstacle ? Obstacle : !Fits ? TEXT("Keep the rug inside one room, clear of walls.") :
        !OnFloor && !OnBar && Mouse ? TEXT("Point at the floor or nudge into place") :
        *DropHint,786,815,19,Outline,.5f,true,500);
    Round(1052,804,174,46,4,Fits ? (PlaceMove?HoverLime:Signal) : Hairline);
    Text(InstallingBench ? Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT("  Install") : SingleDrop ? TEXT("Place now") : PendingCarton!=INDEX_NONE ? Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT("   Place") : Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT("   Stage"),1139,816,21,Fits?Graphite:MutedUI,.5f,true,162);
    return;
}
const bool SofaButton=Over(485,44,198,53);
const bool ChairButton=Over(692,44,219,53);
const bool CabinetButton=Over(920,44,220,53);
const bool SwapButton=Over(1149,44,306,53);
const bool PotButton=Over(925,106,215,53);
const bool ShelfButton=Over(692,106,219,53);
if((Click && PotButton) || Pressed(EKeys::N))
{
    if(!Home.MoveInReady(6)) return;
    StartPlantMove(0);
    return;
}
if((Click && ShelfButton) || Pressed(EKeys::L))
{
    bLayoutShelf=true;
    LayoutOverwrite=INDEX_NONE;
    LayoutMessage.Reset();
    Cue(Vectra::UiOpen);
    return;
}
const bool ShowPrinterMove=!Home.Installing() && CanMovePrinter();
const bool PrinterButton=ShowPrinterMove && Over(1149,106,306,53);
const bool ShowToolMove=!Home.Installing() && CanMoveTools();
const bool ToolButton=ShowToolMove && Over(1149,168,306,53);
if (ShowToolMove && ((Click && ToolButton) || Pressed(EKeys::K)))
{
    StartToolMove();
    return;
}
if (ShowPrinterMove && ((Click && PrinterButton) || Pressed(EKeys::P)))
{
    StartPrinterMove();
    return;
}
const bool SwapRequested=(Click && SwapButton) || Pressed(EKeys::X);
const bool CabinetSelected=(Click && CabinetButton) || Pressed(EKeys::V);
const bool SofaSelected=(Click && SofaButton) || Pressed(EKeys::C);
const bool DeskSelected=(Click && DeskPick) || (Pressed(EKeys::M) && Home.DecorRow()==Home.DeskRow);
if(DeskSelected || CabinetSelected || SofaSelected || (Click && ChairButton) || (Pressed(EKeys::M) && Home.DecorRow()==Home.ChairRow))
{
    if(!DeskSelected && !Home.MoveInReady(CabinetSelected ? 1 : SofaSelected ? 0 : 3)) return;
    StartSeatMove(!CabinetSelected && SofaSelected,CabinetSelected,DeskSelected);
    RugMouse=FVector2D(MX,MY);
    Cue(Vectra::UiOpen);
    return;
}
if(Home.bHasBench && ((Click && BayPick) || (Home.DecorRow()==Home.BenchRow && Pressed(EKeys::M))))
{
    Home.PreviewDecor(Home.BenchRow,0);
    bMoveBay=bRugMove=true;
    bRugEye=false;
    RugOrbit=0.;
    RugGrip=FVector::ZeroVector;
    RugMouse=FVector2D(MX,MY);
    RugPreview=Home.BayPose();
    bRugNorth=RugPreview.Y>220.;
    SeatBlock=nullptr;
    Cue(Vectra::UiOpen);
    return;
}
// The hooks sit on the divider, in world space. Project through the same
// camera as the print so the hit targets also work in a letterboxed window.
const auto HookPoint=[&](int32 Index,FVector2D& Out)
{
    const auto& Hook=Vectra::WallPrint::Hooks[Index];
    FVector2D Screen;
    if(!PlayerOwner->ProjectWorldLocationToScreen(
        Office->GetActorLocation()+FVector(Hook.X,230.,Hook.Z),Screen)) return false;
    Out={(Screen.X-Left)/Scale,(Screen.Y-Top)/Scale};
    return Out.X>485. && Out.X<1575. && Out.Y>150. && Out.Y<765.;
};
const auto ShelfX=[](int32 I){return 609.f+287.f*I;};
int32 SupportPick=INDEX_NONE;
if(Home.DecorRow()==5)
{
    for(int32 I=0;I<Vectra::WallPrint::Count;++I)
    {
        FVector2D Center;
        if(HookPoint(I,Center) && Over(Center.X-32,Center.Y-32,64,64)) SupportPick=I;
    }
}
else if(Home.DecorRow()==7)
{
    for(int32 I=0;I<3;++I)
        if((I==1 || Home.MoveInReady(4)) && Over(ShelfX(I),788,272,55)) SupportPick=I;
}
if (Home.MoveInReady(2) && (Pressed(EKeys::M) || (Click && (PickOver || (MX>464 && Home.DecorRow()!=5 && Home.DecorRow()!=7 && !RotateOver && !SwapButton && MY<780)))))
{
    FVector Hit=FVector::ZeroVector;
    const FVector StartPose=RugDraft();
    const bool DirectPick=Click && !PickOver && !Pressed(EKeys::M);
    const bool HitFloor=DirectPick && RugFloor(Hit);
    const FVector Grip=HitFloor ?
        FRotator(0.,-StartPose.Z,0.).RotateVector(Hit-RugCenter(StartPose)) : FVector::ZeroVector;
    if (!DirectPick || (HitFloor && FMath::Abs(Grip.X)<=RugHalfX && FMath::Abs(Grip.Y)<=RugHalfY))
    {
        Home.PreviewDecor(Home.RugRow,0);
        bRugMove=true;
        bRugEye=false;
        bRugNorth=StartPose.Y>225.;
        RugOrbit=0.;
        RugGrip=Grip;
        RugMouse=FVector2D(MX,MY);
        RugPreview=StartPose;
        ApplyRug(RugPreview);
        Cue(Vectra::UiOpen);
        return;
    }
}
if(Click && CancelOver)
{
    CloseDecor(false);
    return;
}
if(Pressed(EKeys::Enter) || (Click && ApplyOver))
{
    CloseDecor(true);
    return;
}
const uint32 PreviousPreview=Home.DecorPreview();
const uint8 PreviousLayout=Home.LayoutPreview();
const bool PreviousBay=Home.BayInset();
const FVector PriorBenchPose=Home.BayPose();
const FTransform PriorDeskPose=Home.DeskPose();
const int32 PriorRow=Home.DecorRow();
struct FRugMove
{
    const FKey& Code;
    const TCHAR* Name;
    const TCHAR* Direction;
    int32 Forward,Right;
};
const FRugMove RugMoves[]={
    {EKeys::A,TEXT("A"),TEXT("Left"),0,-1},
    {EKeys::D,TEXT("D"),TEXT("Right"),0,1},
    {EKeys::W,TEXT("W"),TEXT("Forward"),1,0},
    {EKeys::S,TEXT("S"),TEXT("Back"),-1,0}
};
const auto RugButtonX=[](int32 I){ return 864.f+139.f*I; };
const auto RugButtonHot=[&](int32 I){ return Over(RugButtonX(I),795,131,46); };
if (SwapRequested)
{
    // SwapStations validates both destinations together and keeps one undo
    // entry. Select the bench only after success so Z restores the old view.
    Home.SetBayOccupant(Walker->EyeLocation()-Office->GetActorLocation());
    if (Home.SwapStations())
    {
        Home.PreviewDecor(Home.BenchRow,0);
        SeatBlock=nullptr;
    }
}
else if(Click && !StillPacked(PriorRow) && SupportPick!=INDEX_NONE) Home.PreviewDecor(PriorRow,SupportPick-Home.DecorIndex(PriorRow));
else if(Pressed(EKeys::Z) || (Click && UndoOver)) Home.UndoDecor();
else if(CanTurn && (Pressed(EKeys::T) || (Click && RotateOver))) Home.RotateDecor();
else if(Pressed(EKeys::R) || (Click && ClearOver))
    Home.ResetDecor();
else if(Click)
{
    for(int32 I=0;I<Home.DecorRows;++I)
    {
        const float Y=DecorY(I);
        if(!Over(52,Y-24,393,48)) continue;
        Home.PreviewDecor(I,StillPacked(I) ? 0 : MX>=376 ? 1 : MX>=312 ? -1 : 0);
        break;
    }
    if(PriorRow==Home.RugRow && !StillPacked(PriorRow))
        for(int32 I=0;I<UE_ARRAY_COUNT(RugMoves);++I)
            if(RugButtonHot(I)) Home.NudgeRug(RugMoves[I].Forward,RugMoves[I].Right);
}
else
{
    const int32 Move=Pressed(EKeys::Down) ? 1 : Pressed(EKeys::Up) ? -1 : 0;
    const int32 Delta=Pressed(EKeys::Right) ? 1 : Pressed(EKeys::Left) ? -1 : 0;
    if(Move || Delta) Home.PreviewDecor((PriorRow+Move+Home.DecorRows)%Home.DecorRows,StillPacked(PriorRow) ? 0 : Delta);
    else if(PriorRow==Home.RugRow && !StillPacked(PriorRow))
        for(const auto& Nudge:RugMoves)
            if(Pressed(Nudge.Code)) Home.NudgeRug(Nudge.Forward,Nudge.Right);
}
const int32 SelectedDecor=Home.DecorRow();
const bool StationsMoved=!Home.BayPose().Equals(PriorBenchPose,.00001) || !Home.DeskPose().Equals(PriorDeskPose,.00001);
// Moving printers and tools changes the local transform without moving
// the desk or bench. Undo must update these attachments immediately too.
if (StationsMoved || Pressed(EKeys::Z) || (Click && UndoOver) || Pressed(EKeys::R) || (Click && ClearOver))
{
    ApplyRug(RugDraft());
    SyncWorkshop();
}
if(StationsMoved || PreviousLayout!=Home.LayoutPreview() || PreviousPreview!=Home.DecorPreview() || PriorRow!=SelectedDecor || PreviousBay!=Home.BayInset()) Cue(Vectra::UiAdjust);
const bool WorktopChanged=Home.DecorChanged(Home.BenchRow);
const bool DirtyDecor=Home.SeatsChanged() || Home.Layout()!=Home.LayoutPreview() || Home.Pack()!=Home.DecorPreview() ||
    WorktopChanged || Home.DecorChanged(Home.RugRow);
const FLinearColor DecorSoft=Swatch(0xB4BDC6), DecorFocus=Swatch(0x27331F), DecorHover=Swatch(0x21262A);
const auto DecorLine=[&](float X,float Y,float X1,float Y1,FLinearColor C,float Width=2.f){
    DrawLine(Left+X*Scale,Top+Y*Scale,Left+X1*Scale,Top+Y1*Scale,C,FMath::Max(1.f,Width*Scale));
};
const auto DecorChip=[&](int32 I,float X,float Y)
{
    const int32 Pick=Home.DecorIndex(I);
    const FLinearColor Tint=Home.DecorTint(I,Pick);
    Round(X,Y,43,43,7,I<5 ? Tint : Graphite);
    if(I==1)
    {
        if(Pick==1)
            for(int J=0;J<4;++J) Box(X+7+9*J,Y+3,3,37,Swatch(0xB2926E));
        if(Pick==2)
            for(int J=0;J<4;++J)
            {
                const float U=X+13+17*(J%2),V=Y+13+17*(J/2);
                const auto C=Swatch(0x547A69);
                DecorLine(U,V-6,U+6,V,C); DecorLine(U+6,V,U,V+6,C);
                DecorLine(U,V+6,U-6,V,C); DecorLine(U-6,V,U,V-6,C);
            }
    }
    if(I==3)
    {
        Box(X+2,Y+21,39,2,Graphite);
        if(!Pick) Round(X+1,Y+23,41,19,5,Swatch(0xC1B7A8));
        Box(X+15,Y+15,13,2,White);
        Box(X+15,Y+27,13,2,Pick ? White : Graphite);
    }
    if(I==4)
    {
        for(int J:{5,9,33,37}) Box(X+3,Y+J,37,1,Swatch(0xEDD195));
        for(int J=0;J<3;++J) Box(X+10+9*J,Y+20,4,4,Swatch(0xEDD195));
    }
    if(I==5)
    {
        Box(X+8,Y+5,27,33,White);
        Box(X+11,Y+8,21,24,Swatch(0xF79050));
        Round(X+15,Y+11,8,8,4,Swatch(0xFDE58A));
        for(int J=0;J<21;++J)
        {
            const float Height=5+3*FMath::Sin(.23f*J);
            Box(X+11+J,Y+32-Height,1,Height,Swatch(0x287076));
        }
    }
    if(I==6)
    {
        Round(X+17,Y+5,9,19,4,Swatch(0x9CC354));
        Round(X+8,Y+12,10,12,5,Swatch(0x538E68));
        Round(X+25,Y+10,10,14,5,Swatch(0x69A96C));
        Round(X+13,Y+23,17,14,3,Swatch(0xD0B999));
        Box(X+11,Y+23,21,4,Swatch(0xFAE4C6));
    }
    if(I==Home.FloorRow)
        for(int J=0;J<4;++J)
        {
            Box(X+4,Y+4+9*J,35,8,Tint);
            Box(X+(J%2 ? 11 : 28),Y+4+9*J,1,8,Graphite);
        }
    if(I==Home.ChairRow)
    {
        Round(X+9,Y+5,6,22,3,DecorSoft);
        Round(X+10,Y+21,24,6,3,White);
        Box(X+20,Y+27,3,7,White);
        Box(X+12,Y+34,19,2,DecorSoft);
    }
    if(I==Home.BenchRow || I==Home.DeskRow)
    {
        Box(X+6,Y+24,31,3,White);
        for(int J:{9,31}) Box(X+J,Y+27,3,9,DecorSoft);
        Round(X+9,Y+7,21,13,2,DecorSoft);
        Box(X+11,Y+9,17,9,Graphite);
        Box(X+14,Y+14,10,2,HoverLime);
        Box(X+18,Y+20,3,4,DecorSoft);
    }
    if(I==7)
    {
        const FLinearColor Covers[]={Swatch(0xC15132),Swatch(0xD99738),Swatch(0x428579)};
        for(int J=0;J<3;++J)
        {
            const float U=X+10-J*2,V=Y+8+9*J;
            Round(U,V,27,8,2,Covers[J]);
            Box(U+4,V+2,23,4,Swatch(0xEADFC5));
        }
    }
};

const auto DecorButton=[&](float X,float Y,float W,float H,bool Hot,const TCHAR* KeyText,const TCHAR* Label,bool Enabled=true)
{
    VectraUI::FCanvasFill BtnFill(360);
    const float SX=Left+X*Scale, SY=Top+Y*Scale, SW=W*Scale, SH=H*Scale, SR=7.f*Scale;
    BtnFill.SoftRect(SX,SY+2.f*Scale,SW,SH,SR,StudioInk.CopyWithNewOpacity(.34f),4.f*Scale,6.f*Scale);
    BtnFill.SoftRect(SX-Scale,SY-Scale,SW+2.f*Scale,SH+2.f*Scale,SR+.5f*Scale,Hot ? StudioLime : StudioRule.CopyWithNewOpacity(.88f));
    BtnFill.SoftRect(SX,SY,SW,SH,SR,Hot ? StudioLime : StudioInk.CopyWithNewOpacity(.90f));
    if(!Hot) BtnFill.SoftRect(SX+8.f*Scale,SY+.5f*Scale,FMath::Max(2.f*Scale,SW-16.f*Scale),Scale,.5f*Scale,StudioWhite.CopyWithNewOpacity(.11f));
    BtnFill.Flush(Canvas);
    if(KeyText && KeyText[0])
    {
        const float KW=FMath::Clamp(17.f+10.f*FString(KeyText).Len(),30.f,84.f);
        Round(X+11.f,Y+12.f,KW,H-24.f,4.f,Hot ? StudioInk.CopyWithNewOpacity(.18f) : Swatch(0x223033));
        Text(KeyText,X+11.f+KW*.5f,Y+13.f,18,Hot ? StudioInk : Enabled ? StudioLime : MutedUI,.5f,true,KW-4.f);
        Text(Label,X+11.f+KW+12.f,Y+13.f,20,Hot ? StudioInk : Enabled ? StudioWhite : MutedUI,0.f,true,W-KW-32.f);
    }
    else
    {
        Text(Label,X+W*.5f,Y+13.f,20,Hot ? StudioInk : Enabled ? StudioWhite : MutedUI,.5f,true,W-20.f);
    }
};
DecorButton(925,106,215,53,PotButton,*Walker->Bindings.BuildLabel(EKeys::N),Home.MoveInReady(6) ? TEXT("Move plants") : TEXT("Plants boxed"),Home.MoveInReady(6));
DecorButton(692,106,219,53,ShelfButton,*Walker->Bindings.BuildLabel(EKeys::L),TEXT("Layouts"));
DecorButton(485,44,198,53,SofaButton,*Walker->Bindings.BuildLabel(EKeys::C),Home.MoveInReady(0) ? (TEXT("Move sofa")) : TEXT("Sofa boxed"),Home.MoveInReady(0));
DecorButton(692,44,219,53,ChairButton,nullptr,Home.MoveInReady(3) ? (TEXT("Move desk chair")) : TEXT("Chair boxed"),Home.MoveInReady(3));
DecorButton(920,44,220,53,CabinetButton,*Walker->Bindings.BuildLabel(EKeys::V),Home.MoveInReady(1) ? (TEXT("Move cabinet")) : TEXT("TV boxed"),Home.MoveInReady(1));
DecorButton(1149,44,306,53,SwapButton,*Walker->Bindings.BuildLabel(EKeys::X),TEXT("Swap desk and bench"),Home.bHasBench);
if (ShowPrinterMove)
    DecorButton(1149,106,306,53,PrinterButton,*Walker->Bindings.BuildLabel(EKeys::P),TEXT("Move printer"));
if (ShowToolMove)
    DecorButton(1149,168,306,53,ToolButton,*Walker->Bindings.BuildLabel(EKeys::K),TEXT("Arrange tools"));
{
    VectraUI::FCanvasFill PanelShadow(160);
    PanelShadow.SoftRect(Left+34.f*Scale,Top+43.f*Scale,430.f*Scale,820.f*Scale,10.f*Scale,StudioInk.CopyWithNewOpacity(.36f),8.f*Scale,10.f*Scale);
    PanelShadow.Flush(Canvas);
}
Round(33,39,432,822,10,StudioRule.CopyWithNewOpacity(.88f));
Round(34,40,430,820,9,StudioInk.CopyWithNewOpacity(.94f));
Round(46,41,406,1.2f,0.5f,StudioWhite.CopyWithNewOpacity(.11f));
Text(TEXT("Decorate"),59,58,31,StudioWhite,0,true);
if(DirtyDecor && ClearOver) Round(343,52,99,46,4,Hairline);
if(Home.CanUndoDecor() && UndoOver) Round(237,52,104,46,4,Hairline);
Text((Walker->Bindings.Build(EKeys::Z)==EKeys::Z ? FString(TEXT("Ctrl+Z Undo")) : Walker->Bindings.BuildLabel(EKeys::Z)+TEXT(" Undo")),242,64,16,Home.CanUndoDecor() ? White : MutedUI,0,true,94);
Text(Walker->Bindings.BuildLabel(EKeys::R)+TEXT("  Reset"),350,64,19,DirtyDecor ? White : MutedUI,0,true,88);
const FString MoveKey=Walker->Bindings.BuildLabel(EKeys::M);
const FString GroupUndo=TEXT("     ")+Walker->Bindings.BuildLabel(EKeys::Z)+TEXT("   Undo");
const FString ChoiceHelp=StillPacked(SelectedDecor) ? FString(TEXT("Open its box or use Move-In on your phone.")) :
    SelectedDecor==Home.DeskRow ? MoveKey+TEXT("   Move desk")+GroupUndo :
    SelectedDecor==Home.ChairRow ? MoveKey+TEXT("   Move chair      ")+Walker->Bindings.BuildLabel(EKeys::C)+TEXT("   Move sofa") :
    SelectedDecor==Home.BenchRow && Home.bHasBench ? MoveKey+TEXT("   Move bench")+GroupUndo :
    SelectedDecor==Home.RugRow ? MoveKey+TEXT("   Move freely") :
    SelectedDecor==7 && !Home.MoveInReady(4) ? FString(TEXT("Unpack lamps for both table options.")) :
    Vectra::PlacementDirections54(Walker->Bindings)+(SelectedDecor==5 ? TEXT("   Choose a wall hook") :
        SelectedDecor==7 ? TEXT("   Choose a surface") : TEXT("   Preview changes"));
Text(ChoiceHelp,59,100,19,DecorSoft,0,false,374);
Text(TEXT("FINISHES"),60,128,16,DecorSoft,0,true);
Box(155,136,284,1,Hairline);
Text(TEXT("FURNISHINGS"),60,401,16,DecorSoft,0,true);
Box(182,409,257,1,Hairline);
for(int32 I=0;I<Home.DecorRows;++I)
{
    const float Y=DecorY(I);
    const bool Selected=SelectedDecor==I, Hot=Over(52,Y-24,393,48);
    if(Selected || Hot) Round(52,Y-24,393,48,9,Selected ? DecorFocus : DecorHover);
    if(Selected) Round(52,Y-20,4,40,2,Signal);
    DecorChip(I,66,Y-21);
    Text(DecorLabels[I],125,Y-23,22,White,0,true,I==Home.BenchRow || I==Home.DeskRow?108:181);
    if(StillPacked(I))
    {
        Text(TEXT("Still packed"),125,Y+2,19,DecorSoft,0,false,180);
        continue;
    }
    if(I==Home.DeskRow || (I==Home.BenchRow && Home.bHasBench))
    {
        const bool PlaceHot=I==Home.DeskRow ? DeskPick : BayPick;
        Round(230,Y-21,62,42,4,PlaceHot ? StudioLime : StudioInk);
        Text(TEXT("Move"),261,Y-11,19,PlaceHot ? StudioInk : StudioLime,.5f,true,54);
    }
    if(I==Home.RugRow)
    {
        Round(219,Y-21,65,42,4,PickOver ? HoverLime : Graphite);
        Text(TEXT("Move"),251,Y-11,19,PickOver ? Graphite : HoverLime,.5f,true,59);
    }
    const TCHAR* Choice=Home.DecorName(I,Home.DecorIndex(I));
    if(I==7 && !Home.MoveInReady(4)) Choice=Home.DecorName(7,1);
    if(I==6 && Home.Seating().OnDesk[0]) Choice=TEXT("Work desk");
    else if (I==Home.DeskRow && Home.Seating().CustomDesk)
        Choice=Home.Seating().DeskY>220. ? TEXT("Bedroom") : TEXT("Custom");
    else if (I==Home.BenchRow)
    {
        if (!Home.bHasBench) Choice=TEXT("Buy in Workshop");
        else if (Home.CustomBay()) Choice=Home.BayPose().Y>220. ? TEXT("Custom") : TEXT("Living room");
    }
    else if (I==Home.ChairRow)
    {
        if (Home.Seating().CustomChair) Choice=TEXT("Custom");
        else if (Home.Seating().CustomDesk && (Home.LayoutPreview()&Home.ChairOut)) Choice=TEXT("Pulled forward");
    }
    Text(Choice,125,Y+2,19,Selected ? White : DecorSoft,0,false,
        I==Home.DeskRow || (I==Home.BenchRow && Home.bHasBench) ? 107 : 182);
    if(Home.DecorChanged(I))
    {
        const float CheckX=(I==Home.DeskRow || (I==Home.BenchRow && Home.bHasBench)) ? 297.f : 289.f;
        DecorLine(CheckX,Y-11,CheckX+4,Y-7,StudioLime);
        DecorLine(CheckX+4,Y-7,CheckX+12,Y-16,StudioLime);
    }
    if(I==Home.BenchRow && !Home.bHasBench) continue;
    for(int Dir:{-1,1})
    {
        const float X=Dir>0 ? 404.f : 341.f;
        const bool Target=Hot && (Dir>0 ? MX>=376 : MX>=312 && MX<376);
        const auto Icon=Target ? Graphite : Selected ? White : DecorSoft;
        Round(X-23,Y-22,46,44,7,Target ? HoverLime : Selected ? Graphite : Hairline);
        DecorLine(X-Dir*3,Y-7,X+Dir*4,Y,Icon,2.4f);
        DecorLine(X+Dir*4,Y,X-Dir*3,Y+7,Icon,2.4f);
    }
}
Box(59,764,380,1,StudioRule);
Round(55,782,166,56,9,CancelOver ? Swatch(0x45585B) : StudioRule);
Round(56,783,164,54,8,CancelOver ? Swatch(0x2B383B) : StudioPanel);
Text(TEXT("Cancel"),73,798,23,StudioWhite,0,true);
Text(TEXT("Esc"),182,800,19,StudioMuted,.5f);
Round(233,782,209,56,9,ApplyOver ? HoverLime : StudioLime);
Text(TEXT("Apply"),256,798,23,StudioInk,0,true);
Round(353,795,72,30,5,StudioInk.CopyWithNewOpacity(.14f));
Text(Walker->Bindings.BuildLabel(EKeys::Enter),389,800,19,StudioInk,.5f,true,68);

if(StillPacked(SelectedDecor)) return;
if(CanTurn)
{
    Round(481,788,110,55,5,RotateOver ? HoverLime : Graphite);
    Text(TEXT("T  Turn"),536,803,20,RotateOver ? Graphite : White,.5f,true);
}
if(!Home.PlacementIssue().IsEmpty())
{
    // A refused swap must not hide the rug's movement buttons.
    const float IssueY=SelectedDecor==Home.RugRow ? 710.f : 790.f;
    Round(731,IssueY,611,61,5,Graphite);
    Text(Home.PlacementIssue(),1036,IssueY+17,21,WarnAmber,.5f,true,561);
    if (SelectedDecor!=Home.RugRow) return;
}
if(SelectedDecor==5)
{
    for(int32 I=0;I<Vectra::WallPrint::Count;++I)
    {
        FVector2D Center;
        if(I==Home.DecorIndex(5) || !HookPoint(I,Center)) continue;
        const bool Hot=I==SupportPick;
        Round(Center.X-12,Center.Y-12,24,24,12,Hot ? HoverLime : Graphite);
        Round(Center.X-4,Center.Y-4,8,8,4,Hot ? Graphite : White);
    }
}
else if(SelectedDecor==7)
{
    for(int32 I=0;I<3;++I)
    {
        const bool Active=I==(Home.MoveInReady(4) ? Home.DecorIndex(7) : 1);
        const bool PackedTable=!Home.MoveInReady(4) && I!=1;
        Round(ShelfX(I),788,272,55,5,Active ? StudioLime : SupportPick==I ? HoverLime : Graphite);
        Text(PackedTable ? (I ? TEXT("Lower shelf (packed)") : TEXT("Table (packed)")) : Home.DecorName(7,I),
            ShelfX(I)+136,803,20,Active || SupportPick==I ? Graphite : PackedTable ? MutedUI : White,.5f,true,250);
    }
    return;
}
else if(SelectedDecor==Home.RugRow)
{
    const FVector RugAt=RugDraft();
    const FVector Offset=RugAt-FVector(-80.,RugAt.Y>220. ? 460. : 0.,0.);
    const auto Distance=[](double Value,const TCHAR* Positive,const TCHAR* Negative)
    {
        return FString::Printf(TEXT("%d cm %s"),FMath::Abs(int32(Value)),Value>0 ? Positive : Negative);
    };
    FString Placement;
    if(Offset.X!=0.) Placement=Distance(Offset.X,TEXT("forward"),TEXT("back"));
    if(Offset.Y!=0.)
    {
        if(!Placement.IsEmpty()) Placement+=TEXT("  /  ");
        Placement+=Distance(Offset.Y,TEXT("right"),TEXT("left"));
    }
    if(Placement.IsEmpty()) Placement=RugAt.Y>220. ? TEXT("Aligned with original") : TEXT("Original position");
    Round(594,782,832,72,10,Graphite);
    Text(FString::Printf(TEXT("%s   /   %d cm"),RugAt.Y>220. ? TEXT("Bedroom") : TEXT("Living room"),Home.RugStepCm),
        615,793,22,White,0,true,237);
    Text(Placement,615,823,19,DecorSoft,0,false,237);
    for(int32 I=0;I<UE_ARRAY_COUNT(RugMoves);++I)
    {
        const auto& Nudge=RugMoves[I];
        const bool Enabled=Home.CanNudgeRug(Nudge.Forward,Nudge.Right);
        const bool Hot=Enabled && RugButtonHot(I);
        const float X=RugButtonX(I);
        Round(X,795,131,46,6,Hot ? HoverLime : Enabled ? Hairline : SurfaceUI);
        Round(X+8,803,30,30,4,Graphite);
        Readout(Nudge.Name,X+23,808,20,Enabled ? HoverLime : MutedUI,.5f);
        Text(Nudge.Direction,X+46,808,20,Hot ? Graphite : Enabled ? White : MutedUI,0,true,78);
    }
    return;
}

if (Home.bHasBench && (SelectedDecor==Home.BenchRow || SelectedDecor==Home.DeskRow) &&
    (Home.CustomBay() || Home.Seating().CustomDesk || (Home.DecorChanged(Home.DeskRow) && WorktopChanged)))
{
    const FString Rooms=FString(Home.DeskPose().GetLocation().Y>220. ? TEXT("Desk   Bedroom") : TEXT("Desk   Living room"))+
        (Home.BayPose().Y>220. ? TEXT("     /     Bench   Bedroom") : TEXT("     /     Bench   Living room"));
    Round(688,780,681,72,9,Graphite);
    Text(Rooms,710,790,21,White,0,true,637);
    Text(Home.DecorChanged(Home.DeskRow) || WorktopChanged ?
        TEXT("Preview   /   ")+Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT(" to apply   /   ")+Walker->Bindings.BuildLabel(EKeys::Z)+TEXT(" to undo") : TEXT("Move the chair separately."),
        710,819,18,DecorSoft,0,false,637);
    return;
}
if(SelectedDecor==Home.BenchRow)
{
    Round(687,779,683,74,10,StudioRule.CopyWithNewOpacity(.88f));
    Round(688,780,681,72,9,StudioInk.CopyWithNewOpacity(.92f));
    Round(698,781,661,1.f,.5f,StudioWhite.CopyWithNewOpacity(.11f));
    Text(!Home.bHasBench ? TEXT("Get a workbench from the Workshop app") :
        Home.BayInset() ? TEXT("30 cm out from the wall, 15 cm toward the door") : TEXT("Along the bedroom wall"),
        710,790,21,StudioWhite,0,true,637);
    Text(!Home.bHasBench ? TEXT("Placement unlocks when you own the table") :
        WorktopChanged ? TEXT("Preview   /   ")+Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT(" to apply   /   ")+Walker->Bindings.BuildLabel(EKeys::Z)+TEXT(" to undo") :
        TEXT("Your tools, card, monitor and lights move together"),
        710,819,18,DecorSoft,0,false,637);
    return;
}

// Show which part of the home the finish covers, even with sound muted.
Round(816,792,430,62,10,StudioRule.CopyWithNewOpacity(.88f));
Round(817,793,428,60,9,StudioInk.CopyWithNewOpacity(.92f));
Round(827,794,408,1.f,.5f,StudioWhite.CopyWithNewOpacity(.11f));
Text(DecorPlaces[SelectedDecor],839,811,22,StudioWhite,0,true,304);
const FString OptionNumber=FString::FromInt(1+Home.DecorIndex(SelectedDecor))+
    (SelectedDecor==5 ? TEXT(" / 8") : SelectedDecor==Home.ChairRow ? TEXT(" / 2") : TEXT(" / 3"));
Readout(OptionNumber,1220,812,20,DecorSoft,1.f);
