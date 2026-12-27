// No files or game world. Follow the same orders as Mail > Foundry > checkout.
#include <cassert>
#include <cstdio>
#include <cstring>
#include "CompanySimulation.h"

namespace
{
using namespace Vectra;
using Company=FCompanySimulation;

void Reload(Company& S)
{
    const auto Record=S.Snapshot();
    Company Copy;
    assert(Copy.Restore(Record) && Copy.Snapshot()==Record && Copy.Statement()==S.Statement());
    S=Copy;
}

// Test the preview for every reachable combination of buyer and declined leads.
void Leads(const Company& Original)
{
    const int Job=Original.JobIndex();
    const int Count=FEdition::BuyerCount(Job);
    for(int Mask=0;Mask<FEdition::OfferMask(Job);++Mask)
    {
        auto A=Original;
        for(int I=0;I<Count;++I) if(Mask&(1<<I)) assert(A.Offer(I,0,true,A.Revision()));
        for(int Who=0;Who<Count;++Who)
        {
            if(Mask&(1<<Who)) continue;
            auto B=A;
            assert(B.Offer(Who,5,false,B.Revision()));
            for(int I=0;I<Count;++I)
            {
                auto C=B;
                const int Preview=C.BuildSpec().AfterDecline(Job,I);
                assert(C.Offer(I,0,true,C.Revision())==(Preview>=0));
                if(Preview<0) assert(C.Snapshot()==B.Snapshot());
                else assert(C.BuildSpec().Buyer==Preview && C.BuildSpec().Bid==(I==Who ? 0 : 5));
                assert(C.Cash()==Original.Cash() && C.JobIndex()==Job);
            }
        }
    }
}

void Complete(Company& S,int Marks,int RecordedScore=0)
{
    const int Job=S.JobIndex(), Who=S.BuildSpec().Buyer;
    const int Cash=S.Cash(), Cost=S.PartsCost(), Quote=S.PriceFor(Job), Points=S.Credits();
    assert(S.BuyKit(S.Revision()) && S.Cash()==Cash-Cost);
    assert(!S.Offer(1,0,false,S.Revision()) && !S.SetOption(4,1,S.Revision()));
    assert(!S.SetCapacity(true,S.Revision()) && S.BuildSpec().Buyer==Who);
    Reload(S);
    S.Advance(Company::DeliverySeconds);
    assert(S.Unpack(S.Revision()) && S.TakeKit(S.Revision()) && S.SetDown(S.Revision()));
    for(int I=0;I<S.Required(MemoryItem)+3;++I) assert(S.FitNext(S.Revision()));
    assert(S.StartBenchmark(S.Revision()));
    if(RecordedScore>0) S.ScheduleBenchmark(-1,RecordedScore);
    S.Advance(Company::BenchmarkSeconds);
    assert(S.MeetsSpec() && S.SetCraft(Marks,S.Revision()));
    assert(S.LiftCard(S.Revision()) && S.PackCard(S.Revision()) && S.PrintLabel(S.Revision()));
    assert(S.TakeLabel(S.Revision()) && S.ApplyLabel(S.Revision()) && S.TakeParcel(S.Revision()));
    assert(S.StageBox(S.Revision()) && S.SchedulePickup(S.Revision()));
    S.Advance(Company::PickupSeconds);
    const int Paid=Cash-Cost+Quote+Craft::Value(Marks);
    assert(S.Cash()==Paid && S.Credits()==Points && !S.NextPartsCost() && !S.SaleIssuer(Job)[0]);
    S.Advance(77.25f);
    assert(S.BuyerTesting() && !S.CanBeginNextOrder());
    Reload(S);
    S.Advance(float(S.EffectiveTransitDuration()-S.TransitSeconds()));
    assert(S.AtDestination() && S.Credits()==Points+2 && S.SaleIssuer(Job)[0]);
    assert(S.ApprovedCount()==Job+1 && S.Statement().Orders==Job+1 && S.Cash()==Paid);
    S.Advance(30.f);
    Reload(S);
    assert(!S.SchedulePickup(S.Revision()) && S.Cash()==Paid && S.Credits()==Points+2);
}
}

int main()
{
    auto S=Company::NewCompany();
    const auto Original=S.Brand();
    for(int I=0;I<EquipmentCount;++I) assert(S.PurchaseEquipment(I,S.Revision()));
    Leads(S);
    auto Lower=S;
    assert(Lower.Offer(0,5,false,Lower.Revision()));
    Complete(Lower,Craft::All);
    assert(Lower.Cash()==653 && Lower.CanBeginNextOrder() && Lower.ReferralFor(0)<0);
    Complete(S,Craft::All);
    assert(S.Cash()==648 && S.ReferralFor(0)==3 && !S.RepeatBuyer(1,0));
    // Same order and $135 kit. Replay recorded score/award pairs, independent
    // of the other fixture that calculates performance for a different kit.
    for(int Stable46=0;Stable46<=1;++Stable46)
    {
        auto Job46=S;
        assert(Job46.BeginNextOrder(Job46.Revision()) && Job46.Offer(5,0,false,Job46.Revision()));
        assert(Job46.PartsCost()==135 && Job46.PriceFor(1)==265);
        const int Before46=Job46.Cash();
        const int Marks46=Craft::Joints|Craft::Contact|Craft::Film|(Stable46 ? Craft::Stable|Craft::Fast : 0);
        Complete(Job46,Marks46,Stable46 ? 13948 : 13227);
        const char* Review46=Job46.CustomerReview(1);
        assert(Job46.CraftMarksForJob(1)==Marks46 && Job46.RatingFor(1)==4+Stable46);
        assert(Job46.PriceFor(1)+Job46.CraftPremium(1)==279+16*Stable46);
        assert(Job46.Cash()-Before46==144+16*Stable46);
        assert(!std::strstr(Review46,"signed") && !std::strstr(Review46,"signature"));
        if(!Stable46) assert(std::strstr(Review46,"Relay") && std::strstr(Review46,"stability"));
        std::printf("DEV46 gross=%d net=%d stars=%d %s\n",Job46.PriceFor(1)+Job46.CraftPremium(1),
            Job46.Cash()-Before46,Job46.RatingFor(1),Review46);
    }
    assert(S.NextPartsCost()==135 && S.Study(3,S.Revision()) && S.NextPartsCost()==133);
    const auto First=S.Foundry().Cards[0];
    const auto Open=S.Revision();
    assert(S.BeginNextOrder(Open) && !S.BeginNextOrder(Open));
    assert(S.PartsCost()==133 && S.ReferredBuyer(1,3) && !std::strcmp(S.BuyerName(1,0),"Nora"));
    Leads(S);
    auto Brand=S.Brand();
    std::memset(Brand.Company,0,sizeof(Brand.Company));
    std::memcpy(Brand.Company,"Blue Works",11);
    assert(S.SetBrand(Brand,S.Revision()));
    assert(S.Offer(5,0,false,S.Revision()) && S.SetOption(4,2,S.Revision()));
    assert(!std::strcmp(FEdition::Compound(S.BuildSpec().Interface),"Liquid metal"));
    assert(S.PriceFor(1)==265 && S.PartsCost()==140);
    Complete(S,Craft::All);
    assert(S.Cash()==797 && S.ReferralFor(1)==3 && S.RepeatBuyer(2,5));
    assert(S.Study(2,S.Revision()) && S.Study(7,S.Revision()));
    const auto Second=S.Foundry().Cards[1];
    const int Projected=S.NextPartsCost();
    assert(Projected==504 && S.BeginNextOrder(S.Revision()) && S.PartsCost()==Projected);
    Reload(S);
    assert(S.Foundry().Cards[0]==First && S.Foundry().Cards[1]==Second);
    assert(!std::strcmp(S.SaleIssuer(0),Original.Company) && !std::strcmp(S.SaleIssuer(1),"Blue Works"));
    assert(!S.SaleIssuer(-1)[0] && !S.SaleIssuer(2)[0]);
    assert(!std::strcmp(S.BuyerName(2,0),"Maya Ortiz") && S.PriceFor(2)==660);
    for(int I=0;I<5;++I) assert(S.Offer(I,0,true,S.Revision()));
    assert(S.BuildSpec().Buyer==5 && S.PriceFor(2)==676 && S.Cash()==797);
    Reload(S);
    assert(S.ApprovedCount()==2 && S.Statement().Balance==S.Cash() && S.Credits()==1);
    std::puts("BUYER_CONTINUITY40_PASS");
}
