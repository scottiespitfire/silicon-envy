#ifdef NDEBUG
#undef NDEBUG
#endif

#include "CompanySimulation.h"
#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <limits>

using namespace Vectra;

template<std::size_t N>
static void Label(char (&Dest)[21], const char (&Text)[N])
{
    static_assert(N <= 21);
    std::fill(Dest, Dest + 21, '\0');
    std::copy(Text, Text + N, Dest);
}

static void Reload(FCompanySimulation& Sim)
{
    const auto Saved = Sim.Snapshot();
    const unsigned Stale = Sim.Revision();
    FCompanySimulation Fresh;
    const bool Loaded = Fresh.Restore(Saved);
    if (!Loaded)
        std::fprintf(stderr, "Reload failed at %.6fs: tier %d, %d pairs, active %d, cash %d, basket %.6f, history %d\n",
                     Saved.History.Elapsed, Saved.Tier, Saved.Pairs.Completed(), Saved.Pairs.Active,
                     Saved.Cash, Saved.Household.OrderedAt, Saved.History.Count);
    assert(Loaded && Fresh.Snapshot() == Saved);
    assert(Sim.Restore(Saved) && Sim.Revision() == Stale + 1 && Sim.Snapshot() == Saved);
    assert(!Sim.StartPair(PairJon, Stale) && !Sim.CollectPair(Stale));
    assert(Sim.Snapshot() == Saved && Sim.Revision() == Stale + 1);
}

static void CheckWallet(const FCompanySimulation& Sim, int Spent, int Net)
{
    const int Last = Sim.ValueCount() - 1;
    assert(Sim.PairUnlocked() && !Sim.PartsReserve());
    assert(Last >= 9 && Last < FCompanyHistory::Capacity);
    assert(Sim.Cash() == 1252 - Spent + Net && Sim.Cash() == Sim.GroceryBudget());
    assert(Sim.Cash() == Sim.CompanyValue() && Sim.Cash() == Sim.CompanyValueAt(Last));
    assert(Sim.PairNetAt(Last) == Net && Sim.Pairs().CashDelta() == Net);
    assert(Sim.HouseholdSpentAt(Last) == Spent);
}

static void OrderBasket(FCompanySimulation& Sim, int Packs)
{
    for (int I = 0; I < GoodCount; ++I) assert(Sim.ChangeGrocery(I, Packs, Sim.Revision()));
    assert(Sim.GroceryTotal() == 43 * Packs && Sim.BuyGroceries(Sim.Revision()));
}

// Reach the first referral using public commands and the minimum valid waits.
// A grocery order can arrive with the first hardware kit.
static FCompanySimulation FinishMaya(bool Shop)
{
    FCompanySimulation Sim;
    assert(Sim.Brand() == FProductIdentity{} && Sim.Pairs() == FPairOrders{});
    auto Brand = Sim.Brand();
    Label(Brand.Company, "Rain & Pine Graphics"); // Exactly 20 characters.
    if (Shop) OrderBasket(Sim, 1);
    const int Closing[] = {898, 1082, 1252};
    for (int Tier = 0; Tier < BoardCount; ++Tier)
    {
        assert(Sim.Tier() == Tier && !Sim.PairUnlocked() && !Sim.StartPair(PairJon, Sim.Revision()));
        const unsigned Before = Sim.Revision();
        auto Other = Brand;
        Other.Stripe[(Tier + 1) % 3] = 5;
        assert(!Sim.SetBrand(Other, Before)); // Cannot edit future or earlier editions.
        Label(Brand.Models[Tier], "Windward-1");
        Brand.Models[Tier][9] = char('1' + Tier);
        Brand.Stripe[Tier] = 3 + Tier;
        assert(Sim.SetBrand(Brand, Before) && !Sim.SetBrand(Brand, Before));
        const unsigned Edited = Sim.Revision();
        assert(Sim.SetBrand(Brand, Edited) && Sim.Revision() == Edited);
        assert(Sim.BuyKit(Sim.Revision()));
        Sim.Advance(15.f);
        if (Shop && Tier == 0) assert(Sim.CollectGroceries(Sim.Revision()));
        assert(Sim.Unpack(Sim.Revision()) && Sim.TakeKit(Sim.Revision()) && Sim.SetDown(Sim.Revision()));
        for (int I = 0; I < Sim.ChipsRequired() + 3; ++I) assert(Sim.FitNext(Sim.Revision()));
        assert(Sim.StartBenchmark(Sim.Revision()));
        Sim.Advance(12.f);
        assert(Sim.MeetsSpec() && Sim.Mount(Sim.Revision()) && Sim.LiftCard(Sim.Revision()));
        assert(Sim.PackCard(Sim.Revision()));
        Other = Brand;
        Other.Stripe[Tier] = 1;
        assert(!Sim.SetBrand(Other, Sim.Revision()));
        Other = Brand;
        Label(Other.Models[Tier], "Change after packing");
        assert(!Sim.SetBrand(Other, Sim.Revision()));
        Reload(Sim);
        assert(Sim.PrintLabel(Sim.Revision()) && Sim.TakeLabel(Sim.Revision()) && Sim.ApplyLabel(Sim.Revision()));
        assert(Sim.TakeParcel(Sim.Revision()) && Sim.StageBox(Sim.Revision()) && Sim.SchedulePickup(Sim.Revision()));
        Sim.Advance(10.f);
        assert(Sim.Cash() == Closing[Tier] - (Shop ? 43 : 0));
        Sim.Advance(119.75f);
        assert(!Sim.PairUnlocked() && !Sim.StartPair(PairCedar, Sim.Revision()));
        Reload(Sim);
        Sim.Advance(.25f);
        assert(Sim.AtDestination() && Sim.PairUnlocked() == (Tier == 2));
        if (Tier < 2) assert(!Sim.StartPair(PairJon, Sim.Revision()) && Sim.BeginNextOrder(Sim.Revision()));
        assert(Sim.Brand() == Brand);
        Reload(Sim);
    }
    assert(Sim.ElapsedSeconds() == 471. && !Sim.CanBeginNextOrder());
    Label(Brand.Company, "Pine Labs");
    assert(Sim.SetBrand(Brand, Sim.Revision()) && Sim.Brand() == Brand);
    Reload(Sim);
    assert(Sim.FirstApproved() && std::strcmp(Sim.OriginalSeller(), "Rain & Pine Graphics") == 0);
    assert(std::strcmp(Sim.FirstEdition().Models[0], "Windward-1") == 0 && Sim.FirstEdition().Stripe[0] == 3);
    CheckWallet(Sim, Shop ? 43 : 0, 0);
    return Sim;
}

static void TestClocks(const FCompanySimulation& Approved)
{
    const int Upfront[] = {976, 1140, 0};
    const int Profit[] = {214, 260, 164};
    for (int Route : {PairCedar, PairDrift, PairJon})
    {
        for (int Hz : {30, 60, 90, 100, 120, 144})
        {
            auto Sim = Approved;
            const auto Brand = Sim.Brand();
            const unsigned Start = Sim.Revision();
            assert(Sim.StartPair(Route, Start) && !Sim.StartPair(Route, Start));
            assert(!Sim.StartPair(PairJon, Sim.Revision()) && Sim.Pairs().Screening == Route);
            CheckWallet(Sim, 43, -Upfront[Route]);
            const double Began = Sim.ElapsedSeconds();
            const float Dt = 1.f / Hz;
            int Frames = 0;
            while (!Sim.Pairs().Ready(Sim.ElapsedSeconds()))
            {
                assert(Frames <= 60 * Hz);
                if (Frames == 30 * Hz) Reload(Sim);
                assert(!Sim.CollectPair(Sim.Revision()) && Sim.Pairs().Remaining(Sim.ElapsedSeconds()) > 0.);
                const unsigned Before = Sim.Revision();
                Sim.Advance(Dt);
                ++Frames;
                const bool Due = Sim.ElapsedSeconds() >= Began + 60.;
                assert(Sim.Revision() == Before + unsigned(Due));
                if (Due) assert(!Sim.CollectPair(Before));
            }
            // A float frame interval can undershoot the deadline by a few microseconds.
            assert(Frames >= Hz * 60 && Frames <= Hz * 60 + 1);
            CheckWallet(Sim, 43, -Upfront[Route]); // Ready does not mean paid.
            Reload(Sim);
            assert(Sim.CollectPair(Sim.Revision()) && !Sim.CollectPair(Sim.Revision()));
            assert(Sim.Pairs().Last == Route && Sim.Pairs().LastPaidAt == Sim.ElapsedSeconds());
            Reload(Sim);
            assert(!Sim.CollectPair(Sim.Revision()) && Sim.Brand() == Brand);
            CheckWallet(Sim, 43, Profit[Route]);
        }
    }
}

static void TestRecovery(FCompanySimulation Sim)
{
    // Empty the wallet through real pantry purchases after Maya releases the reserve.
    for (int I = 0; I < 3; ++I)
    {
        OrderBasket(Sim, 9);
        Sim.Advance(15.f);
        assert(Sim.CollectGroceries(Sim.Revision()));
    }
    assert(Sim.ChangeGrocery(GoodHouseplant, 4, Sim.Revision()));
    assert(Sim.ChangeGrocery(GoodCatFood, 4, Sim.Revision()));
    assert(Sim.ChangeGrocery(GoodRamen, 1, Sim.Revision()));
    assert(Sim.GroceryTotal() == 91 && Sim.BuyGroceries(Sim.Revision()));
    CheckWallet(Sim, 1252, 0);
    const auto Empty = Sim.Snapshot();
    assert(!Sim.StartPair(PairDrift, Sim.Revision()) && !Sim.StartPair(PairCedar, Sim.Revision()));
    assert(Sim.Snapshot() == Empty && Sim.StartPair(PairJon, Sim.Revision()));
    Sim.Advance(4320.f);
    Reload(Sim);
    assert(Sim.Cash() == 0 && Sim.GroceriesAtDoor() && Sim.Pairs().Ready(Sim.ElapsedSeconds()));
    const auto Unpaid = Sim.Statement();
    assert(Unpaid.Household == 1252 && !Unpaid.InProgress && !Unpaid.Fees && !Unpaid.Balance);
    assert(Sim.CollectGroceries(Sim.Revision()) && Sim.CollectPair(Sim.Revision()));
    CheckWallet(Sim, 1252, 164);
    const auto Funded = Sim.Statement();
    assert(Funded.Revenue - Unpaid.Revenue == 1190 && Funded.CostOfSales - Unpaid.CostOfSales == 976);
    assert(Funded.Fees == 50 && Funded.Profit - Unpaid.Profit == 164 && Funded.Balance == Sim.Cash());
    Reload(Sim);
    assert(Sim.Pairs().RepeatsLeft() == 6 && Sim.Pairs().Available(PairDrift));
    assert(!Sim.StartPair(PairDrift, Sim.Revision())); // Held, but $164 cannot cover it.
    for (int I = 2; I <= 7; ++I)
    {
        assert(Sim.StartPair(I == 7 ? PairCedar : PairJon, Sim.Revision()));
        Sim.Advance(59.75f);
        Reload(Sim);
        assert(!Sim.CollectPair(Sim.Revision()));
        Sim.Advance(.25f);
        assert(Sim.CollectPair(Sim.Revision()) && Sim.Pairs().RepeatsLeft() == 7 - I);
        Reload(Sim);
    }
    CheckWallet(Sim, 1252, 1198);
    assert(Sim.StartPair(PairDrift, Sim.Revision()));
    OrderBasket(Sim, 1);
    CheckWallet(Sim, 1295, 58);
    Sim.Advance(60.f);
    assert(Sim.CollectPair(Sim.Revision()) && Sim.CollectGroceries(Sim.Revision()));
    CheckWallet(Sim, 1295, 1458);
    Reload(Sim);
    assert(Sim.Replay(Sim.Revision()) && Sim.Snapshot() == FCompanySimulation{}.Snapshot());
}

static void TestInvalidSaves(FCompanySimulation Sim)
{
    const auto Approved = Sim.Snapshot();
    assert(Sim.StartPair(PairDrift, Sim.Revision()));
    const auto Active = Sim.Snapshot();
    Sim.Advance(60.f);
    assert(Sim.CollectPair(Sim.Revision()));
    const auto Receipt = Sim.Snapshot();
    const unsigned Version = Sim.Revision();
    const auto Reject = [&](const FCompanySnapshot& Bad)
    {
        assert(!Sim.Restore(Bad) && Sim.Revision() == Version && Sim.Snapshot() == Receipt);
    };
    auto Bad = Receipt;
    Bad.Brand.Stripe[0] = 6; Reject(Bad);
    Bad = Receipt; Bad.Brand.Company[20] = 'x'; Reject(Bad); // Hidden data after terminator
    Bad = Receipt; Bad.FirstSeller[0] = '/'; Reject(Bad);
    Bad = Receipt; Bad.FirstSeller[20] = 'X'; Reject(Bad); // No terminator
    Bad = Receipt; Bad.FirstSeller[0] = 0; Reject(Bad); // Unknown issuer must be all zero
    Bad = Receipt; Bad.FirstSeller[3] = 0; Reject(Bad); // Hidden suffix
    Bad = Receipt; Label(Bad.FirstSeller, "--."); Reject(Bad);
    Bad = Receipt; Label(Bad.Brand.Company, "--."); Reject(Bad);
    Bad = Receipt; Label(Bad.Brand.Models[2], "Trailing "); Reject(Bad);
    Bad = Receipt; Label(Bad.Brand.Models[0], "Bad/name"); Reject(Bad);
    Bad = Receipt; std::fill_n(Bad.Brand.Models[1], 21, 'x'); Reject(Bad);
    Bad = Receipt; Bad.Pairs.DriftPaid = INT_MAX; Reject(Bad);
    Bad = Receipt; Bad.Pairs.LastPaidAt -= .25; Reject(Bad);
    Bad = Receipt; Bad.Pairs.LastPaidAt = std::numeric_limits<double>::infinity(); Reject(Bad);
    Bad = Receipt; Bad.Pairs.Screening = PairJon; Reject(Bad);
    Bad = Receipt; Bad.Pairs.Last = PairCedar; Reject(Bad);
    Bad = Receipt; Bad.Cash += 1400; Reject(Bad);
    Bad = Receipt; Bad.History.PairNet[1] = 214; Reject(Bad);
    Bad = Receipt; Bad.History.PairNet[Bad.History.Count - 1] = 1400; Reject(Bad);
    Bad = Active; Bad.Pairs.StartedAt -= 1.; Reject(Bad); // Before Maya accepted the last card.
    Bad = Active; Bad.Pairs.Active = PairCount; Reject(Bad);
    Bad = Active; Bad.Pairs.StartedAt = std::numeric_limits<double>::quiet_NaN(); Reject(Bad);
    Bad = Approved; Bad.Pairs.Active = Bad.Pairs.Screening = PairJon;
    Bad.History.Elapsed -= .25; Bad.Pairs.StartedAt = Bad.History.Elapsed; Reject(Bad);
    Bad = FCompanySimulation{}.Snapshot(); Bad.Pairs.Active = Bad.Pairs.Screening = PairJon;
    Bad.Pairs.StartedAt = 0.; Reject(Bad);
    // No referral fields in older companies. Defaults must preserve Maya's approval and balance.
    Bad = Approved; Bad.Brand = FProductIdentity{};
    assert(Sim.Restore(Bad) && Sim.PairUnlocked() && Sim.Snapshot() == Bad);
}

static void TestHistory(FCompanySimulation Sim, bool LeaveBag)
{
    int Net = 0, Spent = 0;
    // This legacy company started with three retail jobs and no equipment bill.
    // Check cumulative receipts even after the oldest transactions leave the chart.
    int Revenue = 2170, Materials = 1668, Fees = 0;
    const auto CheckBook = [&](int Pairs, int Pending)
    {
        const auto Book = Sim.Statement();
        assert(Book.Orders == 3 + Pairs && Book.Units == 3 + 2 * Pairs);
        assert(Book.Revenue == Revenue && Book.CostOfSales == Materials && Book.Fees == Fees);
        assert(Book.Profit == 502 + Net && Book.Household == Spent && Book.Equipment == 0);
        assert(Book.Opening == 750 && Book.InProgress == Pending);
        assert(Book.Balance == 1252 + Net - Spent - Pending && Book.Balance == Sim.Cash());
    };
    const auto Brand = Sim.Brand();
    if (LeaveBag)
    {
        OrderBasket(Sim, 1);
        Spent = 43;
        Sim.Advance(1.f); // The next transaction cannot stand in for the grocery timestamp.
    }
    for (int I = 0; I < 4 * FCompanyHistory::Capacity; ++I)
    {
        const int Route = I % 8 == 0 ? PairDrift : I % 3 == 0 ? PairJon : PairCedar;
        const int Cost = Route == PairDrift ? 1140 : Route == PairJon ? 0 : 976;
        assert(Sim.StartPair(Route, Sim.Revision()));
        CheckWallet(Sim, Spent, Net - Cost);
        Reload(Sim);
        CheckBook(I, Cost);
        if (!LeaveBag && I % 4 == 1)
        {
            Sim.Advance(1.f);
            OrderBasket(Sim, 1);
            Spent += 43;
            Sim.Advance(15.f);
            Reload(Sim);
            assert(Sim.CollectGroceries(Sim.Revision()));
            Sim.Advance(44.f);
        }
        else Sim.Advance(60.f);
        CheckBook(I, Cost);
        assert(Sim.CollectPair(Sim.Revision()));
        Net += Route == PairDrift ? 260 : Route == PairJon ? 164 : 214;
        Revenue += Route == PairDrift ? 1400 : 1190;
        Materials += Route == PairDrift ? 1140 : 976;
        if (Route == PairJon) Fees += 50;
        CheckWallet(Sim, Spent, Net);
        Reload(Sim);
        CheckBook(I + 1, 0);
        assert(Sim.Pairs().Completed() == I + 1 && Sim.Brand() == Brand);
        assert(Sim.TransitSeconds() == Sim.ElapsedSeconds() - 351.);
    }
    assert(Sim.ValueCount() == FCompanyHistory::Capacity);
    if (LeaveBag) assert(Sim.CollectGroceries(Sim.Revision()) && !Sim.CollectGroceries(Sim.Revision()));
    Reload(Sim);
}

static void TestSharedDeadlines(FCompanySimulation Sim)
{
    // Fill the log with household purchases before production. Four deliveries
    // per pair then force turnover on both event types, including equal times.
    int Spent = 43, Net = 0;
    for (int I = 0; I < FCompanyHistory::Capacity; ++I)
    {
        assert(Sim.ChangeGrocery(GoodRamen, 1, Sim.Revision()) && Sim.BuyGroceries(Sim.Revision()));
        Spent += 3;
        Sim.Advance(15.f);
        assert(Sim.CollectGroceries(Sim.Revision()));
    }
    Reload(Sim);
    for (int I = 0; I < 12; ++I)
    {
        assert(Sim.StartPair(PairCedar, Sim.Revision()));
        for (int Basket = 0; Basket < 4; ++Basket)
        {
            assert(Sim.ChangeGrocery(GoodCatFood, 1, Sim.Revision()) && Sim.BuyGroceries(Sim.Revision()));
            Spent += 4;
            Sim.Advance(15.f);
            assert(Sim.GroceriesAtDoor() && Sim.Pairs().Ready(Sim.ElapsedSeconds()) == (Basket == 3));
            Reload(Sim);
            if (Basket == 3)
            {
                const unsigned Before = Sim.Revision();
                assert(Sim.CollectPair(Before) && !Sim.CollectGroceries(Before));
                Net += 214;
                Reload(Sim);
            }
            assert(Sim.CollectGroceries(Sim.Revision()));
            CheckWallet(Sim, Spent, Net - (Basket == 3 ? 0 : 976));
        }
    }
    assert(Sim.Stock(GoodCatFood) == 100 && Sim.Stock(GoodRamen) == 35);
    Reload(Sim);
}

// Both personal orders together earn $108. Keep enough to buy the first
// $512 retail kit, even if all discretionary cash goes to household goods.
static void SpendStarterBudget(FCompanySimulation& Sim)
{
    assert(Sim.GroceryBudget() == 346);
    for (int I = 0; I < GoodCount; ++I) assert(Sim.ChangeGrocery(I, 8, Sim.Revision()));
    assert(Sim.ChangeGrocery(GoodRamen, 1, Sim.Revision()));
    assert(Sim.GroceryTotal() == 347 && !Sim.GroceryReady());
    const auto Over = Sim.Snapshot();
    const unsigned Version = Sim.Revision();
    assert(!Sim.BuyGroceries(Version) && Sim.Revision() == Version && Sim.Snapshot() == Over);
    Reload(Sim); // A basket over budget is editable, even after restarting.
    assert(Sim.ChangeGrocery(GoodRamen, -1, Sim.Revision()));
    assert(Sim.ChangeGrocery(GoodCoffee, 1, Sim.Revision()));
    assert(Sim.ChangeGrocery(GoodCatFood, -1, Sim.Revision()));
    assert(Sim.GroceryTotal() == 346 && Sim.GroceryReady());
    assert(Sim.BuyGroceries(Sim.Revision()) && !Sim.BuyGroceries(Sim.Revision()));
    assert(Sim.Cash() == Sim.PartsReserve() && Sim.GroceryBudget() == 0);
    Reload(Sim);
}

static void TestWorkshopOffers(const FCompanySimulation& Approved)
{
    assert(Approved.Cash() == 1150 && Approved.PartsReserve() == 0);
    for (int Expense : {0, 11, 136})
    for (int Pilot : {PairCedar, PairJon})
    {
        auto Sim = Approved;
        if (Expense)
        {
            if (Expense == 11)
            {
                assert(Sim.ChangeGrocery(GoodRamen, 1, Sim.Revision()));
                assert(Sim.ChangeGrocery(GoodCatFood, 2, Sim.Revision()));
            }
            else
            {
                assert(Sim.ChangeGrocery(GoodHouseplant, 7, Sim.Revision()));
                assert(Sim.ChangeGrocery(GoodCoffee, 1, Sim.Revision()));
                assert(Sim.ChangeGrocery(GoodCatFood, 1, Sim.Revision()));
            }
            assert(Sim.GroceryTotal() == Expense && Sim.BuyGroceries(Sim.Revision()));
            Sim.Advance(15.f);
            assert(Sim.CollectGroceries(Sim.Revision()));
        }
        const auto Preview = Sim.Snapshot();
        assert(Sim.Cash() == 1150 - Expense && Sim.Pairs().Available(PairDrift));
        assert(Sim.Pairs().CanStart(PairDrift, Sim.Cash()) == (Expense == 0));
        if (Expense) assert(!Sim.StartPair(PairDrift, Sim.Revision()));
        assert(Sim.Snapshot() == Preview);
        assert(Sim.StartPair(Pilot, Sim.Revision()));
        assert(Sim.Cash() == (Pilot == PairCedar ? 174 : 1150) - Expense);
        Reload(Sim);
        Sim.Advance(60.f);
        assert(Sim.CollectPair(Sim.Revision()) && !Sim.CollectPair(Sim.Revision()));
        Reload(Sim);
        const int Paid = (Pilot == PairCedar ? 1364 : 1314) - Expense;
        assert(Sim.Cash() == Paid && Sim.Pairs().CanStart(PairDrift, Paid));
        assert(Sim.StartPair(PairDrift, Sim.Revision()) && Sim.Cash() == Paid - 1140);
        if (Expense == 11 && Pilot == PairCedar) assert(Paid == 1353 && Sim.Cash() == 213);
        Reload(Sim);
        Sim.Advance(4320.f);
        Reload(Sim);
        assert(Sim.Cash() == Paid - 1140 && Sim.CollectPair(Sim.Revision()));
        auto Brand = Sim.Brand();
        Label(Brand.Company, "Second Screening");
        assert(Sim.SetBrand(Brand, Sim.Revision()));
        Reload(Sim);
        const auto Receipt = Sim.Snapshot();
        assert(Sim.Cash() == Paid + 260 && Sim.CompanyValue() == Sim.Cash() + 210);
        assert(Sim.Pairs().RepeatsLeft() == 6 && !Sim.Pairs().Available(PairDrift));
        assert(!Sim.CollectPair(Sim.Revision()) && !Sim.StartPair(PairDrift, Sim.Revision()));
        assert(Sim.Snapshot() == Receipt && Sim.StartPair(PairCedar, Sim.Revision()));
        Sim.Advance(60.f);
        assert(Sim.CollectPair(Sim.Revision()));
        Reload(Sim);
        assert(!Sim.Pairs().Available(PairDrift) && Sim.Pairs().RepeatsLeft() == 5);
    }
}

enum class ShopAt { Never, BeforeCheckout, AfterFirst, AfterSecond, Workshop };

static void TestNewCampaign(ShopAt Shop)
{
    // Expected amounts are independent of the live price and reserve formulas.
    const int Memory[] = {4, 8, 16, 24, 32};
    const int Chips[] = {2, 4, 4, 6, 8};
    const int Scores[] = {8400, 11200, 18450, 20160, 21010};
    const int Goals[] = {8000, 11000, 18000, 20000, 21000};
    const int Costs[] = {105, 135, 512, 556, 600};
    const int Receipts[] = {149, 199, 660, 740, 770};
    const int Cash[] = {750, 794, 858, 1006, 1190, 1360};
    const int Reserved[] = {404, 448, 512, 556, 600, 0};
    const bool Legacy = Shop != ShopAt::Workshop;
    auto Sim = FCompanySimulation::NewCompany(Legacy);
    Reload(Sim);
    assert(Sim.Starter() && Sim.JobCount() == 5 && Sim.JobIndex() == 0);
    auto Personal = Sim.Brand();
    Label(Personal.Company, "First Workshop");
    Label(Personal.Models[0], "First Light");
    Personal.Stripe[0] = 2;
    assert(Sim.SetBrand(Personal, Sim.Revision()));
    assert(!Sim.FirstApproved() && !Sim.OriginalSeller()[0]);
    const bool UnknownIssuer = Shop == ShopAt::BeforeCheckout;
    int Spent = 0;
    if (!Legacy)
    {
        for (int I = 0; I < EquipmentCount; ++I) assert(Sim.PurchaseEquipment(I, Sim.Revision()));
        Spent = 210;
    }
    if (Shop == ShopAt::BeforeCheckout)
    {
        SpendStarterBudget(Sim);
        Spent = 346;
    }
    for (int Job = 0; Job < 5; ++Job)
    {
        const int Tier = Job < 2 ? Job : Job - 2;
        assert(Sim.JobIndex() == Job && Sim.Tier() == Tier && Sim.Starter() == (Job < 2));
        assert(Sim.FamilySize() == (Job < 2 ? 2 : 3) && Sim.GetOrder().Lab.Selection() == Tier);
        assert(Sim.GetOrder().Lab.Board().MemoryGB == Memory[Job] && Sim.RequiredScore() == Goals[Job]);
        assert(Sim.PartsCost() == Costs[Job] && Sim.ProjectedProfit(Tier) == Receipts[Job] - Costs[Job]);
        assert(Sim.Required(MemoryItem) == Chips[Job] && Sim.Pieces() == Chips[Job] + 4);
        assert(Sim.Cash() == Cash[Job] - Spent && Sim.PartsReserve() == Reserved[Job]);
        assert(Sim.GroceryBudget() == Cash[Job] - Spent - Reserved[Job]);
        assert(!Sim.PairUnlocked() && !Sim.StartPair(PairJon, Sim.Revision()));
        assert(!Sim.GetOrder().HasReference() && !Sim.HasResult() && Sim.CartTotal() == 0);
        if (Job == 1)
        {
            Label(Personal.Models[1], "Second Wind");
            Personal.Stripe[1] = 4;
            assert(Sim.SetBrand(Personal, Sim.Revision()));
        }
        if (Job == 2)
        {
            auto Retail = FProductIdentity{};
            Label(Retail.Company, "Harbour North");
            assert(Sim.Brand() == Retail && Sim.Snapshot().GamerBrand == Personal);
        }

        for (int I = 0; I < PartCount; ++I)
            assert(Sim.ChangeCart(I, I == MemoryItem ? Chips[Job] - 1 : 1, Sim.Revision()));
        Reload(Sim);
        const auto Partial = Sim.Snapshot();
        const unsigned Before = Sim.Revision();
        assert(!Sim.CartReady() && !Sim.Checkout(Before) && !Sim.ChangeCart(MemoryItem, 2, Before));
        assert(Sim.Revision() == Before && Sim.Snapshot() == Partial);
        auto Invalid = Partial;
        Invalid.Cart[MemoryItem] = Chips[Job] + 1;
        assert(!Sim.Restore(Invalid) && Sim.Snapshot() == Partial);
        assert(Sim.ChangeCart(MemoryItem, 1, Before) && Sim.CartTotal() == Costs[Job]);
        assert(Sim.CartReady() && !Sim.Checkout(Before) && Sim.Checkout(Sim.Revision()));
        assert(!Sim.Checkout(Sim.Revision()) && Sim.PartsReserve() == Reserved[Job] - Costs[Job]);
        if ((Shop == ShopAt::AfterFirst && Job == 0) || (Shop == ShopAt::AfterSecond && Job == 1))
        {
            SpendStarterBudget(Sim);
            Spent = 346;
        }
        const int PaidForParts = Cash[Job] - Spent - Costs[Job];
        assert(Sim.Cash() == PaidForParts && Sim.GroceryBudget() == Cash[Job] - Spent - Reserved[Job]);
        Sim.Advance(6.f);
        Reload(Sim);
        assert(Sim.Kit() == EKit::Ordered && Sim.DeliverySecondsLeft() == 9.);
        Sim.Advance(9.f);
        if (Sim.GroceriesOrdered()) assert(Sim.CollectGroceries(Sim.Revision()));
        for (int I = 0; I < PartCount; ++I) assert(Sim.UnpackOne(Sim.Revision()));
        assert(Sim.UnpackedCount() == Sim.Pieces() && Sim.TakeKit(Sim.Revision()) && Sim.SetDown(Sim.Revision()));
        assert(!Sim.Select(Tier + 1, Sim.Revision()));
        for (int I = 0; I < Chips[Job] + 3; ++I) assert(Sim.FitNext(Sim.Revision()));
        assert(Sim.ChipsFitted() == Chips[Job] && Sim.StartBenchmark(Sim.Revision()));
        Sim.Advance(12.f);
        assert(Sim.MeetsSpec() && Sim.GetOrder().Lab.LastScore() == Scores[Job] && Sim.Mount(Sim.Revision()));
        Reload(Sim);
        assert(Sim.GetOrder().Reference().MemoryGB == Memory[Job] && Sim.LiftCard(Sim.Revision()));
        if (Job == 0)
        {
            const auto Carrying = Sim.Snapshot();
            auto Forged = Carrying;
            Label(Forged.FirstSeller, "Too Early");
            assert(!Sim.Restore(Forged) && !Sim.PackCard(Sim.Revision() - 1) && Sim.Snapshot() == Carrying);
        }
        assert(Sim.PackCard(Sim.Revision()));
        if (Job>0)
        {
            auto Renamed=Sim;
            auto Rebrand=Renamed.Brand();
            auto Distinct=Sim.Snapshot();
            for (int Index=0;Index<Job;++Index) Distinct.LaterSellers[Index][0]=char('A'+Index);
            assert(Renamed.Restore(Distinct));
            Reload(Renamed);
            for (int Index=0;Index<=Tier;++Index)
            {
                const int Serial=Job-Tier+Index;
                if(Serial) assert(Renamed.EditionSeller(Index)[0]=='A'+Serial-1);
            }
            Renamed=Sim;
            Label(Rebrand.Company,"Cecil Circuits");
            assert(Renamed.SetBrand(Rebrand,Renamed.Revision()));
            Reload(Renamed);
            assert(std::strcmp(Renamed.EditionSeller(Tier),"Harbour North")==0);
            auto Forged=Renamed.Snapshot();
            Forged.LaterSellers[Job-1][0]='/';
            assert(!Renamed.Restore(Forged));
            auto Prior=Renamed.Snapshot();
            std::fill_n(Prior.LaterSellers[Job-1],21,'\0');
            assert(Renamed.Restore(Prior) && !Renamed.EditionSeller(Tier)[0]);
        }
        assert(!Sim.PackCard(Sim.Revision()));
        if (Job == 0)
        {
            assert(std::strcmp(Sim.OriginalSeller(), "First Workshop") == 0 && !Sim.FirstApproved());
            Label(Personal.Company, "Harbour North");
            assert(Sim.SetBrand(Personal, Sim.Revision()) && !Sim.PackCard(Sim.Revision()));
            Reload(Sim);
            assert(std::strcmp(Sim.OriginalSeller(), "First Workshop") == 0);
            assert(std::strcmp(Sim.EditionSeller(0), "First Workshop") == 0);
            if (UnknownIssuer)
            {
                auto OldPack = Sim.Snapshot();
                std::fill_n(OldPack.FirstSeller, 21, '\0');
                assert(Sim.Restore(OldPack));
            }
        }
        assert(Sim.PrintLabel(Sim.Revision()) && Sim.TakeLabel(Sim.Revision()));
        assert(Sim.ApplyLabel(Sim.Revision()) && Sim.TakeParcel(Sim.Revision()) && Sim.StageBox(Sim.Revision()));
        assert(Sim.SchedulePickup(Sim.Revision()));
        Sim.Advance(9.75f);
        Reload(Sim);
        assert(Sim.Cash() == PaidForParts && Sim.PickupSecondsLeft() == .25);
        Sim.Advance(.25f);
        assert(Sim.Cash() == PaidForParts + Receipts[Job] && Sim.PartsReserve() == Reserved[Job + 1]);
        assert(Sim.GetOrder().ShippedBoard().MemoryGB == Memory[Job] && !Sim.SchedulePickup(Sim.Revision()));
        Sim.Advance(119.75f);
        Reload(Sim);
        assert(Sim.FirstApproved() == (Job > 0));
        assert(Sim.LatestApproval().GB==(Job ? Memory[Job-1] : 0));
        assert(!Sim.AtDestination() && !Sim.BeginNextOrder(Sim.Revision()) && !Sim.StartPair(PairJon, Sim.Revision()));
        Sim.Advance(.25f);
        assert(Sim.AtDestination() && Sim.CanBeginNextOrder() == (Job < 4) && Sim.PairUnlocked() == (Job == 4));
        const auto Report=Sim.LatestApproval();
        assert(Report.GB==Memory[Job] && Report.Score==Sim.JobBoard(Job).Score);
        assert(std::abs(Report.ApprovedAt-Sim.ElapsedSeconds())<.00001);
        assert(std::strcmp(Report.Seller,Job ? "Harbour North" : UnknownIssuer ? "" : "First Workshop")==0);
        const auto Sold=Sim.Brand();
        assert(Sim.BeginNextOrder(Sim.Revision()) == (Job < 4));
        Reload(Sim);
        assert(Sim.FirstApproved() && Sim.FirstEdition() == Personal);
        assert(std::strcmp(Sim.OriginalSeller(), UnknownIssuer ? "" : "First Workshop") == 0);
        const auto Reopened=Sim.LatestApproval();
        assert(Reopened.GB==Memory[Job] && Reopened.Stripe==Sold.Stripe[Tier] &&
            std::strcmp(Reopened.Model,Sold.Models[Tier])==0 && Reopened.ApprovedAt==Report.ApprovedAt);
        const bool RetailAfterGraduation=Sim.JobCount()==5 && Sim.JobIndex()>=2;
        assert(std::strcmp(Sim.EditionSeller(0), RetailAfterGraduation ? "Harbour North" : Sim.OriginalSeller())==0);
        assert(std::strcmp(Sim.EditionSeller(1), "Harbour North")==0);
    }

    assert(Sim.ElapsedSeconds() == 785. && Sim.Cash() == 1360 - Spent && Sim.PartsReserve() == 0);
    assert(Sim.Snapshot().GamerBrand == Personal);
    if (!Legacy) TestWorkshopOffers(Sim);
    for (int Route : {PairCedar, PairDrift, PairJon})
    {
        auto Branch = Sim;
        const bool Funded = Route != PairDrift || Spent <= 220;
        assert(Branch.StartPair(Route, Branch.Revision()) == Funded);
        if (!Funded) { assert(Branch.Snapshot() == Sim.Snapshot()); continue; }
        Reload(Branch);
        Branch.Advance(60.f);
        assert(Branch.CollectPair(Branch.Revision()) && !Branch.CollectPair(Branch.Revision()));
        assert(Branch.Cash() == Sim.Cash() + (Route == PairCedar ? 214 : Route == PairDrift ? 260 : 164));
        Reload(Branch);
    }
    assert(Sim.Replay(Sim.Revision()) && Sim.Snapshot() == FCompanySimulation::NewCompany(Legacy).Snapshot());
}

int main()
{
    for (auto Shop : {ShopAt::Never, ShopAt::BeforeCheckout, ShopAt::AfterFirst, ShopAt::AfterSecond, ShopAt::Workshop})
        TestNewCampaign(Shop);
    const auto Approved = FinishMaya(false);
    const auto WithPantry = FinishMaya(true);
    TestClocks(WithPantry);
    TestRecovery(Approved);
    TestInvalidSaves(Approved);
    TestHistory(Approved, false);
    TestHistory(Approved, true);
    TestSharedDeadlines(WithPantry);
    std::puts("PASS - founder identity, Maya referrals, pair pickup at 6 rates, $0 recovery, invalid saves and 268 rolling-history jobs.");
}
