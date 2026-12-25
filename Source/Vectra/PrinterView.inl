// This editor uses the desk's local top plane. The case, paper path,
// interaction and audio all consume the same desk-local centimetres.
const bool Unboxing=Home.InstallingPrinter();
const bool CancelHot=Over(360,795,176,55);
const bool AcceptHot=Over(1040,795,200,55);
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
const bool RayValid=Mouse && !Over(355,789,890,69) && !Over(40,40,330,184) &&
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
const bool Accept=Pressed(EKeys::Enter) || (Click && AcceptHot) || DropHere;
const FVector Prior=PrinterPreview;
if(Pressed(EKeys::R)) PrinterPreview=FVector(-20.,53.,83.);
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
    if(!SeatBlock)
        SeatBlock=Home.LiveRoomIssue(Candidate,Home.LayoutPreview(),Home.BayPose(),Home.bHasBench,&Person);
    if(Prior!=PrinterPreview) SyncWorkshop();
}
if(Accept && !SeatBlock)
{
    Home.PlaceSeat(Candidate);
    if(Home.PlacementIssue().IsEmpty() && Home.Seating()==Candidate)
    {
        if(Unboxing) { CloseDecor(true); return; }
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
Border(-7.5,7.5,7.6,89.1,false);
Border(-18.5,-8.,4.4,75.4,true);
Round(40,40,330,184,6,Graphite);
Text(Unboxing ? TEXT("Install printer") : TEXT("Move printer"),60,55,25,White,0,true,286);
Text(TEXT("Arrows    Move 5 cm"),60,100,19,White,0,true);
Text(TEXT("Shift     Fine adjustment"),60,130,19,White,0,true);
Text(TEXT("R         Reset position"),60,160,19,White,0,true);
Text(TEXT("Dashes show the label path"),60,192,16,Lime,0,true,290);
Round(355,789,890,69,6,Graphite);
Round(362,796,174,53,4,CancelHot ? Hairline : SurfaceUI);
Text(TEXT("Esc   Cancel"),449,810,20,White,.5f,true);
Text(SeatBlock ? SeatBlock : Unboxing ? TEXT("Click a clear spot to install") : TEXT("Place, then Apply to keep"),788,810,20,Tint,.5f,true,486);
Round(1040,796,198,53,4,SeatBlock ? Hairline : AcceptHot ? HoverLime : Signal);
Text(Unboxing ? TEXT("Enter  Install") : TEXT("Enter  Place"),1139,810,20,SeatBlock ? MutedUI : Graphite,.5f,true,182);
