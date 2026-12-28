// Native C++20. No Unreal, bank or audio device required.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
using uint8=std::uint8_t;
using uint16=std::uint16_t;
using int32=std::int32_t;
#include "../Source/Vectra/BenchFault47.h"
#include "../Source/Vectra/RelayDiagnostics39.h"

using namespace Vectra;

int main()
{
    using Cue=EBenchCue47;
    constexpr auto Card=StarterBoards[1];
    constexpr auto Clean=FAssemblyDefects::Clean();
    constexpr auto Stock=FGpuTuning::Stock();
    auto Low=Stock,High=Stock;
    Low.UnderSteps=2;
    High.ClockOffsetSteps=2;
    assert(ElectricDrive54(Stock)==0 && ElectricDrive54(Low)<0 && ElectricDrive54(High)>0);
    auto Check=[](const FTunedBenchResult& Sample,const FAssemblyDefects& D,const FGpuTuning& Tune,
                  Cue Expected,const char* Word)
    {
        const auto Observed=BenchCue47(Sample,D,Tune);
        assert(Observed==Expected);
        const auto Caption=BenchCaption47(Observed,Sample,D,Tune);
        assert(bool(*Caption.Sound)==(Observed!=Cue::None));
        assert(std::strstr(Caption.Action,Word));
    };
    Check({},Clean,Stock,Cue::None,"");
    for(auto Board:{StarterBoards[0],Card,Boards[0],Boards[1],Boards[2]})
        for(int Tick=0;Tick<=BenchRunTicks;++Tick)
            Check(ReadBenchmarkTuned(Board,float(Tick)/BenchRunTicks,Stock),Clean,Stock,Cue::None,"");

    // Same workload, changing only pad seating or commanded fan speed.
    auto Pads=Clean;
    Pads.MisalignedVramPads=1;
    Check(ReadBenchmarkTuned(Card,.5f,Stock,1.f,{},Pads),Pads,Stock,Cue::Bearing,"reseat");
    Check(ReadBenchmarkTuned(Card,.5f,Stock),Clean,Stock,Cue::None,"");
    auto Fast=Stock;
    Fast.Fan40=Fast.Fan65=Fast.Fan90=36;
    Check(ReadBenchmarkTuned(Card,.5f,Fast),Clean,Fast,Cue::Bearing,"speed");

    // Follow the actual test only through the protection trip. The pulse
    // precedes throttle and the cooler instruction reflects the assembly.
    auto Dry=Clean;
    Dry.bThermalPasteApplied=false;
    const auto Run=ReadBenchmarkRun(Card,Stock,1.f,{},Dry);
    assert(Run.FirstFaultTick>0);
    int Pulse=-1,Heat=-1;
    for(int Tick=0;Tick<=Run.FirstFaultTick;++Tick)
    {
        const auto S=ReadBenchmarkTuned(Card,float(Tick)/BenchRunTicks,Stock,1.f,{},Dry);
        const auto Heard=BenchCue47(S,Dry,Stock);
        if(Heard==Cue::Pulse && Pulse<0) Pulse=Tick;
        if(Heard==Cue::Heat && Heat<0) Heat=Tick;
        if(Heard==Cue::Heat || Heard==Cue::Pulse) Check(S,Dry,Stock,Heard,"paste");
    }
    assert(Pulse>0 && Heat>Pulse);
    Check(Run.Fault,Dry,Stock,Cue::Heat,"paste");

    // The protected load shares the diagnostic without needing a scored lap.
    auto Missing=Clean;
    Missing.MissingVramPads=1;
    FDiagnostics39 Probe;
    Probe.Advance(2,Probe.Limit(2),Card,Stock,1.f,{},Missing);
    assert(Probe.Last.Metrics.VramOverheat);
    Check(Probe.Last,Missing,Stock,Cue::Heat,"pad");

    auto Open=Clean;
    Open.ColdMask=1;
    const auto NoPost=ReadBenchmarkTuned(Card,0.f,Stock,1.f,{},Open);
    assert(NoPost.Reading.Usage==0.f);
    Check(NoPost,Open,Stock,Cue::Buzz,"joint");
    auto Overclock=Stock;
    Overclock.ClockOffsetSteps=10;
    Check(ReadBenchmarkTuned(Card,0.f,Overclock),Clean,Overclock,Cue::None,"");
    Check(ReadBenchmarkTuned(Card,.25f,Overclock),Clean,Overclock,Cue::Buzz,"core");
    auto Undervolt=Stock;
    Undervolt.UnderSteps=15;
    Check(ReadBenchmarkTuned(Card,.25f,Undervolt),Clean,Undervolt,Cue::Buzz,"undervolt");
    Check(ReadBenchmarkTuned(Card,.25f,Stock),Clean,Stock,Cue::None,"");
    std::puts("Bench fault cues and repair guidance passed");
}
