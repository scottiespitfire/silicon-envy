#pragma once

#include "GpuTuning.h"

namespace Vectra
{
    // Temporary protected rig loads. No writes to the card, appraisal or
    // customer ledger. Only the scored city run can certify a configuration.
    struct FDiagnostics39
    {
        int Ticks=0, Errors=0, Artifacts=0, FirstError=0, FirstArtifact=0, Throttled=0;
        int Checked[8]{}, Bad[8]{};
        float Core[601]{}, Memory[601]{};
        float PeakCore=0, PeakMemory=0, PeakW=0, PeakRPM=0;
        FTunedBenchResult Last{};
        bool Stopped=false;

        static constexpr int Limit(int Page) { return (Page==3 ? 30 : 6)*BenchRunHz; }

        void Advance(int Page,int Through,const FBoardSpec& Board,const FGpuTuning& Tune,
                     float SQ,FBenchTuningConfig Config,const FAssemblyDefects& Defects)
        {
            if(Page<1 || Page>3 || !Tune.Valid()) return;
            const int Banks=std::clamp(Board.ChipsRequired(),1,8);
            while(!Stopped && Ticks<std::min(Through,Limit(Page)))
            {
                ++Ticks;
                const float Seconds=float(Ticks)/BenchRunHz;
                // Keep repeated stress cycles at full load after warm-up.
                // Accumulated heat exposes marginal coolers and memory pads.
                const float Soak=1.f-std::exp(-Seconds/11.f);
                Config.CoreSoakC=Page==3 ? 13.f*Soak : 0.f;
                Config.MemorySoakC=Page==2 ? 17.f*std::min(1.f,Seconds/5.f) : Page==3 ? 6.f*Soak : 0.f;
                const float Load=std::min(1.f,Seconds/(Page==3?8.f:4.f));
                Last=ReadBenchmarkTuned(Board,Load,Tune,SQ,Config,Defects);
                const auto& M=Last.Metrics;
                const auto& R=Last.Reading;
                Core[Ticks]=R.Celsius; Memory[Ticks]=M.VramTempC;
                PeakCore=std::max(PeakCore,R.Celsius); PeakMemory=std::max(PeakMemory,M.VramTempC);
                PeakW=std::max(PeakW,R.Watts); PeakRPM=std::max(PeakRPM,R.FanRPM);
                if(M.ThermalThrottle) ++Throttled;
                if(SignalCorruption39(Last) && !Artifacts++) FirstArtifact=Ticks;
                // Overcurrent and thermal trips take priority over a data test.
                Stopped=!M.EffectiveVramGB || M.Symptom==EBenchSymptom::Spill || M.Symptom==EBenchSymptom::ProcessorContact ||
                    R.Celsius>Config.CrashTempC || M.VramTempC>108.f ||
                    (M.ClockUnstable && Load>=M.CrashProgress && (Page!=2 || Tune.ClockOffsetMHz()>M.MaxStableCoreMHz));
                if(Stopped || Page==1) continue;
                // Each pattern checks a word per bank at each sample. Model an
                // open joint, lost timing margin or temperature-induced bit loss.
                const float Margin=M.MaxStableMemMHz-Tune.MemClockOffsetMHz()-
                    std::max(0.f,M.VramTempC-82.f)*2.f;
                for(int I=0;I<Banks;++I)
                {
                    const bool Open=(Defects.ColdMask&(2u<<I)) || (!Defects.ColdMask && Defects.bColdSolderJoint && I==0);
                    const int Phase=(Ticks-1)*4/Limit(Page);
                    const uint32_t Word=Phase==0 ? 0xaaaaaaaau : Phase==1 ? 0x55555555u :
                        Phase==2 ? 1u<<(Ticks%32) : ~(1u<<(Ticks%32));
                    const bool Late=Load>.5f && Margin<0.f && (Ticks+I*3)%7==0;
                    const bool Hot=M.VramTempC>100.f && (Ticks+I)%5==0;
                    const uint32_t Readback=Open ? 0u : (Late || Hot) ? Word^(1u<<I) : Word;
                    ++Checked[I];
                    if(Readback!=Word)
                    {
                        if(!Errors++) FirstError=Ticks;
                        ++Bad[I];
                    }
                }
            }
        }
    };

    struct FRelayPanel39
    {
        int Page=0, Row=0, Drag=-1, Channel=0;
        bool Running=false, Playing=false;
        float FanRPM=0.f, Load=0.f;
        double Start=0., Playback=0.;
        FDiagnostics39 Data{};
    };
}
