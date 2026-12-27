#include <cassert>
#include <cstdint>
#include <cstdio>
using uint8 = std::uint8_t;
using uint16 = std::uint16_t;
#include "GpuTuning.h"
#include "FounderProfile.h"
using namespace Vectra;

static_assert(BenchRunTicks==240 && HairpinFirstTick==142 && HairpinLastTick==168 && PeakFirstTick==200);
static constexpr auto Eli = StarterBoards[0], Nora = StarterBoards[1];
static constexpr FGpuTuning Efficient{3,90,0,0,0};

static int CheckFault(const FAssemblyDefects& D, EBenchSymptom Symptom, FGpuTuning Tune={})
{
    const auto Run=ReadBenchmarkRun(Nora,Tune,1.f,{},D);
    assert(!Run.Stable && Run.FirstFaultTick>=0 && !Run.Final.PassedSpec && !Run.Final.Metrics.TunedScore);
    assert(Run.Fault.Metrics.Symptom==Symptom && !Run.Fault.PassedSpec);
    assert(!EvaluateRunChallenge(1,Nora,Tune,1.f,{},D));
    // Walk every due tick even if a frame spans the whole test.
    for (int Hz : {30,60,120,1,0})
    {
        int Tick=0, Fault=-1;
        for (int Frame=0; Tick<=BenchRunTicks && Fault<0; ++Frame)
        {
            const int Through=Hz ? std::min(BenchRunTicks,Frame*BenchRunHz/Hz) : BenchRunTicks;
            for (; Tick<=Through; ++Tick)
            {
                const float P=float(Tick)/BenchRunTicks;
                const auto S=ReadBenchmarkTuned(Nora,P,Tune,1.f,{},D);
                if (S.Metrics.FailReason!=EBenchFailReason::None && P>=S.Metrics.CrashProgress)
                {
                    Fault=Tick;
                    assert(S.Metrics==Run.Fault.Metrics && S.Reading==Run.Fault.Reading);
                    break;
                }
            }
        }
        assert(Fault==Run.FirstFaultTick);
    }
    return Run.FirstFaultTick;
}

int main()
{
    const auto Clean=FAssemblyDefects::Clean();
    assert(Clean==FAssemblyDefects{} && !Clean.HasAnyDefect());
    FFounderProfile Repairer,Other;
    Repairer.Story=1;
    assert(Repairer.AfterScorch(1.f)==.95f && Other.AfterScorch(1.f)==.90f);
    assert(Repairer.AfterScorch(.77f)==.74f && Other.AfterScorch(.77f)==.74f);
    // After reworking the site, even a worn first board must still be viable.
    for(int Grade=740; Grade<=1140; ++Grade)
    {
        const auto Repaired=ReadBenchmarkRun(Eli,{},Grade/1000.f,{},Clean);
        assert(Repaired.Stable && Repaired.Final.PassedSpec);
    }
    const auto First=ReadBenchmarkRun(Eli,{},1.f,{},Clean);
    assert(First.Stable && First.FirstFaultTick==-1 && First.Final.PassedSpec && First.Final.Metrics.TunedScore==8400);
    assert(!EvaluateRunChallenge(1,Eli,Efficient,1.f,{},Clean));
    auto D=Clean;
    D.ColdMask=1;
    assert(D!=Clean && D.HasAnyDefect() && CheckFault(D,EBenchSymptom::ProcessorContact)==20);
    const auto NoPost=ReadBenchmarkRun(Nora,{},1.f,{},D).Fault;
    assert(!NoPost.Reading.FPS && !NoPost.Metrics.TunedScore && NoPost.Metrics.EffectiveVramGB==8);
    D.ColdMask=1|2|8;
    assert(ReadBenchmarkRun(Nora,{},1.f,{},D).Fault.Metrics.EffectiveVramGB==4);
    D.ColdMask=2|8;
    assert(CheckFault(D,EBenchSymptom::MemoryContact)==154);
    D.ColdMask=8;
    assert(ReadBenchmarkRun(Nora,{},1.f,{},D).Fault.Metrics.EffectiveVramGB==6);
    D.ColdMask=30;
    assert(CheckFault(D,EBenchSymptom::MemoryContact)==29);
    assert(ReadBenchmarkRun(Nora,{},1.f,{},D).Fault.Metrics.EffectiveVramGB==0);
    D.ColdMask=1u<<8;
    assert(ReadBenchmarkRun(Boards[2],{},1.f,{},D).Fault.Metrics.EffectiveVramGB==28);
    D.ColdMask=0;
    D.bColdSolderJoint=true;
    assert(ReadBenchmarkRun(Nora,{},1.f,{},D).Fault.Metrics.EffectiveVramGB==6);
    D=Clean; D.bCoolerFilmRemoved=false;
    CheckFault(D,EBenchSymptom::CoolerContact);
    D=Clean; D.bThermalPasteApplied=false;
    CheckFault(D,EBenchSymptom::CoolerContact);
    D=Clean; D.TotalVramChips=4; D.MissingVramPads=1;
    CheckFault(D,EBenchSymptom::MemoryHeat);
    D=Clean; D.bLiquidMetalShort=true;
    assert(CheckFault(D,EBenchSymptom::Spill)==15);
    CheckFault(Clean,EBenchSymptom::ClockLimit,{10,100,0,0,0});
    const auto Stock=ReadBenchmarkRun(Nora,{},1.f,{},Clean);
    const auto Tuned=ReadBenchmarkRun(Nora,Efficient,1.f,{},Clean);
    assert(Stock.Stable && Stock.Final.PassedSpec && Stock.HairpinMinFPS>=60.f && Stock.PeakMaxWatts>115.f);
    assert(!EvaluateRunChallenge(1,Nora,{},1.f,{},Clean));
    assert(Tuned.Final.PassedSpec && Tuned.HairpinMinFPS>=60.f && Tuned.PeakMaxWatts<=115.f);
    assert(Tuned.PeakMaxWatts>Tuned.Final.Reading.Watts);
    // This setting passes the old endpoint check while exceeding the power
    // budget inside the peak interval. Do not award it on a skipped frame.
    const FGpuTuning NearMiss{0,95,0,0,1};
    const auto Spike=ReadBenchmarkRun(Nora,NearMiss,1.f,{},Clean);
    assert(EvaluateChallenge(1,ReadBenchmarkTuned(Nora,BenchFlightStart+.25f,NearMiss),Spike.Final));
    assert(Spike.PeakMaxWatts>115.f && !EvaluateRunChallenge(1,Nora,NearMiss,1.f,{},Clean));
    float Minimum=10000.f, Maximum=0.f;
    for(int Tick=142; Tick<=168; ++Tick)
        Minimum=std::min(Minimum,ReadBenchmark(Nora,Tick/240.f,Efficient).FPS);
    for(int Tick=200; Tick<=240; ++Tick)
        Maximum=std::max(Maximum,ReadBenchmark(Nora,Tick/240.f,Efficient).Watts);
    assert(Tuned.HairpinMinFPS==Minimum && Tuned.PeakMaxWatts==Maximum);
    for (int Grade=1000; Grade<=1140; ++Grade)
        assert(EvaluateRunChallenge(1,Nora,Efficient,Grade/1000.f,{},Clean));
    std::printf("POWER_ON_PASS 141 grades, Nora stock %.2f fps %.2f W, tuned %.2f fps %.2f W %d pts\n",
        Stock.HairpinMinFPS,Stock.PeakMaxWatts,Tuned.HairpinMinFPS,Tuned.PeakMaxWatts,Tuned.Final.Metrics.TunedScore);
}
