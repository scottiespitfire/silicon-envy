// Native, in-memory test. No game or save slot.
#include <cassert>
#include <cstdint>
#include <cstdio>
using uint8 = std::uint8_t;
using uint16 = std::uint16_t;
#include "CompanySimulation.h"
#include "GpuTuning.h"

namespace
{
    using namespace Vectra;
    using Sim = FCompanySimulation;
    using Stage = EService41;

    struct ByteCounter
    {
        int Count=0;
        template<class T> ByteCounter& operator<<(T&) { Count+=int(sizeof(T)); return *this; }
        bool IsError() const { return false; }
    };

    void Reload(Sim& S)
    {
        const auto Record=S.Snapshot();
        Sim Copy;
        assert(Copy.Restore(Record) && Copy.Snapshot()==Record);
        assert(Copy.Statement()==S.Statement() && Copy.Statement().Balance==S.Cash());
        S=Copy;
    }

    void RealTurn()
    {
        // The same workload stalls when the 4 GB texture budget runs out.
        auto S=Sim::NewCompany();
        assert(S.Offer(1,0,false,S.Revision()));
        const auto Turn=[&](){
            FBenchTuningConfig Config;
            Config.Product=S.BuildSpec();
            const auto Run=ReadBenchmarkRun(S.GetOrder().Lab.Board(),{},1.f,Config,FAssemblyDefects::Clean());
            assert(Run.Stable && Run.Final.PassedSpec);
            return Run.HairpinMinFPS;
        };
        const float Stock=Turn();
        const int Net=S.DealNet(0);
        assert(S.SetCapacity(true,S.Revision()));
        const float Expanded=Turn();
        std::printf("Jae 4 GB %.2f / expanded %.2f FPS, target %d, net $%d / $%d\n",
            Stock,Expanded,S.TurnGoal41(0),Net,S.DealNet(0));
        std::fflush(stdout);
        assert(int(Stock)<S.TurnGoal41(0) && int(Expanded)>=S.TurnGoal41(0) && S.DealNet(0)<Net);
    }

    Sim First(int Temp,int Watts,int Turn,int Marks=Craft::All)
    {
        auto S=Sim::NewCompany();
        for(int I=0;I<EquipmentCount;++I) assert(S.PurchaseEquipment(I,S.Revision()));
        assert(S.Offer(1,0,false,S.Revision()) && S.BuyKit(S.Revision()));
        S.Advance(Sim::DeliverySeconds);
        assert(S.Unpack(S.Revision()) && S.TakeKit(S.Revision()) && S.SetDown(S.Revision()));
        for(int I=0;I<S.Required(MemoryItem)+3;++I) assert(S.FitNext(S.Revision()));
        assert(S.StartBenchmark(S.Revision()));
        S.Advance(Sim::BenchmarkSeconds);
        assert(S.SetCraft(Marks,S.Revision()));
        S.RecordPeak(Watts,Temp,1450);
        const auto BeforePreview=S.Snapshot();
        const int Predicted=S.RatingFor(0,Turn);
        const bool Goal=S.PriorityMet(0,Turn);
        assert(BeforePreview==S.Snapshot());
        S.RecordTurn41(70);
        assert(!S.TurnFPS41(0) && S.LiftCard(S.Revision()));
        S.RecordTurn41(70);
        assert(S.ReturnCard(S.Revision()) && !S.TurnFPS41(0));
        assert(S.LiftCard(S.Revision()));
        S.RecordTurn41(Turn);
        assert(S.RatingFor(0)==Predicted && S.PriorityMet(0)==Goal);
        assert(S.RatingFor(0,Turn==34 ? 70 : 20)==Predicted);
        S.RecordTurn41(120);
        assert(S.TurnFPS41(0)==Turn);
        assert(S.PackCard(S.Revision()) && S.PrintLabel(S.Revision()) && S.TakeLabel(S.Revision()));
        assert(S.ApplyLabel(S.Revision()) && S.TakeParcel(S.Revision()) && S.StageBox(S.Revision()));
        assert(S.SchedulePickup(S.Revision()));
        S.Advance(Sim::PickupSeconds);
        assert(!S.ApprovedCount() && !S.Inspect41(0,S.Revision()) && !S.AdvanceService41());
        S.Advance(float(S.EffectiveTransitDuration()));
        assert(S.ApprovedCount()==1 && S.ServiceAge41(0)==0. && S.ServiceSeconds41(0)==180.);
        Reload(S);
        assert(S.RatingFor(0)==Predicted && S.PriorityMet(0)==Goal);
        return S;
    }
}

int main()
{
    using namespace Vectra;
    RealTurn();
    FService41 Raw;
    ByteCounter Bytes;
    assert(Raw.Fields(Bytes) && Bytes.Count==FService41::Bytes);
    Raw.DamageMask=8;
    assert(!Raw.Valid(5));
    Raw.DamageMask=0;
    Raw.Turn[4]=10;
    assert(!Raw.Valid(3));
    Raw.Turn[4]=10001;
    assert(!Raw.Valid(5));

    auto S=First(90,60,35);
    auto Cool=First(63,60,34);
    assert(Cool.Reliability41(0)>S.Reliability41(0) && Cool.RatingFor(0)==4 && !Cool.PriorityMet(0));
    assert(S.PriorityMet(0) && S.RatingFor(0)==5 && S.ReferralFor(0)==4);
    assert(S.Reliability41(0)<70 && S.ServiceCost41(0)==12 && S.RepeatBuyer(1,1));
    assert(First(85,60,35,Craft::All&~Craft::Pads).ServiceCost41(0)==8);
    assert(First(85,61,35).ServiceCost41(0)==18);
    Cool.Advance(5000.f);
    assert(Cool.ServiceStage41(0)==Stage::Healthy && !Cool.Inspect41(0,Cool.Revision()));
    Reload(Cool);

    Sim Reject;
    auto Bad=S.Snapshot();
    Bad.Service.Stage[0]=static_cast<std::uint8_t>(Stage::Claim);
    assert(!Reject.Restore(Bad)); // Before the deadline.
    Bad=S.Snapshot();
    Bad.Service.Turn[1]=99;
    assert(!Reject.Restore(Bad)); // Future customer.
    Bad=S.Snapshot();
    Bad.Service={};
    assert(Reject.Restore(Bad) && !Reject.TurnFPS41(0) && Reject.PriorityMet(0)); // Old score rule.

    auto Jump=S;
    Jump.Advance(999.f);
    assert(Jump.ServiceStage41(0)==Stage::Claim && !Jump.AdvanceService41());
    assert(Jump.BeginNextOrder(Jump.Revision()) && Jump.PriceLimit(1)==15);
    assert(!Jump.Offer(1,25,false,Jump.Revision()));
    assert(Jump.Inspect41(0,Jump.Revision()) && Jump.Resolve41(0,true,Jump.Revision()));
    assert(Jump.PriceLimit(1)==25 && Jump.Offer(1,25,false,Jump.Revision()));
    Reload(Jump);

    assert(S.BeginNextOrder(S.Revision()) && S.PriceLimit(1)==25);
    assert(S.Offer(1,25,false,S.Revision()) && S.BuyKit(S.Revision()));
    const int Quote=S.PriceFor(1), Balance=S.Cash();
    S.Advance(179.f);
    assert(S.ServiceStage41(0)==Stage::Waiting && S.ServiceSeconds41(0)==1.);
    Reload(S);
    const unsigned Early=S.Revision();
    S.Advance(1.f);
    assert(S.ServiceStage41(0)==Stage::Claim && S.RatingFor(0)==3 && S.ReferralFor(0)==-1);
    assert(!S.RepeatBuyer(1,1) && S.PriceFor(1)==Quote && S.Cash()==Balance);
    assert(!S.Inspect41(-1,S.Revision()) && !S.Inspect41(5,S.Revision()) && !S.Inspect41(0,Early));
    assert(!S.Resolve41(0,true,S.Revision()));
    Reload(S); // A claim must not break an order already signed with a repeat premium.
    const unsigned Before=S.Revision();
    assert(S.Inspect41(0,Before) && !S.Inspect41(0,S.Revision()));
    assert(!S.Resolve41(0,true,Before) && S.ServiceStage41(0)==Stage::Inspected);
    Reload(S);

    auto Tight=S;
    assert(Tight.PayLease(Tight.GroceryBudget()/5*5,Tight.Revision()));
    const auto Restricted=Tight.Snapshot();
    assert(!Tight.Resolve41(0,true,Tight.Revision()) && Tight.Snapshot()==Restricted);
    assert(Tight.Resolve41(0,false,Tight.Revision()) && Tight.Cash()==Restricted.Cash);
    assert(Tight.ServiceStage41(0)==Stage::Exchange && Tight.RatingFor(0)==4 && !Tight.RepeatBuyer(1,1));
    assert(!Tight.Resolve41(0,false,Tight.Revision()) && Tight.PriceFor(1)==Quote);
    Reload(Tight);

    const unsigned Ready=S.Revision();
    assert(S.Resolve41(0,true,Ready) && !S.Resolve41(0,true,Ready) && !S.Resolve41(0,false,S.Revision()));
    assert(S.Cash()==Balance-12 && S.Statement().Fees==12 && S.Service().Spent()==12);
    assert(S.ServiceStage41(0)==Stage::Repaired && S.RatingFor(0)==5 && S.RepeatBuyer(1,1));
    S.Advance(36000.f);
    assert(!S.AdvanceService41() && !S.Inspect41(0,S.Revision()) && S.Cash()==Balance-12);
    Reload(S);
    Bad=S.Snapshot();
    Bad.Service.Bill[0]=8;
    Bad.Cash+=4;
    assert(!Reject.Restore(Bad)); // Even a balanced but mismatched repair must fail.
    Bad=S.Snapshot();
    Bad.Product.Cards[1].Bid=30;
    assert(!Reject.Restore(Bad));
    std::puts("SERVICE41_PASS");
}
