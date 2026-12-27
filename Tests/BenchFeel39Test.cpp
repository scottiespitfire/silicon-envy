#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/Vectra/BenchFeel39.h"
#include <cassert>
#include <cstdio>

using namespace Vectra::Bench39;

static void PadTargets()
{
    FPadPick P;
    assert(P.Target()==-1);
    P.Consider(0,1.1,0.,false);
    P.Consider(1,-1.1,0.,false);
    assert(P.Between() && P.Target()==-1);
    P.Consider(2,.2,0.,true);
    assert(!P.Between() && P.Taken && P.Target()==-1);
    P={};
    P.Consider(0,1.4,0.,false);
    assert(P.Target()==-1);
    P.Consider(4,1.4,0.,false);
    assert(P.Target()==4);
    P.Consider(5,.08,.06,false);
    assert(P.Target()==5);
    // A near-centre placement helps, but an unsafe drop is still possible.
    const FPadFit Centre=PadFit(.09,-.09,false);
    assert(Centre.X==0. && Centre.Y==0. && Centre.Coverage==100.f);
    assert(PadFit(.13,0.,true).Clean());
    assert(!PadFit(.24,0.,false).Clean());
    assert(PadFit(.29,0.,false).Overhang && PadFit(0.,-.31,true).Overhang);
    assert(PadFit(.4,.8,false).Coverage==PadFit(.8,.4,true).Coverage);
    assert(PadFit(3.,4.,true).Coverage==0.f);
    float Prior=100.f;
    for(int I=0; I<=1550; ++I)
    {
        const auto Fit=PadFit(I/1000.,0.,false);
        assert(Fit.Coverage<=Prior && Fit.Coverage>=0.f);
        Prior=Fit.Coverage;
    }
}

static void LeadsAndTools()
{
    // Clicking a dock never installs a lead. A second off-target click fails.
    assert(Drop(false,true,true,0.,false)==EDrop::Carry);
    assert(Drop(false,false,false,196.,false)==EDrop::Latch);
    assert(Drop(true,false,false,3600.,true)==EDrop::Carry);
    assert(Drop(true,true,true,3600.,false)==EDrop::Miss);
    assert(Drop(true,true,true,3600.,true)==EDrop::Seat);
    assert(Drop(false,true,false,3600.,true)==EDrop::Carry);
    assert(Drop(false,false,false,3600.,true)==EDrop::Seat);
    assert(Drop(false,false,false,3600.,false)==EDrop::Miss);
    assert(PlugTravel(.09)==1. && PlugTravel(1.)==0.);
    assert(Abs(PlugTravel(.20)-.08)<1.e-8 && PlugTravel(.24)<1.e-8);
    assert(LatchLift(0.)==0. && LatchLift(1.)==0. && LatchLift(.10)>.99);
    double Last=1.;
    for(int I=-50; I<=420; ++I)
    {
        const double Travel=PlugTravel(I/1000.);
        assert(Travel<=Last && Travel>=0.);
        Last=Travel;
    }
    assert(!StrokeSound(false,0.,2.) && !StrokeSound(true,.1,.05));
    assert(StrokeSound(true,0.,.18) && StrokeSound(false,.002,.42));
}

int main()
{
    PadTargets();
    LeadsAndTools();
    assert(Joint(214.99f)==EHeat::Cold && Service(214.99f,false));
    assert(Joint(215.f)==EHeat::Target && Joint(235.f)==EHeat::Target);
    assert(Joint(236.f)==EHeat::High && !Service(250.f,false));
    assert(Joint(250.1f)==EHeat::Scorched && Service(250.1f,false));
    assert(Service(224.f,true) && !Service(224.f,false));
    for(int Banks=2; Banks<=8; Banks+=2)
    {
        for(int Count=0; Count<Banks; ++Count)
        {
            assert(AfterPaste(Count,Banks)==1);
            assert(AfterPad(Count,Banks,1.f,false)==1);
        }
        assert(AfterPaste(Banks,Banks)==3);
        assert(AfterPad(Banks,Banks,.8999f,false)==2);
        assert(AfterPad(Banks,Banks,1.f,true)==2);
        assert(AfterPad(Banks,Banks,.90f,false)==3);
    }
    std::puts("BenchFeel39 PASS: placement, risk, thermal order, leads and sound");
}
