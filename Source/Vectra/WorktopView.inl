// Work in the bench's local plane. Never write a pointer preview to the save.
const bool Unboxing=Home.InstallingTool()!=0;
const bool CancelHot=Over(360,795,176,55);
const bool AcceptHot=Over(1040,795,200,55);
if(Pressed(EKeys::Z) || (Click && CancelHot))
{
    if(Unboxing) { CloseDecor(false); return; }
    ToolItem=0; bFollowTool=false;
    SyncWorkshop();
    Cue(Vectra::UiBack);
    return;
}
const bool Fine=PlayerOwner->IsInputKeyDown(EKeys::LeftShift) || PlayerOwner->IsInputKeyDown(EKeys::RightShift);
constexpr const TCHAR* Names[]={TEXT(""),TEXT("Test PC"),TEXT("ESD mat"),TEXT("Drivers"),
    TEXT("Paste"),TEXT("Iron"),TEXT("Heat gun")};
Round(245,35,1110,68,6,Graphite);
Text(FString(Unboxing ? TEXT("Install  /  ") : Walker->Bindings.BuildLabel(EKeys::K)+TEXT("   Next  /  "))+Names[ToolItem],267,53,23,White,0,true,310);
const bool HandTool=ToolItem>=3;
const bool SideHot=HandTool && Over(1098,45,245,48);
Text(Vectra::PlacementDirections54(Walker->Bindings)+TEXT("  1 cm    Shift  0.25 cm    ")+Walker->Bindings.BuildLabel(EKeys::R)+TEXT("  Reset"),HandTool ? 1075 : 1329,55,19,White,1.f,true,HandTool ? 510 : 705);
if(HandTool)
{
    Round(1098,45,245,48,4,SideHot ? Hairline : SurfaceUI);
    Text(ToolOffset.Y> -50. ? Walker->Bindings.BuildLabel(EKeys::L)+TEXT("   Move to left") : Walker->Bindings.BuildLabel(EKeys::L)+TEXT("   Move to right"),1220,55,19,HoverLime,.5f,true,224);
}
if(!Unboxing)
{
    int32 Selected=ToolItem;
    if(Pressed(EKeys::K) || Pressed(EKeys::Tab))
        for(int I=1;I<=6;++I)
        {
            const int Index=1+(ToolItem-1+(Fine ? 6-I : I))%6;
            if(CanMoveItem(Index)) { Selected=Index; break; }
        }
    for(int I=1;I<=6;++I)
    {
        const float X=245.f+186.f*(I-1);
        const bool Active=ToolItem==I, Available=CanMoveItem(I), Hot=Available && Over(X,111,180,46);
        Round(X,111,180,46,4,Active ? Signal : Hot ? Hairline : Graphite);
        Text(Names[I],X+90,121,19,Active ? Graphite : Available ? White : MutedUI,.5f,true,164);
        if(Hot && Click) Selected=I;
    }
    if(Selected!=ToolItem)
    {
        if(ToolOffset!=FVector2D(Home.Seating().ToolX[ToolItem],Home.Seating().ToolY[ToolItem]))
        {
            WorktopWarning=TEXT("Place this item or press Esc before switching");
            return;
        }
        StartToolMove(Selected);
        SyncWorkshop();
        return;
    }
}

const FTransform Frame=FTransform(Home.BayTurn(),Home.BayPoint({0.,460.,0.}))*Office->GetActorTransform();
const auto& Bounds=WorkshopMovement::WorktopBoxes[ToolItem];
const FVector2D Center((Bounds.MinX+Bounds.MaxX)*.5,(Bounds.MinY+Bounds.MaxY)*.5);
const int ForwardStep=Pressed(EKeys::Up) ? 1 : Pressed(EKeys::Down) ? -1 : 0;
const int SideStep=Pressed(EKeys::Right) ? 1 : Pressed(EKeys::Left) ? -1 : 0;
const FVector2D Cursor(MX,MY);
const bool Moved=Mouse && WorkCursor.X>=0. && !Cursor.Equals(WorkCursor,.01);
if(Mouse) WorkCursor=Cursor;
FVector Origin,Direction;
const bool RayValid=Mouse && !Over(355,789,890,69) && !Over(240,30,1120,Unboxing ? 78 : 132) &&
    Clock>=AllowClickAt && PlayerOwner->DeprojectScreenPositionToWorld(Left+MX*Scale,Top+MY*Scale,Origin,Direction) &&
    Direction.Z<-.01;
FVector2D Spot=FVector2D::ZeroVector;
if(RayValid)
{
    const FVector Local=Frame.InverseTransformPosition(Origin);
    const FVector Ray=Frame.InverseTransformVectorNoScale(Direction);
    Spot=FVector2D(Local+Ray*((81.-Local.Z)/Ray.Z));
}
const bool Table=RayValid && FMath::Abs(Spot.X)<=40. && FMath::Abs(Spot.Y)<=95.;
const FVector2D Prior=ToolOffset;
bool DropHere=false;
if(HandTool && (Pressed(EKeys::L) || (Click && SideHot)))
{
    bFollowTool=false;
    auto Trial=Home.Seating();
    Trial.ToolX[ToolItem]=ToolOffset.X;
    Trial.ToolY[ToolItem]=ToolOffset.Y;
    if(WorkshopMovement::OtherSide(Trial,ToolItem))
        ToolOffset={Trial.ToolX[ToolItem],Trial.ToolY[ToolItem]};
    else WorktopWarning=TEXT("No clear spot on that side");
}
else if(Pressed(EKeys::R)) { ToolOffset=FVector2D::ZeroVector; bFollowTool=false; }
else if(ForwardStep || SideStep)
{
    ToolOffset+=FVector2D(ForwardStep,SideStep)*(Fine ? .25 : 1.);
    bFollowTool=false;
}
else if(Table && Click && !bFollowTool)
{
    // Keep the point grabbed under the cursor, including on the wide mat.
    const auto Pick=Spot-ToolOffset;
    if(Pick.X>=Bounds.MinX-1. && Pick.X<=Bounds.MaxX+1. &&
       Pick.Y>=Bounds.MinY-1. && Pick.Y<=Bounds.MaxY+1.)
    {
        WorkGrip=Spot-Center-ToolOffset;
        bFollowTool=true;
    }

}
else if(Table && bFollowTool && (Moved || Click))
{
    if(Moved)
    {
        const double Step=Fine ? .25 : 1.;
        const FVector2D Target=Spot-Center-WorkGrip;
        ToolOffset=FVector2D(FMath::GridSnap(Target.X,Step),FMath::GridSnap(Target.Y,Step));
    }
    ToolOffset.X=FMath::Clamp(ToolOffset.X,-40.-Center.X,40.-Center.X);
    ToolOffset.Y=FMath::Clamp(ToolOffset.Y,-95.-Center.Y,95.-Center.Y);
    DropHere=Click;
}
const bool SingleDrop=!Unboxing && !Home.CanUndoDecor();
const bool DirectDrop=SingleDrop && ((Click && AcceptHot) ||
    (Pressed(EKeys::Enter) && (PlayerOwner->IsInputKeyDown(EKeys::LeftControl) || PlayerOwner->IsInputKeyDown(EKeys::RightControl))));
const bool Accept=Pressed(EKeys::Enter) || (Click && AcceptHot) || DropHere;
auto Candidate=Home.Seating();
Candidate.ToolX[ToolItem]=ToolOffset.X;
Candidate.ToolY[ToolItem]=ToolOffset.Y;
if(Prior!=ToolOffset || Accept)
{
    WorktopWarning.Reset();
    const FVector Person=Walker->EyeLocation()-Office->GetActorLocation();
    if(const char* Conflict=WorkshopMovement::WorktopIssue(Candidate,ToolItem)) WorktopWarning=UTF8_TO_TCHAR(Conflict);
    else if(const TCHAR* Issue=Home.LiveRoomIssue(Candidate,Home.LayoutPreview(),Home.BayPose(),true,&Person)) WorktopWarning=Issue;
    if(Prior!=ToolOffset) SyncWorkshop();
}
if(Accept && WorktopWarning.IsEmpty())
{
    Home.PlaceSeat(Candidate);
    if(Home.PlacementIssue().IsEmpty() && Home.Seating()==Candidate)
    {
        if(DirectDrop) Home.MarkDirectDrop54();
        if(DirectDrop || Unboxing) { CloseDecor(true); return; }
        ToolItem=0; bFollowTool=false;
        SyncWorkshop();
        return;
    }
    WorktopWarning=Home.PlacementIssue().IsEmpty() ? TEXT("Clear space for the tool") : Home.PlacementIssue();
}
const bool Blocked=!WorktopWarning.IsEmpty();
const FLinearColor Tint=Blocked ? WarnAmber : HoverLime;
FVector2D Corners[4];
bool Projected=true;
for(int I=0;I<4;++I)
{
    const FVector Point(ToolOffset.X+(I==0 || I==3 ? Bounds.MinX : Bounds.MaxX),
        ToolOffset.Y+(I<2 ? Bounds.MinY : Bounds.MaxY),81.);
    if(!PlayerOwner->ProjectWorldLocationToScreen(Frame.TransformPosition(Point),Corners[I])) Projected=false;
}
if(Projected)
    for(int Pass=0;Pass<2;++Pass)
        for(int I=0;I<4;++I)
        {
            const auto A=Corners[I], B=Corners[(I+1)%4];
            DrawLine(A.X,A.Y,B.X,B.Y,Pass ? Tint : Graphite,(Pass ? 1.75f : 4.f)*Scale);
        }
Round(355,789,890,69,6,Graphite);
Round(362,796,174,53,4,CancelHot ? Hairline : SurfaceUI);
Text(TEXT("Esc   Cancel"),449,810,20,White,.5f,true);
const FString DropHint=SingleDrop ?
    Walker->Bindings.Label(EKeys::LeftMouseButton)+TEXT(" stages   /   Ctrl+")+
        Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT(" places now") :
    Unboxing ? TEXT("Choose a clear spot to install") : TEXT("Stage here, then Apply the group");
Text(Blocked ? WorktopWarning : !bFollowTool && !Unboxing ? FString(TEXT("Grab the outline or nudge with keys")) : DropHint,788,810,19,Tint,.5f,true,482);
Round(1040,796,198,53,4,Blocked ? Hairline : AcceptHot ? HoverLime : Signal);
Text(Unboxing ? Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT("  Install") : SingleDrop ? TEXT("Place now") : Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT("  Stage"),1139,810,20,Blocked ? MutedUI : Graphite,.5f,true,182);
