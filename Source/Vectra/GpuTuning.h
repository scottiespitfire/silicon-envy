#pragma once

#include "BenchmarkTelemetry.h"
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

    struct FGpuTuning
    {
        int8_t ClockOffsetSteps = 0; // -4..+6 (each step = +25 MHz, range -100..+150 MHz)
        int8_t PowerLimitPct = 100;  // 75..115 in 5% steps
        int8_t FanCurveSteps = 0;    // -3..+4 (each step = 10% RPM bias)
        uint8_t Cooling = 0;         // ECoolingCompound

        bool operator==(const FGpuTuning&) const = default;
        static constexpr FGpuTuning Stock() { return {0, 100, 0, 0}; }

        bool Valid() const
        {
            return ClockOffsetSteps >= -4 && ClockOffsetSteps <= 6 &&
                   PowerLimitPct >= 75 && PowerLimitPct <= 115 && (PowerLimitPct % 5) == 0 &&
                   FanCurveSteps >= -3 && FanCurveSteps <= 4 &&
                   Cooling <= 1;
        }
        int32_t ClockOffsetMHz() const { return int32_t(ClockOffsetSteps) * 25; }
        int32_t FanBiasPct() const { return int32_t(FanCurveSteps) * 10; }
        bool IsStock() const { return *this == Stock(); }
    };

    struct FTunedMetrics
    {
        float NoiseDBA = 0.f;
        float EfficiencyFPSW = 0.f;
        int32_t TunedScore = 0;
        bool ThermalThrottle = false;
        bool PowerUnstable = false;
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
        if (Board.MemoryGB <= 4)  return 8000;
        if (Board.MemoryGB <= 8)  return 11000;
        if (Board.MemoryGB <= 16) return 18000;
        if (Board.MemoryGB <= 24) return 20000;
        return 21000;
    }

    // Deterministic physics-inspired tuning wrapper around ReadBenchmark().
    // Stock tuning returns bit-identical FBenchReading values so existing tests never drift.
    inline FTunedBenchResult ReadBenchmarkTuned(const FBoardSpec& Board, float Progress, const FGpuTuning& Tuning)
    {
        const FBenchReading R = ReadBenchmark(Board, Progress);
        FTunedBenchResult Out;
        Out.Reading = R;
        const float BaseNoise = 22.f + 32.f * std::log10(std::max(1.f, R.FanRPM / 550.f));

        if (Tuning.IsStock())
        {
            Out.Metrics.NoiseDBA = BaseNoise;
            Out.Metrics.EfficiencyFPSW = (R.Watts > 1.f) ? (R.FPS / R.Watts) : 0.f;
            Out.Metrics.TunedScore = Board.Score;
            Out.Metrics.ThermalThrottle = R.Celsius >= 84.f;
            Out.Metrics.PowerUnstable = false;
            Out.PassedSpec = Board.Score >= RequiredScoreFor(Board);
            return Out;
        }

        const float ClockDelta = float(Tuning.ClockOffsetMHz()) / float(std::max(1, Board.BoostMHz));
        const float PL = float(Tuning.PowerLimitPct) / 100.f;
        const float PowerThrottle = (PL < 1.f) ? (1.f - 0.55f * (1.f - PL)) : (1.f + 0.22f * (PL - 1.f));
        const float WattsRaw = R.Watts * std::clamp(PL, 0.75f, 1.15f) * (1.f + 0.45f * std::max(0.f, ClockDelta));
        const float Watts = std::max(22.f, 22.f + (WattsRaw - 22.f));

        const float PasteDeltaC = (Tuning.Cooling == 1) ? -5.5f : 0.f;
        const float FanMult = std::clamp(1.f + 0.08f * float(Tuning.FanCurveSteps), 0.65f, 1.45f);
        const float HeatLoad = Watts / std::max(1.f, R.Watts);
        const float Celsius = std::clamp(
            34.f + (R.Celsius - 34.f) * (0.65f + 0.35f * HeatLoad) / (0.85f + 0.15f * FanMult) + PasteDeltaC,
            30.f, 94.f);

        const bool ThermalThrottle = Celsius > 84.f;
        const float ThermalDrop = ThermalThrottle ? (0.03f * (Celsius - 84.f)) : 0.f;
        const float ClockMHz = std::max(200.f, (R.ClockMHz + float(Tuning.ClockOffsetMHz())) * PowerThrottle * (1.f - ThermalDrop));
        const float ClockRatio = (R.ClockMHz > 1.f) ? (ClockMHz / R.ClockMHz) : 1.f;
        const float FPS = std::max(1.f, R.FPS * ClockRatio);
        const float FanRPM = std::clamp(R.FanRPM * FanMult * (1.f + 0.12f * std::max(0.f, (Celsius - 65.f) / 20.f)), 600.f, 3000.f);
        const float NoiseDBA = 22.f + 32.f * std::log10(std::max(1.f, FanRPM / 550.f));

        const float OvervoltMargin = (PL - 0.85f) * 400.f;
        const bool PowerUnstable = float(Tuning.ClockOffsetMHz()) > (50.f + std::max(0.f, OvervoltMargin));

        // Average sustained scale approximates score delta faithfully across cards.
        const float ScoreScale = std::clamp(ClockRatio, 0.72f, 1.25f);
        const int32_t TunedScore = int32_t(std::lround(float(Board.Score) * ScoreScale));

        Out.Reading = {Watts, Celsius, ClockMHz, R.Usage, FanRPM, FPS, R.VRAMGB};
        Out.Metrics.NoiseDBA = NoiseDBA;
        Out.Metrics.EfficiencyFPSW = (Watts > 1.f) ? (FPS / Watts) : 0.f;
        Out.Metrics.TunedScore = TunedScore;
        Out.Metrics.ThermalThrottle = ThermalThrottle;
        Out.Metrics.PowerUnstable = PowerUnstable;
        Out.PassedSpec = !PowerUnstable && TunedScore >= RequiredScoreFor(Board);
        return Out;
    }

    // Convenience overload matching ReadBenchmark signature style.
    inline FBenchReading ReadBenchmark(const FBoardSpec& Board, float Progress, const FGpuTuning& Tuning)
    {
        return ReadBenchmarkTuned(Board, Progress, Tuning).Reading;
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
        if (!FlybySample.PassedSpec || !PeakSample.PassedSpec) return false;
        switch (JobIndex)
        {
        case 1: return FlybySample.Reading.FPS >= 60.f && PeakSample.Reading.Watts <= 115.f;
        case 2: return PeakSample.Reading.Watts <= 325.f && PeakSample.Metrics.TunedScore >= 18450;
        case 3: return PeakSample.Metrics.NoiseDBA <= 39.0f;
        case 4: return PeakSample.Metrics.TunedScore >= 21800;
        default: return false;
        }
    }
}
