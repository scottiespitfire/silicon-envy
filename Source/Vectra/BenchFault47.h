#pragma once
#include "GpuTuning.h"

namespace Vectra
{
    // Color the load-dependent coil recording, never change a reading.
    // Undervolting quiets the upper partial only on a stable card. Clock or
    // contact faults keep their separate (captioned) diagnostic recording.
    inline float ElectricDrive54(const FGpuTuning& Tune)
    {
        const float Trim=.060f*Tune.ClockOffsetSteps+.024f*Tune.MemClockSteps
            +.008f*(int(Tune.PowerLimitPct)-100)-.040f*Tune.UnderSteps;
        return std::clamp(Trim,-1.f,1.f);
    }

    // One dominant sound per sample. The mixer and muted/scrubbed displays
    // share this function. It never modifies the test, grade or saved card.
    enum class EBenchCue47 : uint8_t { None, Bearing, Heat, Buzz, Pulse };

    inline EBenchCue47 BenchCue47(const FTunedBenchResult& Sample,const FAssemblyDefects& D,const FGpuTuning& Tune)
    {
        using Cue = EBenchCue47;
        const auto& R=Sample.Reading;
        const auto& M=Sample.Metrics;
        if(!(R.FanRPM>0.f) || !std::isfinite(R.FanRPM)) return Cue::None;

        // A failed power-on can have zero reported usage. Other electrical
        // problems only become audible once the workload reaches the card.
        if(M.Symptom==EBenchSymptom::Spill || M.Symptom==EBenchSymptom::ProcessorContact ||
           (M.Symptom==EBenchSymptom::MemoryContact && !M.EffectiveVramGB)) return Cue::Buzz;
        if(M.ThermalThrottle || M.VramOverheat) return Cue::Heat;
        if(R.Usage>=30.f && (M.ClockUnstable || M.Symptom==EBenchSymptom::MemoryContact)) return Cue::Buzz;

        // Give advance warning in the last five degrees of thermal headroom.
        // An insulating film or a sparse paste print stresses cooling earlier.
        const bool PoorContact=!D.bCoolerFilmRemoved || !D.bThermalPasteApplied || D.ThermalPasteCoverage<.8f;
        if(R.Celsius>=FBenchTuningConfig{}.ThrottleStartTempC-5.f || M.VramTempC>=95.f ||
           (PoorContact && R.Celsius>=65.f)) return Cue::Pulse;

        // An overhanging memory pad prevents a flush seat. An intentionally
        // high fan setting can also excite a bearing resonance without wear.
        if(D.MisalignedVramPads || (R.FanRPM>=3200.f &&
           (Tune.Fan40 || Tune.FanCurveMode()==EFanCurveMode::Aggressive))) return Cue::Bearing;
        return Cue::None;
    }

    struct FBenchCaption47
    {
        const char* Sound;
        const char* Action;
    };

    inline FBenchCaption47 BenchCaption47(EBenchCue47 Cue,const FTunedBenchResult& Sample,
                                          const FAssemblyDefects& D,const FGpuTuning& Tune)
    {
        const auto& M=Sample.Metrics;
        if(Cue==EBenchCue47::Buzz)
        {
            const char* Action=M.Symptom==EBenchSymptom::Spill ? "Swab the liquid metal spill." :
                M.Symptom==EBenchSymptom::ProcessorContact ? "Rework the GPU joint." :
                M.Symptom==EBenchSymptom::MemoryContact ? "Check the memory joints." :
                Tune.MemClockOffsetMHz()>M.MaxStableMemMHz ? "Reduce the memory offset." :
                Tune.UnderSteps ? "Ease the undervolt." : "Reduce the core offset.";
            return {"Electrical buzz",Action};
        }
        if(Cue==EBenchCue47::Bearing)
            return {"Bearing rattle",D.MisalignedVramPads ? "Center the pads and reseat the cooler." :
                                                       "Try a lower fan speed and check heat."};
        if(Cue==EBenchCue47::Heat || Cue==EBenchCue47::Pulse)
        {
            const char* Action=!D.bCoolerFilmRemoved ? "Peel the film off the cooler." :
                !D.bThermalPasteApplied || D.ThermalPasteCoverage<.8f ? "Spread paste to the die corners." :
                D.MisalignedVramPads ? "Center the pads and reseat the cooler." :
                D.MissingVramPads || D.PadCoveragePct<80.f ? "Check each memory pad." :
                M.VramOverheat && Tune.MemClockSteps>0 ? "Reduce the memory offset." :
                Tune.Fan40 || Tune.FanCurveMode()==EFanCurveMode::Quiet ? "Try a faster fan curve." :
                "Lower the power limit and retest.";
            return {Cue==EBenchCue47::Heat ? "Fan strain" : "Pulsing fan",Action};
        }
        return {"",""};
    }
}
