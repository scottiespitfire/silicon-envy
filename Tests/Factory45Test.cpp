#include "StudioCompany43.h"
#include "ArrivalLedger.h"
using namespace StudioTests;
int main()
{
    using L=FLine45;
    auto S=Graduate();
    assert(!S.Act45(L::Buy,1,S.Revision()));
    assert(S.Buy43(1,S.Revision()) && S.Lease44(S.Revision()));
    assert(S.Buy43(0,S.Revision()) && S.Hire44(S.Revision()));
    Pair(S,PairJon);
    assert(S.Buy43(2,S.Revision()));
    for(int I=0;I<6;++I) Pair(S,PairJon);
    const auto Begin=S.Cash();
    FLedger36 Ledger;
    auto Commit=[&](int Action,int Arg){
        const auto Before=S.Snapshot();
        const auto Prev=S.Revision();
        assert(S.Act45(Action,Arg,Prev) && !S.Act45(Action,Arg,Prev));
        Ledger.Capture(Before,S.Snapshot(),5);
        assert(Ledger.Valid(S.Snapshot(),5));
        Reopen(S);
    };
    int Expected=0, Paid[4]{}, Fees[4]{};
    assert(!S.Line45().ProfitFor(-1) && !S.Line45().WagesFor(4));
    for(int Wave=0;Wave<4;++Wave)
    {
        if(Wave==1)
        {
            assert(S.Choose42(1,S.Revision()) && S.Prove42(1,0,S.Revision()) &&
                   S.Prove42(1,1,S.Revision()) && S.Release42(1,S.Revision()));
        }
        for(int I=0; I<4;++I)
        {
            const int Qty=L::Qty(I);
            Commit(L::Buy,Qty); Commit(L::Start,I);
            assert(!S.Act45(L::Ship,0,S.Revision()));
            if(Wave==0)
            {
                Commit(L::Assemble,0); S.Advance(60); Commit(L::Test,0);
            }
            else Commit(L::Delegate,0);
            S.Advance(60); Commit(L::Ship,0);
            assert(!S.Act45(L::Collect,0,S.Revision()));
            S.Advance(60); Commit(L::Collect,0);
            Expected+=(L::UnitPrice(I,Wave>0?1:0)-105-(Wave>0?12:0))*Qty;
            Paid[I]+=Qty*(L::UnitPrice(I,0)+(Wave ? 4 : 0))+(Wave && I==1 ? 16 : 0);
            Fees[I]+=Qty*(Wave ? 12 : 0);
            int All=0;
            for(int J=0;J<4;++J)
            {
                auto& Line=S.Line45();
                assert(Line.ReceiptsFor(J)==Paid[J] && Line.WagesFor(J)==Fees[J]);
                assert(Line.ProfitFor(J)==Paid[J]-105*L::Qty(J)*(Wave+int(J<=I))-Fees[J]);
                All+=Line.ProfitFor(J);
            }
            assert(All==Expected);
            assert(!S.Act45(L::Collect,0,S.Revision()) && S.Cash()==Begin+Expected);
        }
    }
    assert(S.Line45().Units()==60 && S.Line45().Orders()==16 && S.Line45().Wages()==540);
    auto Bad=S.Snapshot();
    Bad.Line45.Assisted[1]=1000; assert(!S.Restore(Bad));
    Bad=S.Snapshot(); ++Bad.Cash; assert(!S.Restore(Bad));
    std::puts("FACTORY45_PASS");
}
