// Fresh isolated company. Use the real order model to reach the review and
// the normal key and mouse routes for the phone, letter and draft.
bRouteAudio=true;
RadioStation=0;
auto Deliver47=[&Sim](bool Quiet)
{
    if(Quiet && !Sim.SetOption(3,2,Sim.Revision())) return false;
    if(!Sim.BuyKit(Sim.Revision())) return false;
    Sim.Advance(FCompanySimulation::DeliverySeconds);
    if(!Sim.Unpack(Sim.Revision()) || !Sim.TakeKit(Sim.Revision()) || !Sim.SetDown(Sim.Revision())) return false;
    for(int I=0;I<Sim.Required(MemoryItem)+3;++I) if(!Sim.FitNext(Sim.Revision())) return false;
    FGpuTuning Tune;
    if(Quiet) Tune.FanCurveSteps=-2;
    FBenchTuningConfig Config;
    Config.Product=Sim.BuildSpec();
    const auto Board=Sim.GetOrder().Lab.Board();
    const auto Clean=FAssemblyDefects::Clean();
    const auto Run=ReadBenchmarkRun(Board,Tune,1.f,Config,Clean);
    if(!Run.Stable || !Sim.StartBenchmark(Sim.Revision())) return false;
    Sim.ScheduleBenchmark(Run.FirstFaultTick,Run.Final.Metrics.TunedScore);
    Sim.Advance(FCompanySimulation::BenchmarkSeconds);
    Sim.RecordPeak(FMath::RoundToInt(Run.PeakMaxWatts),FMath::RoundToInt(Run.Final.Reading.Celsius),
        FMath::RoundToInt(Run.Final.Reading.FanRPM));
    const int Marks=Craft::All|LoadPremiumMarks(Board,Sim.RequiredScore(),Tune,1.f,Config,Clean);
    if(!Sim.SetCraft(Marks,Sim.Revision()) || !Sim.LiftCard(Sim.Revision()) || !Sim.PackCard(Sim.Revision()) ||
        !Sim.PrintLabel(Sim.Revision()) || !Sim.TakeLabel(Sim.Revision()) || !Sim.ApplyLabel(Sim.Revision()) ||
        !Sim.TakeParcel(Sim.Revision()) || !Sim.StageBox(Sim.Revision()) || !Sim.SchedulePickup(Sim.Revision())) return false;
    Sim.Advance(FCompanySimulation::PickupSeconds);
    Sim.Advance(float(Sim.EffectiveTransitDuration()));
    return Sim.AtDestination();
};
Sim=FCompanySimulation::NewCompany(true);
At(.85f,[Deliver47,Passed](){
    if(!Deliver47(false)) { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Starter path failed at Eli delivery")); }
});
Key(1.35f,EKeys::Q);
Key(1.85f,EKeys::One);
Key(2.25f,EKeys::C);
if(FParse::Param(FCommandLine::Get(),TEXT("JulesStudio52")))
{
#include "JulesPlayback52.inl"
    return;
}
Key(2.65f,EKeys::Enter);
Check(3.12f,TEXT("Night Drive call"),[this,&Sim](){
    UE_LOG(LogTemp,Display,TEXT("Night Drive phone open=%d tab=%d calls=%d selected=%d playing=%d"),
        bPhoneOpen,PhoneTab,Phone3D.Calls,Phone3D.SelectedCall,Phone3D.CallPlaying);
    return Sim.JulesAvailable47() && bPhoneOpen && PhoneTab==1 && Phone3D.Calls && Phone3D.SelectedCall==92 &&
        Phone3D.CallPlaying==92 && IsValid(RadioChannel.Get()) && RadioChannel->IsPlaying() && !EliReply36;
});
Shot(3.25f,TEXT("JulesCall47.png"));
Key(3.75f,EKeys::Right);
Check(4.08f,TEXT("voice archive hangup"),[this](){return !Phone3D.CallPlaying && Phone3D.SelectedCall!=92;});
Key(4.25f,EKeys::Q);
At(4.78f,[this](){SetView(EView::Desk);});
Key(5.84f,EKeys::Three);
Click(6.53f,1250,664);
Click(7.26f,200,480);
Check(7.61f,TEXT("Night Drive letter"),[this,&Sim](){
    UE_LOG(LogTemp,Display,TEXT("Night Drive mail open=%d row=%d cash=%d"),bMailOpen,InboxRow,Sim.Cash());
    return bMailOpen && InboxRow==9 && Sim.CanBeginNextOrder();
});
Shot(7.75f,TEXT("JulesMail47.png"));
const auto Cash47=MakeShared<int32>(0);
At(8.1f,[&Sim,Cash47](){ *Cash47=Sim.Cash(); });
Key(8.58f,EKeys::Enter);
At(9.2f,[this,&Sim,Passed,Cash47,Deliver47](){
    if(!bSupplierTab || Sim.Cash()!=*Cash47 || Sim.JobIndex()!=1 || Sim.BuildSpec().Buyer!=FEdition::Jules47 ||
        !Deliver47(true) || Sim.JulesApprovedAt47()<0. || !Sim.JulesLead47(2) || !Sim.JulesLead47(3))
    {
        *Passed=false;
        UE_LOG(LogTemp,Error,TEXT("Starter path failed at Jules draft or approval"));
        return;
    }
    SetView(EView::Walk);
    RadioStation=2;
    MoveInBits|=2;
    const double Air=LateShift47::FirstAir(Sim.JulesApprovedAt47(),StartMinute,SecondsPerMinute);
    Sim.Advance(float(Air-Sim.ElapsedSeconds()));
});
Shot(10.8f,TEXT("JulesAir47.png"));
At(11.85f,[this,&Sim,Passed](){
    const double Air=LateShift47::FirstAir(Sim.JulesApprovedAt47(),StartMinute,SecondsPerMinute);
    const double Age=LateShift47::LiveAge(Sim.ElapsedSeconds(),Air,SecondsPerMinute);
    if(*Passed && Age>=0. && IsValid(RadioChannel.Get()) && RadioChannel->IsPlaying())
    {
        UE_LOG(LogTemp,Display,TEXT("VECTRA_NIGHT_DRIVE_PASS"));
        UE_LOG(LogTemp,Display,TEXT("VECTRA_STARTER_PASS"));
    }
    else UE_LOG(LogTemp,Error,TEXT("Starter path failed at Jules aircheck, age %.3f"),Age);
    FPlatformMisc::RequestExit(false);
});
