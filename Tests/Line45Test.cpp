// In-memory only. The company wrapper checks the player's revision, then
// applies precisely the delta of Net(), as this disposable ledger does.
#include <cassert>
#include <climits>
#include <cstdio>
#include <cstring>
#include <limits>
#include <initializer_list>
#include "Line45.h"

namespace
{
    using Line=Vectra::FLine45;
    using Context=Line::FContext;

    struct Archive
    {
        unsigned char Bytes[Line::Bytes]{};
        int Pos=0, Limit=Line::Bytes;
        bool Reading=false, Error=false;
        template<class T> Archive& operator<<(T& Value)
        {
            const int Size=int(sizeof(T));
            if(Pos>Limit-Size) Error=true;
            if(Error) return *this;
            if(Reading) std::memcpy(&Value,Bytes+Pos,sizeof(T));
            else std::memcpy(Bytes+Pos,&Value,sizeof(T));
            Pos+=Size;
            return *this;
        }
        bool IsError() const {return Error;}
    };

    struct Shop
    {
        Line L;
        Context C{true,8,0,true,7,90.,10000};

        void Reload()
        {
            Archive A;
            assert(L.Fields(A) && A.Pos==Line::Bytes && L.Valid(C));
            A.Reading=true;
            A.Pos=0;
            Line Loaded;
            assert(Loaded.Fields(A) && Loaded==L && Loaded.Valid(C));
            L=Loaded;
            A.Pos=0;
            --A.Limit;
            Line Incomplete;
            assert(!Incomplete.Fields(A) && Incomplete==Line{});
        }
        void Reject(int Action,int Arg=0)
        {
            const Line Before=L;
            assert(!L.Can(Action,Arg,C) && !L.Act(Action,Arg,C) && L==Before);
        }
        void Do(int Action,int Arg=0)
        {
            const Line Before=L;
            assert(L.Can(Action,Arg,C) && L==Before && L.Act(Action,Arg,C));
            C.Budget+=L.Net()-Before.Net();
            assert(C.Budget==10000+L.Net() && C.Budget>=0);
            assert(L.Net()==L.Revenue()-L.Costs()-L.Wages()-L.InProgress());
            Reload();
        }
        void Wait(int Until)
        {
            const double Left=L.Left(C.Now);
            assert(Left>0.);
            C.Now+=Left;
            assert(L.Stage(C.Now)==Until);
            Reload();
        }
        void Finish()
        {
            Do(Line::Ship);
            Reject(Line::Ship);
            Reject(Line::Collect);
            Wait(Line::Delivered);
            const int Sale=L.Sale(), Before=C.Budget;
            assert(Sale>0);
            Do(Line::Collect);
            assert(L.Stage(C.Now)==Line::Idle && C.Budget==Before+Sale);
            Reject(Line::Collect);
        }
    };

    void Manual()
    {
        Shop S;
        S.C={false,1,0,false,0,0.,10000};
        assert(S.L.Valid(S.C));
        S.Reject(Line::Buy,1);
        S.C.Leased=true;
        S.Reject(Line::Buy,2);
        S.Reject(Line::Buy,INT_MAX);
        S.Reject(Line::Buy,0);
        S.Reject(Line::Sell,INT_MIN);
        S.Reject(Line::Start,INT_MAX);
        S.Reject(-1);
        S.Reject(INT_MAX);
        S.C.Budget=104;
        S.Reject(Line::Buy,1);
        S.C.Budget=10000;
        S.Do(Line::Buy,1);
        S.Reject(Line::Buy,1);
        S.Reject(Line::Start,1);
        S.Do(Line::Start,0);
        assert(!S.L.Stock && !S.L.Costs() && S.L.InProgress()==105 && S.L.Sale()==149);
        S.Reject(Line::Sell,1);
        S.Reject(Line::Start,0);
        S.Reject(Line::Delegate);
        S.Reject(Line::Test);
        S.Reject(Line::Ship);
        S.Do(Line::Assemble);
        S.Reject(Line::Assemble);
        S.C.Now+=S.L.AssemblySeconds()-.25;
        assert(S.L.Left(S.C.Now)==.25);
        S.Reject(Line::Test);
        S.C.Now+=200.;
        assert(S.L.Stage(S.C.Now)==Line::Built && !S.L.Left(S.C.Now));
        S.Reject(Line::Ship);
        S.Do(Line::Test);
        S.Reject(Line::Test);
        S.Wait(Line::Tested);
        S.C.Now+=200.;
        S.Reject(Line::Collect);
        S.Finish();
        assert(S.L.Orders()==1 && S.L.Units()==1 && S.L.Costs()==105 && !S.L.Wages());
        assert(S.L.Revenue()==149 && S.L.Net()==44 && !S.L.InProgress());
        S.Do(Line::Buy,1);
        S.Reject(Line::Start,0);
        S.Do(Line::Sell,1);
        assert(S.L.Net()==44);
    }

    void InventoryAndStaff()
    {
        Shop S;
        S.C.Cap=4;
        S.C.Equipment=3;
        S.Do(Line::Buy,3);
        S.Do(Line::Sell,2);
        assert(S.L.Stock==1 && S.L.Net()==-105);
        S.Reject(Line::Start,2);
        S.Do(Line::Buy,3);
        S.Do(Line::Start,2);
        S.C.Budget=47;
        S.Reject(Line::Delegate);
        S.C.Budget=10000+S.L.Net();
        S.Do(Line::Delegate);
        S.Reject(Line::Delegate);
        assert(S.L.Wages()==48 && S.L.InProgress()==420 && S.L.Net()==-468);
        const auto OriginalTime=S.L.AssemblySeconds();
        S.C.Cap=8;
        S.C.Equipment=7;
        S.C.Research=2; // Neither equipment nor the proof rewrites an order in flight.
        assert(S.L.AssemblySeconds()==OriginalTime && Line::AssemblySeconds(2,7)<OriginalTime);
        assert(Line::TestSeconds(2,2)<Line::TestSeconds(2,0));
        S.Do(Line::Buy,2);
        S.Reject(Line::Sell,3);
        S.Wait(Line::Testing);
        S.Reject(Line::Test);
        S.Reject(Line::Ship);
        S.C.Now+=10000.;
        assert(S.L.Stage(S.C.Now)==Line::Tested && !S.L.Revenue() && S.L.Wages()==48);
        S.Finish();
        assert(S.L.Revenue()==608 && S.L.Net()==-70 && S.L.InProgress()==210);
        S.Do(Line::Start,1);
        assert(S.L.Design==2 && S.L.Sale()==322 && S.L.Revenue()==608);
        S.Do(Line::Delegate);
        S.Wait(Line::Testing);
        S.Wait(Line::Tested);
        S.Finish();
        assert(S.L.Wages()==72 && S.L.Revenue()==930 && S.L.Net()==228);
        S.C.Sam=false;
        assert(!S.L.Valid(S.C));
        S.C.Sam=true;
        S.C.Research=3;
        assert(!S.L.Valid(S.C));
    }

    void Rounds(int Design)
    {
        Shop S;
        S.C.Research=Design;
        for(int Round=1;Round<=2;++Round)
        {
            for(int I : {2,0,3,1})
            {
                S.Do(Line::Buy,Line::Qty(I));
                S.Do(Line::Start,I);
                S.Do(Line::Delegate);
                S.C.Now+=200.;
                S.Finish();
            }
            assert(!S.L.Done && S.L.Rounds==Round && S.L.Orders()==Round*4 && S.L.Units()==Round*15);
            assert(S.L.Wages()==180*Round && S.L.Net()==(Design ? 560 : 484)*Round);
        }
    }

    void BadState()
    {
        Shop S;
        S.Do(Line::Buy,1);
        S.Do(Line::Start,0);
        S.Do(Line::Delegate);
        Line Bad=S.L;
        Bad.Phase=Line::Testing;
        assert(!Bad.Valid(S.C));
        Bad=S.L;
        Bad.Done=1;
        assert(!Bad.Valid(S.C));
        Bad=S.L;
        Bad.Active=INT_MIN;
        assert(!Bad.Valid(S.C));
        Bad=S.L;
        Bad.Started=std::numeric_limits<double>::quiet_NaN();
        assert(!Bad.Valid(S.C));
        Bad=S.L;
        Bad.Assisted[3]=1;
        assert(!Bad.Valid(S.C));
        Bad=S.L;
        Bad.PriorDone=1;
        assert(!Bad.Valid(S.C));
        S.C.Now=89.;
        S.Reject(Line::Ship);
        S.C.Now=std::numeric_limits<double>::infinity();
        S.Reject(Line::Ship);
        S.C.Now=1.e9;
        S.Do(Line::Ship);
        S.Wait(Line::Delivered);
        S.C.Budget=INT_MAX;
        S.Reject(Line::Collect);
        Line Limit;
        Limit.Rounds=Line::MaxRounds;
        Limit.PaidAt=S.C.Now;
        assert(Limit.Valid(S.C) && Limit.Units()==150000 && !Limit.Can(Line::Buy,1,S.C));
        ++Limit.Rounds;
        assert(!Limit.Valid(S.C));
    }
}

int main()
{
    Manual();
    InventoryAndStaff();
    for(int Design=0;Design<=3;++Design) Rounds(Design);
    BadState();
    std::puts("LINE45_PASS");
}
