#include "../Source/Vectra/BenchService41.h"
#include "../Source/Vectra/CompanySimulation.h"
#include <cassert>
#include <cstdio>

using Vectra::FBenchService41;
using Vectra::FCompanySimulation;

static void Hold(FBenchService41& Tool)
{
    for(int I=0; I<54; ++I) Tool.Stroke(true,true,1./60.);
    assert(Tool.Holding() && Tool.Ready() && !Tool.Confirming);
    Tool.Stroke(false,false,0.);
    assert(Tool.Confirming && !Tool.Holding());
}

int main()
{
    static_assert(FBenchService41::Contact(.6,-.3));
    static_assert(!FBenchService41::Contact(.9,.9));
    FBenchService41 Tool;
    assert(!Tool.Begin(0,5,-1,false));
    assert(Tool.Begin(0,5,0,true));
    Tool.Stroke(true,true,30.); // No instant threshold on a hitch.
    assert(!Tool.Ready());
    Tool.Stroke(true,false,.05);
    assert(Tool.Seconds==0.);
    Tool.Stroke(false,true,0.);
    assert(!Tool.Active() && !Tool.Confirm(0,5,0));
    assert(Tool.Begin(0,5,0,true));
    Hold(Tool);
    assert(Tool.Confirm(0,5,0) && !Tool.Confirm(0,5,0));
    assert(Tool.Begin(0,5,18,false));
    Tool.Stroke(false,false,.02); // Pick, then press over the target.
    assert(Tool.Holding());
    Hold(Tool);
    assert(!Tool.Confirm(0,5,17));
    assert(Tool.Begin(0,5,18,false));
    Hold(Tool);
    assert(!Tool.Confirm(1,5,18));

    FCompanySimulation Sim;
    assert(Sim.BuyKit(Sim.Revision()));
    Sim.Advance(FCompanySimulation::DeliverySeconds);
    assert(Sim.Unpack(Sim.Revision()));
    assert(Sim.TakeKit(Sim.Revision()) && Sim.SetDown(Sim.Revision()));
    for(int I=0; I<Sim.ChipsRequired()+3; ++I) assert(Sim.FitNext(Sim.Revision()));
    const int Design=Sim.GetOrder().Lab.Selection();
    const int Before=Sim.Cash();
    assert(Sim.StartBenchmark(Sim.Revision()));
    Sim.Advance(FCompanySimulation::BenchmarkSeconds);
    assert(Sim.HasResult());
    assert(Sim.Assembled() && Sim.ScorchPower41(Design));
    assert(!Sim.HasResult() && !Sim.LiftCard(Sim.Revision()));
    assert(!Sim.StartBenchmark(Sim.Revision()) && !Sim.ReplacePower41(Design,Sim.Revision()));
    assert(Sim.UndoFit(Sim.Revision()) && !Sim.ReplacePower41(Design,Sim.Revision()));
    assert(Sim.UndoFit(Sim.Revision()) && Sim.Fitted()==2 && Sim.PowerDamaged41(Design));
    const int Price=Sim.RepairPrice41();
    assert(Price==18 && Tool.Begin(Design,Sim.Revision(),Price,false));
    Hold(Tool);
    const unsigned Old=Sim.Revision();
    const auto Saved=Sim.Snapshot();
    assert(Sim.Restore(Saved) && Sim.PowerDamaged41(Design));
    assert(!Tool.Confirm(Design,Sim.Revision(),Price));
    assert(!Sim.ReplacePower41(Design,Old) && Sim.Cash()==Before);
    assert(Tool.Begin(Design,Sim.Revision(),Price,false));
    Hold(Tool);
    assert(Tool.Confirm(Design,Sim.Revision(),Price));
    assert(Sim.ReplacePower41(Design,Sim.Revision()));
    assert(!Sim.PowerDamaged41(Design) && !Sim.ReplacePower41(Design,Sim.Revision()));
    assert(Sim.Cash()==Before-Price && Sim.FitNext(Sim.Revision()) && Sim.FitNext(Sim.Revision()));
    assert(!Sim.HasResult() && !Sim.LiftCard(Sim.Revision()));
    assert(Sim.StartBenchmark(Sim.Revision()));
    Sim.Advance(FCompanySimulation::BenchmarkSeconds);
    assert(Sim.HasResult() && Sim.Cash()==Before-Price);
    std::puts("BenchService41 PASS");
}
