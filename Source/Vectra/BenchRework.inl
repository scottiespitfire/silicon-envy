// A failed joint can be serviced before finishing the cooler. Release only
// the affected pads. Good peaks and any silicon quality loss stay with the
// board. CommitSkillReflow alone clears faults, after another heat cycle.
const int32 RepairSlot=BenchRepairSlot[Design]<=ChipCount+1 ? int32(BenchRepairSlot[Design])-1 : INDEX_NONE;
if(Step==0 && RepairSlot>=0)
{
    const FVector At=(RepairSlot ? MemoryPad(RepairSlot-1) : FVector::ZeroVector)+FVector(0.,0.,-1.385);
    const auto Target=OnGlass(At);
    const FString Which=RepairSlot ? FString::Printf(TEXT("M%02d"),RepairSlot) : FString(TEXT("GPU"));
    const float TabY=FMath::Clamp(float(Target.Y)-(RepairSlot ? 53.f : 82.f),94.f,738.f);
    Round(Target.X-48.f,TabY,96.f,21.f,5.f,GlassBase);
    MicroLabel(TEXT("REWORK  ")+Which,Target.X,TabY+5.f,Signal,.5f,11.f);
}
if(Step>0 && !GuestMat() && !Reflowing &&
    (AssemblyDefects[Design].bBoardScorch || AssemblyDefects[Design].bColdSolderJoint || AssemblyDefects[Design].ColdMask))
{
    const bool CanRework39=!bToolHeld || (Step==2 && !bBenchKeyTool && (!ToolDown || ControlClick));
    int32 Cold=0,Burnt=0;
    int32 PickedJoint=INDEX_NONE;
    double NearestMark=1.e9;
    FVector2D PickPoint=FilmPoint(FVector2D(.5,.5));
    const auto NeedsService=[&](int32 Index)
    {
        const float Peak=ChipReflowTempC[Design][Index];
        return Vectra::Bench39::Service(Peak,(AssemblyDefects[Design].ColdMask & (1u<<Index))!=0);
    };
    for(int32 Slot=0;Slot<=ChipCount;++Slot)
    {
        const float Peak=ChipReflowTempC[Design][Slot];
        if(!NeedsService(Slot)) continue;
        const bool Charred=Peak>250.f;
        if(Charred) ++Burnt;
        else ++Cold;
        const FVector At=(Slot ? MemoryPad(Slot-1) : FVector::ZeroVector)+FVector(0.,0.,-1.385);
        // Spot on the chip shoulder, clear of both the die and pad centres.
        const auto Point=OnGlass(At+FVector(Slot ? .64 : 2.55,Slot ? -.62 : -2.55,0.));
        const bool Hot=CanRework39 && Over(Point.X-12,Point.Y-12,24,24);
        Round(Point.X-10,Point.Y-10,20,20,10,Hot ? ReadoutWhite : Charred ? FaultRed : WarnAmber);
        Readout(TEXT("!"),Point.X,Point.Y-7,14,GlassBase,.5f);
        const double Distance=(Point-FVector2D(MX,MY)).SizeSquared();
        if(Hot)
        {
            const FString AtSite=Slot ? FString::Printf(TEXT("M%02d"),Slot) : FString(TEXT("GPU"));
            Round(Point.X-90,Point.Y-40,180,24,6,GlassBase);
            Readout(FString::Printf(TEXT("%s  %.0f\u00B0   %s"),*AtSite,Peak,
                Charred ? TEXT("SCORCHED") : TEXT("COLD")),Point.X,Point.Y-35,13,Charred ? FaultRed : WarnAmber,.5f);
        }
        if(Hot && ControlClick && Distance<NearestMark)
        {
            NearestMark=Distance;
            PickedJoint=Slot;
            PickPoint=Point;
        }
    }
    const float ServiceY=CardY+CardH+10.f;
    const bool Damaged=Burnt>0;
    GlassPanel(1138,ServiceY,414,110,Damaged ? FaultRed : WarnAmber,false,true,.95f);
    MicroLabel(FString::Printf(TEXT("%d COLD    %d SCORCHED"),Cold,Burnt),1154,ServiceY+11,
        Damaged ? FaultRed : WarnAmber,0.f,12.f);
    Text(Damaged ? TEXT("Click ! to rework one site. Silicon wear remains.") :
        TEXT("Click ! to reheat just that package."),1154,ServiceY+30,14,ReadoutWhite,0,false,380);
    const bool AllSites=BenchKey(1154,ServiceY+53,382,EKeys::J,TEXT("Rework all marked joints")) || Pressed(EKeys::J);
    if((AllSites || PickedJoint!=INDEX_NONE) && !bBenchGuide && CanRework39 && Cold+Burnt>0 && Chosen==INDEX_NONE)
    {
        if(AllSites && Cold+Burnt==1)
        {
            for(int32 I=0;I<=ChipCount;++I) if(NeedsService(I)) { PickedJoint=I; break; }
        }
        BenchRepairSlot[Design]=PickedJoint==INDEX_NONE || (AllSites && Cold+Burnt>1) ? 0 : uint8(PickedJoint+1);
        bool Lifted=false;
        for(int32 Slot=0;Slot<=ChipCount;++Slot)
        {
            if((!AllSites && Slot!=PickedJoint) || !NeedsService(Slot)) continue;
            // Removing a joint opens its circuit. Reflow will recompute the
            // complete mask from measured peaks, including untouched faults.
            ChipReflowTempC[Design][Slot]=25.f;
            AssemblyDefects[Design].ColdMask|=uint16(1u<<Slot);
            AssemblyDefects[Design].bColdSolderJoint=true;
            const int32 Bank=Slot-1;
            if(Bank<0 || !PlacedPads[Design].Has(Bank)) continue;
            PlacedPads[Design].Remove(Bank);
            PlacedPadOffset[Design][Bank]=FVector2D::ZeroVector;
            PlacedPadYaw[Design][Bank]=0.f;
            PlacedPadCov[Design][Bank]=0.f;
            PlacedPadOverhang[Design][Bank]=false;
            Lifted=true;
        }
        const FVector2D Centre=AllSites ? FilmPoint(FVector2D(.5,.5)) : PickPoint;
        if(Lifted)
        {
            RecomputePadStats(Design,ChipCount);
            SetCraftStep(Vectra::Craft::Pads,false,TEXT("Pad lifted"),Centre);
        }
        SetCraftStep(Vectra::Craft::Joints,false,AllSites ? TEXT("Rework marked sites") :
            PickedJoint==0 ? TEXT("Reheat processor") : TEXT("Reheat memory"),Centre);
        Prep[Design]=0;
        ReflowLiveTempC=25.f;
        bReflowScorchTriggered=bReflowHeatActive=false;
        bDragging=bToolHeld=bBenchKeyTool=bHadPrevPasteUV=bAlcoholEraser=bPadLatched=false;
        ToolCharge=SyringePlungerPress=0.f;
        Cue(Vectra::UiAdjust);
        UpdateCard();
        ShowBenchTool(0,{});
        return;
    }
}
