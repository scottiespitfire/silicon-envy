#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
using uint8=std::uint8_t;
using uint16=std::uint16_t;
using int32=std::int32_t;
#include "RelayDiagnostics39.h"
#include "BenchFeel39.h"

// A byte stream for the portable field-order check. Real profile migration is
// exercised by the Unreal save route separately.
struct FMath { static float Clamp(float T,float A,float B){return std::clamp(T,A,B);} };
struct FArchive
{
    std::vector<uint8> Bytes;
    size_t Index=0;
    bool Read=false,Error=false;
    bool IsLoading() const {return Read;}
    bool IsError() const {return Error;}
    template<class T> FArchive& operator<<(T& V)
    {
        if(!Read) Bytes.resize(Index+sizeof(T));
        if(Index+sizeof(T)>Bytes.size()) Error=true;
        else if(Read) std::memcpy(&V,Bytes.data()+Index,sizeof(T));
        else std::memcpy(Bytes.data()+Index,&V,sizeof(T));
        Index+=sizeof(T);
        return *this;
    }
};
#include "Relay37.h"

using namespace Vectra;

static void CheckJointLabels()
{
    int Cases=0;
    for(const auto& Card : {StarterBoards[0],StarterBoards[1],Boards[1],Boards[2]})
    {
        const int Banks=Card.ChipsRequired();
        for(int Mask=0; Mask<(2<<Banks); ++Mask)
        for(bool Legacy : {false,true})
        {
            // No slot information means one missing bank, historically M01.
            // Any explicit mask, including a processor-only one, takes priority.
            FRun37 Saved;
            Saved.Id=1;
            Saved.Spec=Card;
            Saved.Defects.ColdMask=uint16(Mask);
            Saved.Defects.bColdSolderJoint=Legacy;
            FArchive Ar;
            assert(Saved.Fields(Ar));
            Ar.Read=true; Ar.Index=0;
            FRun37 Restored;
            assert(Restored.Fields(Ar) && Restored==Saved);
            const auto& D=Restored.Defects;
            const int Expected=Mask==0 && Legacy ? 2 : Mask;
            assert(D.EffectiveColdMask()==Expected);
            int Missing=0, First=0;
            FDiagnostics39 Probe;
            Probe.Advance(2,1,Card,{},1.f,{},D);
            for(int Slot=1; Slot<=Banks; ++Slot)
            {
                const bool Offline=(Expected&(1<<Slot))!=0;
                if(Offline && !First) First=Slot;
                Missing+=int(Offline);
                assert(Bench39::Service(225.f,(D.EffectiveColdMask()&(1u<<Slot))!=0)==Offline);
                if(!Probe.Stopped) assert(Probe.Checked[Slot-1]==1 && Probe.Bad[Slot-1]==int(Offline));
            }
            assert(D.FirstColdBank()==First);
            assert(Probe.Stopped==bool((Expected&1) || Missing==Banks));
            const auto Run=ReadBenchmarkRun(Card,{},1.f,{},D);
            const auto& M=Run.FirstFaultTick<0 ? Run.Final.Metrics : Run.Fault.Metrics;
            assert(M.EffectiveVramGB==Card.MemoryGB-Missing*Card.PackageGB);
            if(Expected&1) assert(M.Symptom==EBenchSymptom::ProcessorContact);
            else if(Missing) assert(M.Symptom==EBenchSymptom::MemoryContact && Run.FirstFaultTick==(Missing==Banks ? 29 : 154));
            else assert(Run.Stable && Run.Final.PassedSpec && Run.FirstFaultTick<0);
            ++Cases;
        }
    }
    std::printf("Relay joint labels, archive, probe and rework: %d cases passed\n",Cases);
}

int main()
{
    CheckJointLabels();
    constexpr auto Card=StarterBoards[1];
    const auto Clean=FAssemblyDefects::Clean();
    auto Tune=FGpuTuning::Stock();
    for(int Tick=0; Tick<=BenchRunTicks; ++Tick)
    {
        const float P=float(Tick)/BenchRunTicks;
        assert(ReadBenchmark(Card,P)==ReadBenchmarkTuned(Card,P,Tune).Reading);
    }
    const auto Stock=ReadBenchmarkRun(Card,Tune,1.f,{},Clean);
    assert(Stock.Stable && !Stock.Artifacts && Stock.Final.PassedSpec);
    assert(EvaluateRunChallenge(1,Card,{3,90,0,0,0},1.f,{},Clean));
    assert(Tune.AdjustPoint(0,5));
    const auto UV=ReadBenchmarkRun(Card,Tune,1.f,{},Clean);
    assert(UV.Stable && UV.Final.PassedSpec && UV.PeakMaxWatts<Stock.PeakMaxWatts);
    assert(UV.Final.Reading.Celsius<Stock.Final.Reading.Celsius);
    assert(Tune.AdjustPoint(0,10) && !Tune.AdjustPoint(0,1));
    const auto UVFault=ReadBenchmarkRun(Card,Tune,1.f,{},Clean);
    assert(UVFault.FirstFaultTick>0 && UVFault.Artifacts>0 && !UVFault.Stable);
    assert(UVFault.Fault.Metrics.Symptom==EBenchSymptom::ClockLimit);
    Tune.UnderSteps=16;
    assert(!Tune.Valid());
    Tune=FGpuTuning::Stock();
    assert(Tune.AdjustPoint(2,1) && Tune.Valid() && Tune.Fan65==17);
    assert(Tune.CurveRPM(40.f)==800 && Tune.CurveRPM(65.f)==1700 && Tune.CurveRPM(90.f)==2600);
    assert(Tune.CurveRPM(52.5f)==1250);
    {
        FArchive Ar;
        FRunBook37 Archive;
        Archive.Serial=1; Archive.Latest.Id=1; Archive.Latest.Spec=Card;
        Archive.Latest.Tune=Tune;
        Archive.Pin=Archive.Latest;
        FGpuTuning Current=Tune, Passing=Tune;
        Current.UnderSteps=4;
        assert(Archive.Fields(Ar));
        const auto OldSize=Ar.Index;
        assert(Archive.Fields39(Ar,Current,Passing));
        assert(Ar.Index==OldSize+FRunBook37::TrimBytes39);
        FRunBook37 Loaded;
        FGpuTuning A,B;
        Ar.Read=true; Ar.Index=0;
        assert(Loaded.Fields(Ar) && !Loaded.Latest.Tune.Fan40);
        assert(Loaded.Fields39(Ar,A,B) && A==Current && B==Passing && Loaded==Archive);
        Ar.Index=OldSize;
        Ar.Bytes[OldSize+1]=37;
        assert(!Loaded.Fields39(Ar,A,B));
    }
    Tune.AdjustPoint(2,100);
    assert(Tune.Fan65==Tune.Fan90);
    const auto Loud=ReadBenchmarkTuned(Card,1.f,Tune);
    Tune.AdjustPoint(2,-100);
    const auto Quiet=ReadBenchmarkTuned(Card,1.f,Tune);
    assert(Quiet.Reading.Celsius>Loud.Reading.Celsius && Loud.Metrics.NoiseDBA>Quiet.Metrics.NoiseDBA);
    Tune.Fan90=7;
    assert(!Tune.Valid());
    Tune.SetFanCurveMode(EFanCurveMode::Balanced);
    assert(Tune.IsStock());
    for(int Page=1;Page<=3;++Page)
    {
        FDiagnostics39 One,Many;
        const int End=FDiagnostics39::Limit(Page);
        One.Advance(Page,End+200,Card,Tune,1.f,{},Clean);
        for(int N=1;N<=End;++N) Many.Advance(Page,N,Card,Tune,1.f,{},Clean);
        assert(One.Ticks==End && Many.Ticks==End && !One.Errors && !One.Stopped);
        assert(One.Last.Reading==Many.Last.Reading && One.Last.Metrics==Many.Last.Metrics);
        assert(One.PeakCore==Many.PeakCore && One.PeakMemory==Many.PeakMemory);
        assert(Page==1 ? !One.Checked[0] : One.Checked[0]==End);
        if(Page==3) assert(One.PeakCore>Stock.Final.Reading.Celsius+10.f);
        std::printf("Probe %d   %d samples   peak %.1f C   memory %.1f C\n",Page,End,One.PeakCore,One.PeakMemory);
    }
    FDiagnostics39 Missing;
    auto Damage=Clean;
    Damage.ColdMask=4;
    Missing.Advance(2,120,Card,Tune,1.f,{},Damage);
    assert(Missing.Bad[1]==120 && Missing.Errors==120 && !Missing.Bad[0] && !Missing.Bad[2]);
    Damage=Clean; Damage.bLiquidMetalShort=true;
    auto OfflineDefect=Clean;
    OfflineDefect.ColdMask=(2u<<(Card.MemoryGB/Card.PackageGB))-2u;
    FDiagnostics39 Offline;
    Offline.Advance(1,120,Card,Tune,1.f,{},OfflineDefect);
    assert(Offline.Stopped && Offline.Ticks==1 && !Offline.Last.Metrics.EffectiveVramGB);
    FDiagnostics39 Trip;
    Trip.Advance(3,600,Card,Tune,1.f,{},Damage);
    assert(Trip.Stopped && Trip.Ticks==1 && !Trip.Checked[0]);
    FDiagnostics39 BadMem;
    Tune.MemClockSteps=10;
    BadMem.Advance(2,120,Card,Tune,1.f,{},Clean);
    assert(BadMem.Artifacts && BadMem.FirstArtifact && BadMem.Errors && BadMem.FirstError);
    assert(!BadMem.Stopped && BadMem.Ticks==120);
    Tune=FGpuTuning::Stock();
    Damage=Clean; Damage.MissingVramPads=1;
    FDiagnostics39 Pad;
    Pad.Advance(3,600,Card,Tune,1.f,{},Damage);
    assert(Pad.Stopped && Pad.Throttled && Pad.Ticks<600);
    std::puts("Relay39: stock, unsafe trims, curve, stable/hitched probes, memory, short and pad trip passed");
}
