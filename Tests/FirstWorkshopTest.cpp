#ifdef NDEBUG
#undef NDEBUG
#endif

#include "CompanySimulation.h"
#include <cassert>
#include <climits>
#include <cstdio>
#include <initializer_list>

using namespace Vectra;

// Cumulative invoice amounts in job order. Keep the expected ledger independent
// of the model's price, reserve and referral calculations.
static void CheckStatement(const FCompanySimulation& S, int Singles, int Equipment,
                           int Household, int InProgress, int PaidPair = -1)
{
    constexpr int Receipts[] = {0, 149, 348, 1008, 1748, 2518};
    constexpr int Materials[] = {0, 105, 240, 752, 1308, 1908};
    const bool Pair = PaidPair != -1;
    const int Revenue = Receipts[Singles] + (!Pair ? 0 : PaidPair == PairDrift ? 1400 : 1190);
    const int Cost = Materials[Singles] + (!Pair ? 0 : PaidPair == PairDrift ? 1140 : 976);
    const int Fees = PaidPair == PairJon ? 50 : 0;
    const int Profit = Revenue - Cost - Fees;
    const auto Book = S.Statement();
    assert(Book.Orders == Singles + int(Pair) && Book.Units == Singles + 2 * int(Pair));
    assert(Book.Revenue == Revenue && Book.CostOfSales == Cost && Book.Fees == Fees && Book.Profit == Profit);
    assert(Book.Equipment == Equipment && Book.Household == Household && Book.InProgress == InProgress);
    assert(Book.Opening == 750 && Book.Balance == 750 + Profit - Equipment - Household - InProgress);
    assert(Book.Balance == S.Cash());
}

static void Reload(FCompanySimulation& S)
{
    const auto Saved = S.Snapshot();
    const unsigned Prior = S.Revision();
    FCompanySimulation Fresh;
    if (!Fresh.Restore(Saved) || Fresh.Snapshot() != Saved)
    {
        std::fprintf(stderr, "Restore failed: job %d gear %d kit %d dispatch %d cash %d elapsed %.2f\n",
                     S.JobIndex(), S.Equipment().Mask, int(S.Kit()), int(S.Dispatch()), S.Cash(), S.ElapsedSeconds());
        assert(false);
    }
    assert(S.Restore(Saved) && S.Revision() == Prior + 1 && S.Snapshot() == Saved);
}

static void Reject(FCompanySimulation& S, const FCompanySnapshot& Bad)
{
    const auto Before = S.Snapshot();
    const unsigned Version = S.Revision();
    assert(!S.Restore(Bad) && S.Revision() == Version && S.Snapshot() == Before);
}

static void SpendAllowance(FCompanySimulation& S)
{
    // Buy the last affordable basket, leaving exactly enough for the retail jump.
    assert(S.GroceryBudget() == 136);
    assert(S.ChangeGrocery(GoodHouseplant, 7, S.Revision()));
    assert(S.ChangeGrocery(GoodCoffee, 1, S.Revision()));
    assert(S.ChangeGrocery(GoodCatFood, 1, S.Revision()));
    assert(S.ChangeGrocery(GoodRamen, 1, S.Revision()));
    const auto Over = S.Snapshot();
    const unsigned Stale = S.Revision();
    assert(S.GroceryTotal() == 139 && !S.GroceryReady() && !S.BuyGroceries(Stale));
    assert(S.Snapshot() == Over && S.Revision() == Stale);
    assert(S.ChangeGrocery(GoodRamen, -1, Stale) && !S.BuyGroceries(Stale));
    assert(S.GroceryTotal() == 136 && S.GroceryReady() && S.BuyGroceries(S.Revision()));
    assert(!S.BuyGroceries(S.Revision()) && !S.CollectGroceries(S.Revision()));
    assert(S.GroceryBudget() == 0 && S.GroceryPending(GoodHouseplant) == 7);
    Reload(S);
}

static void Equip(FCompanySimulation& S, bool Shop)
{
    assert(S.Starter() && S.JobCount() == 5 && S.Cash() == 750);
    assert(!S.Equipment().Mask && S.PartsReserve() == 404 && S.GroceryBudget() == 136);
    CheckStatement(S, 0, 0, 0, 0);
    Reload(S);
    const auto Initial = S.Snapshot();
    const unsigned Before = S.Revision();
    for (int Item : {-1, int(EquipmentCount), INT_MIN, INT_MAX, int(EquipMat), int(EquipComputer)})
        assert(!S.PurchaseEquipment(Item, Before));
    assert(!S.BuyKit(Before) && S.Snapshot() == Initial && S.Revision() == Before);
    auto Bad = Initial;
    Bad.Equipment.Mask = 1 << EquipMat;
    Bad.Cash -= 10;
    Reject(S, Bad);

    // The basket can be prepared early. Neither checkout nor direct purchase
    // may charge for a kit until the last missing item has been bought.
    for (int Part = 0; Part < PartCount; ++Part)
        assert(S.ChangeCart(Part, S.Required(Part), S.Revision()));
    assert(S.CartTotal() == 105);
    const int Items[] = {EquipPrinter, EquipBench, EquipComputer, EquipDriver,
                         EquipIron, EquipPaste, EquipMat, EquipHeatGun};
    const int Prices[] = {26, 25, 95, 10, 16, 6, 10, 22};
    int Spent = 0, Mask = 0;
    for (int I = 0; I < EquipmentCount; ++I)
    {
        const int Item = Items[I];
        const auto Partial = S.Snapshot();
        const auto Version = S.Revision();
        assert(!S.Checkout(Version) && !S.BuyKit(Version) && S.Snapshot() == Partial);
        Reload(S);
        assert(!S.PurchaseEquipment(Item, Version) && S.Snapshot() == Partial);
        assert(S.PurchaseEquipment(Item, S.Revision()));
        Mask |= 1 << Item;
        Spent += Prices[I];
        if (!I && Shop) SpendAllowance(S);
        const auto Bought = S.Snapshot();
        const unsigned Paid = S.Revision();
        assert(!S.PurchaseEquipment(Item, Paid) && S.Revision() == Paid && S.Snapshot() == Bought);
        assert(S.Equipment().Mask == Mask && S.Equipment().Spent() == Spent);
        assert(S.Cash() == 750 - Spent - (Shop ? 136 : 0));
        assert(S.CompanyValue() == S.Cash() + Spent && S.GroceryBudget() == (Shop ? 0 : 136));
        Reload(S);
        CheckStatement(S, 0, Spent, Shop ? 136 : 0, 0);
    }
    assert(S.Equipment().Complete() && Spent == 210);
    Bad = S.Snapshot();
    ++Bad.Cash;
    Reject(S, Bad);
}

enum class EShop { None, BeforeBench, AfterCheckout };

static void Campaign(EShop Shop)
{
    auto S = FCompanySimulation::NewCompany();
    Equip(S, Shop == EShop::BeforeBench);
    const int GB[] = {4, 8, 16, 24, 32};
    const int Chips[] = {2, 4, 4, 6, 8};
    const int Cost[] = {105, 135, 512, 556, 600};
    const int Sale[] = {149, 199, 660, 740, 770};
    const int Reserve[] = {404, 448, 512, 556, 600, 0};
    int Household = Shop == EShop::BeforeBench ? 136 : 0;
    int Cash = Shop == EShop::BeforeBench ? 404 : 540;
    for (int Job = 0; Job < 5; ++Job)
    {
        assert(S.JobIndex() == Job && S.GetOrder().Lab.Board().MemoryGB == GB[Job]);
        assert(S.Cash() == Cash && S.PartsReserve() == Reserve[Job] && S.Equipment().Mask == EquipmentAll);
        assert(!S.PairUnlocked() && !S.StartPair(PairCedar, S.Revision()));
        if (Job)
        {
            assert(!S.CartTotal() && !S.Fitted() && !S.HasResult());
            for (int Part = 0; Part < PartCount; ++Part)
                assert(S.ChangeCart(Part, S.Required(Part), S.Revision()));
        }
        const auto Stale = S.Revision();
        Reload(S);
        assert(S.CartReady() && S.CartTotal() == Cost[Job] && !S.Checkout(Stale));
        CheckStatement(S, Job, 210, Household, 0); // A filled cart has not spent the parts reserve.
        assert(S.Checkout(S.Revision()) && !S.Checkout(S.Revision()));
        Cash -= Cost[Job];
        assert(S.Cash() == Cash && S.PartsReserve() == Reserve[Job] - Cost[Job]);
        CheckStatement(S, Job, 210, Household, Cost[Job]);
        auto Bad = S.Snapshot();
        Bad.Equipment.Mask ^= 1 << EquipPrinter;
        Bad.Cash += 26;
        Reject(S, Bad);
        if (!Job && Shop == EShop::AfterCheckout) { SpendAllowance(S); Household = 136; Cash -= 136; }
        if (Job == 2 && Shop != EShop::None) assert(Cash == 0);
        S.Advance(14.75f);
        assert(S.DeliverySecondsLeft() == .25 && !S.UnpackOne(S.Revision()));
        Reload(S);
        CheckStatement(S, Job, 210, Household, Cost[Job]);
        S.Advance(.25f);
        if (!Job && Shop != EShop::None)
        {
            assert(S.GroceriesAtDoor() && S.CollectGroceries(S.Revision()));
            assert(!S.CollectGroceries(S.Revision()) && S.Stock(GoodHouseplant) == 8);
        }
        for (int Part = 0; Part < PartCount; ++Part)
        {
            assert(S.UnpackOne(S.Revision()));
            if (Part == MemoryItem) Reload(S);
        }
        assert(S.TakeKit(S.Revision()) && S.SetDown(S.Revision()));
        assert(S.ChipsRequired() == Chips[Job] && !S.StartBenchmark(S.Revision()));
        for (int Step = 0; Step < Chips[Job] + 3; ++Step)
        {
            assert(S.FitNext(S.Revision()));
            if (Step == 1) { Reload(S); assert(S.ChipsFitted() == 1 && !S.Assembled()); }
        }
        assert(S.StartBenchmark(S.Revision()));
        S.Advance(4.f);
        Reload(S);
        assert(S.IsRunning() && !S.LiftCard(S.Revision()));
        S.Advance(8.f);
        assert(S.MeetsSpec() && S.LiftCard(S.Revision()) && S.PackCard(S.Revision()));
        assert(S.PrintLabel(S.Revision()) && S.TakeLabel(S.Revision()) && S.ApplyLabel(S.Revision()));
        assert(S.TakeParcel(S.Revision()) && S.StageBox(S.Revision()) && S.SchedulePickup(S.Revision()));
        S.Advance(9.75f);
        Reload(S);
        assert(S.Cash() == Cash && S.PickupSecondsLeft() == .25 && !S.BuyerTesting());
        CheckStatement(S, Job, 210, Household, Cost[Job]);
        S.Advance(.25f);
        Cash += Sale[Job];
        assert(S.Cash() == Cash && S.CompanyValue() == Cash + 210 && S.CourierSeconds() == 60.);
        CheckStatement(S, Job + 1, 210, Household, 0); // Pickup pays before buyer review.
        assert(!S.SchedulePickup(S.Revision()) && S.PartsReserve() == Reserve[Job + 1]);
        S.Advance(59.75f);
        assert(!S.BuyerTesting() && !S.AtDestination());
        S.Advance(.25f);
        Reload(S);
        assert(S.BuyerTesting() && !S.AtDestination() && !S.BeginNextOrder(S.Revision()));
        CheckStatement(S, Job + 1, 210, Household, 0);
        S.Advance(59.75f);
        assert(S.BuyerTesting() && !S.PairUnlocked() && !S.StartPair(PairJon, S.Revision()));
        S.Advance(.25f);
        Reload(S);
        assert(!S.BuyerTesting() && S.AtDestination() && S.PairUnlocked() == (Job == 4));
        CheckStatement(S, Job + 1, 210, Household, 0);
        assert(S.CanBeginNextOrder() == (Job < 4) && S.BeginNextOrder(S.Revision()) == (Job < 4));
    }
    assert(S.ElapsedSeconds() == 785. && Cash == (Shop == EShop::None ? 1150 : 1014));
    assert(S.Pairs().CanStart(PairDrift, Cash) == (Shop == EShop::None));
    if (Shop != EShop::None) assert(!S.StartPair(PairDrift, S.Revision()));
    const int Route = Shop == EShop::None ? PairDrift : Shop == EShop::BeforeBench ? PairCedar : PairJon;
    const int Upfront = Route == PairDrift ? 1140 : Route == PairCedar ? 976 : 0;
    assert(S.StartPair(Route, S.Revision()) && !S.StartPair(Route, S.Revision()));
    Reload(S);
    CheckStatement(S, 5, 210, Household, Upfront);
    S.Advance(59.75f);
    assert(!S.CollectPair(S.Revision()));
    S.Advance(.25f);
    CheckStatement(S, 5, 210, Household, Upfront); // Ready, still awaiting collection.
    assert(S.CollectPair(S.Revision()) && !S.CollectPair(S.Revision()));
    assert(S.Cash() == Cash + (Route == PairDrift ? 260 : Route == PairCedar ? 214 : 164));
    Reload(S);
    CheckStatement(S, 5, 210, Household, 0, Route);
}

static void Plants(bool First)
{
    auto S = FCompanySimulation::NewCompany();
    constexpr float ThreeDays = float(3 * HouseholdDay);
    S.Advance(ThreeDays);
    assert(S.PlantState(false) == EPlant::Wilting && S.PlantState(true) == EPlant::Wilting);
    const unsigned Stale = S.Revision();
    assert(S.WaterPlant(Stale, First) && !S.WaterPlant(Stale, !First));
    assert(!S.WaterPlant(S.Revision(), First) && S.PlantAgeDays(!First) == 3.);
    Reload(S);
    S.Advance(ThreeDays);
    assert(S.PlantState(First) == EPlant::Wilting && S.PlantState(!First) == EPlant::Dead);
    assert(!S.WaterPlant(S.Revision(), !First) && !S.ReplacePlant(S.Revision(), First));
    assert(S.ReplacePlant(S.Revision(), !First) && S.Stock(GoodHouseplant) == 0);
    Reload(S);
    assert(S.PlantAgeDays(First) == 3. && S.PlantAgeDays(!First) == 0.);
    S.Advance(ThreeDays);
    assert(!S.ReplacePlant(S.Revision(), First) && S.WaterPlant(S.Revision(), !First));
    assert(S.PlantState(First) == EPlant::Dead && S.PlantState(!First) == EPlant::Healthy);
    auto Bad = S.Snapshot();
    Bad.Household.LastDeskWatered = S.ElapsedSeconds() + 1.;
    Reject(S, Bad);
    Reload(S);
}

int main()
{
    Campaign(EShop::None);
    Campaign(EShop::BeforeBench);
    Campaign(EShop::AfterCheckout);
    Plants(false);
    Plants(true);
    std::puts("First workshop passed. Five jobs, $136 grocery limit, three referrals, buyer clocks and independent plants.");
}
