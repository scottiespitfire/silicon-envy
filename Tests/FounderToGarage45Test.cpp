// One uninterrupted company. No legacy workshop, money injection, state
// substitution or save load in the campaign. Restore only into a scratch copy.
#include "StudioCompany43.h"
using namespace StudioTests;
using L45=FLine45;

static void Audit45(const Sim& S)
{
    const auto State=S.Snapshot();
    Sim Verification;
    assert(Verification.Restore(State) && Verification.Snapshot()==State);
    assert(Verification.Statement().Balance==S.Cash() && S.GroceryBudget()>=0);
}

static void Campaign45(int Research,bool Delegate)
{
    auto S=Sim::NewCompany();
    assert(!S.Equipment().Mask && S.Cash()==750 && !S.CanBuy43(1) && !S.CanLease44());
    for(int Item=0;Item<EquipmentCount;++Item)
    {
        assert(S.PurchaseEquipment(Item,S.Revision()));
        assert(!S.PurchaseEquipment(Item,S.Revision()));
        Audit45(S);
    }
    assert(S.Cash()==750-EquipmentCost);
    const int Equipped=S.Cash();
    for(int I=0; I<5; ++I)
    {
        if(I) assert(S.BeginNextOrder(S.Revision()));
        Ship(S);
        S.Advance(float(S.EffectiveTransitDuration()));
        assert(S.ApprovedCount()==I+1);
        if(I==0 && Research)
        {
            assert(S.Choose42(Research,S.Revision()));
            for(int T=0;T<2;++T) assert(S.Prove42(Research,T,S.Revision()));
            assert(S.Release42(Research,S.Revision()));
        }
        if(I==1) assert(S.Buy43(0,S.Revision()));
        Audit45(S);
    }
    const int BeforeLease=S.Cash();
    assert(S.CanBuy43(1) && S.Buy43(1,S.Revision()));
    assert(S.Lease44(S.Revision()));
    if(Delegate) assert(S.Hire44(S.Revision()));
    Audit45(S);
    const int Ready=S.Cash();
    const auto Act=[&](int Code,int Arg=0){
        const unsigned V=S.Revision();
        const bool Good=S.Act45(Code,Arg,V);
        if(!Good)
        {
            std::printf("action failed code=%d arg=%d patent=%d sam=%d stage=%d budget=%d\n",
                Code,Arg,Research,int(Delegate),S.Line45().Stage(S.ElapsedSeconds()),S.GroceryBudget());
            std::fflush(stdout);
        }
        assert(Good && !S.Act45(Code,Arg,V));
        Audit45(S);
    };
    for(int Buyer=0;Buyer<2;++Buyer)
    {
        const int Count=L45::Qty(Buyer);
        const int Before=S.Cash();
        Act(L45::Buy,Count);
        Act(L45::Start,Buyer);
        if(Delegate) Act(L45::Delegate);
        else
        {
            assert(!S.Act45(L45::Delegate,0,S.Revision()));
            Act(L45::Assemble);
            S.Advance(float(S.Line45().AssemblySeconds()));
            Act(L45::Test);
        }
        if(Delegate) S.Advance(float(S.Line45().AssemblySeconds())+.05f);
        S.Advance(float(S.Line45().Left(S.ElapsedSeconds()))+.05f);
        Act(L45::Ship);
        assert(!S.Act45(L45::Collect,0,S.Revision()));
        S.Advance(float(S.Line45().ShipSeconds())+.05f);
        Act(L45::Collect);
        assert(!S.Act45(L45::Collect,0,S.Revision()));
        const int Net=(L45::UnitPrice(Buyer,Research)-L45::Material-(Delegate?L45::Wage:0))*Count;
        assert(S.Cash()==Before+Net && S.Line45().ProfitFor(Buyer)==Net);
        Audit45(S);
    }
    std::printf("founder path patent=%d sam=%d equipped=%d pre_lease=%d ready=%d settled=%d\n",
        Research,int(Delegate),Equipped,BeforeLease,Ready,S.Cash());
}
int main()
{
    for(int I=0;I<4;++I)
        for(bool Sam:{false,true}) Campaign45(I,Sam);
    std::puts("FOUNDER_TO_GARAGE45_PASS");
}
