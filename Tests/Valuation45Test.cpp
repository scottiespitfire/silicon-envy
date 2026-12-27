#include "StudioCompany43.h"
#include "Valuation45.h"
#include <cstring>
using namespace StudioTests;

namespace
{
    using Chart=FValuation45;
    using Line=FLine45;

    Chart Inspect(const Sim& S,double Window=0.)
    {
        const auto Before=S.Snapshot();
        const Chart Q(S,Window);
        assert(Q.Floor<=Q.Low && Q.High<=Q.Ceiling);
        assert(Q.Floor<=Q.Live && Q.Live<=Q.Ceiling && Q.Ceiling>Q.Floor);
        assert(Q.Step>0 && (Q.Ceiling-Q.Floor)/Q.Step<=7);
        assert(Q.Live==Q.QuoteAt(S,Q.Now));
        assert(Q.Live==S.Cash()+Q.Equipment+Q.Inventory+Q.Forecast);
        assert(Q.Recorded==S.CompanyValueAt(S.ValueCount()-1));
        assert(Q.Opening==S.CompanyValueAt(Q.First));
        assert(Q.Forecast>=0);
        if(Q.Now>Q.Begin) assert(Q.QuoteAt(S,Q.Begin)==Q.Opening);
        assert(S.Snapshot()==Before);
        return Q;
    }

    void LampAndRefund45()
    {
        // Place a one-time lamp receipt before, between, and after reversals
        // around the 32-row limit. Include a grocery delivery still at the door.
        const auto Startup=Graduate();
        for(int Place=0;Place<28;++Place)
        {
            auto S=Startup;
            assert(S.Buy43(1,S.Revision()) && S.Lease44(S.Revision()));
            for(int I=0;I<64;++I)
            {
                if(I==Place)
                    assert(S.BuySecondSpin(S.SecondSpinPrice(),S.Revision()));
                if(I==9 || I==37)
                {
                    assert(S.ChangeGrocery(GoodRamen,1,S.Revision()) && S.BuyGroceries(S.Revision()));
                    S.Advance(Sim::DeliverySeconds);
                    if(I==9) assert(S.CollectGroceries(S.Revision()));
                }
                assert(S.Act45(I%2 ? Line::Sell : Line::Buy,1,S.Revision()));
                S.Advance(1.f);
                Reopen(S);
            }
            assert(S.SecondSpinSpent()>0 && S.GroceriesAtDoor() && S.CollectGroceries(S.Revision()));
            Reopen(S);
        }
    }

    void EquipmentAndBills()
    {
        auto S=Sim::NewCompany();
        assert(Inspect(S).Live==Sim::StartingCash);
        for(int I=0; I<EquipmentCount; ++I) assert(S.PurchaseEquipment(I,S.Revision()));
        assert(Inspect(S).Live==Sim::StartingCash);
        assert(S.BuyKit(S.Revision()));
        assert(Inspect(S).Live==Sim::StartingCash && Inspect(S).Inventory==S.CartTotal());

        auto B=Graduate(2);
        const auto Initial=Inspect(B);
        assert(B.Buy43(0,B.Revision()));
        B.Advance(400.f);
        auto Quiet=Inspect(B,180.);
        assert(Quiet.Live==Initial.Live && Quiet.Equipment==Initial.Equipment+165);
        assert(Quiet.Low==Quiet.High && Quiet.Opening==Quiet.Recorded);
        const auto SavedHistory=B.Snapshot().History;
        assert(B.CreditTuningBonus(165,B.Revision()));
        Quiet=Inspect(B,180.);
        assert(Quiet.Live==Initial.Live+165 && Quiet.QuoteAt(B,Quiet.Now-1.)==Initial.Live);
        assert(B.PayLease(200,B.Revision()));
        Quiet=Inspect(B,180.);
        assert(Quiet.Live==Initial.Live-35 && Quiet.QuoteAt(B,Quiet.Now-1.)==Initial.Live);
        assert(B.Snapshot().History==SavedHistory);
        Reopen(B);
        assert(Inspect(B,180.).Live==Quiet.Live);
    }

    void GarageAndProduction()
    {
        auto S=Graduate();
        const int Start=Inspect(S).Live;
        assert(S.Buy43(1,S.Revision()) && S.Lease44(S.Revision()) && S.Hire44(S.Revision()));
        const int Net=Start-FTeam44::Lease-FTeam44::Onboard;
        assert(Inspect(S).Live==Net);
        FLedger36 Account;
        auto Act=[&](int Action,int Arg,const char* Expected)
        {
            const auto Before=S.Snapshot();
            assert(S.Act45(Action,Arg,S.Revision()));
            Account.Capture(Before,S.Snapshot(),12);
            const int Last=S.ValueCount()-1;
            if(Expected)
            {
                const char* Reason=Chart::Activity(S,Account,Last,12);
                assert(Reason && !std::strcmp(Reason,Expected));
            }
            Inspect(S);
            Reopen(S);
        };
        Act(Line::Buy,1,"Material kits");
        assert(Inspect(S).Inventory==Line::Material && Inspect(S).Live==Net);
        Act(Line::Sell,1,"Kits returned");
        assert(!std::strcmp(Chart::Activity(S,Account,S.ValueCount()-2,12),"Material kits"));
        assert(!std::strcmp(Chart::Activity(S,{},S.ValueCount()-1,12),"Order credit"));
        assert(Inspect(S).Inventory==0 && Inspect(S).Live==Net);
        Act(Line::Buy,1,"Material kits");
        Act(Line::Start,0,nullptr);
        Act(Line::Delegate,0,"Line wages");
        assert(Inspect(S).Inventory==Line::Material && Inspect(S).Live==Net-Line::Wage);
        S.Advance(60.f);
        Act(Line::Ship,0,nullptr);
        S.Advance(60.f);
        Act(Line::Collect,0,"Shipment paid");
        const int Earned=Net+Line::UnitPrice(0,0)-Line::Material-Line::Wage;
        assert(Inspect(S).Live==Earned && !Inspect(S).Inventory);
        Reopen(S);
        // Equal timestamps, history compaction, both edges of the price scale.
        for(int I=0; I<24; ++I)
        {
            S.Advance(10.f);
            Act(Line::Buy,1,"Material kits");
            Act(Line::Sell,1,"Kits returned");
        }
        assert(S.ValueCount()>=FCompanyHistory::Capacity-1 && S.ValueCount()<=FCompanyHistory::Capacity);
        for(double Width:{0.,180.,720.,4320.})
        {
            const auto Q=Inspect(S,Width);
            assert(Q.Live==Earned);
            assert(Chart::At(S,Q.Now)==S.ValueCount()-1);
        }
        Reopen(S);
        S.Advance(200.f);
        const auto Quiet=Inspect(S,180.);
        assert(Quiet.Live==Earned && Quiet.Recorded==Quiet.Opening);
        assert(Quiet.Live<Quiet.Low && Quiet.QuoteAt(S,Quiet.Begin+1.)==Quiet.Recorded);
    }
}

int main()
{
    Line Offer45;
    Line::FContext At45{true,4,1,true,3,200.,622};
    auto Later45=At45;
    Later45.Now+=2.;
    assert(Offer45.SameOffer45(Offer45,At45,Later45,1,1,2,2));
    assert(!Offer45.SameOffer45(Offer45,At45,Later45,1,2,2,2));
    assert(!Offer45.SameOffer45(Offer45,At45,Later45,1,1,2,3));
    Later45.Budget-=12;
    assert(!Offer45.SameOffer45(Offer45,At45,Later45,1,1,2,2));
    Later45=At45; Later45.Sam=false;
    assert(!Offer45.SameOffer45(Offer45,At45,Later45,1,1,2,2));
    auto Moved45=Offer45;
    assert(Moved45.Act(Line::Buy,1,At45));
    assert(!Moved45.SameOffer45(Offer45,At45,At45,1,1,2,2));
    assert(Moved45.Act(Line::Start,0,At45) && Moved45.Act(Line::Delegate,0,At45));
    Later45=At45; Later45.Now+=Moved45.AssemblySeconds();
    assert(!Moved45.SameOffer45(Moved45,At45,Later45,0,0,1,1));
    EquipmentAndBills();
    GarageAndProduction();
    LampAndRefund45();
    std::puts("VALUATION45_PASS");
}
