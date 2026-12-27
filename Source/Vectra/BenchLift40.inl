// A short upward pull distinguishes service from an ordinary click or
// orbit. The same undo path owns interlocks, test validity and hardware.
bool PullUndo40=false;
double PartLift40=0.;
int32 ScrewOut40=INDEX_NONE;
if(HandsOn && !GuestMat() && !Testing && !Securing && !Reflowing && !InHand &&
    !bToolHeld && !bExploded && Gap<.03f && Fitted>=3 && Mouse &&
    !Pressed(EKeys::BackSpace) && !Pressed(EKeys::U) && !Pressed(EKeys::E))
{
    const bool Cabled40=bRigConnected || bRiserSeated;
    const bool Power40=bRigConnected && SampleSpec.PowerWatts>75;
    const bool Slotted40=!Cabled40 && HasScrews;
    const int32 Count40=Slotted40 ? ScrewCount[Design] : 1;
    const auto Handle40=[&](int32 Slot)
    {
        if(Cabled40) return OnGlass(Power40 ? FVector(7.48,5.78,-.89) : FVector(-6.94,-3.32,-1.47));
        if(Slotted40) return OnGlass(ScrewPosition((ScrewOrder[Design]>>(Slot*2))&3));
        return OnGlass(FVector(0.,8.5,Complete ? 2.24 : 1.25));
    };
    const TCHAR* Operation40=Cabled40 ? TEXT("UNPLUG RIG") : Slotted40 ? TEXT("UNSCREW") :
        Complete ? TEXT("LIFT SHROUD") : TEXT("LIFT COOLER");
    if(Gesture40.Lift>=Count40) Gesture40.Lift=INDEX_NONE;
    int32 Hover40=INDEX_NONE;
    double Range40=Slotted40 ? 19.*19. : 27.*27.;
    for(int32 S40=0;S40<Count40;++S40)
    {
        const auto Here40=Handle40(S40);
        if(Here40.X<15 || Here40.X>1085 || Here40.Y<110 || Here40.Y>750) continue;
        const double D40=(Here40-FVector2D(MX,MY)).SizeSquared();
        if(D40<Range40) { Hover40=S40; Range40=D40; }
        if(!Slotted40 && !bDriverPicked)
        {
            for(double Side40:{-1.,1.})
                StrokeBench(Here40.X+Side40*7,Here40.Y+3,Here40.X,Here40.Y-3,ReadoutWhite,1.8f);
        }
    }
    if(Hover40>=0 && ControlClick && !Attach && !PlacePart && !Run)
    {
        Gesture40.Lift=Hover40;
        Gesture40.HandleY=MY;
        bDragging=false;
    }
    const bool Grabbing40=Gesture40.Lift>=0;
    if(Grabbing40 || Hover40>=0)
    {
        const auto HandleAt40=Handle40(Grabbing40 ? Gesture40.Lift : Hover40);
        const float Lift40=Grabbing40 ? FMath::Clamp(float((Gesture40.HandleY-MY)/50.),0.f,1.f) : 0.f;
        const float X40=FMath::Clamp(float(HandleAt40.X),122.f,1000.f);
        const float Y40=FMath::Clamp(float(HandleAt40.Y)-54.f-42.f*Lift40,90.f,744.f);
        Round(X40-103,Y40,206,27,5,GlassBase);
        Readout(FString(Lift40>=1.f ? TEXT("RELEASE   /   ") : TEXT("PULL UP   /   "))+Operation40,
            X40,Y40+5,13,Lift40>=1.f ? Signal : ReadoutWhite,.5f);
        if(Grabbing40)
        {
            bDragging=false;
            if(!Slotted40 && !Cabled40 && !bReducedMotion) PartLift40=Lift40*2.7;
            Box(X40-98,Y40+22,196*Lift40,2,Signal);
            if(!ToolDown)
            {
                PullUndo40=Lift40>=1.f;
                if(PullUndo40 && Slotted40) ScrewOut40=Gesture40.Lift;
                Gesture40.Lift=INDEX_NONE;
            }
        }
    }
}
else Gesture40.Lift=INDEX_NONE;
