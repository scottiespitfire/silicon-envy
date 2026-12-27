#include "StudioCompany43.h"
using namespace StudioTests;
int main()
{
    auto A=Graduate(1);
    assert(!A.Buy43(0,A.Revision()) && !A.Buy43(1,A.Revision()));
    auto B=Graduate(2);
    assert(!B.CanBuy43(1) && B.CanBuy43(0));
    const int Initial=B.Cash();
    assert(B.Buy43(0,B.Revision()) && B.Cash()==Initial-165 && B.Expansion43().Capacity()==2);
    assert(!B.Buy43(0,B.Revision()) && !B.Buy43(2,B.Revision()));
    assert(B.BeginNextOrder(B.Revision()) && B.GroceryBudget()>=0 && B.Expansion43().Has(0));
    Reopen(B);
    auto S=Graduate();
    const auto Old=S.Revision();
    assert(S.Buy43(1,Old) && !S.Buy43(0,Old));
    assert(S.Buy43(0,S.Revision()) && S.Expansion43().Capacity()==4 && !S.CanBuy43(2));
    Reopen(S);
    Pair(S,PairJon);
    assert(S.Buy43(2,S.Revision()) && S.Expansion43().Capacity()==8);
    assert(S.Expansion43().Cost()==885);
    Reopen(S);
    auto Bad=S.Snapshot();
    Bad.Expansion43.Mask=4;
    assert(!B.Restore(Bad));
    auto Low=Graduate(2);
    const int Drain=Low.GroceryBudget()/5*5;
    assert(Low.PayLease(Drain,Low.Revision()) && !Low.CanBuy43(0) && !Low.Buy43(0,Low.Revision()));
    Reopen(Low);
    std::puts("EXPANSION43_PASS");
}
