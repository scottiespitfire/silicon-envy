// Portable state, archive, Relay and company integration. No game profile.
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
using uint8=std::uint8_t;
using uint16=std::uint16_t;
#include "Research42.h"
#include "GpuTuning.h"

namespace
{
    using namespace Vectra;
    using Sim=FCompanySimulation;
    using Lab=FResearch42;

    struct Archive
    {
        std::uint8_t Data[Lab::Bytes]{};
        int Index=0, Limit=Lab::Bytes;
        bool Reading=false;
        bool IsError() const { return Index>Limit; }
        Archive& operator<<(std::uint8_t& Value)
        {
            if(Index<Limit)
            {
                if(Reading) Value=Data[Index];
                else Data[Index]=Value;
            }
            ++Index;
            return *this;
        }
    };

    void RoundTrip(Lab State)
    {
        Archive Stream;
        assert(State.Fields(Stream) && Stream.Index==Lab::Bytes);
        Stream.Reading=true;
        for(int Count=0; Count<=Lab::Bytes; ++Count)
        {
            Stream.Index=0;
            Stream.Limit=Count;
            Lab Loaded;
            assert(Loaded.Fields(Stream)==(Count==Lab::Bytes));
            assert(Loaded==(Count==Lab::Bytes ? State : Lab{}));
        }
    }

    void CheckProofs()
    {
        Lab L;
        RoundTrip(L);
        assert(L.Valid(0) && !L.Valid(-1) && !L.Valid(6));
        assert(!L.Choose(1,0) && !L.Prove(1,0,0) && !L.Release(1,0));
        assert(!L.Choose(-1,1) && !L.Choose(0,1) && !L.Choose(4,1));
        assert(!Lab::Comparison(0,0).Passed && !Lab::Comparison(1,2).Passed);
        assert(L.Choose(2,1) && L.Prove(2,0,1));
        assert(!L.Choose(2,1) && !L.Prove(2,0,1) && !L.Prove(3,1,1));
        assert(!L.Release(2,1) && L.Proofs==1 && !L.TechFor(1));
        RoundTrip(L);
        assert(L.Choose(3,1) && !L.Proofs && !L.Prove(3,1,1));
        assert(L.Prove(3,0,1) && L.Prove(3,1,1) && !L.Prove(3,1,1));
        assert(!L.Prove(3,2,1) && !L.Release(2,1) && !L.Valid(0));
        RoundTrip(L);
        assert(L.Release(3,2) && L.Valid(2) && !L.Valid(1));
        assert(!L.TechFor(0) && !L.TechFor(1) && L.TechFor(2)==3072 && L.TechFor(4)==3072);
        const auto Fixed=L;
        assert(!L.Release(3,3) && !L.Choose(1,3) && !L.Prove(3,0,3) && L==Fixed);
        RoundTrip(L);
        for(const auto Bad : {Lab{0,1,0,0},Lab{1,2,0,0},Lab{2,3,1,1},Lab{3,1,3,1},
                              Lab{4,0,0,0},Lab{2,3,2,0},Lab{1,3,0,1},Lab{2,3,2,6}})
        {
            Archive In{{Bad.Draft,Bad.Proofs,Bad.Released,Bad.ReleasedAt}};
            In.Reading=true;
            assert(!Bad.Valid(5) && !L.Fields(In) && L==Fixed);
        }
    }

    // Compare every claimed improvement to measured stock Relay samples.
    Lab::FReading Measure(int Design,int Trial)
    {
        FBenchTuningConfig C;
        C.Product.Tech=Design<<10;
        assert(C.Product.Valid());
        const auto Sample=ReadBenchmarkTuned(StarterBoards[1],(Trial ? 12.f : 5.f)/Sim::BenchmarkSeconds,{},1.f,C);
        assert(Sample.PassedSpec && !Sample.Metrics.ThermalThrottle);
        return {Sample.Metrics.TunedScore,int(std::lround(Sample.Reading.Watts)),int(std::lround(Sample.Reading.Celsius))};
    }

    void Reload(Sim& S)
    {
        const auto Save=S.Snapshot();
        Sim Copy;
        assert(Copy.Restore(Save) && Copy.Snapshot()==Save);
        assert(Copy.Statement()==S.Statement() && Copy.Statement().Balance==Copy.Cash());
        S=Copy;
    }

    void Ship(Sim& S)
    {
        assert(S.BuyKit(S.Revision()));
        S.Advance(Sim::DeliverySeconds);
        assert(S.Unpack(S.Revision()) && S.TakeKit(S.Revision()) && S.SetDown(S.Revision()));
        for(int I=0; I<S.Required(MemoryItem)+3; ++I) assert(S.FitNext(S.Revision()));
        FBenchTuningConfig C;
        C.Product=S.BuildSpec();
        const auto Run=ReadBenchmarkRun(S.GetOrder().Lab.Board(),{},1.f,C,FAssemblyDefects::Clean());
        assert(Run.Stable && Run.Final.PassedSpec && S.StartBenchmark(S.Revision()));
        S.ScheduleBenchmark(Run.FirstFaultTick,Run.Final.Metrics.TunedScore);
        S.Advance(Sim::BenchmarkSeconds);
        assert(S.MeetsSpec() && S.SetCraft(Craft::All,S.Revision()));
        assert(S.LiftCard(S.Revision()) && S.PackCard(S.Revision()) && S.PrintLabel(S.Revision()));
        assert(S.TakeLabel(S.Revision()) && S.ApplyLabel(S.Revision()) && S.TakeParcel(S.Revision()));
        assert(S.StageBox(S.Revision()) && S.SchedulePickup(S.Revision()));
        S.Advance(Sim::PickupSeconds);
        assert(S.ApprovedCount()==S.JobIndex() && !S.CanRelease42());
    }

    void Product(Sim S,int Design)
    {
        for(int Trial=0; Trial<2; ++Trial)
        {
            const auto Result=Lab::Comparison(Design,Trial);
            assert(Result.Passed && Result.Base==Measure(0,Trial) && Result.Candidate==Measure(Design,Trial));
            std::printf("design %d trial %d: score %d, %d W, %d C\n",Design,Trial,
                        Result.Candidate.Score,Result.Candidate.Watts,Result.Candidate.Temp);
        }
        const int Cash=S.Cash();
        const auto Sold=S.BuildSpec();
        const unsigned Before=S.Revision();
        assert(S.Choose42(Design,Before) && !S.Prove42(Design,0,Before));
        assert(!S.Release42(Design,S.Revision()) && S.Prove42(Design,0,S.Revision()));
        Reload(S);
        const unsigned Nominal=S.Revision();
        assert(S.Prove42(Design,1,Nominal) && !S.Release42(Design,Nominal));
        auto Pending=S;
        assert(Pending.BeginNextOrder(Pending.Revision()) && !Pending.BuildSpec().Tech);
        auto Paid=Pending;
        assert(Paid.BuyKit(Paid.Revision()) && !Paid.CanRelease42());
        assert(!Paid.Release42(Design,Paid.Revision()) && !Paid.BuildSpec().Tech);
        assert(Pending.Release42(Design,Pending.Revision()) && Pending.BuildSpec().Tech==(Design<<10));
        Reload(Pending);
        assert(S.Release42(Design,S.Revision()) && !S.Release42(Design,S.Revision()));
        assert(S.BuildSpec()==Sold && S.Cash()==Cash && S.Credits()==2);
        const auto Patent=S.Research42();
        assert(Patent.ReleasedAt==1 && Patent.Released==Design);
        Reload(S);
        assert(S.BeginNextOrder(S.Revision()) && S.BuildSpec()==Pending.BuildSpec());
        assert(S.Foundry().Cards[0]==Sold && S.BuildSpec().Tech==Patent.TechFor(1));
        assert(S.Cash()==Cash && !S.Study(5,S.Revision()));
        assert(S.Study(0,S.Revision()) && !S.Study(0,S.Revision()) && S.Study(5,S.Revision()));
        assert(S.Credits()==0 && !S.Study(1,S.Revision()) && S.Foundry().Research==33);
        assert(S.BuildSpec().Tech==(Patent.TechFor(1)|33) && S.Foundry().Cards[0]==Sold);
        Reload(S);
        Sim Reject;
        auto Bad=S.Snapshot();
        Bad.Research42={};
        assert(!Reject.Restore(Bad));
        Bad=S.Snapshot();
        Bad.Product.Cards[0].Tech|=Patent.TechFor(1);
        assert(!Reject.Restore(Bad));
        Bad=S.Snapshot();
        Bad.Research42.ReleasedAt=2;
        assert(!Reject.Restore(Bad));
        Ship(S);
        S.Advance(float(S.EffectiveTransitDuration()));
        assert(S.ApprovedCount()==2 && S.BeginNextOrder(S.Revision()));
        assert(S.Research42()==Patent && S.BuildSpec().Tech==(Patent.TechFor(2)|33));
        assert(!S.Starter() && S.Credits()==2 && S.Foundry().Cards[0]==Sold);
        Reload(S);
    }
}

int main()
{
    CheckProofs();
    auto Company=Sim::NewCompany(true);
    assert(!Company.CanRelease42() && !Company.Choose42(1,Company.Revision()));
    Ship(Company);
    assert(!Company.ApprovedCount() && !Company.Choose42(2,Company.Revision()));
    Company.Advance(float(Company.EffectiveTransitDuration()));
    assert(Company.ApprovedCount()==1);
    for(int Design=1; Design<=3; ++Design) Product(Company,Design);
    std::puts("RESEARCH42_PASS");
}
