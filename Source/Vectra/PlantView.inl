// Keep the displayed plant separate from the draft until a deliberate drop.
const bool CancelHot=Over(362,796,174,53);
const bool AcceptHot=Over(1040,796,198,53);
const bool ReturnHot=Over(56,266,306,44);
const bool BasilHot=Over(56,98,147,44),SucculentHot=Over(211,98,151,44);
if(Pressed(EKeys::Z) || (Click && CancelHot))
{
    if(PendingCarton!=INDEX_NONE) {CloseDecor(false);return;}
    Home.ShowSeats(Home.Seating());
    PotItem=INDEX_NONE;
    SeatBlock=nullptr;
    Cue(Vectra::UiBack);
    return;
}
if(Pressed(EKeys::N) || Pressed(EKeys::Tab) || (Click && (PotItem ? BasilHot : SucculentHot)))
{
    // StartPlantMove takes a fresh copy of the draft, discarding only the
    // unplaced preview. Previously placed objects stay in the undo history.
    StartPlantMove(1-PotItem);
    return;
}

constexpr double DeskZ=WorkshopMovement::PotDeskHeight;
const FTransform Frame=Home.DeskPose()*Office->GetActorTransform();
const bool Fine=PlayerOwner->IsInputKeyDown(EKeys::LeftShift) || PlayerOwner->IsInputKeyDown(EKeys::RightShift);
const bool Continuous=PlayerOwner->IsInputKeyDown(EKeys::LeftAlt) || PlayerOwner->IsInputKeyDown(EKeys::RightAlt);
const int ForwardStep=Pressed(EKeys::Up) ? 1 : Pressed(EKeys::Down) ? -1 : 0;
const int SideStep=Pressed(EKeys::Right) ? 1 : Pressed(EKeys::Left) ? -1 : 0;
const bool ReturnHome=Pressed(EKeys::R) || (Click && ReturnHot);
const FVector2D Cursor(MX,MY);
const bool FirstSample=PotMouse.X==-1.;
const bool Moved=Mouse && PotMouse.X>=0. && !Cursor.Equals(PotMouse,.01);
PotMouse=Mouse ? Cursor : FVector2D(-2.,-2.);
const FVector Prior=PotPreview;
bool DropHere=false;
if(!ReturnHome && (ForwardStep || SideStep))
{
    const double Step=Fine ? 1. : 5.;
    PotPreview+=FVector(ForwardStep*Step,SideStep*Step,0.);
}
else if(!ReturnHome && Mouse && (Moved || Click) && Clock>=AllowClickAt &&
    !Over(40,40,338,288) && !Over(355,789,890,69))
{
    FVector Origin,Direction;
    if(PlayerOwner->DeprojectScreenPositionToWorld(Left+MX*Scale,Top+MY*Scale,Origin,Direction))
    {
        const FVector Local=Frame.InverseTransformPosition(Origin);
        const FVector Ray=Frame.InverseTransformVectorNoScale(Direction);
        if(Ray.Z<-.01 && Local.Z>DeskZ)
        {
            const FVector Spot=Local+Ray*((DeskZ-Local.Z)/Ray.Z);
            if(FMath::Abs(Spot.X)<=39.5 && FMath::Abs(Spot.Y)<=90.)
            {
                PotPreview=FVector(Continuous ? Spot.X : FMath::GridSnap(Spot.X,1.),
                    Continuous ? Spot.Y : FMath::GridSnap(Spot.Y,1.),DeskZ);
                DropHere=Click;
            }
        }
    }
}
PotPreview.X=FMath::Clamp(PotPreview.X,-38.5,38.5);
PotPreview.Y=FMath::Clamp(PotPreview.Y,-89.,89.);
PotPreview.Z=DeskZ;
const bool Changed=PotPreview!=Prior;
const bool SingleDrop=PendingCarton==INDEX_NONE && !Home.CanUndoDecor();
const bool DirectDrop=SingleDrop && !ReturnHome && ((Click && AcceptHot) ||
    (Pressed(EKeys::Enter) && (PlayerOwner->IsInputKeyDown(EKeys::LeftControl) || PlayerOwner->IsInputKeyDown(EKeys::RightControl))));
const bool Accept=ReturnHome || Pressed(EKeys::Enter) || (Click && AcceptHot) || DropHere;
auto Candidate=Home.Seating();
Candidate.OnDesk[PotItem]=!ReturnHome;
Candidate.PotX[PotItem]=ReturnHome ? 0. : PotPreview.X;
Candidate.PotY[PotItem]=ReturnHome ? 0. : PotPreview.Y;

// Reserve the actual feed strip even when the printer is still in its box.
const double PX=Candidate.PrinterX,PY=Candidate.PrinterY;
const double Spread=PotItem ? 16. : 13.;
const auto NearPrinter=[&](double X0,double X1,double HalfWidth)
{
    const double DX=PotPreview.X-FMath::Clamp(PotPreview.X,PX+X0,PX+X1);
    const double DY=PotPreview.Y-FMath::Clamp(PotPreview.Y,PY-HalfWidth,PY+HalfWidth);
    return DX*DX+DY*DY<Spread*Spread;
};
const bool PaperBlocked=NearPrinter(-18.5,-7.8,4.4);
const bool CaseBlocked=NearPrinter(-8.,8.,8.);
if(FirstSample || Changed || Accept)
{
    const FVector Person=Walker->EyeLocation()-Office->GetActorLocation();
    Home.SetBayOccupant(Person);
    SeatBlock=nullptr;
    if(!WorkshopMovement::ValidPots(Candidate))
    {
        const double Rim=PotItem ? 7.32 : 6.2;
        const int Other=1-PotItem;
        if(ReturnHome) SeatBlock=TEXT("Check the other plant first");
        else if(PotPreview.X>0.) SeatBlock=TEXT("Use the near half of the desk");
        else if(PotPreview.X< -38.5+Rim || FMath::Abs(PotPreview.Y)>89.-Rim)
            SeatBlock=TEXT("Keep the whole pot on the desk");
        else if(Candidate.OnDesk[Other] && FMath::Square(PotPreview.X-Candidate.PotX[Other])+
            FMath::Square(PotPreview.Y-Candidate.PotY[Other])<900.)
            SeatBlock=TEXT("Leave room to water each plant");
        else if(PaperBlocked) SeatBlock=TEXT("Keep the label path clear");
        else if(CaseBlocked) SeatBlock=TEXT("Leave space for the printer");
        else SeatBlock=TEXT("Keep the screen and desk equipment clear");
    }
    else SeatBlock=Home.LiveRoomIssue(Candidate,Home.LayoutPreview(),Home.BayPose(),Home.bHasBench,&Person);
    if(Changed && !ReturnHome) Home.ShowSeats(Candidate);
}
if(Accept && !SeatBlock)
{
    const bool Same=Home.Seating()==Candidate;
    Home.PlaceSeat(Candidate);
    if(Home.PlacementIssue().IsEmpty() && Home.Seating()==Candidate)
    {
        // Returning an unplaced plant home has no edit to replay.
        if(Same) Home.ShowSeats(Home.Seating());
        PotItem=INDEX_NONE;
        SeatBlock=nullptr;
        Cue(Vectra::UiConfirm);
        if(DirectDrop) Home.MarkDirectDrop54();
        if(DirectDrop || PendingCarton!=INDEX_NONE) CloseDecor(true);
        return;
    }
    SeatBlock=TEXT("Leave a clear path to the desk");
}

const FLinearColor Tint=SeatBlock ? WarnAmber : HoverLime;
const auto ProjectPot=[&](double X,double Y,double Z,FVector2D& Out)
{
    return PlayerOwner->ProjectWorldLocationToScreen(Frame.TransformPosition(FVector(X,Y,Z)),Out);
};
const auto Stroke=[&](FVector2D A,FVector2D B,FLinearColor Color)
{
    DrawLine(A.X,A.Y,B.X,B.Y,Graphite,3.8f*Scale);
    DrawLine(A.X,A.Y,B.X,B.Y,Color,1.8f*Scale);
};
// Project both circles from the support plane. The smaller one marks the
// base. The broken arc around it includes the mature leaves.
for(int Band=0; Band<2; ++Band)
{
    const double Radius=Band ? Spread : PotItem ? 7.32 : 6.2;
    FVector2D A=FVector2D::ZeroVector;
    bool Previous=false;
    constexpr int Segments=32;
    for(int I=0;I<=Segments;++I)
    {
        const double Angle=I*(2.*UE_DOUBLE_PI/Segments);
        FVector2D B;
        const bool Visible=ProjectPot(PotPreview.X+Radius*FMath::Cos(Angle),
            PotPreview.Y+Radius*FMath::Sin(Angle),DeskZ+.2,B);
        if(Visible && Previous && (!Band || I%2)) Stroke(A,B,Tint);
        if(Visible) A=B;
        Previous=Visible;
    }
}
const auto DrawReserve=[&](double X0,double X1,double HalfWidth,bool Label)
{
    FVector2D Corners[4];
    for(int I=0;I<4;++I)
        if(!ProjectPot(PX+(I==0 || I==3 ? X0 : X1),PY+(I<2 ? -HalfWidth : HalfWidth),
            DeskZ+.35,Corners[I])) return;
    const FLinearColor Line=(Label ? PaperBlocked : CaseBlocked) ? WarnAmber : Label ? White : MutedUI;
    for(int I=0;I<4;++I)
    {
        const auto A=Corners[I],D=Corners[(I+1)%4]-A;
        if(Label)
            for(int J=0;J<5;++J) Stroke(A+D*(J/5.),A+D*((J+.56)/5.),Line);
        else Stroke(A,A+D,Line);
    }
};
DrawReserve(-8.,8.,8.,false);
DrawReserve(-18.5,-7.8,4.4,true);

Round(40,40,338,288,6,Graphite);
Text(TEXT("Desk plants"),56,57,25,White,0,true,174);
Text(Walker->Bindings.BuildLabel(EKeys::N)+TEXT("   Switch"),361,60,17,MutedUI,1.f,true,128);
Round(56,98,147,44,4,!PotItem ? Signal : BasilHot ? Hairline : SurfaceUI);
Round(211,98,151,44,4,PotItem ? Signal : SucculentHot ? Hairline : SurfaceUI);
Text(TEXT("Basil"),129,110,19,!PotItem ? Graphite : White,.5f,true);
Text(TEXT("Succulent"),286,110,19,PotItem ? Graphite : White,.5f,true);
Text(Vectra::PlacementDirections54(Walker->Bindings)+TEXT("   5 cm     Shift   1 cm"),56,160,18,White,0,true,304);
Text(TEXT("Alt      Move without snap"),56,191,18,White,0,true,304);
Text(TEXT("Dashed box   Label path"),56,227,17,PaperBlocked ? WarnAmber : MutedUI,0,true,302);
Round(56,266,306,44,4,ReturnHot ? Hairline : SurfaceUI);
Text(Walker->Bindings.BuildLabel(EKeys::R)+TEXT("   Return to original spot"),209,278,18,White,.5f,true,285);
Round(355,789,890,69,6,Graphite);
Round(362,796,174,53,4,CancelHot ? Hairline : SurfaceUI);
Text(TEXT("Esc   Cancel"),449,810,20,White,.5f,true);
const FString DropHint=SingleDrop ?
    Walker->Bindings.Label(EKeys::LeftMouseButton)+TEXT(" stages   /   Ctrl+")+
        Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT(" places now") :
    PendingCarton!=INDEX_NONE ? Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT(" places it here") : TEXT("Stage here, then Apply the group");
Text(SeatBlock ? SeatBlock : *DropHint,788,810,19,Tint,.5f,true,482);
Round(1040,796,198,53,4,SeatBlock ? Hairline : AcceptHot ? HoverLime : Signal);
Text(SingleDrop ? TEXT("Place now") : PendingCarton!=INDEX_NONE ? Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT("   Place") : Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT("   Stage"),1139,810,20,SeatBlock ? MutedUI : Graphite,.5f,true,182);
