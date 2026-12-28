#include <cassert>
#include <cstdio>
#include <cstdint>
using uint8=std::uint8_t;
using uint16=std::uint16_t;
using int32=std::int32_t;
#include "RelayDiagnostics39.h"
#include "WorkshopInteraction.h"

using namespace Vectra;

int main()
{
    int Count=0;
    for(int Banks : {2,4,6,8})
    for(unsigned Mask=0; Mask<(2u<<Banks); ++Mask)
    {
        auto D=FAssemblyDefects::Clean();
        D.ColdMask=uint16(Mask);
        float Peaks[9]{};
        for(int I=0;I<=Banks;++I) Peaks[I]=225.f;
        const auto Plan=FJointPlan52::Inspect(Peaks,Banks,D);
        assert(Plan.Required()==Mask && Plan.Targets(-1)==Mask && !Plan.Targets(9));
        unsigned Seen=0;
        assert(Plan.Multiple()==bool(Mask && (Mask&(Mask-1))));
        for(int Slot=Plan.Next(-1);Slot>=0;Slot=Plan.Next(Slot))
        {
            const unsigned Bit=1u<<Slot;
            assert(Plan.Targets(Slot)==Bit && !(Seen&Bit));
            Seen|=Bit;
            const auto Remaining=FJointPlan52::Untouched(Mask,Slot);
            assert(Remaining==(Mask^Bit));
            auto Pads=FPadRun::Sequential(Banks);
            if(Slot) Pads.Remove(Slot-1);
            assert(Pads.Valid(Banks) && Pads.Count()==Banks-int(Slot!=0));
            for(int I=1;I<=Banks;++I) assert(Pads.Has(I-1)==(I!=Slot));
        }
        assert(Mask==Seen);
        ++Count;
    }
    auto D=FAssemblyDefects::Clean();
    float Peaks[9]{215.f,235.f,235.01f,250.f,250.01f,214.99f,225.f,225.f,225.f};
    auto Plan=FJointPlan52::Inspect(Peaks,8,D);
    assert(Plan.High==12 && Plan.Burnt==16 && Plan.Cold==32 && Plan.Offered()==48);
    Peaks[4]=Peaks[5]=225.f;
    Plan=FJointPlan52::Inspect(Peaks,8,D);
    assert(!Plan.Required() && Plan.Offered()==12 && Plan.Next(-1)==2 && Plan.Next(2)==3 && Plan.Next(3)==-1);
    D.bColdSolderJoint=true;
    assert(FJointPlan52::Inspect(Peaks,8,D).Offered()==2);

    constexpr auto Card=StarterBoards[1];
    constexpr auto Stock=FGpuTuning::Stock();
    constexpr auto Clean=FAssemblyDefects::Clean();
    D=Clean;
    D.ColdMask=4;
    FDiagnostics39 Offline;
    Offline.Advance(2,119,Card,Stock,1.f,{},D);
    assert(!Offline.Verified52(0,2) && !Offline.Verified52(1,2));
    Offline.Advance(2,120,Card,Stock,1.f,{},D);
    assert(Offline.Verified52(0,2) && !Offline.Verified52(1,2) && Offline.Bad[1]==120);
    assert(!Offline.HeatErrors52 && !Offline.TimingErrors52);
    assert(!FStockProbe52::Compare(2,Card,1.f,{},D).Clear(2));
    D.ColdMask=30;
    FDiagnostics39 Stop;
    Stop.Advance(2,120,Card,Stock,1.f,{},D);
    assert(Stop.Stopped && !Stop.Verified52(0,2) && !Stop.Checked[0]);
    Stop.Ticks=120;
    assert(!Stop.Finished52(2) && !Stop.Verified52(1,2));
    auto Hot=Clean;
    Hot.MissingVramPads=1;
    FDiagnostics39 Heat;
    Heat.Advance(2,120,Card,Stock,1.f,{},Hot);
    assert(Heat.Stopped && !Heat.Verified52(0,2) && !Heat.TimingErrors52);
    assert(Heat.HeatErrors52 && Heat.Errors>0);
    FDiagnostics39 Timing;
    auto Tune=Stock;
    Tune.MemClockSteps=10;
    Timing.Advance(2,120,Card,Tune,1.f,{},Clean);
    assert(Timing.Errors && Timing.TimingErrors52);
    const auto Baseline=FStockProbe52::Compare(2,Card,1.f,{},Clean);
    assert(Baseline.Clear(2) && Tune.MemClockSteps==10 && !Baseline.Errors);
    for(int Page : {1,2,3})
    for(auto Fault : {Clean,D,Hot})
    {
        FDiagnostics39 Actual;
        for(int T=1;T<=Actual.Limit(Page);++T) Actual.Advance(Page,T,Card,Stock,.98f,{},Fault);
        const auto Estimate=FStockProbe52::Compare(Page,Card,.98f,{},Fault);
        assert(Actual.Stopped==Estimate.Stopped && Actual.Errors==Estimate.Errors && Actual.Ticks==Estimate.Ticks);
        assert(Actual.PeakMemory==Estimate.Memory && Actual.PeakCore==Estimate.Core);
        assert(Actual.Throttled==Estimate.Throttled && Actual.Artifacts==Estimate.Artifacts);
    }
    std::printf("%d joint masks, M02 %d/120 errors, OC %d vs stock %d, heat trip %.1f C\n",
        Count,Offline.Bad[1],Timing.Errors,Baseline.Errors,Heat.PeakMemory);
}
