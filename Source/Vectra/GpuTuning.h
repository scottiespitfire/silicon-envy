#pragma once

#include "BenchmarkTelemetry.h"
#include "Foundry.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Vectra
{
    enum class ECoolingCompound : uint8_t
    {
        Standard = 0,    // Baseline paste & pads ($0)
        Performance = 1  // High-flow compound (-5.5 C thermal advantage)
    };

    enum class EFanCurveMode : uint8_t
    {
        Quiet = 0,      // FanCurveSteps = -2 (-20% RPM bias, runs warmer)
        Balanced = 1,   // FanCurveSteps =  0 (stock curve)
        Aggressive = 2  // FanCurveSteps = +3 (+30% RPM bias, runs cooler)
    };

    enum class EBenchFailReason : uint8_t
    {
        None = 0,
        DriverTimeout = 1,   // Unstable clocks or GPU temp > 95 C
        ScorchedVRM = 2,     // Hardware failure: GPU temp > 102 C
        LiquidMetalShort = 3 // Conductive liquid-metal spill shorted SMD components
    };

    // Diagnostic channels are independent of the existing shutdown codes.
    enum class EBenchSymptom : uint8_t
    {
        None, ProcessorContact, MemoryContact, MemoryHeat, CoolerContact, Spill, ClockLimit, CoreHeat
    };

    struct FBenchTuningConfig
    {
        FEdition Product{};
        float SiliconQualityMin = 0.88f;
        float SiliconQualityMax = 1.14f;
        float ThrottleStartTempC = 88.f;
        float ArtifactTempC = 92.f;
        float CrashTempC = 95.f;
        float ScorchedVrmTempC = 102.f;
        // Instrument loads only. Relay's fixed city run always uses zero.
        float CoreSoakC = 0.f, MemorySoakC = 0.f;
    };

    struct FAssemblyDefects
    {
        bool bColdSolderJoint = false;    // Reflow stopped below 215 C
        bool bBoardScorch = false;        // Heat gun held past 250 C
        bool bCoolerFilmRemoved = true;   // Protective peel-film on heatsink coldplate (false on fresh build)
        bool bThermalPasteApplied = true; // GPU die thermal interface material applied
        bool bUseLiquidMetal = false;     // Liquid Metal selected instead of standard paste (-8.5 C)
        bool bBarrierTapeApplied = false; // Protective conformal/barrier tape around GPU die SMDs
        bool bLiquidMetalShort = false;   // Conductive liquid metal spilled onto unprotected SMDs
        float ThermalPasteCoverage = 1.f; // 0.0 (missing) .. 1.0 (full die grid coverage)
        float PadCoveragePct = 100.f;     // 0.0 .. 100.0 average VRAM pad alignment/coverage
        uint8_t MissingVramPads = 0;      // Populated VRAM packages lacking thermal pads
        uint8_t MisalignedVramPads = 0;   // Overhanging pads reducing heatsink contact pressure
        uint8_t TotalVramChips = 0;       // Total populated VRAM packages
        float PeakReflowTempC = 225.f;    // Peak solder reflow temperature reached
        float AppliedMetalFraction = -1.f;
        uint16_t ColdMask = 0; // Bit 0 processor, bits 1..8 memory. Zero retains the legacy aggregate.

        bool operator==(const FAssemblyDefects&) const = default;

        // Older records only identified one open memory joint. The memory
        // probe assigns that fault to M01. Explicit sites always take priority.
        constexpr uint16_t EffectiveColdMask() const
        {
            return ColdMask ? ColdMask : uint16_t(bColdSolderJoint ? 2 : 0);
        }

        // One-based memory label. Bit zero belongs to the processor.
        constexpr int FirstColdBank() const
        {
            const auto Mask=EffectiveColdMask();
            for(int Bank=1; Bank<=8; ++Bank)
                if(Mask & (1u<<Bank)) return Bank;
            return 0;
        }

        bool HasAnyDefect() const
        {
            return ColdMask || bColdSolderJoint || bBoardScorch || !bCoolerFilmRemoved ||
                   !bThermalPasteApplied || ThermalPasteCoverage < 0.80f ||
                   MissingVramPads > 0 || MisalignedVramPads > 0 || PadCoveragePct < 80.f ||
                   bLiquidMetalShort;
        }

        static constexpr FAssemblyDefects Clean()
        {
            return {false, false, true, true, false, false, false, 1.f, 100.f, 0, 0, 0, 225.f};
        }
    };

    struct FGpuTuning
    {
        int8_t ClockOffsetSteps = 0; // -4..+10 (each step = +25 MHz, range -100..+250 MHz)
        int8_t PowerLimitPct = 100;  // 75..125 in 5% steps (UI slider 80..125%)
        int8_t FanCurveSteps = 0;    // -3..+4 (Quiet=-2, Balanced=0, Aggressive=+3)
        uint8_t Cooling = 0;         // ECoolingCompound
        int8_t MemClockSteps = 0;    // -4..+10 (each step = +50 MHz, range -200..+500 MHz)
        uint8_t UnderSteps=0;       // 10 mV per step below nominal voltage
        uint8_t Fan40=0,Fan65=0,Fan90=0; // 100 RPM units. All zero selects the factory curve.

        bool operator==(const FGpuTuning&) const = default;
        static constexpr FGpuTuning Stock() { return {0, 100, 0, 0, 0}; }

        bool Valid() const
        {
            return ClockOffsetSteps >= -4 && ClockOffsetSteps <= 10 &&
                   PowerLimitPct >= 75 && PowerLimitPct <= 125 && (PowerLimitPct % 5) == 0 &&
                   FanCurveSteps >= -3 && FanCurveSteps <= 4 &&
                   Cooling <= 1 &&
                   MemClockSteps >= -4 && MemClockSteps <= 10 && UnderSteps<=15 &&
                   ((!Fan40 && !Fan65 && !Fan90) ||
                    (Fan40>=6 && Fan40<=Fan65 && Fan65<=Fan90 && Fan90<=36));
        }
        int32_t ClockOffsetMHz() const { return int32_t(ClockOffsetSteps) * 25; }
        int32_t MemClockOffsetMHz() const { return int32_t(MemClockSteps) * 50; }
        int32_t FanBiasPct() const { return int32_t(FanCurveSteps) * 10; }
        EFanCurveMode FanCurveMode() const
        {
            if (FanCurveSteps <= -1) return EFanCurveMode::Quiet;
            if (FanCurveSteps >= 2)  return EFanCurveMode::Aggressive;
            return EFanCurveMode::Balanced;
        }
        void SetFanCurveMode(EFanCurveMode Mode)
        {
            Fan40=Fan65=Fan90=0;
            FanCurveSteps = (Mode == EFanCurveMode::Quiet) ? -2 :
                            (Mode == EFanCurveMode::Aggressive) ? 3 : 0;
        }
        float CurveRPM(float Celsius) const
        {
            const float T=std::clamp((Celsius-40.f)/25.f,0.f,2.f);
            const float Low=Fan40?float(Fan40):8.f, Mid=Fan40?float(Fan65):16.f, High=Fan40?float(Fan90):26.f;
            return 100.f*(T<=1.f ? Low+T*(Mid-Low) : Mid+(T-1.f)*(High-Mid));
        }
        bool AdjustPoint(int Row,int Delta)
        {
            if(!Delta || Row<0 || Row>3) return false;
            const auto Old=*this;
            if(Row==0) UnderSteps=uint8_t(std::clamp(int(UnderSteps)+Delta,0,15));
            else
            {
                if(!Fan40) { Fan40=8; Fan65=16; Fan90=26; }
                if(Row==1) Fan40=uint8_t(std::clamp(int(Fan40)+Delta,6,int(Fan65)));
                if(Row==2) Fan65=uint8_t(std::clamp(int(Fan65)+Delta,int(Fan40),int(Fan90)));
                if(Row==3) Fan90=uint8_t(std::clamp(int(Fan90)+Delta,int(Fan65),36));
            }
            return Old!=*this;
        }
        bool IsStock() const { return *this == Stock(); }
    };

    struct FTunedMetrics
    {
        float NoiseDBA = 0.f;
        float EfficiencyFPSW = 0.f;
        int32_t TunedScore = 0;
        float SiliconQuality = 1.f;
        float MaxStableCoreMHz = 150.f;
        float MaxStableMemMHz = 300.f;
        float ArtifactLevel = 0.f;
        float CrashProgress = 1.1f;
        float VramTempC = 45.f;
        int32_t EffectiveVramGB = 0;
        bool ThermalThrottle = false;
        bool VramOverheat = false;
        bool PowerUnstable = false;
        bool ClockUnstable = false;
        EBenchFailReason FailReason = EBenchFailReason::None;
        EBenchSymptom Symptom = EBenchSymptom::None;
        bool operator==(const FTunedMetrics&) const = default;
    };

    struct FTunedBenchResult
    {
        FBenchReading Reading{};
        FTunedMetrics Metrics{};
        bool PassedSpec = false;
    };

    inline int32_t RequiredScoreFor(const FBoardSpec& Board)
    {
        if (Board.Score <= 8400)  return 8000;
        if (Board.Score <= 11200)  return 11000;
        if (Board.Score <= 18450) return 18000;
        if (Board.Score <= 20160) return 20000;
        return 21000;
    }

    // Deterministic physics-inspired tuning wrapper around ReadBenchmark().
    // Stock tuning at 1.0x silicon quality returns bit-identical FBenchReading values
    // so automated regression tests never drift.
    inline FTunedBenchResult ReadBenchmarkTuned(
        const FBoardSpec& Board,
        float Progress,
        const FGpuTuning& Tuning,
        float SiliconQuality = 1.f,
        const FBenchTuningConfig& Cfg = {},
        const FAssemblyDefects& Defects = FAssemblyDefects::Clean())
    {
        const FBenchReading R = ReadBenchmark(Board, Progress);
        FTunedBenchResult Out;
        Out.Reading = R;
        const float ScorchPenalty = Defects.bBoardScorch ? 0.08f : 0.f;
        const auto& Build=Cfg.Product;
        // A qualified chip meets its advertised grade at factory settings.
        // The lottery primarily changes leakage and headroom. Apply the grade
        // floor before player tuning, thermal throttling and assembly faults.
        const float SQ = std::clamp(SiliconQuality - ScorchPenalty + Build.GainPct()*.01f, 0.72f, 1.25f);
        const int32_t Target = RequiredScoreFor(Board);
        const float Qualified = float(Target) / float(std::max(1, Board.Score));
        const float Throughput = std::max(Qualified, 1.f + .20f*(SiliconQuality-1.f) + Build.GainPct()*.01f) - ScorchPenalty;
        const float PL = float(Tuning.PowerLimitPct) / 100.f;
        // Less voltage lowers dynamic power but consumes this die's clock margin.
        const float Volts=1.f-.01f*Tuning.UnderSteps;
        const float MaxStableCore = std::max(0.f,75.f + float(Build.Headroom()) + (SQ - 0.88f) * 650.f + (PL - 1.0f) * 180.f)
            -float(Tuning.UnderSteps)*(8.f+.55f*Tuning.UnderSteps);
        const float MaxStableMem = std::max(0.f,150.f + ((Build.Tech&512)?65.f:0.f) + float(FEdition::Delta(Build.Ram,-35,65)) + (SQ - 0.88f) * 1350.f + (PL - 1.0f) * 200.f);
        const float BaseNoise = 22.f + 32.f * std::log10(std::max(1.f, R.FanRPM / 550.f));
        const auto OpenSites = Defects.EffectiveColdMask();
        const bool ProcessorOpen = (OpenSites & 1u) != 0;
        int MissingBanks = 0;
        for (int Slot=1; Slot<=std::min(8,Board.ChipsRequired()); ++Slot)
            if (OpenSites & (1u<<Slot)) ++MissingBanks;
        const int32_t EffectiveVram = std::max(0,Board.MemoryGB - MissingBanks * Board.PackageGB);

        Out.Metrics.SiliconQuality = SQ;
        Out.Metrics.MaxStableCoreMHz = MaxStableCore;
        Out.Metrics.MaxStableMemMHz = MaxStableMem;
        Out.Metrics.EffectiveVramGB = EffectiveVram;
        Out.Metrics.VramTempC = R.Celsius + 6.f;

        if (!(Build.Tech&64) && Build.GainPct()==0 && Build.WattsPct()==0 && Build.CoolingC()==0 && !Build.Interface && !Build.Headroom() &&
            !Defects.bUseLiquidMetal && Defects.AppliedMetalFraction<=0.f && Tuning.IsStock() && std::abs(SiliconQuality - 1.f) < 1e-4f &&
            !Defects.HasAnyDefect() && Defects.ThermalPasteCoverage>=1.f && Defects.PadCoveragePct>=100.f &&
            !Cfg.CoreSoakC && !Cfg.MemorySoakC && R.Celsius<Cfg.ThrottleStartTempC && R.Celsius<Cfg.CrashTempC && R.Celsius<Cfg.ScorchedVrmTempC)
        {
            Out.Metrics.NoiseDBA = BaseNoise;
            Out.Metrics.EfficiencyFPSW = (R.Watts > 1.f) ? (R.FPS / R.Watts) : 0.f;
            Out.Metrics.TunedScore = Board.Score;
            Out.Metrics.ThermalThrottle = R.Celsius >= Cfg.ThrottleStartTempC;
            Out.Metrics.VramOverheat = false;
            Out.Metrics.PowerUnstable = false;
            Out.Metrics.ClockUnstable = false;
            Out.Metrics.ArtifactLevel = 0.f;
            Out.Metrics.CrashProgress = 1.1f;
            Out.Metrics.FailReason = EBenchFailReason::None;
            Out.PassedSpec = Board.Score >= RequiredScoreFor(Board);
            return Out;
        }

        const float CoreMHz = float(Tuning.ClockOffsetMHz());
        const float MemMHz = float(Tuning.MemClockOffsetMHz());
        const float CoreDelta = CoreMHz / float(std::max(1, Board.BoostMHz));
        const float MemDelta = MemMHz / 4000.f;
        const float LeakageFactor = 1.f + 0.35f * (1.f - SQ);
        const float PowerThrottle = (PL < 1.f) ? (1.f - 0.50f * (1.f - PL)) : (1.f + 0.16f * (PL - 1.f));
        const float PowerDrawFactor = std::clamp(PL, 0.75f, 1.25f) *
            (1.f + 0.55f * std::max(0.f, CoreDelta) + 0.25f * std::max(0.f, MemDelta));
        const float Demand = std::max(22.f, 22.f + (R.Watts - 22.f) * PowerDrawFactor * LeakageFactor * (1.f+Build.WattsPct()*.01f)*Volts*Volts);
        // A slot-only board has no auxiliary supply to draw from.
        const float Watts = Board.PowerWatts<=75 ? std::min(Demand,75.f) : Demand;

        const float Metal=Defects.AppliedMetalFraction<0.f ? (Defects.bUseLiquidMetal?1.f:0.f) :
            std::clamp(Defects.AppliedMetalFraction,0.f,1.f);
        const float PasteDeltaC = !Defects.bThermalPasteApplied ? 0.f :
            -std::clamp(Defects.ThermalPasteCoverage,0.f,1.f)*
            (8.5f*Metal+((Build.Interface==1 || Tuning.Cooling==1)?5.5f:0.f)*(1.f-Metal));
        const float FanMult = (Tuning.FanCurveSteps <= -2) ? 0.72f :
                              (Tuning.FanCurveSteps >= 3)  ? 1.38f :
                              std::clamp(1.f + 0.12f * float(Tuning.FanCurveSteps), 0.68f, 1.45f);
        const float FanThermalDiv = (FanMult < 1.f) ? (0.74f + 0.26f * ((FanMult - 0.72f) / 0.28f)) :
                                    (1.f + 0.24f * ((FanMult - 1.f) / 0.38f));
        const float HeatLoad = Watts / std::max(1.f, R.Watts);
        const float BaseRise = std::max(0.f, R.Celsius - 34.f);
        const float HeatProgress = std::clamp(BaseRise / 42.f, 0.f, 1.2f);
        const float FastLoadRamp = std::clamp(Progress / 0.28f, 0.f, 1.f);
        const float OcHeatC = (std::max(0.f, PL - 1.f) * 42.f +
                               std::max(0.f, CoreMHz) * 0.045f +
                               std::max(0.f, MemMHz) * 0.015f) * HeatProgress;

        // Assembly contact defects: peel-film left on coldplate, missing/thin thermal paste,
        // or overhanging misaligned VRAM pads reducing heatsink contact pressure.
        const float FilmPenaltyC = !Defects.bCoolerFilmRemoved ? (44.f * FastLoadRamp) : 0.f;
        const float MissingPasteFrac = !Defects.bThermalPasteApplied ? 1.f : std::clamp(1.f - Defects.ThermalPasteCoverage, 0.f, 1.f);
        const float PastePenaltyC = MissingPasteFrac * 36.f * FastLoadRamp;
        const float OverhangPenaltyC = float(Defects.MisalignedVramPads) * 7.5f * FastLoadRamp;
        const float ScorchHeatC = Defects.bBoardScorch ? (6.5f * FastLoadRamp) : 0.f;

        float Celsius = std::clamp(
            34.f + (BaseRise * (0.55f + 0.45f * HeatLoad) + OcHeatC) / std::max(0.55f, FanThermalDiv)
                + (float(Build.CoolingC()) + PasteDeltaC) * FastLoadRamp + FilmPenaltyC + PastePenaltyC + OverhangPenaltyC + ScorchHeatC + Cfg.CoreSoakC,
            30.f, 114.f);

        // Report the hottest memory package. Adding healthy banks does not
        // cool the one left without a pad.
        const float MissingPadRatio = Defects.MissingVramPads > 0 ? 1.f : 0.f;
        const float UnderCoverRatio = std::clamp((100.f - Defects.PadCoveragePct) / 100.f, 0.f, 1.f);
        const float VramDefectRatio = std::max(MissingPadRatio, UnderCoverRatio);
        const float VramRamp = std::clamp(Progress / 0.42f, 0.f, 1.f);
        if(Tuning.Fan40)
        {
            // Solve the intersection of the temperature-controlled motor and
            // heatsink response. Independent of frame rate and sampling order.
            float Lo=30.f, Hi=114.f;
            for(int I=0; I<10; ++I)
            {
                const float Mid=.5f*(Lo+Hi);
                const float Cooling=std::clamp(.56f+.44f*Tuning.CurveRPM(Mid)/std::max(640.f,R.FanRPM),.68f,1.62f);
                const float Expected=34.f+(BaseRise*(.55f+.45f*HeatLoad)+OcHeatC+Cfg.CoreSoakC)/Cooling+
                    (float(Build.CoolingC())+PasteDeltaC)*FastLoadRamp+FilmPenaltyC+PastePenaltyC+OverhangPenaltyC+ScorchHeatC;
                if(Expected>Mid) Lo=Mid; else Hi=Mid;
            }
            Celsius=.5f*(Lo+Hi);
        }
        const float VramTempC = std::clamp(
            Celsius + 6.f + VramDefectRatio * 42.f * VramRamp + std::max(0.f, MemMHz) * 0.016f * VramRamp + Cfg.MemorySoakC,
            34.f, 122.f);
        const bool VramOverheat = VramTempC >= 100.f;

        // 88 C - 94 C thermal throttling reduces core clock and frame rate.
        const bool ThermalThrottle = Celsius >= Cfg.ThrottleStartTempC || VramOverheat;
        const float ThrottleSpan = std::max(1.f, (Cfg.CrashTempC - 1.f) - Cfg.ThrottleStartTempC);
        const float ThrottleSeverity = (Celsius >= Cfg.ThrottleStartTempC)
            ? std::clamp((Celsius - Cfg.ThrottleStartTempC) / ThrottleSpan, 0.f, 1.5f) : 0.f;
        const float VramThrottleDrop = VramOverheat ? std::clamp((VramTempC - 100.f) * 0.015f, 0.04f, 0.18f) : 0.f;
        const float ThermalDrop = (Celsius >= Cfg.ThrottleStartTempC ? (0.04f + 0.14f * ThrottleSeverity) : 0.f) + VramThrottleDrop;

        const float ClockMHz = std::max(200.f, (R.ClockMHz + CoreMHz) * PowerThrottle * (Watts/Demand) * (1.f - std::min(0.45f, ThermalDrop)));
        const float ClockRatio = (R.ClockMHz > 1.f) ? (ClockMHz / R.ClockMHz) : 1.f;
        const float MemBoost = 1.f + 0.10f * (MemMHz / 500.f);
        const float ColdSolderPenalty = MissingBanks ? 0.86f : 1.f;
        const float FPS = std::max(0.f, R.FPS * Throughput * ClockRatio * MemBoost * ColdSolderPenalty);
        const float ThermalFanDriver = std::max(Celsius, VramTempC - 10.f);
        const float FanRPM = Tuning.Fan40 ? Tuning.CurveRPM(Celsius) :
            std::clamp(R.FanRPM * ((Build.Tech&64)?.92f:1.f) * (1.f+.01f*float(FEdition::Delta(Build.Cooler,14,-12))) * FanMult * (1.f + 0.24f * std::max(0.f, (ThermalFanDriver - 60.f) / 22.f)), 600.f, 3600.f);
        const float NoiseDBA = 22.f + 32.f * std::log10(std::max(1.f, FanRPM / 550.f));

        const float CoreOvershoot = std::max(0.f, (CoreMHz - MaxStableCore) / 50.f);
        const float MemOvershoot = std::max(0.f, (MemMHz - MaxStableMem) / 100.f);
        const float ClockOvershoot = CoreOvershoot + MemOvershoot;
        const bool ClockUnstable = ClockOvershoot > 0.f;

        // Visual artifacts start appearing above 92 C, near/beyond silicon clock limits,
        // on VRAM overheat (>100 C), or with a Cold Solder Joint under load.
        const float TempArtifact = (Celsius > Cfg.ArtifactTempC) ?
            std::clamp((Celsius - Cfg.ArtifactTempC) / std::max(1.f, Cfg.CrashTempC - Cfg.ArtifactTempC), 0.f, 1.f) : 0.f;
        const float VramArtifact = (VramTempC > 100.f) ? std::clamp((VramTempC - 100.f) / 10.f, 0.f, 1.f) : 0.f;
        const float ColdSolderArtifact = (MissingBanks && Progress > 0.15f) ? 0.62f : 0.f;
        const float CoreNear = std::clamp((CoreMHz - (MaxStableCore - 25.f)) / 50.f, 0.f, 1.f);
        const float MemNear = std::clamp((MemMHz - (MaxStableMem - 50.f)) / 100.f, 0.f, 1.f);
        const float ClockArtifact = std::clamp(std::max(CoreNear, MemNear), 0.f, 1.f);
        const float ArtifactLevel = std::clamp(std::max(std::max(TempArtifact, VramArtifact), std::max(ClockArtifact, ColdSolderArtifact)), 0.f, 1.f);

        EBenchFailReason FailReason = EBenchFailReason::None;
        const bool PoorContact = !Defects.bCoolerFilmRemoved || !Defects.bThermalPasteApplied ||
                                 Defects.ThermalPasteCoverage < .80f || Defects.MisalignedVramPads;
        EBenchSymptom Symptom = EBenchSymptom::None;
        float CrashProgress = 1.1f;
        if (Defects.bLiquidMetalShort)
        {
            Symptom = EBenchSymptom::Spill;
            FailReason = EBenchFailReason::LiquidMetalShort;
            CrashProgress = 0.06f; // Immediate electrical short on power-on
        }
        else if (ProcessorOpen)
        {
            Symptom = EBenchSymptom::ProcessorContact;
            FailReason = EBenchFailReason::DriverTimeout;
            CrashProgress = 0.08f;
        }
        else if (Celsius > Cfg.ScorchedVrmTempC)
        {
            Symptom = PoorContact ? EBenchSymptom::CoolerContact : EBenchSymptom::CoreHeat;
            FailReason = EBenchFailReason::ScorchedVRM;
            CrashProgress = std::clamp(Progress, 0.10f, 1.f);
        }
        else if (Celsius > Cfg.CrashTempC || VramTempC > 108.f)
        {
            Symptom = Celsius <= Cfg.CrashTempC ? EBenchSymptom::MemoryHeat :
                      PoorContact ? EBenchSymptom::CoolerContact : EBenchSymptom::CoreHeat;
            FailReason = EBenchFailReason::DriverTimeout;
            CrashProgress = std::clamp(Progress, 0.15f, 1.f);
        }
        else if (ClockUnstable)
        {
            Symptom = EBenchSymptom::ClockLimit;
            FailReason = EBenchFailReason::DriverTimeout;
            CrashProgress = std::clamp(0.88f - 0.30f * ClockOvershoot, 0.28f, 0.92f);
        }
        else if (MissingBanks)
        {
            Symptom = EBenchSymptom::MemoryContact;
            FailReason = EBenchFailReason::DriverTimeout;
            CrashProgress = EffectiveVram ? 0.64f : 0.12f;
        }
        else if (ThermalThrottle)
            Symptom = Celsius < Cfg.ThrottleStartTempC ? EBenchSymptom::MemoryHeat :
                      PoorContact ? EBenchSymptom::CoolerContact : EBenchSymptom::CoreHeat;

        const bool PowerUnstable = ClockUnstable || FailReason != EBenchFailReason::None;
        const float ScoreScale = std::clamp(ClockRatio * MemBoost * ColdSolderPenalty, 0.55f, 1.35f);
        // Company approval consumes the score directly. A fault on the final
        // sample must never become shippable if the frame missed the abort.
        const int32_t RawScore = int32_t(std::lround(float(Board.Score) * Throughput * ScoreScale));
        const int32_t TunedScore = PowerUnstable ? std::min(RawScore,Target-1) : RawScore;
        const float EffectiveVRAMUsage = std::min(R.VRAMGB, float(EffectiveVram));

        Out.Reading = {Watts, Celsius, ClockMHz, R.Usage, FanRPM, FPS, EffectiveVRAMUsage};
        Out.Metrics.NoiseDBA = NoiseDBA;
        Out.Metrics.EfficiencyFPSW = (Watts > 1.f) ? (FPS / Watts) : 0.f;
        Out.Metrics.TunedScore = TunedScore;
        Out.Metrics.VramTempC = VramTempC;
        Out.Metrics.ArtifactLevel = ArtifactLevel;
        Out.Metrics.CrashProgress = CrashProgress;
        Out.Metrics.ThermalThrottle = ThermalThrottle;
        Out.Metrics.VramOverheat = VramOverheat;
        Out.Metrics.PowerUnstable = PowerUnstable;
        Out.Metrics.ClockUnstable = ClockUnstable;
        Out.Metrics.FailReason = FailReason;
        Out.Metrics.Symptom = Symptom;
        if (ProcessorOpen || !EffectiveVram || Defects.bLiquidMetalShort)
        {
            // A card that never initialized cannot draw a frame or produce a score.
            Out.Reading.FPS = Out.Reading.ClockMHz = Out.Reading.Usage = Out.Reading.VRAMGB = 0.f;
            Out.Metrics.TunedScore = 0;
            Out.Metrics.EfficiencyFPSW = 0.f;
        }
        Out.PassedSpec = (FailReason == EBenchFailReason::None) && !PowerUnstable &&
                         !ProcessorOpen && !MissingBanks && !Defects.bLiquidMetalShort &&
                         (TunedScore >= RequiredScoreFor(Board));
        return Out;
    }

    // Convenience overload matching ReadBenchmark signature style.
    inline FBenchReading ReadBenchmark(
        const FBoardSpec& Board,
        float Progress,
        const FGpuTuning& Tuning,
        float SiliconQuality = 1.f,
        const FBenchTuningConfig& Cfg = {},
        const FAssemblyDefects& Defects = FAssemblyDefects::Clean())
    {
        return ReadBenchmarkTuned(Board, Progress, Tuning, SiliconQuality, Cfg, Defects).Reading;
    }

    // Independent personal records persisted in Save V30 (all 0 = unset).
    struct FPersonalRecords
    {
        float FastestFPS = 0.f;
        float BestEfficiency = 0.f;
        float QuietestDBA = 0.f;
        int32_t BestProfitUSD = 0;
        uint8_t FastestJob = 0xFF;
        uint8_t EfficiencyJob = 0xFF;
        uint8_t QuietestJob = 0xFF;
        uint8_t ProfitJob = 0xFF;
        uint8_t Badges = 0;         // Bit 0: Nora Eff, 1: Cool Run, 2: Silent Master, 3: OC Champ, 4: Zero-Rollback, 5: Auto-Tuner
        uint8_t ChallengeFlags = 0; // Bit per JobIndex (0..4)

        bool operator==(const FPersonalRecords&) const = default;

        bool Valid() const
        {
            const auto ValidJob = [](uint8_t J) { return J < 5 || J == 0xFF; };
            const bool OKFps = std::isfinite(FastestFPS) && (FastestFPS == 0.f || (FastestFPS >= 1.f && FastestFPS <= 250.f));
            const bool OKEff = std::isfinite(BestEfficiency) && (BestEfficiency == 0.f || (BestEfficiency >= 0.05f && BestEfficiency <= 3.0f));
            const bool OKQuiet = std::isfinite(QuietestDBA) && (QuietestDBA == 0.f || (QuietestDBA >= 18.f && QuietestDBA <= 65.f));
            return OKFps && OKEff && OKQuiet &&
                   BestProfitUSD >= 0 && BestProfitUSD <= 10000 &&
                   ValidJob(FastestJob) && ValidJob(EfficiencyJob) && ValidJob(QuietestJob) && ValidJob(ProfitJob) &&
                   Badges <= 0x3F && ChallengeFlags <= 0x1F;
        }

        // Returns bitmask of broken records: bit 0 FPS, 1 Eff, 2 Quiet, 3 Profit.
        uint8_t TryUpdate(int32_t JobIdx, float FPS, float Eff, float DBA, int32_t ProfitUSD)
        {
            uint8_t Broken = 0;
            const uint8_t J = (JobIdx >= 0 && JobIdx < 5) ? uint8_t(JobIdx) : 0xFF;
            if (FPS > FastestFPS + 0.05f && FPS >= 1.f && FPS <= 250.f)
            {
                FastestFPS = FPS; FastestJob = J; Broken |= 1;
            }
            if (Eff > BestEfficiency + 0.002f && Eff >= 0.05f && Eff <= 3.0f)
            {
                BestEfficiency = Eff; EfficiencyJob = J; Broken |= 2;
            }
            if (DBA >= 18.f && DBA <= 65.f && (QuietestDBA == 0.f || DBA < QuietestDBA - 0.1f))
            {
                QuietestDBA = DBA; QuietestJob = J; Broken |= 4;
            }
            if (ProfitUSD > BestProfitUSD && ProfitUSD <= 10000)
            {
                BestProfitUSD = ProfitUSD; ProfitJob = J; Broken |= 8;
            }
            return Broken;
        }
    };

    struct FCustomerChallenge
    {
        int32_t JobIndex = 0;
        const wchar_t* Title = L"";
        const wchar_t* GoalText = L"";
        int32_t BonusUSD = 0;
        uint8_t BadgeBit = 0;
        bool bActive = false;
    };

    // Sample the complete two-second load interval, independent of render rate.
    // A fan that slows at the end cannot hide a louder reading earlier in the run.
    inline int LoadPremiumMarks(const FBoardSpec& Spec,int Target,const FGpuTuning& Tune,float SQ,
                                const FBenchTuningConfig& Config,const FAssemblyDefects& Defects,float Through=1.f)
    {
        if (Through<BenchPeakStart || Spec.MemoryGB<8 || Defects.HasAnyDefect()) return 0;
        float MaxC=0.f,MaxRpm=0.f;
        int FinalScore=0;
        for(int Sample=0;Sample<=40;++Sample)
        {
            const auto Load=ReadBenchmarkTuned(Spec,BenchPeakStart+(std::min(Through,1.f)-BenchPeakStart)*(float(Sample)/40.f),
                                              Tune,SQ,Config,Defects);
            const auto& M=Load.Metrics;
            if(!Load.PassedSpec || M.ThermalThrottle || M.VramOverheat || M.PowerUnstable || M.ClockUnstable ||
               M.FailReason!=EBenchFailReason::None || !(Load.Reading.Celsius>0.f) || !(Load.Reading.FanRPM>0.f)) return 0;
            MaxC=std::max(MaxC,Load.Reading.Celsius);
            MaxRpm=std::max(MaxRpm,Load.Reading.FanRPM);
            FinalScore=M.TunedScore;
        }
        return Craft::LoadMarks(Spec.MemoryGB,Target,FinalScore,MaxC,MaxRpm,true);
    }

    inline FCustomerChallenge ChallengeForJob(int32_t JobIndex)
    {
        switch (JobIndex)
        {
        case 1:  return {1, L"Efficiency Bonus", L">=60 FPS <=115 W", 25, 0, true};
        case 2:  return {2, L"Cool Run Bonus",   L"<=325 W >=18,450", 35, 1, true};
        case 3:  return {3, L"Silent Master",    L"<=39.0 dBA",       45, 2, true};
        case 4:  return {4, L"OC Champion",      L">=21,800 pts",     60, 3, true};
        default: return {JobIndex, L"", L"", 0, 0, false};
        }
    }

    inline bool EvaluateChallenge(int32_t JobIndex, const FTunedBenchResult& FlybySample, const FTunedBenchResult& PeakSample)
    {
        // A passing score can survive a brief throttle. Customer tuning
        // challenges also require a stable run at both measurement points.
        const auto Stable=[](const FTunedBenchResult& S) {
            return S.PassedSpec && !S.Metrics.ThermalThrottle && !S.Metrics.VramOverheat &&
                   !S.Metrics.PowerUnstable && !S.Metrics.ClockUnstable && S.Metrics.FailReason==EBenchFailReason::None;
        };
        if (!Stable(FlybySample) || !Stable(PeakSample)) return false;
        switch (JobIndex)
        {
        case 1: return FlybySample.Reading.FPS >= 60.f && PeakSample.Reading.Watts <= 115.f;
        case 2: return PeakSample.Reading.Watts <= 325.f && PeakSample.Metrics.TunedScore >= 18450;
        case 3: return PeakSample.Metrics.NoiseDBA <= 39.0f;
        case 4: return PeakSample.Metrics.TunedScore >= 21800;
        default: return false;
        }
    }

    // Integer sample boundaries match Relay's 20 Hz trace, including both
    // endpoints. A skipped render frame must not hide an earlier shutdown.
    inline constexpr int BenchRunHz = 20;
    inline constexpr int BenchRunTicks = int(FCompanySimulation::BenchmarkSeconds * BenchRunHz);
    inline constexpr int HairpinFirstTick = 71*BenchRunHz/10;
    inline constexpr int HairpinLastTick = 84*BenchRunHz/10;
    inline constexpr int PeakFirstTick = BenchRunTicks-2*BenchRunHz;
    inline bool SignalCorruption39(const FTunedBenchResult& Sample)
    {
        const auto& M=Sample.Metrics;
        return Sample.Reading.FPS>0.f && M.ArtifactLevel>.15f &&
            (M.ClockUnstable || M.ThermalThrottle || M.Symptom==EBenchSymptom::MemoryContact);
    }
    struct FBenchRunSummary
    {
        int FirstFaultTick = -1;
        FTunedBenchResult Fault{}, Final{};
        float HairpinMinFPS = 0.f, PeakMaxWatts = 0.f;
        float PeakVramC=0.f;
        int Artifacts=0;
        bool Stable = false;
    };

    inline FBenchRunSummary ReadBenchmarkRun(const FBoardSpec& Spec,const FGpuTuning& Tune,float SQ,
                                             const FBenchTuningConfig& Cfg,const FAssemblyDefects& Defects)
    {
        FBenchRunSummary Run;
        bool Stable = true;
        for (int Tick=0; Tick<=BenchRunTicks; ++Tick)
        {
            const float Progress = float(Tick)/BenchRunTicks;
            const auto S = ReadBenchmarkTuned(Spec,Progress,Tune,SQ,Cfg,Defects);
            const auto& M = S.Metrics;
            Run.PeakVramC=std::max(Run.PeakVramC,M.VramTempC);
            if(SignalCorruption39(S)) ++Run.Artifacts;
            if (M.FailReason!=EBenchFailReason::None && Progress>=M.CrashProgress)
            {
                Run.FirstFaultTick = Tick;
                Run.Fault = S;
                return Run;
            }
            if (M.ThermalThrottle || M.VramOverheat || M.PowerUnstable || M.ClockUnstable)
                Stable = false;
            if (Tick==HairpinFirstTick) Run.HairpinMinFPS = S.Reading.FPS;
            else if (Tick>HairpinFirstTick && Tick<=HairpinLastTick)
                Run.HairpinMinFPS = std::min(Run.HairpinMinFPS,S.Reading.FPS);
            if (Tick>=PeakFirstTick) Run.PeakMaxWatts = std::max(Run.PeakMaxWatts,S.Reading.Watts);
            if (Tick==BenchRunTicks) Run.Final = S;
        }
        Run.Stable = Stable;
        return Run;
    }

    inline bool EvaluateRunChallenge(int Job,const FBoardSpec& Spec,const FGpuTuning& Tune,float SQ,
                                     const FBenchTuningConfig& Cfg,const FAssemblyDefects& Defects)
    {
        if (!ChallengeForJob(Job).bActive || !Tune.Valid()) return false;
        const auto Run = ReadBenchmarkRun(Spec,Tune,SQ,Cfg,Defects);
        if (!Run.Stable || !Run.Final.PassedSpec) return false;
        if (Job==1)
            return Spec.MemoryGB==8 && Run.HairpinMinFPS>=60.f && Run.PeakMaxWatts<=115.f;
        const auto Fly = ReadBenchmarkTuned(Spec,BenchFlightStart+.25f,Tune,SQ,Cfg,Defects);
        return EvaluateChallenge(Job,Fly,Run.Final);
    }
}
