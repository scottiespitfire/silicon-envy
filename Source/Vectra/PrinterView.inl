// This editor uses the desk's local top plane. The case, paper path,
// interaction and audio all consume the same desk-local centimetres.
const bool Unboxing=Home.InstallingPrinter();
const bool CancelHot=Over(360,795,176,55);
const bool AcceptHot=Over(1040,795,200,55);
const bool CornerHot=Over(50,226,310,45);
if(Pressed(EKeys::Z) || (Click && CancelHot))
{
    if(Unboxing) { CloseDecor(false); return; }
    bMovePrinter=false;
    SeatBlock=nullptr;
    SyncWorkshop();
    Cue(Vectra::UiBack);
    return;
}
const auto Frame=Home.DeskPose()*Office->GetActorTransform();
const bool Fine=PlayerOwner->IsInputKeyDown(EKeys::LeftShift) || PlayerOwner->IsInputKeyDown(EKeys::RightShift);
const bool Continuous=PlayerOwner->IsInputKeyDown(EKeys::LeftAlt) || PlayerOwner->IsInputKeyDown(EKeys::RightAlt);
const int ForwardStep=Pressed(EKeys::Up) ? 1 : Pressed(EKeys::Down) ? -1 : 0;
const int SideStep=Pressed(EKeys::Right) ? 1 : Pressed(EKeys::Left) ? -1 : 0;
const FVector2D Cursor(MX,MY);
const bool Moved=Mouse && PrinterMouse.X>=0. && !Cursor.Equals(PrinterMouse,.01);
if(Mouse) PrinterMouse=Cursor;
FVector Origin,Direction;
const bool RayValid=Mouse && !Over(355,789,890,69) && !Over(40,40,330,241) &&
    Clock>=AllowClickAt && PlayerOwner->DeprojectScreenPositionToWorld(Left+MX*Scale,Top+MY*Scale,Origin,Direction) &&
    Direction.Z<-.01;
FVector Spot=FVector::ZeroVector;
if(RayValid)
{
    const FVector Local=Frame.InverseTransformPosition(Origin);
    const FVector Ray=Frame.InverseTransformVectorNoScale(Direction);
    Spot=Local+Ray*((75.-Local.Z)/Ray.Z);
}
const bool Table=RayValid && FMath::Abs(Spot.X)<=38.5 && FMath::Abs(Spot.Y)<=89.;
const bool DropHere=Table && Click;
const bool SingleDrop=!Unboxing && !Home.CanUndoDecor();
const bool DirectDrop=SingleDrop && ((Click && AcceptHot) ||
    (Pressed(EKeys::Enter) && (PlayerOwner->IsInputKeyDown(EKeys::LeftControl) || PlayerOwner->IsInputKeyDown(EKeys::RightControl))));
const bool Accept=Pressed(EKeys::Enter) || (Click && AcceptHot) || DropHere;
const FVector Prior=PrinterPreview;
if(Pressed(EKeys::C) || (Click && CornerHot)) PrinterPreview=FVector(-18.,72.,83.);
else if(Pressed(EKeys::R)) PrinterPreview=FVector(-20.,53.,83.);
else if(ForwardStep || SideStep)
{
    const double Step=Fine ? 1. : 5.;
    PrinterPreview+=FVector(ForwardStep*Step,SideStep*Step,0.);
}
else if(Table && (Moved || DropHere))
{
    PrinterPreview=FVector(Continuous ? Spot.X : FMath::GridSnap(Spot.X,1.),
        Continuous ? Spot.Y : FMath::GridSnap(Spot.Y,1.),83.);
}
// Limit the visual ghost to the immediate edge of the surface.
PrinterPreview.X=FMath::Clamp(PrinterPreview.X,-37.,37.);
PrinterPreview.Y=FMath::Clamp(PrinterPreview.Y,-88.,88.);
auto Candidate=Home.Seating();
Candidate.PrinterX=PrinterPreview.X;
Candidate.PrinterY=PrinterPreview.Y;
if(Prior!=PrinterPreview || Accept)
{
    const FVector Person=Walker->EyeLocation()-Office->GetActorLocation();
    SeatBlock=Vectra::PrinterSpotIssue(Candidate.PrinterX,Candidate.PrinterY);
    if(!SeatBlock && PizzaState>=4 && PizzaBox.PrinterConflict46(Candidate.PrinterX,Candidate.PrinterY))
        SeatBlock=TEXT("Keep the pizza box clear");
    if(!SeatBlock)
        SeatBlock=Home.LiveRoomIssue(Candidate,Home.LayoutPreview(),Home.BayPose(),Home.bHasBench,&Person);
    if(Prior!=PrinterPreview) SyncWorkshop();
}
if(Accept && !SeatBlock)
{
    Home.PlaceSeat(Candidate);
    if(Home.PlacementIssue().IsEmpty() && Home.Seating()==Candidate)
    {
        if(DirectDrop) Home.MarkDirectDrop54();
        if(DirectDrop || Unboxing) { CloseDecor(true); return; }
        bMovePrinter=false;
        SyncWorkshop();
        Cue(Vectra::UiConfirm);
        return;
    }
    SeatBlock=TEXT("Move closer to a clear edge");
}
const FLinearColor Tint=SeatBlock ? WarnAmber : HoverLime;
const auto Border=[&](double MinX,double MaxX,double HalfY,double Z,bool Paper)
{
    FVector2D Corners[4];
    for(int I=0;I<4;++I)
    {
        const FVector Point(PrinterPreview.X+((I==0 || I==3) ? MinX : MaxX),
            PrinterPreview.Y+(I<2 ? -HalfY : HalfY),Z);
        if(!PlayerOwner->ProjectWorldLocationToScreen(Frame.TransformPosition(Point),Corners[I])) return;
    }
    for(int I=0;I<4;++I)
    {
        const auto A=Corners[I], B=Corners[(I+1)%4];
        if(Paper)
        {
            for(int J=0;J<6;++J)
            {
                const auto P=A+(B-A)*(J/6.), Q=A+(B-A)*((J+.55)/6.);
                DrawLine(P.X,P.Y,Q.X,Q.Y,Tint.CopyWithNewOpacity(.78f),1.6f*Scale);
            }
        }
        else DrawLine(A.X,A.Y,B.X,B.Y,Tint,1.8f*Scale);
    }
};
// The carton may still be boxed while the printer is being installed.
// Mark the reserved base and hinge sweep in desktop space, independent of yaw.
const FVector Mailer40[]={{-2.5,33.,75.3},{30.,33.,75.3},{30.,73.,75.3},{-2.5,73.,75.3}};
for(int I=0;I<4;++I)
{
    FVector2D MailerA,MailerB;
    if(PlayerOwner->ProjectWorldLocationToScreen(Frame.TransformPosition(Mailer40[I]),MailerA) &&
       PlayerOwner->ProjectWorldLocationToScreen(Frame.TransformPosition(Mailer40[(I+1)%4]),MailerB))
        DrawLine(MailerA.X,MailerA.Y,MailerB.X,MailerB.Y,WarnAmber.CopyWithNewOpacity(.86f),1.5f*Scale);
}
Border(-8.,8.,8.,89.45,false);
Border(-18.5,-7.8,4.4,75.4,true);
Round(40,40,330,241,6,Graphite);
Text(Unboxing ? TEXT("Install printer") : TEXT("Move printer"),60,55,25,White,0,true,286);
Text(Vectra::PlacementDirections54(Walker->Bindings)+TEXT("    Move 5 cm"),60,100,19,White,0,true,286);
Text(TEXT("Shift     Fine adjustment"),60,130,19,White,0,true);
Text(Walker->Bindings.BuildLabel(EKeys::R)+TEXT("         Reset position"),60,160,19,White,0,true,286);
Text(TEXT("Dashes   Label   /   Amber   Mailer"),60,192,16,Lime,0,true,290);
Round(50,226,310,45,5,CornerHot ? Hairline : SurfaceUI);
Text(Walker->Bindings.BuildLabel(EKeys::C)+TEXT("   Try front right corner"),205,236,19,White,.5f,true,284);
Round(355,789,890,69,6,Graphite);
Round(362,796,174,53,4,CancelHot ? Hairline : SurfaceUI);
Text(TEXT("Esc   Cancel"),449,810,20,White,.5f,true);
const FString DropHint=SingleDrop ?
    Walker->Bindings.Label(EKeys::LeftMouseButton)+TEXT(" stages   /   Ctrl+")+
        Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT(" places now") :
    Unboxing ? TEXT("Choose a clear spot to install") : TEXT("Stage here, then Apply the group");
Text(SeatBlock ? SeatBlock : *DropHint,788,810,19,Tint,.5f,true,486);
Round(1040,796,198,53,4,SeatBlock ? Hairline : AcceptHot ? HoverLime : Signal);
Text(Unboxing ? Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT("  Install") : SingleDrop ? TEXT("Place now") : Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT("  Stage"),1139,810,20,SeatBlock ? MutedUI : Graphite,.5f,true,182);
