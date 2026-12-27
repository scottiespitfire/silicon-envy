#include "StudioCompany43.h"
using namespace StudioTests;
int main()
{
    auto S=Graduate();
    assert(!S.Lease44(S.Revision()) && !S.Hire44(S.Revision()));
    assert(S.Buy43(1,S.Revision()));
    assert(S.StartPair(PairJon,S.Revision()) && !S.Lease44(S.Revision()));
    S.Advance(61);
    assert(S.CollectPair(S.Revision()));
    const int Opening=S.Cash();
    auto V=S.Revision();
    assert(S.Lease44(V) && !S.Lease44(S.Revision()) && !S.Hire44(V));
    assert(S.Quote44(PairJon,true).Credit==164 && S.Quote44(PairJon).Credit==214);
    assert(S.Quote44(PairCedar).Upfront==926 && S.Quote44(PairDrift).Upfront==1090);
    assert(S.Hire44(S.Revision()) && !S.Hire44(S.Revision()) && S.Cash()==Opening-185);
    Reopen(S);
    Pair(S,PairJon);
    assert(S.Cash()==Opening+29 && S.SavedPairs44()==1 && !S.CollectPair(S.Revision()));
    Pair(S,PairCedar);
    assert(S.Cash()==Opening+293 && S.SavedPairs44()==2);
    auto Bad=S.Snapshot();
    Bad.Team44.AtMove=0;
    assert(!S.Restore(Bad));
    Bad=S.Snapshot(); Bad.Team44.Leased=0; assert(!S.Restore(Bad));
    std::puts("TEAM44_PASS");
}
