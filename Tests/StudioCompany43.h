#pragma once
#include <cassert>
#include <cstdio>
#include <cstdint>
using uint8=std::uint8_t;
using uint16=std::uint16_t;
#include "CompanySimulation.h"
#include "GpuTuning.h"
namespace StudioTests {
    using namespace Vectra;
    using Sim=FCompanySimulation;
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
        assert(S.ApprovedCount()==S.JobIndex());
    }


    inline void Reopen(Sim& S)
    {
        const auto Save=S.Snapshot();
        Sim Next;
        assert(Next.Restore(Save) && Next.Snapshot()==Save);
        assert(Next.Statement().Balance==S.Cash() && Next.Statement()==S.Statement());
        S=Next;
    }
    inline Sim Graduate(int Count=5)
    {
        Sim S=Sim::NewCompany(true);
        for(int J=0;J<Count;++J)
        {
            if(J) assert(S.BeginNextOrder(S.Revision()));
            Ship(S);
            S.Advance(float(S.EffectiveTransitDuration()));
            assert(S.ApprovedCount()==J+1);
            Reopen(S);
        }
        return S;
    }
    inline void Pair(Sim& S,int Route)
    {
        assert(S.StartPair(Route,S.Revision()));
        Reopen(S);
        S.Advance(float(FPairOrders::Duration)+.1f);
        assert(S.CollectPair(S.Revision()));
        Reopen(S);
    }
}
