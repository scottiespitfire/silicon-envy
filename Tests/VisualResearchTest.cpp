#ifdef NDEBUG
#undef NDEBUG
#endif

#include "VisualResearch.h"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace Vectra;

struct FDelivery
{
    int GB;
    int ClosingCash;
    int TierAfterArrival;
};

static constexpr FDelivery GamerRoute[] = {
    // Legacy workshop owns the tools. $750 plus cumulative invoice margins
    // $84, $114, $148, $184 and $170. Cross-check with FirstWorkshopTest.
    {4, 834, 1}, {8, 948, 2}, {16, 1096, 2}, {24, 1280, 2}, {32, 1450, 3}
};
static constexpr FDelivery RetailRoute[] = {
    {16, 898, 1}, {24, 1082, 2}, {32, 1252, 3}
};

// Full fidelity can skip visual progress queries entirely. Evolution polls
// progress as the world changes. Neither presentation may affect a company.
// Compare every handoff, including the saved offer and the active pair.
static std::vector<FCompanySnapshot> Journey(bool WithGamers, bool PollWorld)
{
    FCompanySimulation Sim = WithGamers ? FCompanySimulation::NewCompany(true) : FCompanySimulation{};
    std::vector<FCompanySnapshot> Records;
    const FDelivery* Route = WithGamers ? GamerRoute : RetailRoute;
    const int Count = WithGamers ? 5 : 3;
    assert(Sim.JobCount() == Count);
    int Earned = 0;
    const auto Checkpoint = [&]()
    {
        const auto Saved = Sim.Snapshot();
        const unsigned Version = Sim.Revision();
        if (PollWorld)
        {
            assert(VisualTier(Sim) == Earned);
            assert(VisualTier(Sim) == Earned && Sim.Snapshot() == Saved && Sim.Revision() == Version);
        }
        // Market reads earned research even when the apartment is at full fidelity.
        FCompanySimulation Restored;
        assert(Restored.Restore(Saved));
        assert(Restored.Snapshot() == Saved && VisualTier(Restored) == Earned);
        assert(Restored.PairUnlocked() == (Earned == 3));
        Records.push_back(Saved);
        Sim = Restored;
    };
    const auto Locked = [&]()
    {
        const auto Before = Sim.Snapshot();
        assert(!Sim.AtDestination() && !Sim.CanBeginNextOrder() && !Sim.PairUnlocked());
        assert(!Sim.BeginNextOrder(Sim.Revision()));
        assert(!Sim.StartPair(PairJon, Sim.Revision()));
        assert(Sim.Snapshot() == Before);
        Checkpoint();
    };
    for (int Job = 0; Job < Count; ++Job)
    {
        const auto& Expected = Route[Job];
        assert(Sim.JobIndex() == Job && Sim.GetOrder().Lab.Board().MemoryGB == Expected.GB);
        assert(Sim.Starter() == (WithGamers && Job < 2));
        if (WithGamers && Job == 2) assert(Sim.Tier() == 0 && Earned == 2);
        Locked();
        for (int I = 0; I < PartCount; ++I)
            assert(Sim.ChangeCart(I, Sim.Required(I), Sim.Revision()));
        assert(Sim.Checkout(Sim.Revision()));
        Sim.Advance(FCompanySimulation::DeliverySeconds);
        assert(Sim.Kit() == EKit::Delivered);
        Locked(); // A parts delivery never earns a customer milestone.
        for (int I = 0; I < PartCount; ++I) assert(Sim.UnpackOne(Sim.Revision()));
        assert(Sim.TakeKit(Sim.Revision()) && Sim.SetDown(Sim.Revision()));
        assert(!Sim.Select(Sim.Tier() + 1, Sim.Revision()));
        for (int I = 0; I < Sim.ChipsRequired() + 3; ++I) assert(Sim.FitNext(Sim.Revision()));
        assert(Sim.StartBenchmark(Sim.Revision()));
        Sim.Advance(FCompanySimulation::BenchmarkSeconds);
        assert(Sim.MeetsSpec());
        Locked();
        assert(Sim.LiftCard(Sim.Revision()) && Sim.PackCard(Sim.Revision()));
        assert(Sim.PrintLabel(Sim.Revision()) && Sim.TakeLabel(Sim.Revision()));
        assert(Sim.ApplyLabel(Sim.Revision()) && Sim.TakeParcel(Sim.Revision()));
        assert(Sim.StageBox(Sim.Revision()) && Sim.SchedulePickup(Sim.Revision()));
        Locked();

        // A calendar skip across both timers must yield the same unlock and
        // wallet as watching a courier collect and deliver the parcel.
        auto Skip = Sim;
        Skip.Advance(FCompanySimulation::PickupSeconds + FCompanySimulation::TransitDuration + 1.f);
        assert(Skip.AtDestination() && VisualTier(Skip) == Expected.TierAfterArrival);
        assert(Skip.Cash() == Expected.ClosingCash);
        Sim.Advance(FCompanySimulation::PickupSeconds);
        assert(Sim.Dispatch() == EDispatch::Collected && Sim.Cash() == Expected.ClosingCash);
        Locked();
        Sim.Advance(FCompanySimulation::TransitDuration - .25f);
        Locked();
        auto Invalid = Sim.Snapshot();
        ++Invalid.Tier;
        assert(!Sim.Restore(Invalid));
        Locked();
        Sim.Advance(.25f);
        Earned = Expected.TierAfterArrival;
        assert(Sim.AtDestination() && Sim.Cash() == Expected.ClosingCash);
        assert(Sim.CanBeginNextOrder() == (Job + 1 < Count));
        Checkpoint();
        if (Job + 1 < Count)
        {
            assert(!Sim.StartPair(PairCedar, Sim.Revision()));
            assert(Sim.NextBoard().MemoryGB == Route[Job + 1].GB);
            const auto Prior = Sim.Revision();
            assert(Sim.BeginNextOrder(Prior) && !Sim.BeginNextOrder(Prior));
            assert(Sim.Cash() == Expected.ClosingCash);
            Checkpoint();
        }
    }
    assert(Earned == 3 && Sim.PairUnlocked() && !Sim.BeginNextOrder(Sim.Revision()));
    assert(Sim.StartPair(PairCedar, Sim.Revision()));
    assert(!Sim.StartPair(PairDrift, Sim.Revision()));
    Checkpoint();
    Sim.Advance(static_cast<float>(FPairOrders::Duration));
    assert(Sim.CollectPair(Sim.Revision()) && !Sim.CollectPair(Sim.Revision()));
    assert(Sim.Cash() == Route[Count - 1].ClosingCash + 214);
    Checkpoint();
    assert(Sim.Replay(Sim.Revision()));
    Earned = 0;
    assert(Sim.JobIndex() == 0 && Sim.JobCount() == Count && Sim.Cash() == 750);
    Locked();
    return Records;
}

int main()
{
    const auto Gamer = Journey(true, true);
    const auto Retail = Journey(false, true);
    assert(Gamer == Journey(true, false));
    assert(Retail == Journey(false, false));
    std::printf("Visual research passed: %zu gamer and %zu retail handoffs match with or without world queries.\n",
                Gamer.size(), Retail.size());
}
