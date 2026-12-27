bool AVectraLab::ReadyRig37() const
{
    if(!Mode || !bRigConnected || bRiserSeated || bExploded || !IsSecured() || DriverStart>=0.) return false;
    const auto& Sim=Mode->Simulation;
    return Sim.Assembled() && Sim.Kit()==Vectra::EKit::AtBench && Sim.Dispatch()==Vectra::EDispatch::Bench &&
           !bVrmScorched[Sim.GetOrder().Lab.Selection()];
}

void AVectraLab::ArmRelay37()
{
    auto& Sim=Mode->Simulation;
    if(!Sim.IsRunning()) return;
    auto& R=Runs37.Active;
    if(!R.Id)
    {
        if(!ReadyRig37()) { Sim.AbortBenchmark(); bEvalPendingAfterRun=false; return; }
        R.Id=++Runs37.Serial;
        R.Spec=Sim.GetOrder().Lab.Board();
        R.Job=Sim.JobIndex();
        R.Target=Sim.RequiredScore();
        R.Product=Sim.BuildSpec();
        R.Tune=LastTestedTuning;
        R.SQ=CurrentSiliconQuality(Sim.GetOrder().Lab.Selection());
        R.Defects=CurrentAssemblyDefects(Sim.GetOrder().Lab.Selection());
        PowerSound37();
    }
    ResetBenchFailure();
    LastTestedTuning=R.Tune;
    auto C=GetBenchTuningConfig(); C.Product=R.Product;
    Outcome37=Vectra::ReadBenchmarkRun(R.Spec,R.Tune,R.SQ,C,R.Defects);
    Sim.ScheduleBenchmark(Outcome37.FirstFaultTick,Outcome37.Final.Metrics.TunedScore);
    bEvalPendingAfterRun=true;
    bCraftEvaluated=false;
}

void AVectraLab::Pin37()
{
    if(!Runs37.Latest.Id || !Mode || !Mode->Simulation.HasResult() ||
        Mode->Simulation.GetOrder().Lab.Board()!=Runs37.Latest.Spec) return;
    Runs37.Pin=Runs37.Latest;
    SaveProgress(true);
}

void AVectraLab::Diagnose37(const Vectra::FRun37& Run,bool Notify)
{
    using namespace Vectra;
    const auto Result=Run.Sample(1.f);
    BenchFailProgress=float(Run.FaultTick)/BenchRunTicks;
    BenchFailState=Result.Metrics.FailReason;
    BenchFailTempC=Result.Reading.Celsius;
    BenchFailClockMHz=Result.Reading.ClockMHz;
    int Bank=1;
    while(Bank<Run.Spec.ChipsRequired() && !(Run.Defects.ColdMask&(1u<<Bank))) ++Bank;
    switch(Result.Metrics.Symptom)
    {
        case EBenchSymptom::ProcessorContact: BenchFailDetail=TEXT("No POST  /  Inspect the GPU joint"); break;
        case EBenchSymptom::MemoryContact:
            BenchFailDetail=FString::Printf(TEXT("Bank M%02d offline  /  Inspect its joint"),Bank); break;
        case EBenchSymptom::MemoryHeat:
            BenchFailTempC=Result.Metrics.VramTempC;
            BenchFailDetail=TEXT("Memory too hot  /  Check pad contact"); break;
        case EBenchSymptom::CoolerContact:
            BenchFailDetail=Run.Defects.bCoolerFilmRemoved ? TEXT("Hot spot  /  Check the paste imprint") :
                TEXT("Cooler insulated  /  Check protective film"); break;
        case EBenchSymptom::Spill: BenchFailDetail=TEXT("Short detected  /  Swab metal off the SMDs"); break;
        case EBenchSymptom::ClockLimit:
            BenchFailDetail=Run.Tune.MemClockOffsetMHz()>Result.Metrics.MaxStableMemMHz ?
                TEXT("Memory timing  /  Reduce the memory clock") :
                Run.Tune.UnderSteps ? TEXT("Core unstable  /  Reduce the undervolt") : TEXT("Core unstable  /  Reduce clock offset");
            break;
        default: BenchFailDetail=TEXT("Core too hot  /  Check fan and power"); break;
    }
    if(BenchFailState==EBenchFailReason::ScorchedVRM)
    {
        bVrmScorched[Mode->Simulation.GetOrder().Lab.Selection()]=true;
        BenchFailDetail=TEXT("Power fault  /  Remove cooler for service");
    }
    if(!Notify) return;
    if(BenchFailState==EBenchFailReason::LiquidMetalShort || BenchFailState==EBenchFailReason::ScorchedVRM)
        SparkFlashAt=GetWorld()->GetTimeSeconds();
    FaultSound37();
    if(View!=EView::Test) ShowToast(BenchFailDetail,4.f);
}

void AVectraLab::RecordRelay37(bool Aborted)
{
    using namespace Vectra;
    auto& Sim=Mode->Simulation;
    if(!Runs37.Active.Id || Sim.IsRunning()) return;
    FRun37 R=Runs37.Active;
    Runs37.Active={};
    bEvalPendingAfterRun=false;
    bCraftEvaluated=true;
    if(R.Job!=Sim.JobIndex() || (!Aborted && !Sim.HasResult())) return;
    R.FaultTick=Outcome37.FirstFaultTick;
    R.Hairpin=Outcome37.HairpinMinFPS;
    R.PeakWatts=Outcome37.PeakMaxWatts;
    if(Aborted) Diagnose37(R,true);
    else
    {
        const auto& End=Outcome37.Final;
        const int Design=Sim.GetOrder().Lab.Selection();
        const int Built=Sim.CraftMarksForJob(R.Job)&Craft::Prep;
        const auto& D=R.Defects;
        R.Score=Sim.GetOrder().Lab.LastScore();
        R.Passed=End.PassedSpec && Sim.MeetsSpec() && !bVrmScorched[Design];
        auto C=GetBenchTuningConfig(); C.Product=R.Product;
        if(R.Passed) Sim.RecordPeak(FMath::RoundToInt(R.PeakWatts),FMath::RoundToInt(End.Reading.Celsius),FMath::RoundToInt(End.Reading.FanRPM));
        if(Built && R.Passed && IsSecured() && Outcome37.Stable && !D.bBoardScorch && D.bCoolerFilmRemoved &&
            !D.MissingVramPads && !D.MisalignedVramPads && D.bThermalPasteApplied && D.ThermalPasteCoverage>=.80f)
            Sim.SetCraft(Built|Craft::Stable|LoadPremiumMarks(R.Spec,R.Target,R.Tune,R.SQ,C,D),Sim.Revision());
        R.Premium=Sim.CertifiedPremium();
        R.Net=Sim.ProjectedProfit(Design);
        if(R.Passed)
        {
            LastPassingTuning=R.Tune;
            HasLastPassing=true;
            const auto Fly=R.Sample(BenchFlightStart+.25f);
            PersonalRecords.TryUpdate(R.Job,Fly.Reading.FPS,Fly.Metrics.EfficiencyFPSW,End.Metrics.NoiseDBA,R.Net);
            const auto Goal=ChallengeForJob(R.Job);
            if(R.Job>=1 && Goal.bActive && !(PersonalRecords.ChallengeFlags&(1u<<R.Job)) &&
                EvaluateRunChallenge(R.Job,R.Spec,R.Tune,R.SQ,C,D))
            {
                const int Pay=FMath::Min(Goal.BonusUSD,165-Sim.TuningBonusSpent());
                if(Pay>0 && Sim.CreditTuningBonus(Pay,Sim.Revision()))
                {
                    PersonalRecords.ChallengeFlags|=uint8(1u<<R.Job);
                    PersonalRecords.Badges|=uint8(1u<<Goal.BadgeBit);
                    BonusEarnedUSD+=uint16(Pay);
                    R.Challenge=Pay;
                    ShowToast(FString::Printf(TEXT("%s   +$%d paid"),Goal.Title,Pay),3.6f);
                }
            }
        }
        if(View==EView::Test || View==EView::Lab)
            Cue(R.Challenge ? UiPaid : R.Passed ? CraftPass : CraftRework);
    }
    Runs37.Previous=Runs37.Latest;
    Runs37.Latest=R;
    NextSaveAt=0.;
    UE_LOG(LogTemp,Display,TEXT("RELAY37 id=%d job=%d tick=%d score=%d pass=%d hairpin=%.2f peak=%.2f net=%d challenge=%d"),R.Id,R.Job,R.FaultTick,R.Score,R.Passed,R.Hairpin,R.PeakWatts,R.Net,R.Challenge);
}
