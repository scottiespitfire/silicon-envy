// In-memory, real city benchmark and order settlement. No game or save slots.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
using uint8 = std::uint8_t;
using uint16 = std::uint16_t;
#include "CompanySimulation.h"
#include "GpuTuning.h"

using namespace Vectra;
using Sim39=FCompanySimulation;

static void Reload(Sim39& S)
{
    const auto Saved=S.Snapshot();
    const auto Before=S.Statement();
    Sim39 Loaded;
    assert(Loaded.Restore(Saved) && Loaded.Snapshot()==Saved);
    assert(Before==Loaded.Statement() && Before.Balance==Loaded.Cash());
    assert(S.RatingFor(S.JobIndex())==Loaded.RatingFor(S.JobIndex()));
    S=Loaded;
}

static void Assemble(Sim39& S,FGpuTuning Tune={})
{
    const int Initial=S.Cash(), Materials=S.PartsCost();
    assert(S.BuyKit(S.Revision()) && S.Cash()==Initial-Materials);
    assert(!S.Offer(0,0,false,S.Revision()));
    S.Advance(Sim39::DeliverySeconds);
    assert(S.Unpack(S.Revision()) && S.TakeKit(S.Revision()) && S.SetDown(S.Revision()));
    for(int I=0;I<S.Required(MemoryItem)+3;++I) assert(S.FitNext(S.Revision()));
    assert(S.SetCraft(Craft::Prep,S.Revision()));
    FBenchTuningConfig Config;
    Config.Product=S.BuildSpec();
    const auto Board=S.GetOrder().Lab.Board();
    const auto Clean=FAssemblyDefects::Clean();
    const auto Run=ReadBenchmarkRun(Board,Tune,1.f,Config,Clean);
    const int Score=Run.Final.Metrics.TunedScore;
    const int Extra=LoadPremiumMarks(Board,S.RequiredScore(),Tune,1.f,Config,Clean);
    std::printf("buyer=%d base=%d score=%d watts=%.1f rpm=%.1f marks=%d\n",S.BuildSpec().Buyer,
        S.PriceFor(S.JobIndex()),Score,Run.PeakMaxWatts,Run.Final.Reading.FanRPM,Extra);
    std::fflush(stdout);
    assert(Run.Stable && Run.FirstFaultTick<0 && Run.Final.PassedSpec && Score>=S.RequiredScore());
    assert(S.StartBenchmark(S.Revision()));
    S.ScheduleBenchmark(Run.FirstFaultTick,Score);
    S.Advance(Sim39::BenchmarkSeconds);
    assert(S.MeetsSpec() && S.SetCraft(Craft::All|Extra,S.Revision()));
    S.RecordPeak(int(std::lround(Run.PeakMaxWatts)),int(std::lround(Run.Final.Reading.Celsius)),
                 int(std::lround(Run.Final.Reading.FanRPM)));
    assert(S.Cash()==Initial-Materials);
    Reload(S);
}

static void Settle(Sim39& S)
{
    const int Job=S.JobIndex(), Cash=S.Cash(), Pay=S.PriceFor(Job)+S.CertifiedPremium();
    const int Expected=S.RatingFor(Job);
    assert(S.LiftCard(S.Revision()) && S.PackCard(S.Revision()) && S.PrintLabel(S.Revision()));
    assert(S.TakeLabel(S.Revision()) && S.ApplyLabel(S.Revision()) && S.TakeParcel(S.Revision()));
    assert(S.StageBox(S.Revision()) && S.SchedulePickup(S.Revision()) && !S.SchedulePickup(S.Revision()));
    S.Advance(Sim39::PickupSeconds);
    assert(S.Cash()==Cash+Pay && S.Statement().Orders==Job+1);
    assert(S.ReferralFor(Job)==-1 && !S.RepeatBuyer(Job+1,S.BuildSpec().Buyer));
    Reload(S);
    S.Advance(float(S.EffectiveTransitDuration()));
    assert(S.RatingFor(Job)==Expected && S.AtDestination());
    assert(!S.SchedulePickup(S.Revision()) && !S.Offer(1,0,false,S.Revision()));
    S.Advance(150.f);
    assert(S.Cash()==Cash+Pay && S.Statement().Orders==Job+1);
    Reload(S);
    if(Job+1<S.JobCount()) {
        assert(S.BeginNextOrder(S.Revision()) && !S.BeginNextOrder(S.Revision()));
        assert(S.RatingFor(Job)==Expected && S.Cash()==Cash+Pay);
        Reload(S);
    }
}

int main()
{
    auto Opening=Sim39::NewCompany();
    for(int I=0;I<EquipmentCount;++I) assert(Opening.PurchaseEquipment(I,Opening.Revision()));
    assert(!Opening.Offer(3,0,false,Opening.Revision()));
    auto Budget=Opening, Upsell=Opening;
    assert(Upsell.Offer(0,5,false,Upsell.Revision()));
    Assemble(Budget); Assemble(Upsell);
    assert(Budget.RatingFor(0)==5 && Upsell.RatingFor(0)==4);
    Settle(Budget); Settle(Upsell);
    assert(Budget.Cash()==648 && Upsell.Cash()==653);
    assert(Budget.ReferralFor(0)==3 && Budget.ReferredBuyer(1,3) && !Upsell.ReferredBuyer(1,3));
    assert(Budget.PriceLimit(3)==20 && Upsell.PriceLimit(3)==15);
    assert(!Upsell.Offer(3,20,false,Upsell.Revision()));
    auto Bad=Upsell.Snapshot();
    Bad.Product.Cards[1].Buyer=3; Bad.Product.Cards[1].Bid=20;
    assert(!Upsell.Restore(Bad));

    auto Close=Budget;
    for(int I=0;I<5;++I) assert(Close.Offer(I,0,true,Close.Revision()));
    assert(Close.BuildSpec().Buyer==5 && !Close.Offer(5,0,true,Close.Revision()));
    assert(!Close.Offer(1,0,false,Close.Revision()) && !Close.Offer(6,0,false,Close.Revision()));
    Reload(Close);

    for(int Who=1;Who<6;++Who)
    {
        auto S=Budget;
        const int Bid=Who==3 ? 20 : 0;
        assert(S.Offer(Who,Bid,false,S.Revision()));
        const int Base=S.PriceFor(1);
        assert(Base==S.QuoteFor(1,Who,Bid));
        assert(std::strlen(S.BuyerName(1,Who)) && std::strlen(S.BuyerGoal(1,Who)));
        auto Missed=S;
        FGpuTuning Tune{};
        if(Who==1) {
            assert(S.SetOption(1,2,S.Revision()) && S.SetOption(2,2,S.Revision()));
            Tune.ClockOffsetSteps=4;
        }
        if(Who==2) {
            assert(S.SetCapacity(true,S.Revision()) && S.Capacity(1)==12 && S.PriceFor(1)==Base+42);
        }
        if(Who==3) {
            assert(S.SetOption(3,2,S.Revision()) && S.SetOption(5,2,S.Revision()));
            assert(S.PriceFor(1)==Base+11);
            Tune.FanCurveSteps=-2; Tune.UnderSteps=5;
        }
        if(Who==4) {
            assert(S.SetOption(0,2,S.Revision()) && S.SetOption(1,2,S.Revision()));
            assert(S.BuildSpec().Headroom()==50 && S.PriceFor(1)==Base+19);
            Tune.ClockOffsetSteps=5;
        }
        if(Who==5) {
            assert(Missed.SetOption(0,1,Missed.Revision()) && Missed.PriceFor(1)==Base-16);
        }
        Reload(S);
        Assemble(S,Tune);
        Assemble(Missed);
        assert(S.RatingFor(1)==5 && S.PriorityMet(1));
        assert(Missed.RatingFor(1)==4 && !Missed.PriorityMet(1));
        assert(std::strcmp(S.CustomerReview(1),Missed.CustomerReview(1)));
        Settle(S);
        assert(S.RepeatBuyer(2,Who) && S.ReferredBuyer(2,S.ReferralFor(1)));
        assert(S.Reputation(2)==5 && S.PriceLimit(Who)==FFoundry::Ceiling(Who,5,0)+5);
        assert(S.Offer(Who,S.PriceLimit(Who),false,S.Revision()));
        Reload(S);
    }
    std::puts("BUYER39_PASS");
}
