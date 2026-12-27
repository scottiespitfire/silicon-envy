// Included once at global scope in CompanySession.cpp.
void AVectraLab::SaveBoard37(Vectra::FWorkshopProgress& Work)
{
    static_assert(PasteCanvasRes*PasteCanvasRes==Vectra::FBoardState37::Pixels);
    auto& Records=Work.Board37.Samples;
    Records.Reset();
    if(!Mode) return;
    const auto& Sim=Mode->Simulation;
    if(Sim.Kit()!=Vectra::EKit::AtBench || LastSiliconJobIndex!=Sim.JobIndex()) return;
    const auto State=Sim.Snapshot();
    for(int32 I=0;I<=Sim.Tier() && I<Sim.FamilySize();++I)
    {
        if(!bSiliconRolled[I] && !bAssemblyDefectsInit[I]) continue;
        auto& Record=Records.AddDefaulted_GetRef();
        Record.Design=uint8(I);
        Record.Chips=uint8(Sim.BoardAt(I).ChipsRequired());
        Record.Rolled=bSiliconRolled[I];
        Record.Silicon=SiliconQuality[I];
        Record.Scorched=Sim.PowerDamaged41(I);
        Record.Initialized=bAssemblyDefectsInit[I];
        for(int32 J=0;J<9;++J)
            Record.Peak[J]=Record.Initialized && J<=Record.Chips ? ChipReflowTempC[I][J] : 25.f;
        if(!Record.Initialized) continue;
        Record.Defects=AssemblyDefects[I];
        if(State.Stages[I]==2 && Prep[I]==0)
        {
            Record.RepairSlot=BenchRepairSlot[I];
            Record.HeatPenalty=I==State.Selection && bReflowScorchTriggered;
        }
        // Work.Pads only covers the original mid-prep window. A single joint
        // repair can retain good pads at Prep==0, and mounting hides them.
        Record.Pads=PlacedPads[I];
        for(int32 P=0;P<Record.Chips;++P)
            if(Record.Pads.Has(P))
            {
                const auto& Offset=PlacedPadOffset[I][P];
                Record.Contacts[P]={Offset.X,Offset.Y,PlacedPadYaw[I][P],PlacedPadCov[I][P],
                    uint8(PlacedPadOverhang[I][P])};
            }
        Record.DieMask=DiePaintMask[I];
        const auto HasPaint=[](uint8 Byte){return Byte!=0;};
        if(PasteMask[I].ContainsByPredicate(HasPaint) || PasteKindMask[I].ContainsByPredicate(HasPaint))
        {
            Record.Alpha=PasteMask[I];
            Record.Material=PasteKindMask[I];
        }
    }
}

void AVectraLab::LoadBoard37(const Vectra::FWorkshopProgress& Work)
{
    if(!Mode) return;
    const auto& Sim=Mode->Simulation;
    const auto State=Sim.Snapshot();
    LastSiliconJobIndex=Sim.JobIndex();
    // Restore the physical work, never a held tool, hot input or a line from
    // the old mouse position to the first stroke in the newly opened slot.
    bInspectSilicon=bAlcoholEraser=bHadPrevPasteUV=bPadLatched=bPadWasDown=false;
    bReflowHeatActive=bReflowScorchTriggered=false;
    ReflowLiveTempC=25.f;
    ReflowUntil=FilmPeelAt=OptimalStepPulseAt=SparkFlashAt=LastPasteSoundAt=-10.;
    ReflowDesign=PasteCanvasDesign=INDEX_NONE;
    SyringePlungerPress=0.f;
    PrevPasteUV=FVector2D::ZeroVector;
    bPasteCanvasDirty=true;
    bool HeatPenalty=false;
    for(int32 I=0;I<Vectra::BoardCount;++I)
    {
        bSiliconRolled[I]=bVrmScorched[I]=bAssemblyDefectsInit[I]=false;
        SiliconQuality[I]=1.f;
        AssemblyDefects[I]=Vectra::FAssemblyDefects::Clean();
        BenchRepairSlot[I]=0;
        DiePaintMask[I]=0;
        PadAlignCount[I]=0;
        PadAlignSum[I]=0.f;
        PasteMask[I].Reset();
        PasteKindMask[I].Reset();
        for(float& Temp:ChipReflowTempC[I]) Temp=25.f;
        for(int32 P=0;P<8;++P)
        {
            PlacedPadOffset[I][P]=FVector2D::ZeroVector;
            PlacedPadYaw[I][P]=PlacedPadCov[I][P]=0.f;
            PlacedPadOverhang[I][P]=false;
        }

        const auto LegacyPads=PlacedPads[I];
        PlacedPads[I]={};
        if(State.Kit!=Vectra::EKit::AtBench || I>Sim.Tier() || I>=Sim.FamilySize()) continue;
        const int32 Chips=Sim.BoardAt(I).ChipsRequired();
        const auto* Record=Work.Board37.Samples.FindByPredicate([I](const auto& R){return R.Design==I;});
        if(Record && Record->Chips==Chips)
        {
            bSiliconRolled[I]=Record->Rolled;
            SiliconQuality[I]=Record->Silicon;
            bVrmScorched[I]=Sim.PowerDamaged41(I);
            if(Record->Initialized)
            {
                bAssemblyDefectsInit[I]=true;
                AssemblyDefects[I]=Record->Defects;
                BenchRepairSlot[I]=Record->RepairSlot;
                if(I==State.Selection) HeatPenalty=Record->HeatPenalty;
                for(int32 J=0;J<=Chips;++J) ChipReflowTempC[I][J]=Record->Peak[J];
                PlacedPads[I]=Record->Pads;
                for(int32 P=0;P<Chips;++P)
                    if(PlacedPads[I].Has(P))
                    {
                        const auto& Pad=Record->Contacts[P];
                        PlacedPadOffset[I][P]=FVector2D(Pad.X,Pad.Y);
                        PlacedPadYaw[I][P]=Pad.Yaw;
                        PlacedPadCov[I][P]=Pad.Coverage;
                        PlacedPadOverhang[I][P]=Pad.Overhang!=0;
                        PadAlignSum[I]+=Pad.Coverage;
                        ++PadAlignCount[I];
                    }
                if(Record->Alpha.IsEmpty()) ClearPasteCanvas(I);
                else
                {
                    PasteMask[I]=Record->Alpha;
                    PasteKindMask[I]=Record->Material;
                }
                DiePaintMask[I]=Record->DieMask;
                continue;
            }
        }

        // Earlier versions saved order and phase, never placement accuracy.
        // Credit completed work with neutral contacts and protect unfinished
        // work from inheriting defects or compound from the previous slot.
        if(State.Stages[I]<2) continue;
        const bool Mounted=State.Stages[I]>=3;
        ResetAssemblyDefects(I,!Mounted && Prep[I]<3);
        if(!Mounted && Prep[I]==3) AssemblyDefects[I].bCoolerFilmRemoved=false;
        if(Mounted || Prep[I]>0)
            for(int32 J=0;J<=Chips;++J) ChipReflowTempC[I][J]=225.f;
        PlacedPads[I]=Mounted ? Vectra::FPadRun::Sequential(Chips) : LegacyPads;
        for(int32 P=0;P<Chips;++P)
            if(PlacedPads[I].Has(P)) PlacedPadCov[I][P]=100.f;
        if(PlacedPads[I].Order) RecomputePadStats(I,Chips);
    }
    bReflowScorchTriggered=HeatPenalty;
}
