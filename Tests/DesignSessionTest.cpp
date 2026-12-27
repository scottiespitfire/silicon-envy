#include "CompanySimulation.h"
#include "BenchmarkTelemetry.h"
#include <cassert>
#include <climits>
#include <cstdio>
#include <initializer_list>
#include <limits>
#include <windows.h>

using Vectra::FFirstOrder;
using Vectra::EKit;
using Vectra::EDispatch;
using Vectra::FCompanySimulation;
using Vectra::FCompanySnapshot;

static_assert(FFirstOrder::Quantity == 1);
static_assert(FFirstOrder::UnitPrice(19999) == 660);
static_assert(FFirstOrder::UnitPrice(20000) == 740);
static_assert(FFirstOrder::UnitPrice(20999) == 740);
static_assert(FFirstOrder::UnitPrice(21000) == 770);
static_assert(FFirstOrder::Profit(Vectra::Boards[0]) == 148);
static_assert(FFirstOrder::Profit(Vectra::Boards[1]) == 184);
static_assert(FFirstOrder::Profit(Vectra::Boards[2]) == 170);
static_assert(Vectra::PartCount == 5 && Vectra::PieceCount == 12);
static_assert(FCompanySimulation::KitCost == 600);
static_assert(FCompanySimulation::OpeningCash(0) == 750);
static_assert(FCompanySimulation::OpeningCash(1) == 898);
static_assert(FCompanySimulation::OpeningCash(2) == 1082);
static_assert(FCompanySimulation::OpeningCash(3) == 1252);
static_assert(FCompanySimulation::TransitDuration == 120.);
static_assert(FCompanySimulation::DeliverySeconds == 15.f);
static_assert(FCompanySimulation::BenchmarkSeconds == 12.f);
static_assert(FCompanySimulation::PickupSeconds == 10.f);
static_assert(Vectra::HouseholdDay == 4320.);
static_assert(Vectra::BenchFlightStart == 2.f / 12.f);
static_assert(Vectra::BenchPeakStart == 10.f / 12.f);

static void RoundTrip(FCompanySimulation& Sim)
{
    const auto Saved = Sim.Snapshot();
    const unsigned Before = Sim.Revision();
    assert(Sim.Restore(Saved));
    assert(Sim.Revision() == Before + 1 && Sim.Snapshot() == Saved);
}

static void CheckBenchLocked(Vectra::FCompanySimulation& Sim, EKit Expected)
{
    const unsigned Before = Sim.Revision();
    assert(Sim.Dispatch() == EDispatch::Bench && Sim.PickupSecondsLeft() == 0.);
    assert(Sim.CompanyValue() == Sim.OpeningCash(Sim.Tier()) && Sim.ValueCount() >= 1 + 3 * Sim.Tier());
    assert(Sim.Kit() == Expected);
    assert(!Sim.Select(0, Before) && !Sim.FitNext(Before) && !Sim.UndoFit(Before));
    assert(!Sim.StartBenchmark(Before) && !Sim.Mount(Before) && !Sim.LiftCard(Before));
    assert(!Sim.CanBeginNextOrder() && !Sim.BeginNextOrder(Before));
    assert(!Sim.Replay(Before) && !Sim.IsRunning() && !Sim.HasResult());
    assert(Sim.Revision() == Before && Sim.GetOrder().Lab.Selection() == Sim.Tier() && Sim.Fitted() == 0);
    assert(Sim.Cash() == (Expected == EKit::Empty ? Sim.OpeningCash(Sim.Tier()) : Sim.OpeningCash(Sim.Tier()) - Sim.PartsCost()));
}

static void SupplyBench(Vectra::FCompanySimulation& Sim)
{
    const unsigned Initial = Sim.Revision();
    Sim.Advance(10.f);
    CheckBenchLocked(Sim, EKit::Empty);
    assert(!Sim.Unpack(Initial) && !Sim.TakeKit(Initial) && !Sim.SetDown(Initial));
    assert(!Sim.BuyKit(Initial + 1) && Sim.Cash() == Sim.OpeningCash(Sim.Tier()));
    assert(Sim.BuyKit(Initial) && Sim.Revision() == Initial + 1);
    const unsigned Ordered = Sim.Revision();
    assert(!Sim.BuyKit(Initial) && !Sim.BuyKit(Ordered));
    assert(!Sim.Unpack(Ordered) && !Sim.TakeKit(Ordered) && !Sim.SetDown(Ordered));
    Sim.Advance(-1.f);
    Sim.Advance(0.f);
    Sim.Advance(14.99f);
    assert(Sim.Revision() == Ordered);
    CheckBenchLocked(Sim, EKit::Ordered);
    Sim.Advance(0.01f);
    assert(Sim.Revision() == Ordered + 1);
    const unsigned Delivered = Sim.Revision();
    Sim.Advance(10.f);
    assert(Sim.Revision() == Delivered && !Sim.BuyKit(Delivered));
    CheckBenchLocked(Sim, EKit::Delivered);
    assert(!Sim.Unpack(Ordered) && !Sim.TakeKit(Delivered) && !Sim.SetDown(Delivered));
    assert(Sim.Unpack(Delivered) && Sim.Revision() == Delivered + 1);
    const unsigned Stored = Sim.Revision();
    CheckBenchLocked(Sim, EKit::Stored);
    assert(!Sim.TakeKit(Delivered) && !Sim.Unpack(Stored) && !Sim.SetDown(Stored));
    assert(Sim.TakeKit(Stored) && Sim.Revision() == Stored + 1);
    const unsigned Carried = Sim.Revision();
    CheckBenchLocked(Sim, EKit::Carried);
    assert(!Sim.SetDown(Stored) && !Sim.TakeKit(Carried) && !Sim.Unpack(Carried));
    assert(Sim.SetDown(Carried) && Sim.Revision() == Carried + 1);
    const unsigned Ready = Sim.Revision();
    assert(Sim.Kit() == EKit::AtBench && !Sim.SetDown(Ready) && !Sim.BuyKit(Ready));
    assert(!Sim.TakeKit(Ready) && !Sim.Unpack(Ready) && !Sim.FitNext(Carried));
    assert(Sim.Cash() == Sim.OpeningCash(Sim.Tier()) - Sim.PartsCost() && Sim.Revision() == Ready);
}

static void Assemble(Vectra::FDesignSession& Lab)
{
    assert(Lab.Fitted() == 0 && Lab.ChipsFitted() == 0);
    assert(Lab.FitNext() && Lab.Fitted() == 1);
    for (int Chip = 1; Chip <= Lab.ChipsRequired(); ++Chip)
    {
        assert(Lab.FitNext() && Lab.ChipsFitted() == Chip);
        assert(Lab.Fitted() == (Chip == Lab.ChipsRequired() ? 2 : 1));
    }
    assert(Lab.FitNext() && Lab.Fitted() == 3);
    assert(Lab.FitNext() && Lab.Assembled() && !Lab.FitNext());
}

static void Assemble(Vectra::FCompanySimulation& Sim)
{
    assert(Sim.Fitted() == 0 && !Sim.UndoFit(Sim.Revision()));
    assert(Sim.ChipsFitted() == 0 && Sim.ChipsRequired() == 4 + 2 * Sim.GetOrder().Lab.Selection());
    for (int Part = 0; Part < Sim.ChipsRequired() + 3; ++Part)
    {
        const unsigned Before = Sim.Revision();
        assert(!Sim.Assembled() && !Sim.HasResult());
        assert(!Sim.StartBenchmark(Before) && !Sim.Mount(Before) && !Sim.LiftCard(Before));
        assert(Sim.FitNext(Before) && Sim.Revision() == Before + 1);
        assert(!Sim.FitNext(Before) && !Sim.UndoFit(Before));
        if (Part <= Sim.ChipsRequired())
        {
            assert(Sim.ChipsFitted() == Part);
            assert(Sim.Fitted() == (Part == Sim.ChipsRequired() ? 2 : 1));
        }
        else assert(Sim.ChipsFitted() == Sim.ChipsRequired());
    }
    assert(Sim.Fitted() == 4 && Sim.Assembled() && !Sim.FitNext(Sim.Revision()));
}

static void UnlockTier(FCompanySimulation& Sim, int Target);

static void TestShopping(int Tier)
{
    using Vectra::Parts;
    FCompanySimulation Sim;
    UnlockTier(Sim, Tier);
    const int Chips = 4 + Tier * 2;
    assert(Sim.Required(2) == Chips && Sim.PartsCost() == 512 + 44 * Tier);
    assert(!Sim.Required(-1) && !Sim.Required(INT_MAX));
    const auto Empty = Sim.Snapshot();
    const unsigned Initial = Sim.Revision();
    assert(!Sim.CartReady() && !Sim.CartTotal() && !Sim.UnpackedCount());
    assert(!Sim.Checkout(Initial) && !Sim.UnpackOne(Initial));
    for (int Item : {-1, Vectra::PartCount, INT_MAX, INT_MIN})
        assert(!Sim.CartCount(Item) && !Sim.ChangeCart(Item, 1, Initial));
    assert(!Sim.ChangeCart(2, -1, Initial) && !Sim.ChangeCart(2, 0, Initial));
    assert(!Sim.ChangeCart(2, Chips + 1, Initial) && !Sim.ChangeCart(2, 1, Initial + 1));
    assert(Sim.Snapshot() == Empty && Sim.Revision() == Initial);
    assert(Sim.ChangeCart(2, Chips, Initial) && Sim.CartTotal() == 22 * Chips);
    const unsigned FullMemory = Sim.Revision();
    assert(!Sim.ChangeCart(2, -1, Initial));
    assert(!Sim.ChangeCart(2, INT_MAX, FullMemory) && !Sim.ChangeCart(2, INT_MIN, FullMemory));
    assert(Sim.ChangeCart(2, -1, FullMemory) && Sim.CartCount(2) == Chips - 1 && Sim.CartTotal() == 22 * (Chips - 1));
    assert(!Sim.ChangeCart(2, -Chips, Sim.Revision()) && Sim.ChangeCart(2, 1 - Chips, Sim.Revision()));
    assert(Sim.Snapshot() == Empty);

    // Exercise every legal basket in this tier, including complete and one-piece-short orders.
    const int Prices[] = {92, 254, 22, 46, 32};
    for (int Mask = 0; Mask < 16; ++Mask)
    {
        for (int Memory = 0; Memory <= Chips; ++Memory)
        {
            auto Shop = Sim;
            const int Counts[] = {Mask & 1, (Mask >> 1) & 1, Memory, (Mask >> 2) & 1, (Mask >> 3) & 1};
            int Total = 0;
            for (int Item = 0; Item < Vectra::PartCount; ++Item)
            {
                assert(Parts[Item].Price == Prices[Item] && Parts[Item].Required == (Item == 2 ? 8 : 1));
                assert(Shop.Required(Item) == (Item == 2 ? Chips : 1));
                assert(Shop.ChangeCart(Item, Counts[Item], Shop.Revision()) == (Counts[Item] > 0));
                Total += Prices[Item] * Counts[Item];
                assert(Shop.CartCount(Item) == Counts[Item] && Shop.CartTotal() == Total);
                assert(Shop.Cash() == Sim.OpeningCash(Tier) && Shop.Kit() == EKit::Empty);
            }
            const auto Before = Shop.Snapshot();
            const unsigned Previous = Shop.Revision();
            RoundTrip(Shop);
            const unsigned Current = Shop.Revision();
            const bool Complete = Mask == 15 && Memory == Chips;
            assert(Shop.CartReady() == Complete && !Shop.Checkout(Previous));
            assert(Shop.Checkout(Current) == Complete);
            if (Complete)
            {
                assert(Shop.Kit() == EKit::Ordered && Shop.Cash() == Sim.Cash() - Sim.PartsCost() && !Shop.CartReady());
                assert(Shop.Revision() == Current + 1 && !Shop.Checkout(Shop.Revision()));
            }
            else assert(Shop.Revision() == Current && Shop.Snapshot() == Before);
        }
    }
}

static void TestContractRequirements()
{
    FCompanySimulation Sim;
    UnlockTier(Sim, 1);
    SupplyBench(Sim);
    assert(!Sim.Select(2, Sim.Revision()));
    assert(!Sim.ProjectedProfit(-1) && !Sim.ProjectedProfit(INT_MAX));
    assert(Sim.ProjectedProfit(0) == 104 && Sim.ProjectedProfit(1) == 184);
    assert(Sim.Select(0, Sim.Revision()));
    Assemble(Sim);
    assert(Sim.StartBenchmark(Sim.Revision()));
    Sim.Advance(12.f);
    assert(Sim.HasResult() && !Sim.MeetsSpec() && !Sim.LiftCard(Sim.Revision()));
    assert(Sim.Mount(Sim.Revision()) && Sim.CompanyValue() == 898);
    RoundTrip(Sim);
    const auto Experiment = Sim.Snapshot();
    auto Bad = Experiment;
    Bad.Stages[2] = 1;
    assert(!Sim.Restore(Bad));
    Bad = Experiment; Bad.Scores[2] = 21010;
    assert(!Sim.Restore(Bad));
    Bad = Experiment; Bad.Dispatch = EDispatch::Carrying;
    assert(!Sim.Restore(Bad) && Sim.Snapshot() == Experiment);
    assert(Sim.Select(1, Sim.Revision()) && Sim.Cash() == 342 && Sim.CartCount(2) == 6);
    Assemble(Sim);
    assert(Sim.StartBenchmark(Sim.Revision()));
    Sim.Advance(12.f);
    assert(Sim.MeetsSpec() && Sim.LiftCard(Sim.Revision()) && Sim.CompanyValue() == 990);
    RoundTrip(Sim);
}

static void TestDeliveryClock()
{
    for (int Hz : {30, 60, 90, 120, 144})
    {
        FCompanySimulation Sim;
        assert(Sim.DeliverySecondsLeft() == 0. && Sim.BuyKit(Sim.Revision()));
        Sim.Advance(std::numeric_limits<float>::quiet_NaN());
        Sim.Advance(std::numeric_limits<float>::infinity());
        assert(Sim.DeliverySecondsLeft() == 15.);
        for (int Frame = 0; Frame < 15 * Hz; ++Frame)
        {
            const double Left = Sim.DeliverySecondsLeft();
            assert(Sim.Kit() == EKit::Ordered && Sim.Cash() == 238);
            assert(std::abs(Left - (15. - double(Frame) / Hz)) < .00001);
            assert(!Sim.UnpackOne(Sim.Revision()));
            if (Frame == 8 * Hz)
            {
                RoundTrip(Sim);
                assert(Sim.DeliverySecondsLeft() == Left);
            }
            Sim.Advance(1.f / Hz);
            assert(Sim.DeliverySecondsLeft() < Left);
        }
        assert(Sim.Kit() == EKit::Delivered && Sim.DeliverySecondsLeft() == 0.);
        RoundTrip(Sim);
        assert(Sim.DeliverySecondsLeft() == 0. && Sim.Cash() == 238);
        assert(Sim.UnpackOne(Sim.Revision()) && Sim.DeliverySecondsLeft() == 0.);
    }
}

// Exercise the alternate route on a copy so the original shipment's
// benchmark, pickup time and cash assertions still cover the direct route.
static void CheckReturnToMat(FCompanySimulation Sim)
{
    assert(Sim.Dispatch() == EDispatch::Carrying);
    const unsigned InHand = Sim.Revision();
    RoundTrip(Sim);
    assert(!Sim.ReturnCard(InHand));
    auto OnMat = Sim.Snapshot();
    OnMat.Dispatch = EDispatch::Bench;
    const unsigned Loaded = Sim.Revision();
    assert(Sim.ReturnCard(Loaded) && Sim.Revision() == Loaded + 1);
    assert(!Sim.ReturnCard(Sim.Revision()) && !Sim.PackCard(Loaded));
    assert(Sim.Snapshot() == OnMat); // Includes the full log, pin, assembly, seller and wallet.
    RoundTrip(Sim);
    assert(Sim.MeetsSpec() && Sim.LiftCard(Sim.Revision()));
    assert(!Sim.PackCard(Loaded) && Sim.ReturnCard(Sim.Revision()));
    assert(Sim.StartBenchmark(Sim.Revision()) && !Sim.LiftCard(Sim.Revision()));
    Sim.Advance(Sim.BenchmarkSeconds);
    assert(Sim.MeetsSpec() && Sim.Cash() == OnMat.Cash && Sim.LiftCard(Sim.Revision()));
    assert(Sim.PackCard(Sim.Revision()) && !Sim.ReturnCard(Sim.Revision()));
}

static void TestStarterReturn()
{
    auto Sim = FCompanySimulation::NewCompany();
    for (int I = 0; I < Vectra::EquipmentCount; ++I) assert(Sim.PurchaseEquipment(I, Sim.Revision()));
    assert(Sim.BuyKit(Sim.Revision()));
    Sim.Advance(Sim.DeliverySeconds);
    assert(Sim.Unpack(Sim.Revision()) && Sim.TakeKit(Sim.Revision()));
    assert(!Sim.ReturnCard(Sim.Revision()) && Sim.SetDown(Sim.Revision()));
    for (int I = 0; I < Sim.ChipsRequired() + 3; ++I) assert(Sim.FitNext(Sim.Revision()));
    assert(Sim.StartBenchmark(Sim.Revision()));
    Sim.Advance(Sim.BenchmarkSeconds);
    assert(Sim.Mount(Sim.Revision()) && Sim.LiftCard(Sim.Revision()));
    CheckReturnToMat(Sim);
}

// R58Cooler regression: removing and refitting the cooler preserves historical
// WasTested()/ReferenceIndex, invalidates approval until a fresh benchmark,
// survives snapshot round-trips, rejects forged ResultValid flags, and keeps
// ReturnCard() approval intact across jobs 0, 1, and 2.
static void TestStaleBenchmarkApproval()
{
    for (int Tier = 0; Tier < Vectra::BoardCount; ++Tier)
    {
        FCompanySimulation Sim;
        UnlockTier(Sim, Tier);
        SupplyBench(Sim);
        Assemble(Sim);
        assert(Sim.StartBenchmark(Sim.Revision()));
        Sim.Advance(Sim.BenchmarkSeconds);
        const int Score = Sim.BoardAt(Tier).Score;
        assert(Sim.MeetsSpec() && Sim.GetOrder().Lab.LastScore() == Score && Sim.Mount(Sim.Revision()));
        const int Opening = Sim.OpeningCash(Tier);
        const int TestedValue = Sim.CompanyValue();
        assert(TestedValue > Opening);

        const unsigned BeforeUndo = Sim.Revision();
        assert(Sim.UndoFit(BeforeUndo) && Sim.Revision() == BeforeUndo + 1);
        assert(!Sim.HasResult() && !Sim.MeetsSpec() && Sim.GetOrder().Lab.LastScore() == 0);
        assert(Sim.WasTested(Tier) && Sim.GetOrder().Reference().MemoryGB == Sim.BoardAt(Tier).MemoryGB);
        assert(Sim.CompanyValue() == Opening);

        const unsigned BeforeRefit = Sim.Revision();
        assert(Sim.FitNext(BeforeRefit) && Sim.Revision() == BeforeRefit + 1);
        assert(Sim.Assembled() && !Sim.HasResult() && !Sim.MeetsSpec() && Sim.GetOrder().Lab.LastScore() == 0);
        assert(!Sim.Mount(Sim.Revision()) && !Sim.LiftCard(Sim.Revision()));
        assert(Sim.WasTested(Tier) && Sim.GetOrder().Reference().MemoryGB == Sim.BoardAt(Tier).MemoryGB);
        assert(Sim.CompanyValue() == Opening);

        // Invalidated sample survives snapshot round-trip and blocks lift after reload.
        RoundTrip(Sim);
        const auto Stale = Sim.Snapshot();
        assert(!Stale.ResultValid[Tier] && Stale.Scores[Tier] == Score);
        assert(!Sim.HasResult() && !Sim.MeetsSpec() && !Sim.LiftCard(Sim.Revision()));

        // Forged ResultValid flags must be rejected.
        auto Forged = Stale;
        Forged.Stages[Tier] = 3;
        Forged.ResultValid[Tier] = true;
        assert(!Sim.Restore(Forged) && Sim.Snapshot() == Stale);
        Forged = Stale;
        Forged.Scores[Tier] = 0;
        Forged.ResultValid[Tier] = true;
        assert(!Sim.Restore(Forged) && Sim.Snapshot() == Stale);
        if (Tier + 1 < Vectra::BoardCount)
        {
            Forged = Stale;
            Forged.ResultValid[Tier + 1] = true;
            assert(!Sim.Restore(Forged) && Sim.Snapshot() == Stale);
        }

        // Fresh re-benchmark restores approval and value, and ReturnCard preserves it.
        assert(Sim.StartBenchmark(Sim.Revision()));
        Sim.Advance(Sim.BenchmarkSeconds);
        assert(Sim.MeetsSpec() && Sim.GetOrder().Lab.LastScore() == Score && Sim.CompanyValue() == TestedValue);
        RoundTrip(Sim);
        assert(Sim.Snapshot().ResultValid[Tier] && Sim.LiftCard(Sim.Revision()));
        assert(Sim.ReturnCard(Sim.Revision()) && Sim.MeetsSpec() && Sim.WasTested(Tier));
        assert(Sim.GetOrder().Reference().MemoryGB == Sim.BoardAt(Tier).MemoryGB);
        RoundTrip(Sim);
        assert(Sim.MeetsSpec() && Sim.Snapshot().ResultValid[Tier]);
    }
}

static void ScheduleShipment(FCompanySimulation& Sim)
{
    using FAction = bool (FCompanySimulation::*)(unsigned);
    const FAction Actions[] = {
        &FCompanySimulation::LiftCard, &FCompanySimulation::PackCard, &FCompanySimulation::PrintLabel,
        &FCompanySimulation::TakeLabel, &FCompanySimulation::ApplyLabel, &FCompanySimulation::TakeParcel,
        &FCompanySimulation::StageBox, &FCompanySimulation::SchedulePickup
    };
    const EDispatch States[] = {
        EDispatch::Bench, EDispatch::Carrying, EDispatch::Packed, EDispatch::Printed,
        EDispatch::LabelInHand, EDispatch::Sealed, EDispatch::Labelled, EDispatch::Staged, EDispatch::Scheduled
    };
    const int Selection = Sim.GetOrder().Lab.Selection();
    const int Opening = Sim.OpeningCash(Sim.Tier()) - Sim.HouseholdSpentAt(Sim.ValueCount() - 1);
    assert(Sim.MeetsSpec() && Selection == Sim.Tier());
    const int Net = FFirstOrder::Profit(Vectra::Boards[Selection]);
    const auto Reference = Sim.GetOrder().Reference().MemoryGB;
    for (int Step = 0; Step <= 8; ++Step)
    {
        const unsigned Stale = Sim.Revision();
        RoundTrip(Sim);
        const unsigned Current = Sim.Revision();
        const auto Before = Sim.Snapshot();
        assert(Sim.Dispatch() == States[Step] && Sim.HasResult() && !Sim.GetOrder().IsShipped());
        assert(Sim.GetOrder().Reference().MemoryGB == Reference && Sim.GetOrder().Lab.Selection() == Selection);
        assert(Sim.PickupSecondsLeft() == (Step == 8 ? 10. : 0.));
        assert(Sim.EffectivePickupSeconds() == 10. && Sim.EffectiveTransitDuration() == 120.);
        assert(Sim.Cash() == Opening - Sim.PartsCost() && Sim.CompanyValue() == Opening + Net * (Step == 8 ? 3 : 2) / 4);
        assert(!Sim.Replay(Current) && !Sim.BeginNextOrder(Current));
        if (States[Step] == EDispatch::Carrying) CheckReturnToMat(Sim);
        else assert(!Sim.ReturnCard(Current));
        for (int I = 0; I < 8; ++I)
        {
            assert(!(Sim.*Actions[I])(Stale));
            if (I != Step) assert(!(Sim.*Actions[I])(Current));
        }
        if (Step > 0)
        {
            assert(!Sim.Select((Selection+1)%3, Current) && !Sim.UndoFit(Current) && !Sim.FitNext(Current));
            assert(!Sim.StartBenchmark(Current) && !Sim.Mount(Current));
        }
        assert(Sim.Revision() == Current && Sim.Snapshot() == Before);
        if (Step == 8) break;
        Sim.Advance(7.f); // Time alone cannot move a sample or book its collection.
        assert((Sim.*Actions[Step])(Current) && Sim.Revision() == Current + 1);
        assert(!(Sim.*Actions[Step])(Current));
    }
}

// Reach later tiers through the same payments and buyer waits as a new company.
static void UnlockTier(FCompanySimulation& Sim, int Target)
{
    while (Sim.Tier() < Target)
    {
        SupplyBench(Sim);
        Assemble(Sim);
        assert(Sim.StartBenchmark(Sim.Revision()));
        Sim.Advance(Sim.BenchmarkSeconds);
        ScheduleShipment(Sim);
        const double Booking = Sim.ElapsedSeconds();
        Sim.Advance(139.f);
        assert(Sim.ValueTimeAt(Sim.ValueCount() - 1) == Booking + 10.);
        assert(Sim.TransitSeconds() == 129. && Sim.CanBeginNextOrder());
        RoundTrip(Sim);
        assert(Sim.BeginNextOrder(Sim.Revision()));
        RoundTrip(Sim);
    }
    assert(Sim.Tier() == Target && Sim.GetOrder().Lab.Selection() == Target);
}

static void TestHousehold()
{
    using namespace Vectra;
    FCompanySimulation Sim;
    const int Starter[] = {3, 2, 1, 2, 2};
    const int Portions[] = {4, 1, 1, 2, 10};
    assert(!Sim.GroceriesOrdered() && !Sim.GroceriesAtDoor() && Sim.GrocerySecondsLeft() == 0.);
    assert(!Sim.GroceryReady() && !Sim.BuyGroceries(Sim.Revision()) && !Sim.CollectGroceries(Sim.Revision()));
    for (int I : {-1, int(GoodCount), INT_MIN, INT_MAX})
    {
        assert(!Sim.Stock(I) && !Sim.GroceryCount(I) && !Sim.GroceryPending(I));
        assert(!Sim.ChangeGrocery(I, 1, Sim.Revision()) && !Sim.Consume(I, Sim.Revision()));
    }
    assert(!Sim.ChangeGrocery(GoodRamen, 0, Sim.Revision()));
    assert(!Sim.ChangeGrocery(GoodRamen, 1, Sim.Revision() + 1));
    assert(Sim.ChangeCart(MemoryItem, 4, Sim.Revision()));
    for (int I = 0; I < GoodCount; ++I)
    {
        assert(Sim.Stock(I) == Starter[I]);
        if (I != GoodHouseplant)
        {
            for (int J = 0; J < Starter[I]; ++J)
            {
                const unsigned Before = Sim.Revision();
                assert(Sim.Consume(I, Before) && !Sim.Consume(I, Before));
            }
        }
        assert(!Sim.Consume(I, Sim.Revision()));
        assert(Sim.ChangeGrocery(I, 9, Sim.Revision()));
        assert(!Sim.ChangeGrocery(I, 1, Sim.Revision()));
        assert(!Sim.ChangeGrocery(I, INT_MAX, Sim.Revision()) && !Sim.ChangeGrocery(I, INT_MIN, Sim.Revision()));
        assert(Sim.ChangeGrocery(I, -8, Sim.Revision()) && Sim.GroceryCount(I) == 1);
    }
    assert(Sim.GroceryTotal() == 43 && Sim.GroceryReady() && Sim.CartTotal() == 88 && Sim.Cash() == 750);
    const unsigned Stale = Sim.Revision();
    RoundTrip(Sim);
    assert(!Sim.BuyGroceries(Stale) && Sim.BuyGroceries(Sim.Revision()));
    assert(Sim.Cash() == 707 && Sim.CompanyValue() == 707 && Sim.GroceryBudget() == 195);
    assert(Sim.ValueCount() == 2 && Sim.HouseholdSpentAt(0) == 0 && Sim.HouseholdSpentAt(1) == 43);
    assert(Sim.GrocerySecondsLeft() == 15. && Sim.GroceriesOrdered() && !Sim.GroceriesAtDoor());
    assert(!Sim.GroceryTotal() && !Sim.BuyGroceries(Sim.Revision()) && !Sim.CollectGroceries(Sim.Revision()));
    assert(!Sim.ChangeGrocery(GoodCoffee, 1, Sim.Revision()) && Sim.CartTotal() == 88);
    assert(Sim.BuyKit(Sim.Revision()) && Sim.Cash() == 195 && Sim.CompanyValue() == 707);
    for (int Hz : {30, 60, 90, 120, 144})
    {
        auto Delivery = Sim;
        for (int Frame = 0; Frame < 15 * Hz; ++Frame)
        {
            assert(Delivery.GrocerySecondsLeft() > 0. && !Delivery.GroceriesAtDoor());
            assert(!Delivery.CollectGroceries(Delivery.Revision()));
            if (Frame == 5 * Hz) RoundTrip(Delivery);
            Delivery.Advance(1.f / Hz);
        }
        assert(Delivery.Kit() == EKit::Delivered && Delivery.GroceriesAtDoor());
        assert(Delivery.GrocerySecondsLeft() == 0. && Delivery.GroceriesOrdered());
        assert(!Delivery.BuyGroceries(Delivery.Revision()) && Delivery.Stock(GoodCoffee) == 0);
        const unsigned Waiting = Delivery.Revision();
        RoundTrip(Delivery);
        assert(!Delivery.CollectGroceries(Waiting) && Delivery.CollectGroceries(Delivery.Revision()));
        assert(!Delivery.GroceriesOrdered() && !Delivery.CollectGroceries(Delivery.Revision()));
        assert(Delivery.ValueCount() == 2 && Delivery.Cash() == 195);
        for (int I = 0; I < GoodCount; ++I)
        {
            assert(Sim.GroceryPending(I) == 1 && !Delivery.GroceryPending(I));
            assert(Delivery.Stock(I) == Portions[I] + (I == GoodHouseplant ? 1 : 0));
        }
        RoundTrip(Delivery);
    }

    Sim.Advance(14.75f);
    const auto Pending = Sim.Snapshot();
    const unsigned Waiting = Sim.Revision();
    const auto Reject = [&](const FCompanySnapshot& Bad)
    {
        assert(!Sim.Restore(Bad) && Sim.Revision() == Waiting && Sim.Snapshot() == Pending);
    };
    auto Bad = Pending;
    ++Bad.Cash; Reject(Bad);
    Bad = Pending; Bad.Household.Stock[GoodCoffee] = 4; Reject(Bad);
    Bad = Pending; Bad.Household.Stock[GoodCoffee] = -1; Reject(Bad);
    Bad = Pending; Bad.Household.Stock[GoodHouseplant] = 0; Reject(Bad);
    Bad = Pending; Bad.Household.Pending[GoodRamen] = 2; Reject(Bad);
    Bad = Pending; Bad.Household.Pending[GoodRamen] = 0; Reject(Bad);
    Bad = Pending; Bad.Household.Purchased[GoodCigarettes] = INT_MAX; Reject(Bad);
    Bad = Pending; Bad.Household.Cart[GoodCoffee] = 1; Reject(Bad);
    Bad = Pending; Bad.Household.OrderedAt = .5; Reject(Bad);
    Bad = Pending; Bad.Household.OrderedAt = std::numeric_limits<double>::infinity(); Reject(Bad);
    Bad = Pending; Bad.Household.LastWatered = std::numeric_limits<double>::quiet_NaN(); Reject(Bad);
    Bad = Pending; Bad.Household.LastWatered = 15.; Reject(Bad);
    Bad = Pending; Bad.History.Spent[0] = 1; Reject(Bad);
    Bad = Pending; Bad.History.Spent[1] = INT_MIN; Reject(Bad);
    Bad = Pending; Bad.History.Value[1] = 750; Reject(Bad);
    Bad = Pending; Bad.Household.OrderedAt = -1.;
    for (int& N : Bad.Household.Pending) N = 0;
    Reject(Bad); // No collection before the 15-second doorstep deadline.
}

static void TestPlantCare()
{
    using namespace Vectra;
    FCompanySimulation Sim;
    assert(Sim.PlantState() == EPlant::Healthy && !Sim.ReplacePlant(Sim.Revision()));
    Sim.Advance(12959.75f);
    assert(Sim.PlantState() == EPlant::Healthy);
    const unsigned Before = Sim.Revision();
    Sim.Advance(.25f);
    assert(Sim.PlantState() == EPlant::Wilting && Sim.PlantAgeDays() == 3.);
    assert(!Sim.WaterPlant(Before) && !Sim.ReplacePlant(Sim.Revision()));
    RoundTrip(Sim);
    assert(Sim.WaterPlant(Sim.Revision()) && Sim.PlantAgeDays() == 0. && Sim.Stock(GoodHouseplant) == 1);
    Sim.Advance(25919.75f);
    assert(Sim.PlantState() == EPlant::Wilting);
    Sim.Advance(.25f);
    assert(Sim.PlantState() == EPlant::Dead && !Sim.WaterPlant(Sim.Revision()));
    RoundTrip(Sim);
    assert(Sim.ReplacePlant(Sim.Revision()) && !Sim.ReplacePlant(Sim.Revision()) && !Sim.Stock(GoodHouseplant));
    assert(Sim.PlantState() == EPlant::Healthy && Sim.PlantAgeDays() == 0.);
    Sim.Advance(25920.f);
    assert(!Sim.ReplacePlant(Sim.Revision()) && !Sim.WaterPlant(Sim.Revision()));
    assert(Sim.ChangeGrocery(GoodHouseplant, 1, Sim.Revision()) && Sim.BuyGroceries(Sim.Revision()));
    Sim.Advance(4320.f);
    assert(Sim.GroceriesAtDoor() && !Sim.ReplacePlant(Sim.Revision()));
    assert(Sim.CollectGroceries(Sim.Revision()) && Sim.ReplacePlant(Sim.Revision()));
    assert(Sim.Cash() == 732 && !Sim.Stock(GoodHouseplant) && Sim.PlantState() == EPlant::Healthy);
    RoundTrip(Sim);
}

static void TestHouseholdBudget()
{
    using namespace Vectra;
    FCompanySimulation Sim;
    // Spend every unreserved dollar. Each next basket is bought during
    // customer transit and arrives after accepting the following job.
    const int Packs[][GoodCount] = {{0,0,9,1,6}, {1,0,5,2,0}, {1,0,7,2,0}};
    const int Budget[] = {238, 104, 140};
    const int Kits[] = {512, 556, 600};
    const int Revenue[] = {660, 740, 770};
    for (int Job = 0; Job < BoardCount; ++Job)
    {
        assert(Sim.PartsReserve() == Kits[Job] && Sim.GroceryBudget() == Budget[Job]);
        for (int I = 0; I < GoodCount; ++I)
            if (Packs[Job][I]) assert(Sim.ChangeGrocery(I, Packs[Job][I], Sim.Revision()));
        assert(Sim.GroceryTotal() == Budget[Job]);
        assert(Sim.ChangeGrocery(GoodRamen, 1, Sim.Revision()));
        const auto OverBudget = Sim.Snapshot();
        assert(!Sim.GroceryReady() && !Sim.BuyGroceries(Sim.Revision()) && Sim.Snapshot() == OverBudget);
        assert(Sim.ChangeGrocery(GoodRamen, -1, Sim.Revision()) && Sim.BuyGroceries(Sim.Revision()));
        assert(Sim.Cash() == Kits[Job] && Sim.GroceryBudget() == 0);
        RoundTrip(Sim);
        if (Job)
        {
            assert(Sim.TransitSeconds() == 119. && !Sim.CanBeginNextOrder());
            Sim.Advance(1.f);
            assert(Sim.BeginNextOrder(Sim.Revision()) && Sim.GrocerySecondsLeft() == 14.);
            RoundTrip(Sim);
        }
        assert(Sim.BuyKit(Sim.Revision()) && Sim.Cash() == 0 && Sim.PartsReserve() == 0);
        Sim.Advance(15.f);
        assert(Sim.GroceriesAtDoor() && Sim.CollectGroceries(Sim.Revision()));
        assert(Sim.Unpack(Sim.Revision()) && Sim.TakeKit(Sim.Revision()) && Sim.SetDown(Sim.Revision()));
        Assemble(Sim);
        assert(Sim.StartBenchmark(Sim.Revision()));
        Sim.Advance(12.f);
        ScheduleShipment(Sim);
        Sim.Advance(129.f);
        assert(Sim.Cash() == Revenue[Job] && Sim.TransitSeconds() == 119.);
        RoundTrip(Sim);
    }
    assert(Sim.PartsReserve() == 0 && Sim.GroceryBudget() == 770);
    assert(Sim.HouseholdSpentAt(Sim.ValueCount() - 1) == 482);
    // A forged historic spend that left too little for the first kit cannot
    // be made valid by a later payment, even if all gross values still match.
    auto Bad = Sim.Snapshot();
    for (int I = 1; I < 5; ++I)
    {
        ++Bad.History.Spent[I];
        --Bad.History.Value[I];
    }
    assert(!Sim.Restore(Bad));
    const auto NewGame = FCompanySimulation{}.Snapshot();
    assert(Sim.Replay(Sim.Revision()) && Sim.Snapshot() == NewGame);
}

static void TestHouseholdHistory()
{
    using namespace Vectra;
    FCompanySimulation Sim;
    SupplyBench(Sim);
    Assemble(Sim);
    assert(Sim.StartBenchmark(Sim.Revision()));
    assert(Sim.ChangeGrocery(GoodCoffee, 1, Sim.Revision()) && Sim.BuyGroceries(Sim.Revision()));
    Sim.Advance(12.f);
    assert(Sim.MeetsSpec() && Sim.CompanyValue() == 818 && Sim.GrocerySecondsLeft() == 3.);
    RoundTrip(Sim);
    Sim.Advance(3.f);
    assert(Sim.CollectGroceries(Sim.Revision()));
    // Exercise both history compaction paths. A purchase can interrupt a
    // rework cycle and many small purchases can outnumber the saved samples.
    for (int I = 0; I < 55; ++I)
    {
        if (I < 20) assert(Sim.UndoFit(Sim.Revision()));
        assert(Sim.ChangeGrocery(GoodRamen, 1, Sim.Revision()) && Sim.BuyGroceries(Sim.Revision()));
        RoundTrip(Sim);
        if (I < 20)
        {
            assert(Sim.FitNext(Sim.Revision()) && !Sim.HasResult() && !Sim.MeetsSpec());
            assert(Sim.StartBenchmark(Sim.Revision()));
            Sim.Advance(Sim.BenchmarkSeconds);
            assert(Sim.MeetsSpec());
            Sim.Advance(3.f);
        }
        else Sim.Advance(15.f);
        assert(Sim.CollectGroceries(Sim.Revision()));
        RoundTrip(Sim);
    }
    assert(Sim.ValueCount() == FCompanyHistory::Capacity && Sim.Stock(GoodRamen) == 57);
    assert(Sim.Cash() == 67 && Sim.CompanyValue() == 653 && Sim.HouseholdSpentAt(Sim.ValueCount() - 1) == 171);
    ScheduleShipment(Sim);
    Sim.Advance(5.f);
    assert(Sim.ChangeGrocery(GoodCatFood, 1, Sim.Revision()) && Sim.BuyGroceries(Sim.Revision()));
    assert(Sim.CompanyValue() == 686 && Sim.Cash() == 63 && Sim.PickupSecondsLeft() == 5.);
    RoundTrip(Sim);
    Sim.Advance(15.f);
    assert(Sim.Cash() == 723 && Sim.TransitSeconds() == 10. && Sim.CollectGroceries(Sim.Revision()));
    assert(Sim.ChangeGrocery(GoodCoffee, 1, Sim.Revision()) && Sim.BuyGroceries(Sim.Revision()));
    assert(Sim.TransitSeconds() == 10. && Sim.Cash() == 717);
    Sim.Advance(110.f);
    RoundTrip(Sim);
    assert(Sim.CanBeginNextOrder() && Sim.BeginNextOrder(Sim.Revision()));
    assert(Sim.CollectGroceries(Sim.Revision()) && Sim.Stock(GoodCoffee) == 11);
    assert(Sim.GroceryBudget() == 161 && Sim.Cash() == 717 && Sim.CompanyValue() == 717);
    RoundTrip(Sim);
}

static void TestUnpacking(int Tier)
{
    using Vectra::PieceType;
    FCompanySimulation Sim;
    const auto Empty = Sim.Snapshot();
    UnlockTier(Sim, Tier);
    const int Pieces = 8 + 2 * Tier;
    assert(Sim.Pieces() == Pieces && Sim.PieceAt(-1) == -1 && Sim.PieceAt(Pieces) == -1);
    const int Manifest[] = {0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 3, 4};
    assert(PieceType(-1) == -1 && PieceType(12) == -1 && PieceType(INT_MAX) == -1);
    for (int I = 0; I < Vectra::PieceCount; ++I) assert(PieceType(I) == Manifest[I]);
    for (int I = 0; I < Pieces; ++I)
    {
        const int Item = Sim.PieceAt(I);
        const unsigned Version = Sim.Revision();
        assert(Sim.ChangeCart(Item, 1, Version) && Sim.Revision() == Version + 1);
        assert(!Sim.ChangeCart(Item, 1, Version));
    }
    assert(Sim.CartReady() && Sim.CartTotal() == Sim.PartsCost() && Sim.Checkout(Sim.Revision()));
    assert(!Sim.UnpackOne(Sim.Revision()) && !Sim.ChangeCart(2, -1, Sim.Revision()));
    Sim.Advance(Sim.DeliverySeconds);
    const int Count[] = {0, 1, 2, Pieces - 2, Pieces - 1, Pieces};
    for (int Package = 0; Package < Vectra::PartCount; ++Package)
    {
        RoundTrip(Sim);
        CheckBenchLocked(Sim, EKit::Delivered);
        const unsigned Version = Sim.Revision();
        assert(Sim.UnpackedCount() == Count[Package]);
        for (int Piece = Count[Package]; Piece < Count[Package + 1]; ++Piece)
            assert(Sim.PieceAt(Piece) == Package);
        assert(!Sim.Checkout(Version) && !Sim.TakeKit(Version) && !Sim.SetDown(Version));
        assert(!Sim.ChangeCart(2, -1, Version) && Sim.CartCount(2) == 4 + 2 * Tier);
        assert(Sim.UnpackOne(Version) && Sim.Revision() == Version + 1 && !Sim.UnpackOne(Version));
        assert(Sim.UnpackedCount() == Count[Package + 1] && Sim.CartTotal() == Sim.PartsCost());
    }
    assert(Sim.Kit() == EKit::Stored && !Sim.UnpackOne(Sim.Revision()));
    assert(Sim.TakeKit(Sim.Revision()) && Sim.UnpackedCount() == Pieces);
    assert(Sim.SetDown(Sim.Revision()) && Sim.UnpackedCount() == Pieces);
    FCompanySimulation Fixture;
    UnlockTier(Fixture, Tier);
    SupplyBench(Fixture);
    auto Prepared = Fixture.Snapshot();
    Prepared.History.Elapsed = Sim.ElapsedSeconds(); // The fixture used longer delivery ticks.
    assert(Prepared == Sim.Snapshot());
    Assemble(Sim);
    assert(Sim.StartBenchmark(Sim.Revision()));
    Sim.Advance(Sim.BenchmarkSeconds);
    ScheduleShipment(Sim);
    Sim.Advance(11.f);
    assert(Sim.Cash() == Sim.OpeningCash(Tier + 1) && Sim.Dispatch() == EDispatch::Collected);
    assert(Sim.CartTotal() == Sim.PartsCost() && !Sim.CartReady() && !Sim.UnpackOne(Sim.Revision()));
    assert(Sim.TransitSeconds() == 1. && !Sim.CanBeginNextOrder());
    assert(Sim.Replay(Sim.Revision()) && Sim.Snapshot() == Empty);
}

static void TestFirstOrder()
{
    FFirstOrder Order;
    assert(!Order.Mount());
    assert(!Order.HasReference() && !Order.IsShipped());

    assert(Order.Lab.Selection() == 0 && Order.Lab.Select(1));
    Order.Lab.Benchmark();
    assert(!Order.Lab.LastScore() && !Order.Mount());
    Assemble(Order.Lab);
    Order.Lab.Benchmark();
    assert(Order.Lab.UndoFit() && !Order.Mount());
    assert(Order.Lab.FitNext() && !Order.Lab.LastScore() && !Order.Mount() && Order.Lab.WasTested(1));
    Order.Lab.Benchmark();
    assert(Order.Lab.LastScore() == 20160);
    assert(!Order.Lab.Select(-1) && !Order.Lab.Select(3));
    assert(Order.Mount());
    assert(Order.HasReference() && Order.Reference().MemoryGB == 24);
    assert(&Order.Reference() != &Order.Lab.Board());

    assert(Order.Lab.Select(0));
    assert(!Order.Mount());
    assert(Order.Reference().MemoryGB == 24 && !Order.IsShipped());
    Assemble(Order.Lab);
    Order.Lab.Benchmark();
    assert(Order.Reference().MemoryGB == 24);
    assert(Order.Mount() && Order.Reference().MemoryGB == 16);

    assert(Order.Lab.Select(2));
    Assemble(Order.Lab);
    Order.Lab.Benchmark();
    assert(Order.Mount() && Order.Reference().MemoryGB == 32);
    assert(!Order.IsShipped() && Order.ShippedBoard().Score == 0);

    Order = FFirstOrder{};
    assert(!Order.HasReference() && !Order.IsShipped());
    assert(Order.Lab.Selection() == 0);
    Assemble(Order.Lab);
    Order.Lab.Benchmark();
    assert(Order.Mount() && Order.HasReference());
    assert(Order.Reference().MemoryGB == 16 && !Order.IsShipped());
}

static void TestCashFlow()
{
    Vectra::FCompanySimulation Sim;
    const int FinalCash[] = {898, 1082, 1252};
    const int AfterCheckout[] = {238, 342, 482};
    const int Tested[] = {824, 990, 1167};
    const int Booked[] = {861, 1036, 1209};
    const int TargetScore[] = {18000, 20000, 21000};
    for (int Index = 0; Index < 3; ++Index)
    {
        assert(Sim.Tier() == Index && Sim.GetOrder().Lab.Selection() == Index);
        assert(Sim.RequiredScore() == TargetScore[Index] && Sim.Cash() == Sim.OpeningCash(Index));
        assert(!Sim.MeetsSpec() && !Sim.BeginNextOrder(Sim.Revision()));
        assert(Sim.PartsCost() == Vectra::Boards[Index].CostUSD && Sim.CartTotal() == 0);
        const unsigned Initial = Sim.Revision();
        assert(Sim.BuyKit(Initial) && Sim.Cash() == AfterCheckout[Index]);
        if (Index == 0) Sim.Advance(15.f);
        else if (Index == 1) Sim.Advance(20.f);
        else
        {
            Sim.Advance(14.9f);
            assert(Sim.Kit() == EKit::Ordered);
            Sim.Advance(0.1f);
        }
        assert(Sim.Kit() == EKit::Delivered && Sim.Revision() == Initial + 2);
        assert(Sim.Unpack(Sim.Revision()) && Sim.TakeKit(Sim.Revision()) && Sim.SetDown(Sim.Revision()));
        assert(!Sim.Select(Index, Sim.Revision()) && !Sim.Select(-1, Sim.Revision()));
        for (int Locked = Index + 1; Locked <= Vectra::BoardCount; ++Locked)
            assert(!Sim.Select(Locked, Sim.Revision()));
        Assemble(Sim);
        assert(Sim.StartBenchmark(Sim.Revision()));
        const unsigned Running = Sim.Revision();
        Sim.Advance(Sim.BenchmarkSeconds);
        assert(!Sim.LiftCard(Running) && Sim.Cash() == AfterCheckout[Index]);
        assert(Sim.MeetsSpec() && Sim.CompanyValue() == Tested[Index]);
        const unsigned Reviewed = Sim.Revision();
        ScheduleShipment(Sim);
        const unsigned Scheduled = Sim.Revision();
        Sim.Advance(0.f);
        Sim.Advance(-1.f);
        Sim.Advance(std::numeric_limits<float>::quiet_NaN());
        Sim.Advance(std::numeric_limits<float>::infinity());
        assert(Sim.PickupSecondsLeft() == 10.);
        Sim.Advance(9.75f);
        assert(Sim.PickupSecondsLeft() == .25 && Sim.Revision() == Scheduled && Sim.Cash() == AfterCheckout[Index]);
        RoundTrip(Sim);
        const int BeforeCollection = Sim.Cash();
        Sim.Advance(.25f);
        const unsigned Paid = Sim.Revision();
        assert(Paid == Scheduled + 2 && Sim.Dispatch() == EDispatch::Collected);
        assert(Sim.GetOrder().IsShipped() && !Sim.GetOrder().HasReference());
        assert(Sim.PickupSecondsLeft() == 0. && !Sim.SchedulePickup(Paid));
        assert(Sim.Cash() == FinalCash[Index] && Sim.Kit() == EKit::AtBench);
        const auto& Sold = Sim.GetOrder().ShippedBoard();
        assert(Sim.Cash() - BeforeCollection == FFirstOrder::UnitPrice(Sold.Score));
        assert(Sim.Cash() - Sim.OpeningCash(Index) == FFirstOrder::Profit(Sold));
        assert(Sim.CartCount(2) == Sim.ChipsFitted() && Sim.ProjectedProfit(Index) == FFirstOrder::Profit(Sold));
        const int Base = Index * 3;
        assert(Sim.CompanyValue() == Sim.Cash() && Sim.ValueCount() == Base + 4);
        assert(Sim.CompanyValueAt(0) == 750 && Sim.ValueTimeAt(0) == 0.);
        assert(Sim.CompanyValueAt(Base + 1) == Tested[Index]);
        assert(Sim.CompanyValueAt(Base + 2) == Booked[Index]);
        assert(Sim.CompanyValueAt(Base + 3) == Sim.Cash() && Sim.ValueTimeAt(Base + 3) == Sim.ElapsedSeconds());
        assert(Sim.ValueTimeAt(Base + 3) - Sim.ValueTimeAt(Base + 2) == 10.);
        assert(!Sim.LiftCard(Reviewed) && !Sim.LiftCard(Paid) && !Sim.BuyKit(Paid));
        Sim.Advance(10.f);
        assert(Sim.Cash() == FinalCash[Index] && Sim.Revision() == Paid);
        RoundTrip(Sim);
        assert(!Sim.LiftCard(Sim.Revision()) && !Sim.Replay(Paid) && Sim.Cash() == FinalCash[Index]);
        assert(Sim.GetOrder().ShippedBoard().MemoryGB == Vectra::Boards[Index].MemoryGB);
        Sim.Advance(109.75f);
        assert(!Sim.AtDestination() && !Sim.CanBeginNextOrder() && !Sim.BeginNextOrder(Sim.Revision()));
        Sim.Advance(.25f);
        assert(Sim.AtDestination() && Sim.CanBeginNextOrder() == (Index < 2));
        RoundTrip(Sim);
        const auto Arrival = Sim.Snapshot();
        const unsigned Accepted = Sim.Revision();
        assert(!Sim.BeginNextOrder(Paid));
        if (Index == 2)
        {
            assert(!Sim.BeginNextOrder(Accepted) && Sim.Snapshot() == Arrival);
            assert(Sim.Replay(Accepted) && Sim.Tier() == 0 && Sim.Cash() == 750);
        }
        else
        {
            assert(Sim.BeginNextOrder(Accepted) && Sim.Tier() == Index + 1);
            assert(Sim.Revision() == Accepted + 1 && !Sim.BeginNextOrder(Accepted));
            assert(Sim.Cash() == FinalCash[Index] && Sim.Snapshot().History == Arrival.History);
            assert(!Sim.AtDestination() && !Sim.CanBeginNextOrder());
            RoundTrip(Sim);
        }
        assert(!Sim.BuyKit(Initial) && !Sim.LiftCard(Reviewed) && !Sim.Replay(Paid));
        CheckBenchLocked(Sim, EKit::Empty);
        assert(!Sim.GetOrder().IsShipped() && !Sim.GetOrder().HasReference() && !Sim.WasTested(Index));
    }
}

static void TestPickupClock()
{
    FCompanySimulation Sim;
    SupplyBench(Sim);
    Assemble(Sim);
    assert(Sim.StartBenchmark(Sim.Revision()));
    Sim.Advance(Sim.BenchmarkSeconds);
    ScheduleShipment(Sim);
    const auto Scheduled = Sim.Snapshot();
    Sim.Advance(9.5f);
    Sim.Advance(120.25f);
    assert(Sim.TransitSeconds() == 119.75 && Sim.Cash() == 898 && !Sim.CanBeginNextOrder());
    RoundTrip(Sim);
    Sim.Advance(.25f);
    assert(Sim.TransitSeconds() == 120. && Sim.CanBeginNextOrder());
    Sim.Advance(3600.f);
    assert(Sim.Cash() == 898 && Sim.CompanyValue() == 898 && Sim.ValueCount() == 4);
    RoundTrip(Sim);
    for (int Hz : {30, 60, 90, 120, 144})
    {
        FCompanySimulation Courier;
        assert(Courier.Restore(Scheduled));
        const unsigned Waiting = Courier.Revision();
        for (int Frame = 0; Frame < 10 * Hz; ++Frame)
        {
            assert(Courier.Revision() == Waiting && Courier.Dispatch() == EDispatch::Scheduled);
            assert(Courier.PickupSecondsLeft() > 0. && Courier.Cash() == 238);
            Courier.Advance(1.f / Hz);
        }
        assert(Courier.Dispatch() == EDispatch::Collected && Courier.Revision() == Waiting + 1);
        auto Route = Courier;
        Route.Advance(119.75f);
        assert(!Route.AtDestination());
        RoundTrip(Route);
        Route.Advance(.25f);
        assert(Route.AtDestination() && Route.Cash() == Courier.Cash());
        RoundTrip(Route);
        assert(Route.AtDestination() && Route.ValueCount() == Courier.ValueCount());
        assert(Courier.PickupSecondsLeft() == 0. && Courier.Cash() == 898);
        RoundTrip(Courier);
    }
}

static void TestLegacyShipment()
{
    FCompanySimulation Current;
    SupplyBench(Current);
    Assemble(Current);
    assert(Current.StartBenchmark(Current.Revision()));
    Current.Advance(Current.BenchmarkSeconds);
    ScheduleShipment(Current);
    const double Booking = Current.ElapsedSeconds();

    // A format-6 booking from 0.12.2 and a new booking four seconds later
    // can both show six seconds remaining. Only one has a one-minute trip.
    auto OldBooking = Current.Snapshot();
    OldBooking.PickupRemaining = 6.;
    FCompanySimulation Legacy;
    assert(Legacy.Restore(OldBooking) && Legacy.Snapshot() == OldBooking);
    Current.Advance(4.f);
    RoundTrip(Current);
    assert(Current.PickupSecondsLeft() == Legacy.PickupSecondsLeft());
    assert(Current.EffectivePickupSeconds() == 10. && Current.EffectiveTransitDuration() == 120.);
    assert(Legacy.EffectivePickupSeconds() == 6. && Legacy.EffectiveTransitDuration() == 60.);
    for (auto* Shipment : {&Legacy, &Current})
    {
        Shipment->Advance(5.75f);
        RoundTrip(*Shipment);
        assert(Shipment->Cash() == 238 && Shipment->PickupSecondsLeft() == .25);
        assert(!Shipment->SchedulePickup(Shipment->Revision()));
        Shipment->Advance(.75f); // Credit once and carry the half-second over.
        assert(Shipment->Cash() == 898 && Shipment->TransitSeconds() == .5);
        assert(Shipment->Dispatch() == EDispatch::Collected && Shipment->ValueCount() == 4);
        RoundTrip(*Shipment);
        Shipment->Advance(59.25f);
        assert(!Shipment->AtDestination() && !Shipment->BeginNextOrder(Shipment->Revision()));
        Shipment->Advance(.25f);
        RoundTrip(*Shipment);
        assert(Shipment->Cash() == 898 && !Shipment->SchedulePickup(Shipment->Revision()));
    }
    assert(Current.ValueTimeAt(3) == Booking + 10. && !Current.CanBeginNextOrder());
    assert(Legacy.ValueTimeAt(3) == Booking + 6. && Legacy.CanBeginNextOrder());
    assert(Legacy.EffectiveTransitDuration() == 60. && Current.EffectiveTransitDuration() == 120.);

    // A new contract following an old receipt uses the new schedule. Its
    // earliest valid start still depends on that particular older receipt.
    assert(Legacy.BeginNextOrder(Legacy.Revision()));
    RoundTrip(Legacy);
    assert(Legacy.EffectivePickupSeconds() == 10. && Legacy.EffectiveTransitDuration() == 120.);
    auto TooEarly = Legacy.Snapshot();
    TooEarly.History.Elapsed -= .01;
    assert(!Legacy.Restore(TooEarly));
    UnlockTier(Legacy, 2);
    assert(Legacy.ValueTimeAt(6) - Legacy.ValueTimeAt(5) == 10. && Legacy.Cash() == 1082);
    RoundTrip(Legacy);
}

static void TestPrivateMarket()
{
    FCompanySimulation Sim;
    SupplyBench(Sim);
    Assemble(Sim);
    assert(Sim.CompanyValueAt(-1) == 0 && Sim.ValueTimeAt(INT_MAX) == 0.);
    assert(Sim.StartBenchmark(Sim.Revision()));
    Sim.Advance(Sim.BenchmarkSeconds);
    assert(Sim.ValueCount() == 2 && Sim.CompanyValue() == 824);
    assert(Sim.StartBenchmark(Sim.Revision()));
    Sim.Advance(2.f);
    assert(!Sim.HasResult() && Sim.CompanyValue() == 824);
    Sim.Advance(10.f);
    assert(Sim.Mount(Sim.Revision()) && Sim.ValueCount() == 2);

    // Reworking a prototype can change the estimate without minting cash.
    const int Limit = Vectra::FCompanyHistory::Capacity;
    for (int I = 0; I < Limit; ++I)
    {
        Sim.Advance(1.f);
        assert(Sim.UndoFit(Sim.Revision()) && Sim.CompanyValue() == 750);
        assert(Sim.FitNext(Sim.Revision()) && Sim.CompanyValue() == 750 && !Sim.MeetsSpec());
        assert(Sim.StartBenchmark(Sim.Revision()));
        Sim.Advance(Sim.BenchmarkSeconds);
        assert(Sim.CompanyValue() == 824);
        assert(Sim.Cash() == 238);
    }
    assert(Sim.ValueCount() == Limit && Sim.CompanyValueAt(Limit) == 0);
    for (int I = 1; I < Limit; ++I)
    {
        assert(Sim.ValueTimeAt(I) >= Sim.ValueTimeAt(I-1));
        assert(Sim.CompanyValueAt(I) != Sim.CompanyValueAt(I-1));
    }
    RoundTrip(Sim);
    ScheduleShipment(Sim);
    Sim.Advance(Sim.PickupSeconds);
    assert(Sim.ValueCount() == Limit && Sim.CompanyValueAt(Limit-1) == 898);
    RoundTrip(Sim);
    assert(Sim.CompanyValueAt(0) == 750 && Sim.CompanyValueAt(1) == 824);
    Sim.Advance(120.f);
    assert(Sim.BeginNextOrder(Sim.Revision()));
    SupplyBench(Sim);
    Assemble(Sim);
    assert(Sim.StartBenchmark(Sim.Revision()));
    Sim.Advance(12.f);
    for (int I = 0; I < Limit; ++I)
    {
        assert(Sim.UndoFit(Sim.Revision()) && Sim.FitNext(Sim.Revision()) && !Sim.MeetsSpec());
        assert(Sim.StartBenchmark(Sim.Revision()));
        Sim.Advance(Sim.BenchmarkSeconds);
        assert(Sim.MeetsSpec());
    }
    RoundTrip(Sim);
    ScheduleShipment(Sim);
    Sim.Advance(130.f);
    assert(Sim.CompanyValueAt(2) == 861 && Sim.CompanyValueAt(3) == 898);
    assert(Sim.CompanyValueAt(Sim.ValueCount() - 1) == 1082 && Sim.CanBeginNextOrder());
    RoundTrip(Sim);
    assert(Sim.Replay(Sim.Revision()) && Sim.ValueCount() == 1 && Sim.ElapsedSeconds() == 0.);
}

static void TestCompanySimulation()
{
    Vectra::FCompanySimulation Sim;
    const auto& Order = Sim.GetOrder();
    const unsigned Initial = Sim.Revision();
    assert(!Sim.IsRunning() && !Sim.HasResult());
    assert(!Sim.WasTested(-1) && !Sim.WasTested(3));
    assert(!Sim.Mount(Initial) && !Sim.LiftCard(Initial) && !Sim.Replay(Initial));

    // A run can progress to completion without creating or drawing a HUD.
    UnlockTier(Sim, 2);
    SupplyBench(Sim);
    assert(Sim.Select(1, Sim.Revision()));
    Assemble(Sim);
    assert(Sim.StartBenchmark(Sim.Revision()));
    const unsigned Running = Sim.Revision();
    Sim.Advance(6.f);
    const float Progress = Sim.Progress();
    assert(Progress == .5f && !Sim.HasResult());
    assert(!Sim.UndoFit(Running) && !Sim.FitNext(Running) && Sim.Assembled());
    assert(!Sim.StartBenchmark(Running) && !Sim.Select(1, Running) && !Sim.Select(3, Running));
    Sim.Advance(-1.f);
    assert(Sim.Progress() == Progress && !Sim.WasTested(1));
    Sim.Advance(6.f);
    assert(!Sim.IsRunning() && Sim.HasResult() && Sim.WasTested(1));
    const unsigned FirstResult = Sim.Revision();
    Sim.Advance(10.f);
    assert(Sim.Revision() == FirstResult && Order.Lab.LastScore() == 20160);
    assert(!Sim.LiftCard(Running) && !Sim.StartBenchmark(Initial));

    assert(!Sim.MeetsSpec() && !Sim.LiftCard(Sim.Revision()) && Sim.CompanyValue() == 1082);

    // Retesting blocks the old result, even if this board is already in the log.
    assert(Sim.StartBenchmark(FirstResult));
    assert(!Sim.HasResult() && Sim.WasTested(1));
    assert(!Sim.Mount(Sim.Revision()) && !Sim.LiftCard(Sim.Revision()));
    Sim.Advance(Sim.BenchmarkSeconds);
    assert(!Sim.LiftCard(FirstResult));
    assert(Sim.Mount(Sim.Revision()) && !Sim.Mount(Sim.Revision()));
    const unsigned Reviewed = Sim.Revision();

    // Cancel a partial 16 GB run. A late completion must never test the 32 GB board.
    assert(Sim.Select(0, Reviewed));
    Assemble(Sim);
    assert(Sim.StartBenchmark(Sim.Revision()));
    Sim.Advance(11.75f);
    assert(Sim.Select(2, Sim.Revision()));
    Sim.Advance(12.f);
    assert(!Sim.IsRunning() && !Sim.HasResult() && !Sim.WasTested(0) && !Sim.WasTested(2));
    assert(Sim.Select(0, Sim.Revision()) && Sim.Assembled() && !Sim.HasResult());
    assert(!Sim.LiftCard(Sim.Revision()) && !Sim.Mount(Sim.Revision()));
    assert(Sim.Select(2, Sim.Revision()));
    Assemble(Sim);
    assert(Sim.StartBenchmark(Sim.Revision()));
    Sim.Advance(Sim.BenchmarkSeconds);
    assert(Sim.WasTested(1) && Sim.WasTested(2) && Order.Reference().MemoryGB == 24);
    assert(!Sim.LiftCard(Reviewed) && !Sim.Select(1, Reviewed));

    const unsigned FinalReview = Sim.Revision();
    ScheduleShipment(Sim);
    Sim.Advance(Sim.PickupSeconds);
    assert(Order.ShippedBoard().MemoryGB == 32 && Order.Reference().MemoryGB == 24);
    RoundTrip(Sim);
    assert(Order.ShippedBoard().MemoryGB == 32 && Order.Reference().MemoryGB == 24);
    const unsigned Paid = Sim.Revision();
    assert(!Sim.LiftCard(FinalReview) && !Sim.LiftCard(Paid) && !Sim.Mount(Paid));
    assert(!Sim.UndoFit(Paid) && !Sim.FitNext(Paid));
    assert(!Sim.StartBenchmark(Paid) && !Sim.Select(1, Paid) && !Sim.Replay(FinalReview));
    assert(Sim.Replay(Paid) && !Sim.Replay(Paid));
    assert(!Order.IsShipped() && !Order.HasReference() && Order.Lab.Selection() == 0);
    assert(!Sim.HasResult() && !Sim.IsRunning() && !Sim.WasTested(1) && !Sim.WasTested(2));
    assert(!Sim.FitNext(Initial));
    SupplyBench(Sim);
    Assemble(Sim);
    assert(!Sim.StartBenchmark(Initial) && Sim.StartBenchmark(Sim.Revision()));
}

static void TestDesignRecall()
{
    Vectra::FCompanySimulation Sim;
    const auto& Lab = Sim.GetOrder().Lab;
    const int Scores[] = {18450, 20160, 21010};
    const int Profits[] = {148, 184, 170};
    const int Projected[] = {60, 140, 170};

    // Leave the last memory footprint of the 24 GB board empty while testing both other boards.
    UnlockTier(Sim, 2);
    SupplyBench(Sim);
    assert(Sim.Select(1, Sim.Revision()));
    assert(Sim.FitNext(Sim.Revision()) && Sim.Fitted() == 1);
    for (int Chip = 1; Chip <= 6; ++Chip)
        assert(Sim.FitNext(Sim.Revision()) && Lab.ChipsFitted() == Chip);
    assert(Sim.Fitted() == 2 && Sim.UndoFit(Sim.Revision()));
    assert(Sim.Fitted() == 1 && Lab.ChipsFitted() == 5);
    RoundTrip(Sim);
    for (int Index : {0, 2})
    {
        assert(Sim.Select(Index, Sim.Revision()));
        Assemble(Sim);
        assert(!Sim.HasResult() && !Sim.LiftCard(Sim.Revision()) && !Sim.Mount(Sim.Revision()));
        assert(Sim.StartBenchmark(Sim.Revision()));
        Sim.Advance(Sim.BenchmarkSeconds);
        assert(Sim.HasResult() && Lab.LastScore() == Scores[Index]);
    }
    assert(Sim.Select(1, Sim.Revision()) && Sim.Fitted() == 1 && !Sim.HasResult());
    assert(Lab.ChipsFitted() == 5 && Lab.ChipsRequired() == 6);
    assert(Sim.FitNext(Sim.Revision()) && Sim.Fitted() == 2);
    assert(Sim.FitNext(Sim.Revision()) && Sim.Fitted() == 3);
    assert(!Sim.StartBenchmark(Sim.Revision()));
    assert(Sim.FitNext(Sim.Revision()) && Sim.Fitted() == 4);
    assert(Sim.StartBenchmark(Sim.Revision()));
    Sim.Advance(Sim.BenchmarkSeconds);
    const unsigned OldReview = Sim.Revision();

    // Recover every score and profit without running another benchmark.
    for (int Index = 0; Index < 3; ++Index)
    {
        assert(Sim.Select(Index, Sim.Revision()) && Sim.Assembled());
        assert(Sim.HasResult() && Sim.WasTested(Index) && Lab.LastScore() == Scores[Index]);
        assert(FFirstOrder::Profit(Lab.Board()) == Profits[Index]);
        assert(Sim.ProjectedProfit(Index) == Projected[Index] && Sim.MeetsSpec() == (Index == 2));
        if (Index < 2) assert(!Sim.LiftCard(Sim.Revision()) && Sim.CompanyValue() == 1082);
        assert(Sim.Mount(Sim.Revision()));
    }

    // Removing the fans hides the 32 GB result but preserves the tested reference.
    const unsigned BeforeUndo = Sim.Revision();
    assert(Sim.UndoFit(BeforeUndo) && !Sim.UndoFit(BeforeUndo) && Sim.Fitted() == 3);
    assert(!Sim.HasResult() && !Lab.LastScore() && Sim.WasTested(2));
    assert(!Sim.Mount(Sim.Revision()) && !Sim.LiftCard(Sim.Revision()));
    assert(Sim.Select(1, Sim.Revision()) && Sim.HasResult() && Lab.LastScore() == 20160);
    assert(Sim.GetOrder().Reference().MemoryGB == 32 && !Sim.LiftCard(OldReview));
    assert(Sim.Select(2, Sim.Revision()) && Sim.Fitted() == 3 && !Sim.HasResult());
    assert(Sim.FitNext(Sim.Revision()) && !Sim.HasResult() && !Lab.LastScore() && !Sim.MeetsSpec() &&
        !Sim.Mount(Sim.Revision()) && !Sim.LiftCard(Sim.Revision()) && Sim.WasTested(2) &&
        Sim.GetOrder().Reference().MemoryGB == 32);
    assert(Sim.StartBenchmark(Sim.Revision()));
    Sim.Advance(Sim.BenchmarkSeconds);
    assert(Sim.HasResult() && Lab.LastScore() == 21010 && Sim.MeetsSpec());
    assert(!Sim.LiftCard(BeforeUndo));

    // A cancelled retest cannot erase an already completed test.
    assert(Sim.StartBenchmark(Sim.Revision()));
    Sim.Advance(7.5f);
    assert(Sim.Select(0, Sim.Revision()) && Sim.HasResult() && Lab.LastScore() == 18450);
    assert(Sim.Select(2, Sim.Revision()) && Sim.HasResult() && Lab.LastScore() == 21010);
    ScheduleShipment(Sim);
    Sim.Advance(60.f);
    assert(Sim.Replay(Sim.Revision()));
    UnlockTier(Sim, 2);
    SupplyBench(Sim);
    for (int Index = 0; Index < 3; ++Index)
    {
        assert(Sim.Select(Index, Sim.Revision()) && !Sim.WasTested(Index));
        Assemble(Sim);
        assert(!Sim.HasResult() && !Lab.LastScore() && !Sim.LiftCard(Sim.Revision()));
    }
}

static void TestChipRemoval()
{
    FCompanySimulation Sim;
    UnlockTier(Sim, 2);
    SupplyBench(Sim);
    for (int Index : {0, 1, 2})
    {
        assert(Sim.Select(Index, Sim.Revision()));
        Assemble(Sim);
        assert(Sim.StartBenchmark(Sim.Revision()));
        Sim.Advance(Sim.BenchmarkSeconds);
        assert(Sim.HasResult() && Sim.Mount(Sim.Revision()));
        assert(Sim.UndoFit(Sim.Revision()) && Sim.Fitted() == 3);
        assert(Sim.UndoFit(Sim.Revision()) && Sim.Fitted() == 2);
        for (int Count = Sim.ChipsRequired(); Count > 0; --Count)
        {
            const unsigned Before = Sim.Revision();
            assert(Sim.ChipsFitted() == Count && Sim.UndoFit(Before));
            assert(Sim.Revision() == Before + 1 && !Sim.UndoFit(Before));
            assert(Sim.Fitted() == 1 && Sim.ChipsFitted() == Count - 1);
            assert(!Sim.HasResult() && Sim.WasTested(Index));
            assert(!Sim.StartBenchmark(Sim.Revision()) && !Sim.LiftCard(Sim.Revision()));
            RoundTrip(Sim);
        }
        assert(Sim.UndoFit(Sim.Revision()) && Sim.Fitted() == 0);
        RoundTrip(Sim);
        Assemble(Sim);
        assert(!Sim.HasResult() && !Sim.GetOrder().Lab.LastScore() && Sim.WasTested(Index) && !Sim.LiftCard(Sim.Revision()));
        assert(Sim.StartBenchmark(Sim.Revision()));
        Sim.Advance(Sim.BenchmarkSeconds);
        assert(Sim.HasResult() && Sim.GetOrder().Lab.LastScore() == Vectra::Boards[Index].Score);
    }
}

static void TestBenchmarkClock()
{
    FCompanySimulation Sim;
    UnlockTier(Sim, 1);
    SupplyBench(Sim);
    Assemble(Sim);
    const auto& Lab = Sim.GetOrder().Lab;
    for (int Hz : {30, 60, 90, 120, 144})
    {
        assert(Sim.StartBenchmark(Sim.Revision()) && Sim.Progress() == 0.f);
        const unsigned Running = Sim.Revision();
        for (int Frame = 0; Frame < 12 * Hz; ++Frame)
        {
            assert(Sim.IsRunning() && !Sim.HasResult() && Sim.Revision() == Running);
            assert(std::abs(Sim.Progress() - float(Frame) / (12.f * Hz)) < .00001f);
            Sim.Advance(1.f / Hz);
        }
        assert(!Sim.IsRunning() && Sim.HasResult() && Sim.Revision() == Running + 1);
        assert(Lab.LastScore() == 20160 && Sim.Progress() == 0.f);
    }
    assert(Sim.StartBenchmark(Sim.Revision()));
    Sim.Advance(2.f);
    assert(Sim.Progress() == Vectra::BenchFlightStart);
    Sim.Advance(8.f);
    assert(Sim.Progress() == Vectra::BenchPeakStart);
    const auto Peak = Vectra::ReadBenchmark(Lab.Board(), Sim.Progress());
    RoundTrip(Sim);
    assert(Vectra::ReadBenchmark(Lab.Board(), Sim.Progress()) == Peak);
    Sim.Advance(1.999f);
    assert(Sim.IsRunning() && !Sim.HasResult());
    assert(Sim.Select(0, Sim.Revision()) && !Sim.IsRunning() && Sim.Progress() == 0.f);
    Sim.Advance(99.f);
    assert(!Sim.WasTested(0) && Sim.Select(1, Sim.Revision()) && Sim.HasResult());
    assert(Lab.LastScore() == 20160 && Vectra::ReadBenchmark(Lab.Board(), Vectra::BenchPeakStart) == Peak);
}

static void TestTelemetry()
{
    using Vectra::ReadBenchmark;
    for (const auto& Board : Vectra::Boards)
    {
        const auto Idle = ReadBenchmark(Board, 0.f);
        const auto Worst = Vectra::SlowestFlyby(Board);
        assert(Worst >= Vectra::BenchFlightStart && Worst < Vectra::BenchPeakStart);
        for (int Tick=40; Tick<200; ++Tick)
            assert(ReadBenchmark(Board, Worst).FPS <= ReadBenchmark(Board, Tick/240.f).FPS);
        if (Board.MemoryGB==16) assert(Worst * 12.f > 7.1f && Worst * 12.f < 8.4f);
        const auto Flight = ReadBenchmark(Board, Vectra::BenchFlightStart);
        const auto Peak = ReadBenchmark(Board, 1.f);
        assert(Idle == ReadBenchmark(Board, -1.f) && Peak == ReadBenchmark(Board, 1.1f));
        assert(Idle == ReadBenchmark(Board, std::numeric_limits<float>::quiet_NaN()));
        assert(Idle.FPS == 0.f && Idle.Watts < 30.f && Flight.FPS > 110.f);
        assert(Flight.Watts > .7f * Board.PowerWatts && Peak.Watts > .97f * Board.PowerWatts);
        assert(Peak.Celsius > Flight.Celsius && Peak.FanRPM > Flight.FanRPM);
        assert(Peak.ClockMHz < Flight.ClockMHz && Peak.FPS < Flight.FPS);
        for (float At : {4.14f, 7.49f})
        {
            const auto Dip = ReadBenchmark(Board, At / 12.f);
            const auto Before = ReadBenchmark(Board, (At - .5f) / 12.f);
            const auto After = ReadBenchmark(Board, (At + 1.f) / 12.f);
            assert(Dip.Usage < Before.Usage && Dip.Usage < After.Usage);
            assert(Dip.FPS < Before.FPS && Dip.FPS < After.FPS);
            assert(Dip.Watts < Before.Watts && Dip.Watts < After.Watts);
        }
        for (int I = 0; I <= 1200; ++I)
        {
            const auto R = ReadBenchmark(Board, I / 1200.f);
            assert(R.Watts > 0.f && R.Watts <= Board.PowerWatts);
            assert(R.Celsius >= 30.f && R.Celsius <= 90.f);
            assert(R.ClockMHz > 0.f && R.ClockMHz <= Board.BoostMHz);
            assert(R.Usage >= 0.f && R.Usage <= 100.f);
            assert(R.FanRPM > 0.f && R.FanRPM <= 3000.f);
            assert(R.FPS >= 0.f && R.FPS <= 180.f);
            assert(R.VRAMGB >= 0.f && R.VRAMGB <= Board.MemoryGB);
        }
    }
    assert(ReadBenchmark(Vectra::Boards[0], 7.49f / 12.f).Usage <
           ReadBenchmark(Vectra::Boards[1], 7.49f / 12.f).Usage);
}

static void TestSnapshots()
{
    FCompanySimulation Sim;
    const auto NewCompany = Sim.Snapshot();
    UnlockTier(Sim, 2);
    const auto Empty = Sim.Snapshot();
    RoundTrip(Sim);
    assert(Sim.BuyKit(Sim.Revision()));
    Sim.Advance(0.75f);
    const auto InTransit = Sim.Snapshot();
    FCompanySimulation Loaded;
    assert(Loaded.Restore(InTransit) && Loaded.Cash() == 482);
    assert(Loaded.DeliverySecondsLeft() == 14.25);
    Loaded.Advance(14.f);
    assert(Loaded.Kit() == EKit::Ordered && Loaded.DeliverySecondsLeft() == .25);
    Loaded.Advance(0.25f);
    assert(Loaded.Kit() == EKit::Delivered);
    const auto Delivered = Loaded.Snapshot();
    RoundTrip(Loaded);
    assert(Loaded.Unpack(Loaded.Revision()));
    RoundTrip(Loaded);
    assert(Loaded.TakeKit(Loaded.Revision()));
    RoundTrip(Loaded);
    assert(Loaded.SetDown(Loaded.Revision()));
    RoundTrip(Loaded);
    assert(Loaded.Select(1, Loaded.Revision()));
    Assemble(Loaded);
    assert(Loaded.StartBenchmark(Loaded.Revision()));
    Loaded.Advance(Loaded.BenchmarkSeconds);
    assert(Loaded.Mount(Loaded.Revision()) && Loaded.UndoFit(Loaded.Revision()));
    assert(Loaded.Select(2, Loaded.Revision()));
    Assemble(Loaded);
    assert(Loaded.StartBenchmark(Loaded.Revision()));
    Loaded.Advance(0.25f);
    const auto Running = Loaded.Snapshot();
    assert(Sim.Restore(Running) && Sim.Progress() == Loaded.Progress());
    assert(Sim.IsRunning() && !Sim.WasTested(2) && Sim.GetOrder().Reference().MemoryGB == 24);
    Sim.Advance(11.5f);
    assert(Sim.IsRunning() && !Sim.HasResult());
    Sim.Advance(0.25f);
    assert(Sim.HasResult() && Sim.WasTested(2));
    assert(Sim.Select(1, Sim.Revision()) && Sim.Fitted() == 3 && !Sim.HasResult());
    assert(Sim.FitNext(Sim.Revision()) && !Sim.HasResult() && !Sim.GetOrder().Lab.LastScore() && Sim.WasTested(1));
    assert(Sim.StartBenchmark(Sim.Revision()));
    RoundTrip(Sim);
    assert(Sim.IsRunning() && Sim.WasTested(1) && !Sim.HasResult());
    Sim.Advance(Sim.BenchmarkSeconds);
    const auto TooSmall = Sim.Snapshot();
    assert(!Sim.MeetsSpec() && !Sim.LiftCard(Sim.Revision()));
    assert(Sim.Select(2, Sim.Revision()) && Sim.MeetsSpec());
    const unsigned Review = Sim.Revision();
    const auto Ready = Sim.Snapshot();
    RoundTrip(Sim);
    assert(!Sim.LiftCard(Review));
    ScheduleShipment(Sim);
    Sim.Advance(2.f);
    const auto Scheduled = Sim.Snapshot();
    Sim.Advance(8.f);
    const auto Paid = Sim.Snapshot();
    assert(Sim.Cash() == 1252);
    assert(Loaded.Restore(Paid) && Loaded.Restore(Paid) && !Loaded.LiftCard(Loaded.Revision()));
    assert(Loaded.Cash() == 1252 && Loaded.GetOrder().IsShipped());

    // Every failed load must leave the live paid order and pending commands untouched.
    const unsigned Version = Sim.Revision();
    auto Reject = [&](const FCompanySnapshot& Bad)
    {
        assert(!Sim.Restore(Bad));
        assert(Sim.Revision() == Version && Sim.Snapshot() == Paid);
    };
    auto Bad = Ready;
    ++Bad.FormatVersion; Reject(Bad);
    Bad = InTransit; Bad.FormatVersion = 5; Reject(Bad);
    Bad = Empty; Bad.Tier = -1; Reject(Bad);
    Bad = Empty; Bad.Tier = Vectra::BoardCount; Reject(Bad);
    Bad = NewCompany; Bad.Tier = 1; Bad.Selection = 1; Bad.Cash = 898; Reject(Bad);
    Bad = NewCompany; Bad.Cart[2] = 5; Reject(Bad);
    Bad = NewCompany; Bad.Selection = 1; Reject(Bad);
    Bad = Empty; Bad.History.Elapsed = Empty.History.Time[6] + 119.99; Reject(Bad);
    Bad = Empty; Bad.History.Value[3] = 899; Reject(Bad);
    Bad = Empty; Bad.History.Time[3] -= .5; Reject(Bad);
    Bad = Empty; Bad.History.Time[4] = Bad.History.Time[3] + 146.99; Reject(Bad);
    Bad = TooSmall; Bad.Dispatch = EDispatch::Carrying; Reject(Bad);
    Bad = Empty; Bad.Kit = static_cast<EKit>(99); Reject(Bad);
    Bad = Empty; Bad.Cart[0] = -1; Reject(Bad);
    Bad = Empty; Bad.Cart[2] = INT_MAX; Reject(Bad);
    Bad = Empty; Bad.Cart[3] = 2; Reject(Bad);
    Bad = Empty; Bad.Unpacked = 1; Reject(Bad);
    Bad = InTransit; Bad.Cart[2] = 7; Bad.Cash += 22; Reject(Bad);
    Bad = InTransit; Bad.Unpacked = 1; Reject(Bad);
    Bad = Delivered; Bad.Unpacked = -1; Reject(Bad);
    Bad = Delivered; Bad.Unpacked = Vectra::PieceCount; Reject(Bad);
    for (int PartialTray = 3; PartialTray <= 9; ++PartialTray)
    {
        Bad = Delivered; Bad.Unpacked = PartialTray; Reject(Bad);
    }
    Bad = Ready; Bad.Unpacked = Vectra::PieceCount - 1; Reject(Bad);
    Bad = Ready; Bad.Unpacked = Vectra::PieceCount + 1; Reject(Bad);
    Bad = Paid; Bad.Cart[4] = 0; Reject(Bad);
    Bad = Empty; Bad.Selection = 0; Reject(Bad);
    Bad = Ready; Bad.Selection = -1; Reject(Bad);
    Bad = Ready; Bad.Selection = Vectra::BoardCount; Reject(Bad);
    Bad = InTransit; Bad.Stages[0] = 1; Reject(Bad);
    Bad = InTransit; Bad.Scores[2] = 21010; Reject(Bad);
    Bad = InTransit; Bad.DeliveryElapsed = 15.; Reject(Bad);
    Bad = InTransit; Bad.DeliveryElapsed = InTransit.History.Elapsed + 1.; Reject(Bad);
    Bad = Delivered; Bad.History.Elapsed = 14.99; Reject(Bad);
    Bad = InTransit; Bad.DeliveryElapsed = -0.1; Reject(Bad);
    Bad = InTransit; Bad.DeliveryElapsed = std::numeric_limits<double>::quiet_NaN(); Reject(Bad);
    Bad = Ready; Bad.DeliveryElapsed = 0.25; Reject(Bad);
    Bad = Running; Bad.BenchmarkRemaining = -1.f; Reject(Bad);
    Bad = Running; Bad.BenchmarkRemaining = Sim.BenchmarkSeconds + .01f; Reject(Bad);
    Bad = Running; Bad.BenchmarkRemaining = std::numeric_limits<float>::infinity(); Reject(Bad);
    Bad = Running; Bad.BenchmarkRemaining = std::numeric_limits<float>::quiet_NaN(); Reject(Bad);
    Bad = Running; Bad.Stages[2] = 3; Reject(Bad);
    Bad = Ready; Bad.Stages[0] = -1; Reject(Bad);
    Bad = Ready; Bad.Stages[2] = 5; Reject(Bad);
    Bad = InTransit; Bad.Chips[0] = 1; Reject(Bad);
    Bad = Ready; Bad.Chips[0] = 1; Reject(Bad);
    Bad = Ready; Bad.Stages[0] = 1; Bad.Chips[0] = -1; Reject(Bad);
    Bad = Ready; Bad.Stages[0] = 1; Bad.Chips[0] = 4; Reject(Bad);
    Bad = Ready; Bad.Stages[0] = 2; Bad.Chips[0] = 3; Reject(Bad);
    Bad = Ready; Bad.Stages[0] = 2; Bad.Chips[0] = 5; Reject(Bad);
    Bad = Ready; Bad.Chips[1] = 5; Reject(Bad);
    Bad = Running; Bad.Chips[2] = 7; Reject(Bad);
    Bad = Paid; Bad.Chips[1] = 0; Reject(Bad);
    // Changed builds retain tuned scores, including another tier's nominal score.
    Bad = Ready; Bad.Scores[1] = 2*Vectra::Boards[1].Score+1; Reject(Bad);
    Bad = Ready; Bad.ReferenceIndex = -2; Reject(Bad);
    Bad = Ready; Bad.ReferenceIndex = Vectra::BoardCount; Reject(Bad);
    Bad = Ready; Bad.ReferenceIndex = 0; Reject(Bad);
    Bad = Paid; Bad.ReferenceIndex = 0; Reject(Bad);
    Bad = Paid; Bad.Stages[2] = 3; Reject(Bad);
    Bad = Paid; Bad.BenchmarkRemaining = 0.25f; Reject(Bad);
    Bad = Ready; Bad.Dispatch = static_cast<EDispatch>(-1); Reject(Bad);
    Bad = Ready; Bad.Dispatch = static_cast<EDispatch>(99); Reject(Bad);
    Bad = Empty; Bad.Dispatch = EDispatch::Carrying; Reject(Bad);
    Bad = Delivered; Bad.Dispatch = EDispatch::Packed; Reject(Bad);
    Bad = Running; Bad.Dispatch = EDispatch::Labelled; Reject(Bad);
    Bad = Ready; Bad.Dispatch = EDispatch::Staged; Bad.Scores[2] = 0; Reject(Bad);
    Bad = Ready; Bad.Dispatch = EDispatch::Scheduled; Reject(Bad);
    Bad = Scheduled; Bad.PickupRemaining = 0.; Reject(Bad);
    Bad = Scheduled; Bad.PickupRemaining = 7.; Reject(Bad);
    Bad = Scheduled; Bad.PickupRemaining = 1.; Reject(Bad);
    Bad = Scheduled; Bad.PickupRemaining = -1.; Reject(Bad);
    Bad = Scheduled; Bad.PickupRemaining = std::numeric_limits<double>::quiet_NaN(); Reject(Bad);
    Bad = Scheduled; Bad.Dispatch = EDispatch::Printed; Reject(Bad);
    Bad = Scheduled; Bad.Cash = 1252; Reject(Bad);
    Bad = Paid; Bad.Cash -= Sim.PartsCost(); Reject(Bad);
    Bad = Paid; Bad.Dispatch = EDispatch::Staged; Reject(Bad);
    Bad = Paid; Bad.Dispatch = EDispatch::Bench; Reject(Bad);
    Bad = Paid; Bad.PickupRemaining = 4.; Reject(Bad);
    Bad = Paid; Bad.History.Elapsed = std::numeric_limits<double>::quiet_NaN(); Reject(Bad);
    Bad = Paid; Bad.History.Count = 0; Reject(Bad);
    Bad = Paid; Bad.History.Count = INT_MAX; Reject(Bad);
    Bad = Paid; Bad.History.Value[1] += 123; Reject(Bad);
    Bad = Paid; Bad.History.Value[Bad.History.Count - 1] = 750; Reject(Bad);
    Bad = Paid; Bad.History.Time[1] = -1.; Reject(Bad);
    Bad = Paid; Bad.History.Time[1] = std::numeric_limits<double>::infinity(); Reject(Bad);
    Bad = Paid; Bad.History.Time[Bad.History.Count-1] -= 1.; Reject(Bad);
    Bad = Paid; ++Bad.Cash; Reject(Bad);
    Bad = InTransit; Bad.Cash = 1082; Reject(Bad);
    assert(Sim.Restore(Empty) && Sim.Snapshot() == Empty);
}

int main()
{
    Vectra::FDesignSession Session;
    assert(Session.Selection() == 0 && Session.Board().MemoryGB == 16);
    assert(Session.Select(1) && Session.Board().MemoryGB == 24);
    assert(Session.Board().CostUSD == 556 && Session.Board().PowerWatts == 360);
    assert(Session.LastScore() == 0);
    Assemble(Session);
    Session.Benchmark();
    assert(Session.LastScore() == Session.Board().Score);
    Session.Select(1);
    assert(Session.LastScore() > 0);
    assert(!Session.Select(-1) && !Session.Select(3) && Session.Selection() == 1);

    for (int Index = 0; Index < 3; ++Index)
    {
        assert(Session.Select(Index));
        assert(Session.Board().MemoryGB == 16 + Index * 8);
        if (Index == 1) { assert(Session.LastScore() == 20160); }
        else { assert(Session.LastScore() == 0); Assemble(Session); }
        Session.Benchmark();
        assert(Session.LastScore() > 0);
        std::printf("VX 90 | %d GB | $%d sale | $%d net | %d W | %d simulated points\n",
            Session.Board().MemoryGB, FFirstOrder::UnitPrice(Session.LastScore()),
            FFirstOrder::Profit(Session.Board()), Session.Board().PowerWatts, Session.LastScore());
    }
    for (int Tier = 0; Tier < Vectra::BoardCount; ++Tier)
    {
        TestShopping(Tier);
        TestUnpacking(Tier);
    }
    TestContractRequirements();
    TestHousehold();
    TestPlantCare();
    TestHouseholdBudget();
    TestHouseholdHistory();
    TestDeliveryClock();
    TestFirstOrder();
    TestStarterReturn();
    TestStaleBenchmarkApproval();
    TestCashFlow();
    TestPickupClock();
    TestLegacyShipment();
    TestPrivateMarket();
    TestCompanySimulation();
    TestDesignRecall();
    TestChipRemoval();
    TestBenchmarkClock();
    TestTelemetry();
    TestSnapshots();
    std::printf("PASS - VX 90 cart (336 baskets), household orders, reserves, plant care, 15s inbound, five packages, 8/10/12 pieces, per-chip assembly, benchmark, telemetry, three contracts, 10s pickup, 120s transit, legacy shipments, cash, private value and snapshots, x64 MSVC %d, Windows SDK linked (PID %lu)\n",
        _MSC_VER, GetCurrentProcessId());
    return 0;
}
