#ifdef NDEBUG
#undef NDEBUG
#endif
#include "CompanySimulation.h"
#include <cassert>
#include <climits>
#include <cstdio>
#include <initializer_list>

using namespace Vectra;

static void Reload(FCompanySimulation& S)
{
    const auto File=S.Snapshot();
    const unsigned Before=S.Revision();
    assert(S.Statement().Balance==S.Cash());
    assert(S.HouseholdSpentAt(S.ValueCount()-1)==S.Statement().Household);
    assert(S.Restore(File) && S.Revision()!=Before && S.Snapshot()==File);
    assert(S.SecondSpinSpent()==File.SecondSpin && S.Statement().Balance==S.Cash());
}

static void Decline(FCompanySimulation& S,int Price,unsigned Expected)
{
    const auto File=S.Snapshot();
    const unsigned Before=S.Revision();
    assert(!S.BuySecondSpin(Price,Expected) && S.Snapshot()==File && S.Revision()==Before);
}

static void Reject(FCompanySimulation& S,const FCompanySnapshot& File)
{
    const auto Before=S.Snapshot();
    const unsigned Old=S.Revision();
    assert(!S.Restore(File) && S.Snapshot()==Before && S.Revision()==Old);
}

static void Rotation()
{
    for(int Day=0;Day<4;++Day)
    {
        auto S=FCompanySimulation::NewCompany();
        if (Day)
        {
            S.Advance(2570.5f+4320.f*(Day-1)); // First local midnight, starting at 09:43.
            const int Old=S.SecondSpinPrice();
            assert(Old==9+3*(Day-1));
            S.Advance(.5f);
            Decline(S,Old,S.Revision());
        }
        const int Price=9+3*(Day%3);
        assert(S.SecondSpinPrice()==Price && !S.SecondSpinSpent() && S.GroceryBudget()==136);
        for (int Bad : {INT_MIN,-1,0,5,10,INT_MAX}) Decline(S,Bad,S.Revision());
        const unsigned Old=S.Revision();
        assert(S.ChangeGrocery(GoodCoffee,1,Old));
        Decline(S,Price,Old);
        const auto Before=S.Snapshot();
        const unsigned Stamp=S.Revision();
        assert(S.BuySecondSpin(Price,Stamp) && S.Revision()==Stamp+1);
        assert(S.Cash()==750-Price && S.GroceryBudget()==136-Price && S.CompanyValue()==S.Cash());
        assert(S.ValueCount()==2 && S.CompanyValueAt(1)==750-Price && S.ValueTimeAt(1)==S.ElapsedSeconds());
        assert(S.Snapshot().Household==Before.Household && S.Statement().Household==Price);
        Decline(S,Price,Stamp);
        S.Advance(4320.f);
        Reload(S);
        Decline(S,S.SecondSpinPrice(),S.Revision());
        assert(S.SecondSpinSpent()==Price);
        auto Bad=S.Snapshot();
        Bad.History.Time[1]+=4320.; // A real price, but wrong for that day.
        Reject(S,Bad);
        for (int Invalid : {INT_MIN,0,1,11,INT_MAX})
        {
            Bad=S.Snapshot();
            Bad.SecondSpin=Invalid;
            Reject(S,Bad);
        }
        Bad=S.Snapshot();
        Bad.Cash+=Price;
        Reject(S,Bad);
        Bad=S.Snapshot();
        Bad.History.Spent[1]=INT_MAX;
        Reject(S,Bad);
    }
}

static void Budget()
{
    auto S=FCompanySimulation::NewCompany();
    assert(S.ChangeGrocery(GoodHouseplant,6,S.Revision()) && S.ChangeGrocery(GoodCatFood,5,S.Revision()));
    assert(S.BuyGroceries(S.Revision()) && S.GroceryBudget()==8);
    Decline(S,9,S.Revision());
    Reload(S);
    S=FCompanySimulation::NewCompany();
    assert(S.ChangeGrocery(GoodHouseplant,6,S.Revision()) && S.ChangeGrocery(GoodCatFood,4,S.Revision()) &&
        S.ChangeGrocery(GoodRamen,1,S.Revision()) && S.BuyGroceries(S.Revision()) && S.GroceryBudget()==9);
    assert(S.BuySecondSpin(9,S.Revision()) && S.GroceryBudget()==0);
    for(int Item=0;Item<EquipmentCount;++Item) assert(S.PurchaseEquipment(Item,S.Revision()));
    assert(S.Cash()==404 && S.BuyKit(S.Revision()) && S.GroceryBudget()==0);
    Reload(S);
}

static void ConcurrentOrders()
{
    for (int LampFirst : {0,1})
    {
        FCompanySimulation S;
        if (LampFirst) assert(S.BuySecondSpin(9,S.Revision()));
        assert(S.ChangeGrocery(GoodRamen,3,S.Revision()) && S.BuyGroceries(S.Revision()));
        S.Advance(4.f);
        if (!LampFirst) assert(S.BuySecondSpin(9,S.Revision()));
        Reload(S);
        assert(S.GrocerySecondsLeft()==11. && S.GroceryPending(GoodRamen)==3 && S.Cash()==732);
        auto Bad=S.Snapshot();
        Bad.Household.OrderedAt=1.;
        Reject(S,Bad);
        S.Advance(11.f);
        assert(S.CollectGroceries(S.Revision()) && S.Stock(GoodRamen)==5);
        Reload(S);
    }
    FCompanySimulation S;
    assert(S.ChangeGrocery(GoodRamen,1,S.Revision()) && S.BuyGroceries(S.Revision()));
    S.Advance(15.f);
    assert(S.CollectGroceries(S.Revision()) && S.BuySecondSpin(9,S.Revision()));
    Reload(S);
    assert(S.ChangeGrocery(GoodCoffee,1,S.Revision()) && S.BuyGroceries(S.Revision()));
    Reload(S);
    auto Bad=S.Snapshot();
    Bad.History.Time[1]=1.; // Two grocery orders less than 15 seconds apart.
    Reject(S,Bad);
}

static void Bench(FCompanySimulation& S)
{
    assert(S.BuyKit(S.Revision()));
    S.Advance(15.f);
    assert(S.Unpack(S.Revision()) && S.TakeKit(S.Revision()) && S.SetDown(S.Revision()));
    while(!S.Assembled()) assert(S.FitNext(S.Revision()));
    assert(S.StartBenchmark(S.Revision()));
    S.Advance(12.f);
    assert(S.MeetsSpec());
}

static void LongHistory()
{
    // A pending $9 basket is not the $9 lamp. Keep the exact bill for
    // both, even if the board is refitted repeatedly before the van arrives.
    FCompanySimulation Busy;
    Bench(Busy);
    assert(Busy.ChangeGrocery(GoodRamen,3,Busy.Revision()) && Busy.BuyGroceries(Busy.Revision()));
    Reload(Busy);
    assert(!Busy.SecondSpinSpent());
    Busy.Advance(1.f);
    assert(Busy.UndoFit(Busy.Revision()) && Busy.BuySecondSpin(9,Busy.Revision()));
    for(int I=0;I<64;++I)
    {
        assert(Busy.FitNext(Busy.Revision()) && Busy.UndoFit(Busy.Revision()));
        Reload(Busy);
    }
    assert(Busy.GrocerySecondsLeft()==14. && Busy.SecondSpinSpent()==9);
    Busy.Advance(14.f);
    assert(Busy.CollectGroceries(Busy.Revision()) && Busy.Statement().Household==18);
    Reload(Busy);

    for(int When : {0,11,31,55})
    {
        FCompanySimulation S;
        Bench(S);
        for(int I=0;I<60;++I)
        {
            if (I<20) assert(S.UndoFit(S.Revision()));
            assert(S.ChangeGrocery(GoodRamen,1,S.Revision()) && S.BuyGroceries(S.Revision()));
            if (I==When) assert(S.BuySecondSpin(9,S.Revision()));
            Reload(S);
            if (I<20)
            {
                assert(S.FitNext(S.Revision()) && !S.MeetsSpec());
                assert(S.StartBenchmark(S.Revision()));
                S.Advance(S.BenchmarkSeconds);
                assert(S.MeetsSpec());
                S.Advance(3.f);
            }
            else S.Advance(15.f);
            assert(S.CollectGroceries(S.Revision()));
            Reload(S);
        }
        assert(S.ValueCount()==FCompanyHistory::Capacity && S.Statement().Household==189);
    }
}

static void Campaign()
{
    auto S=FCompanySimulation::NewCompany();
    for(int Item=0;Item<EquipmentCount;++Item) assert(S.PurchaseEquipment(Item,S.Revision()));
    for(int I=0;I<5;++I)
    {
        Bench(S);
        assert(S.LiftCard(S.Revision()) && S.PackCard(S.Revision()) && S.PrintLabel(S.Revision()) &&
            S.TakeLabel(S.Revision()) && S.ApplyLabel(S.Revision()) && S.TakeParcel(S.Revision()) &&
            S.StageBox(S.Revision()) && S.SchedulePickup(S.Revision()));
        S.Advance(10.f);
        S.Advance(30.f);
        if (!I) assert(S.BuySecondSpin(9,S.Revision()));
        Reload(S);
        assert(S.TransitSeconds()==30. && S.SecondSpinSpent()==9);
        S.Advance(90.f);
        if (I<4) assert(S.BeginNextOrder(S.Revision()));
        Reload(S);
    }
    assert(S.ChangeGrocery(GoodCoffee,1,S.Revision()) && S.BuyGroceries(S.Revision()));
    for(int I=0;I<40;++I)
    {
        assert(S.StartPair(PairJon,S.Revision()));
        S.Advance(float(FPairOrders::Duration));
        assert(S.CollectPair(S.Revision()));
        Reload(S);
    }
    assert(S.GroceriesAtDoor() && S.CollectGroceries(S.Revision()) && S.Statement().Household==15);
    assert(S.Replay(S.Revision()) && S.Snapshot()==FCompanySimulation::NewCompany().Snapshot());
}

int main()
{
    Rotation();
    Budget();
    ConcurrentOrders();
    LongHistory();
    Campaign();
    std::puts("SecondSpin: rotation, reserve, ledger, groceries, history and campaign passed");
}
