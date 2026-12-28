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
const auto& JointState52=AssemblyDefects[Design];
const bool Fault52=JointState52.bBoardScorch || JointState52.EffectiveColdMask()!=0;
const bool Solo52=HandsOn && !CompanyVisit;
const auto Plan52=Vectra::FJointPlan52::Inspect(ChipReflowTempC[Design],ChipCount,JointState52);
const bool Optional52=Solo52 && !Fault52 && !Plan52.Required() && Plan52.High;
if(Step>0 && !GuestMat() && !Reflowing && (Fault52 || Optional52) && Plan52.Offered())
{
    const bool CanRework39=!bToolHeld || (Step==2 && !bBenchKeyTool && (!ToolDown || ControlClick));
    const float ServiceY=CardY+CardH+10.f;
    int32& Focus52=Gesture40.RepairFocus52;
    const bool Multiple52=Solo52 && Plan52.Multiple();
    if(!Multiple52 || !Plan52.Has(Focus52)) Focus52=INDEX_NONE;
    const bool Cycle52=Multiple52 && (Pressed(EKeys::Tab) || (ControlClick && Over(1154,ServiceY+53,139,46)));
    if(Cycle52 && CanRework39 && Chosen==INDEX_NONE && !BenchEnter && !bDragging)
    {
        Focus52=Plan52.Next(Focus52);
        Cue(Vectra::UiNavigate);
    }
    const auto SiteID52=[](int Site){return Site ? FString::Printf(TEXT("M%02d"),Site) : FString(TEXT("GPU"));};
    int32 Cold=0,Burnt=0,Marked52=0,LiftCount52=0;
    int32 PickedJoint=INDEX_NONE;
    double NearestMark=1.e9;
    FVector2D PickPoint=FilmPoint(FVector2D(.5,.5));
    for(int32 Slot=0;Slot<=ChipCount;++Slot)
    {
        const float Peak=ChipReflowTempC[Design][Slot];
        if(!Plan52.Has(Slot)) continue;
        ++Marked52;
        if((Focus52<0 || Focus52==Slot) && Slot && PlacedPads[Design].Has(Slot-1)) ++LiftCount52;
        const bool Charred=Peak>250.f;
        if(Charred) ++Burnt;
        else if(!Optional52) ++Cold;
        const FVector At=(Slot ? MemoryPad(Slot-1) : FVector::ZeroVector)+FVector(0.,0.,-1.385);
        // Spot on the chip shoulder, clear of both the die and pad centres.
        const auto Point=OnGlass(At+FVector(Slot ? .64 : 2.55,Slot ? -.62 : -2.55,0.));
        const bool Hot=CanRework39 && Over(Point.X-12,Point.Y-12,24,24);
        if(Focus52==Slot) Round(Point.X-14,Point.Y-14,28,28,14,ReadoutWhite);
        Round(Point.X-10,Point.Y-10,20,20,10,Hot ? ReadoutWhite : Charred ? FaultRed : WarnAmber);
        Readout(Optional52 ? TEXT("+") : TEXT("!"),Point.X,Point.Y-7,14,GlassBase,.5f);
        const double Distance=(Point-FVector2D(MX,MY)).SizeSquared();
        if(Hot)
        {
            const FString AtSite=Slot ? FString::Printf(TEXT("M%02d"),Slot) : FString(TEXT("GPU"));
            Round(Point.X-90,Point.Y-40,180,24,6,GlassBase);
            Readout(FString::Printf(TEXT("%s  %d\u00B0   %s"),*AtSite,Vectra::Bench39::DisplayC40(Peak),
                Charred ? TEXT("SCORCHED") : Optional52 ? TEXT("HIGH") : TEXT("COLD")),Point.X,Point.Y-35,13,Charred ? FaultRed : WarnAmber,.5f);
        }
        if(Hot && ControlClick && Distance<NearestMark)
        {
            NearestMark=Distance;
            PickedJoint=Slot;
            PickPoint=Point;
        }
    }
    const bool Damaged=Burnt>0;
    GlassPanel(1138,ServiceY,414,110,Damaged ? FaultRed : WarnAmber,false,true,.95f);
    MicroLabel(Optional52 ? FString::Printf(TEXT("%d ABOVE TARGET   /   CONDUCTING"),Marked52) :
        FString::Printf(TEXT("%d COLD    %d SCORCHED"),Cold,Burnt),1154,ServiceY+11,
        Damaged ? FaultRed : WarnAmber,0.f,12.f);
    const int Target52=Marked52==1 ? Plan52.Next(-1) : Focus52;
    const FString Label52=Target52>=0 ? FString(TEXT("Rework "))+SiteID52(Target52) : FString(TEXT("Rework all"));
    if(LiftCount52) MicroLabel(FString::Printf(TEXT("LIFTS %d PAD%s"),LiftCount52,LiftCount52==1 ? TEXT("") : TEXT("S")),
        1534,ServiceY+11,WarnAmber,1.f,12.f);
    Text(!CanRework39 ? TEXT("Put the tool down before reworking a joint.") :
        Optional52 ? TEXT("Keep it or retry + for the joint mark. Heat risks wear.") :
        Damaged ? TEXT("Click ! to rework one site. Silicon wear remains.") :
        (Plan52.Cold&1u) ? TEXT("GPU contact open. Reheat it before power-on.") :
        TEXT("Offline memory. Click ! to reheat one bank."),1154,ServiceY+30,14,ReadoutWhite,0,false,380);
    if(Multiple52) BenchKey(1154,ServiceY+53,139,EKeys::Tab,TEXT("Cycle"));
    const bool Begin52=BenchKey(Multiple52 ? 1301 : 1154,ServiceY+53,Multiple52 ? 235 : 382,EKeys::J,*Label52) || Pressed(EKeys::J);
    if((Begin52 || PickedJoint!=INDEX_NONE) && !Cycle52 && !bBenchGuide && CanRework39 && Chosen==INDEX_NONE)
    {
        if(PickedJoint<0) PickedJoint=Target52;
        const bool AllSites=PickedJoint==INDEX_NONE;
        const unsigned Targets52=Plan52.Targets(PickedJoint);
        Focus52=INDEX_NONE;
        BenchRepairSlot[Design]=uint8(PickedJoint+1);
        bool Lifted=false;
        for(int32 Slot=0;Slot<=ChipCount;++Slot)
        {
            if(!(Targets52&(1u<<Slot))) continue;
            // Removing a joint opens its circuit. Reflow will recompute the
            // complete mask from measured peaks, including untouched faults.
            ChipReflowTempC[Design][Slot]=25.f;
            AssemblyDefects[Design].ColdMask=uint16(AssemblyDefects[Design].EffectiveColdMask()|(1u<<Slot));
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
else Gesture40.RepairFocus52=INDEX_NONE;
