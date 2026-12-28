// Night Drive, from an optional Mail draft through an actual Relay run,
// courier settlement, the next buyer's quote, and a later saved company.
#include "StudioCompany43.h"
#include "LateShift47.h"

namespace
{
using namespace StudioTests;

void Assemble(Sim& S)
{
    for(int I=0;I<PartCount;++I) assert(S.ChangeCart(I,S.Required(I),S.Revision()));
    const int Cost=S.PartsCost(), Cash=S.Cash();
    assert(S.CartReady() && S.Checkout(S.Revision()) && S.Cash()==Cash-Cost);
    assert(!S.DraftMail47(FEdition::Jules47,S.Revision()) && !S.Offer(2,0,false,S.Revision()));
    S.Advance(Sim::DeliverySeconds);
    for(int I=0;I<PartCount;++I) assert(S.UnpackOne(S.Revision()));
    assert(S.TakeKit(S.Revision()) && S.SetDown(S.Revision()));
    for(int I=0;I<S.Required(MemoryItem)+3;++I) assert(S.FitNext(S.Revision()));
    assert(S.SetCraft(Craft::Prep,S.Revision()));
    Reopen(S);
}

void RunRelay(Sim& S,bool Quiet,int LoudSteps=3)
{
    const int Job=S.JobIndex();
    FBenchTuningConfig Config;
    Config.Product=S.BuildSpec();
    const auto Board=S.GetOrder().Lab.Board();
    const auto Clean=FAssemblyDefects::Clean();
    FGpuTuning Tune;
    Tune.FanCurveSteps=Quiet ? -2 : static_cast<std::int8_t>(LoudSteps);
    const auto Run=ReadBenchmarkRun(Board,Tune,1.f,Config,Clean);
    const int Extra=LoadPremiumMarks(Board,S.RequiredScore(),Tune,1.f,Config,Clean);
    std::printf("%d GB: %d pts, %.0f RPM at finish, marks %d\n",Board.MemoryGB,
        Run.Final.Metrics.TunedScore,Run.Final.Reading.FanRPM,Extra);
    std::fflush(stdout);
    assert(Run.Stable && Run.Final.PassedSpec && Run.FirstFaultTick<0);
    assert(S.StartBenchmark(S.Revision()) && !S.JulesHit47(Job));
    S.ScheduleBenchmark(Run.FirstFaultTick,Run.Final.Metrics.TunedScore);
    S.Advance(Sim::BenchmarkSeconds);
    assert(S.MeetsSpec());
    S.RecordPeak(int(std::lround(Run.PeakMaxWatts)),int(std::lround(Run.Final.Reading.Celsius)),
                 int(std::lround(Run.Final.Reading.FanRPM)));
    assert(S.SetCraft(Craft::All|Extra,S.Revision()));
    assert(S.JulesHit47(Job)==Quiet && !S.JulesMissed47() && S.JulesApprovedAt47()<0.);
    Reopen(S);
}

void Deliver(Sim& S)
{
    const int Job=S.JobIndex(), Cash=S.Cash(), Payment=S.PriceFor(Job)+S.CertifiedPremium();
    assert(S.LiftCard(S.Revision()) && S.PackCard(S.Revision()) && S.PrintLabel(S.Revision()));
    assert(S.TakeLabel(S.Revision()) && S.ApplyLabel(S.Revision()) && S.TakeParcel(S.Revision()));
    assert(S.StageBox(S.Revision()) && S.SchedulePickup(S.Revision()));
    S.Advance(Sim::PickupSeconds);
    assert(S.Cash()==Cash+Payment && S.Statement().Orders==Job+1);
    S.Advance(float(S.EffectiveTransitDuration())-1.f);
    assert(S.JulesApprovedAt47()<0. && !S.JulesMissed47() && !S.JulesLead47(2) && !S.JulesLead47(3));
    Reopen(S);
    S.Advance(1.f);
    assert(S.AtDestination() && S.Cash()==Cash+Payment);
    Reopen(S);
}
}

int main()
{
    using namespace StudioTests;
    auto S=Sim::NewCompany();
    assert(!S.JulesAvailable47() && !S.DraftMail47(FEdition::Jules47,S.Revision()) && S.JulesJob47()<0);
    for(int I=0;I<EquipmentCount;++I) assert(S.PurchaseEquipment(I,S.Revision()));
    // The first two reviews on the retry path each earn four stars.
    assert(S.Offer(0,5,false,S.Revision()));
    Ship(S);
    assert(!S.JulesAvailable47());
    S.Advance(float(S.EffectiveTransitDuration()));
    assert(S.JulesAvailable47() && S.Reputation(1)==4);
    auto FromLetter=S;
    assert(FromLetter.DraftMail47(FEdition::Jules47,FromLetter.Revision()));
    assert(S.BeginNextOrder(S.Revision()));
    const int Cash=S.Cash();
    assert(!S.DraftMail47(FEdition::Jules47,S.Revision()-1) && S.DraftMail47(FEdition::Jules47,S.Revision()));
    assert(S.Snapshot()==FromLetter.Snapshot());
    assert(!S.JulesAvailable47() && S.JulesJob47()==1 && S.Cash()==Cash && S.PriceFor(1)==269);
    Reopen(S);
    auto Stock=S;
    Assemble(Stock);
    RunRelay(Stock,false,0);
    assert((Stock.CraftMarksForJob(1)&Craft::Quiet) && !Stock.JulesHit47(1));
    assert(Stock.BuildSpec().RPM>S.JulesLimit47(1));
    assert(S.Offer(0,0,false,S.Revision()) && S.JulesAvailable47() && S.JulesJob47()<0);
    assert(S.DraftMail47(FEdition::Jules47,S.Revision()) && S.SetOption(3,2,S.Revision()));
    auto Forgery=S.Snapshot();
    Forgery.Product.Cards[1].Bid=5;
    assert(!S.Restore(Forgery));
    Assemble(S);
    RunRelay(S,false);
    auto Loud=S;
    Deliver(Loud);
    assert(Loud.JulesMissed47() && Loud.JulesAvailable47() && Loud.JulesApprovedAt47()<0.);
    assert(!Loud.JulesLead47(2) && !Loud.JulesLead47(3) && Loud.Reputation(2)==4);
    RunRelay(S,true);
    auto Edge=S;
    Edge.RecordPeak(116,69,Edge.JulesLimit47(1));
    assert(!Edge.JulesHit47(1));
    Edge.RecordPeak(116,69,Edge.JulesLimit47(1)-1);
    assert(Edge.JulesHit47(1));
    assert(Edge.SetCraft(Craft::All,Edge.Revision()) && !Edge.JulesHit47(1));
    Deliver(S);
    const double Approved=S.ElapsedSeconds();
    assert(S.JulesApprovedAt47()==Approved && !S.JulesMissed47() && !S.JulesAvailable47());
    assert(S.Reputation(2)==5 && !S.JulesLead47(1) && S.JulesLead47(2) && S.JulesLead47(3));
    const double Air=LateShift47::FirstAir(Approved,583.,3.);
    const auto Has=[](const LateShift47::FInbox& Log,int Clip){return (Log.Mask&(1u<<(Clip-91)))!=0;};
    const auto Calls=LateShift47::Inbox(S,Air);
    assert(Has(Calls,92) && Has(Calls,93) && Has(Calls,99) && !Has(Calls,100) && !Has(Calls,91));
    const auto Complaint=LateShift47::Inbox(Loud,-1.);
    assert(Has(Complaint,94) && !Has(Complaint,93) && !Has(Complaint,91));
    auto OnAir=S;
    OnAir.Advance(float(Air-Approved));
    Reopen(OnAir);
    assert(!Has(LateShift47::Inbox(OnAir,Air),91));
    OnAir.Advance(10.f);
    Reopen(OnAir);
    const auto Archive=LateShift47::Inbox(OnAir,Air);
    assert(Has(Archive,91) && Has(Archive,100));
    assert(OnAir.Statement().Orders==2 && OnAir.Reputation(2)==5);
    const auto Approval=S;
    assert(S.BeginNextOrder(S.Revision()) && !S.DraftMail47(FEdition::Jules47,S.Revision()));
    Forgery=S.Snapshot();
    Forgery.Product.Cards[2].Buyer=FEdition::Jules47;
    assert(!S.Restore(Forgery));
    for(int Who=2;Who<=3;++Who)
    {
        auto Lead=S;
        assert(Lead.ReferredBuyer(2,Who) && Lead.JulesLead47(Who) && Lead.PriceLimit(Who)==20);
        assert(Lead.DraftMail47(Who,Lead.Revision()));
        auto FromApproval=Approval;
        assert(FromApproval.DraftMail47(Who,FromApproval.Revision()));
        assert(Lead.Snapshot()==FromApproval.Snapshot());
        assert(Lead.Offer(Who,20,false,Lead.Revision()) && !Lead.Offer(Who,25,false,Lead.Revision()));
        Reopen(Lead);
        Ship(Lead);
        Lead.Advance(5000.f);
        Reopen(Lead);
        assert(!Lead.JulesLead47(Who) && Lead.JulesApprovedAt47()==Approved && Lead.JulesJob47()==1);
        assert(Lead.LatestApproval().ApprovedAt>Approved && !Lead.JulesAvailable47());
    }
    assert(S.Offer(2,0,true,S.Revision()) && !S.JulesLead47(2) && S.JulesLead47(3));
    assert(!S.DraftMail47(2,S.Revision()) && !S.DraftMail47(7,S.Revision()));
    assert(S.DraftMail47(3,S.Revision()) && S.Offer(3,20,false,S.Revision()));
    assert(!S.DraftMail47(3,S.Revision()) && S.BuildSpec().Bid==20);
    Reopen(S);
    // A missed commission may be retried without writing over the earlier review.
    for(int J=2;J<=3;++J)
    {
        auto Retry=J==2 ? Loud : Graduate(J);
        assert(Retry.BeginNextOrder(Retry.Revision()) && Retry.DraftMail47(FEdition::Jules47,Retry.Revision()));
        assert(Retry.SetOption(3,2,Retry.Revision()));
        Assemble(Retry);
        RunRelay(Retry,true);
        Deliver(Retry);
        assert(Retry.JulesApprovedAt47()==Retry.ElapsedSeconds() && Retry.JulesJob47()==J);
        assert(Retry.JulesLead47(2) && Retry.JulesLead47(3) && !Retry.JulesAvailable47());
        if(J==2)
        {
            assert(Retry.RatingFor(0)+Retry.RatingFor(1)+Retry.RatingFor(2)==13);
            assert(Retry.Reputation(2)==4 && Retry.Reputation(3)==5); // 4.33 rounds to 4 before +1.
        }
    }
    auto Last=Graduate(4);
    assert(!Last.JulesAvailable47() && Last.BeginNextOrder(Last.Revision()) && !Last.DraftMail47(FEdition::Jules47,Last.Revision()));
    std::puts("JULES47_PASS");
}
