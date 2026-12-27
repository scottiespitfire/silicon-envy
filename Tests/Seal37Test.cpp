#include <cassert>
#include <cstdint>
#include <cstdio>
using uint8 = std::uint8_t;
using uint16 = std::uint16_t;
#include "CompanySimulation.h"
#include "GpuTuning.h"

using namespace Vectra;

static void RoundTrip(FCompanySimulation& S)
{
    assert(S.Statement().Balance==S.Cash());
    const auto Saved=S.Snapshot();
    FCompanySimulation Loaded;
    const bool Valid=Loaded.Restore(Saved);
    if(!Valid || Loaded.Snapshot()!=Saved)
        std::fprintf(stderr,"Seal37 reload job=%d dispatch=%d elapsed=%.2f score=%d valid=%d accepted=%d\n",
            S.JobIndex(),int(S.Dispatch()),S.ElapsedSeconds(),Saved.Scores[Saved.Selection],
            int(Saved.ResultValid[Saved.Selection]),int(Valid));
    assert(Valid && Loaded.Snapshot()==Saved);
    S=Loaded;
}

static void Assemble(FCompanySimulation& S,int Chips,int Cost)
{
    const int Cash=S.Cash();
    assert(S.PartsCost()==Cost && S.BuyKit(S.Revision()) && S.Cash()==Cash-Cost);
    S.Advance(FCompanySimulation::DeliverySeconds);
    assert(S.Unpack(S.Revision()) && S.TakeKit(S.Revision()) && S.SetDown(S.Revision()));
    for(int I=0;I<Chips+3;++I) assert(S.FitNext(S.Revision()));
    assert(S.ChipsFitted()==Chips && S.Assembled() && !S.HasResult());
    assert(S.SetCraft(Craft::Prep,S.Revision()));
}

static int SchedulePass(FCompanySimulation& S,FGpuTuning Tune)
{
    const auto Spec=S.GetOrder().Lab.Board();
    FBenchTuningConfig Config;
    Config.Product=S.BuildSpec();
    const auto Clean=FAssemblyDefects::Clean();
    const auto Run=ReadBenchmarkRun(Spec,Tune,1.f,Config,Clean);
    const int Score=Run.Final.Metrics.TunedScore;
    assert(Run.Stable && Run.FirstFaultTick<0 && Run.Final.PassedSpec && Score>=S.RequiredScore());
    if(S.JobIndex()==1)
    {
        // This is a real passing tune, deliberately outside the $25 goal.
        // A catalog-score fallback must not pass this test.
        assert(Score!=Spec.Score && Run.PeakMaxWatts>115.f);
        assert(!EvaluateRunChallenge(1,Spec,Tune,1.f,Config,Clean));
    }
    const int Cash=S.Cash();
    assert(S.StartBenchmark(S.Revision()));
    S.ScheduleBenchmark(Run.FirstFaultTick,Score);
    S.Advance(FCompanySimulation::BenchmarkSeconds-.25f);
    assert(S.IsRunning() && !S.LiftCard(S.Revision()));
    S.Advance(.25f);
    assert(!S.IsRunning() && S.MeetsSpec() && S.GetOrder().Lab.LastScore()==Score);
    const int Extras=LoadPremiumMarks(Spec,S.RequiredScore(),Tune,1.f,Config,Clean);
    assert(S.SetCraft(Craft::All|Extras,S.Revision()));
    assert(S.Cash()==Cash && !S.TuningBonusSpent());
    return Score;
}

static void Settle(FCompanySimulation& S,int Score,int Payment)
{
    const int Cash=S.Cash(), Job=S.JobIndex();
    assert(S.LiftCard(S.Revision()) && S.ReturnCard(S.Revision()));
    RoundTrip(S);
    assert(S.MeetsSpec() && S.GetOrder().Lab.LastScore()==Score);
    assert(S.PriceFor(Job)+S.CertifiedPremium()==Payment);
    assert(S.LiftCard(S.Revision()) && S.PackCard(S.Revision()));
    assert(S.PrintLabel(S.Revision()) && S.TakeLabel(S.Revision()) && S.ApplyLabel(S.Revision()));
    assert(S.TakeParcel(S.Revision()) && S.StageBox(S.Revision()));
    const unsigned Booking=S.Revision();
    assert(S.SchedulePickup(Booking));
    assert(!S.SchedulePickup(Booking) && !S.SchedulePickup(S.Revision()));
    S.Advance(FCompanySimulation::PickupSeconds-1.f);
    RoundTrip(S);
    assert(S.Cash()==Cash && !S.GetOrder().IsShipped() && S.Statement().Orders==Job);
    S.Advance(1.f);
    assert(S.Dispatch()==EDispatch::Collected && S.BuildSpec().Score==Score);
    assert(S.GetOrder().IsShipped() && S.Cash()==Cash+Payment);
    assert(!S.BeginNextOrder(S.Revision()));
    const auto Paid=S.Statement();
    assert(Paid.Orders==Job+1 && Paid.Units==Job+1);
    RoundTrip(S);
    assert(!S.SchedulePickup(S.Revision()));
    S.Advance(float(S.EffectiveTransitDuration())-1.f);
    assert(S.BuyerTesting() && !S.CanBeginNextOrder());
    S.Advance(1.f);
    assert(S.CanBeginNextOrder() && S.Statement()==Paid);
    S.Advance(FCompanySimulation::PickupSeconds);
    assert(S.Cash()==Cash+Payment && S.Statement()==Paid && !S.TuningBonusSpent());
    assert(S.BeginNextOrder(S.Revision()) && !S.BeginNextOrder(S.Revision()));
    assert(S.Statement()==Paid && S.JobIndex()==Job+1 && !S.HasResult());
    RoundTrip(S);
}

int main()
{
    auto S=FCompanySimulation::NewCompany();
    for(int I=0;I<EquipmentCount;++I) assert(S.PurchaseEquipment(I,S.Revision()));
    assert(S.Cash()==540 && S.Starter() && S.JobIndex()==0);
    Assemble(S,2,105);
    const int Eli=SchedulePass(S,{});
    assert(Eli==8400 && S.CertifiedPremium()==24);
    assert(S.LiftCard(S.Revision()) && S.ReturnCard(S.Revision()) && S.MeetsSpec());
    // Keep the seal-only repair independent of undo/refit and sales.
    auto Opened=S;
    Opened.BreakSeal();
    assert(!Opened.HasResult() && !Opened.MeetsSpec() && Opened.WasTested(0));
    assert(!Opened.CertifiedPremium() && !Opened.LiftCard(Opened.Revision()));
    assert(S.UndoFit(S.Revision()) && S.FitNext(S.Revision()));
    assert(S.Assembled() && S.WasTested(0) && !S.HasResult() && !S.LiftCard(S.Revision()));
    assert(SchedulePass(S,{})==Eli);
    Settle(S,Eli,213);

    assert(S.Starter() && S.Capacity(1)==8 && S.Cash()==648);
    Assemble(S,4,135);
    // First completed run can miss the target without failing electrically.
    // This sample has a real score but has never accrued an estimated gain.
    auto Under=S;
    const int Before=Under.ValueCount();
    const auto Slow=ReadBenchmarkRun(Under.GetOrder().Lab.Board(),{-4,80,0,0,0},1.f,{},FAssemblyDefects::Clean());
    const int Low=Slow.Final.Metrics.TunedScore;
    assert(Slow.FirstFaultTick<0 && !Slow.Final.PassedSpec && Low>0 && Low<Under.RequiredScore());
    assert(Under.StartBenchmark(Under.Revision()));
    Under.ScheduleBenchmark(Slow.FirstFaultTick,Low);
    Under.Advance(FCompanySimulation::BenchmarkSeconds);
    assert(Under.GetOrder().Lab.LastScore()==Low && Under.HasResult() && !Under.MeetsSpec());
    assert(Under.WasTested(1) && Under.ValueCount()==Before && !Under.LiftCard(Under.Revision()));
    FAssemblyDefects Fault=FAssemblyDefects::Clean();
    Fault.ColdMask=8;
    const auto Failed=ReadBenchmarkRun(S.GetOrder().Lab.Board(),{},1.f,{},Fault);
    assert(!Failed.Stable && Failed.FirstFaultTick==154);
    assert(S.StartBenchmark(S.Revision()));
    S.ScheduleBenchmark(Failed.FirstFaultTick,Failed.Final.Metrics.TunedScore);
    S.Advance(FCompanySimulation::BenchmarkSeconds);
    assert(!S.IsRunning() && !S.HasResult() && !S.LiftCard(S.Revision()) && S.Cash()==513);
    const int Nora=SchedulePass(S,{1,100,0,0,0});
    auto Interrupted=S;
    assert(Interrupted.StartBenchmark(Interrupted.Revision()));
    Interrupted.ScheduleBenchmark(Failed.FirstFaultTick,Failed.Final.Metrics.TunedScore);
    Interrupted.Advance(FCompanySimulation::BenchmarkSeconds);
    assert(!Interrupted.IsRunning() && !Interrupted.MeetsSpec() && Interrupted.WasTested(1));
    assert(!Interrupted.LiftCard(Interrupted.Revision()) && !Interrupted.CertifiedPremium());
    assert(S.CertifiedPremium()==32);
    constexpr int Payment=249+32; // $24 workmanship and $8 cool, no efficiency award.
    Settle(S,Nora,Payment);
    assert(!S.Starter() && S.JobIndex()==2 && S.Tier()==0 && S.Capacity(2)==16);
    assert(S.Cash()==513+Payment && !S.TuningBonusSpent() && S.PartsCost()==512);
    assert(S.Statement().Revenue==213+Payment && S.Statement().CostOfSales==240);
    std::printf("Eli %d $213, Nora %d $%d, bonus $0, Maya unlocked, cash $%d\n",Eli,Nora,Payment,S.Cash());
    std::fflush(stdout);
    RoundTrip(Opened);
    assert(!Opened.HasResult() && Opened.WasTested(0));
    assert(SchedulePass(Opened,{})==Eli);
    RoundTrip(Interrupted);
    assert(!Interrupted.HasResult() && Interrupted.WasTested(1));
    assert(SchedulePass(Interrupted,{1,100,0,0,0})==Nora);
    RoundTrip(Under);
    assert(Under.GetOrder().Lab.LastScore()==Low && !Under.MeetsSpec());
    // The missing appraisal is valid only for a below-target first score.
    // Clearing approval alone cannot make a qualifying score with no history valid.
    auto MissingGain=Under.Snapshot();
    MissingGain.ResultValid[1]=false;
    MissingGain.Scores[1]=Nora;
    FCompanySimulation Invalid;
    assert(!Invalid.Restore(MissingGain));
    assert(SchedulePass(Under,{1,100,0,0,0})==Nora);
    RoundTrip(Under);
    // A later miss after a pass legitimately has both a gain and reversal.
    assert(Under.StartBenchmark(Under.Revision()));
    Under.ScheduleBenchmark(Slow.FirstFaultTick,Low);
    Under.Advance(FCompanySimulation::BenchmarkSeconds);
    RoundTrip(Under);
    assert(Under.GetOrder().Lab.LastScore()==Low && !Under.LiftCard(Under.Revision()));
    std::puts("SEAL37_PASS settlements, unchanged return, physical rework and interrupted retest");
}
