#pragma once

#include "CoreMinimal.h"
#include "WorldClock.h"

namespace Vectra
{
    enum class EMarketTrend : uint8
    {
        Baseline = 0,
        QuietRig = 1,
        StudioCrunch = 2,
        EcoWave = 3
    };

    // Deterministic 2-day Cherry Hill market pulse. Zero save-format cost.
    inline EMarketTrend CurrentMarketTrend(double WorldSeconds)
    {
        const int32 Day = FMath::Max(0, WorldTime(WorldSeconds).Day - 1);
        return static_cast<EMarketTrend>((Day / 2) & 3);
    }

    inline const TCHAR* TrendBadge(EMarketTrend T)
    {
        switch (T)
        {
        case EMarketTrend::QuietRig:     return TEXT("TREND: QUIET RIGS (+$10 WHISPER)");
        case EMarketTrend::StudioCrunch: return TEXT("TREND: STUDIO CRUNCH (+$10 OC)");
        case EMarketTrend::EcoWave:      return TEXT("TREND: ECO WAVE (+$10 ECO)");
        default:                         return TEXT("MARKET: STEADY DEMAND");
        }
    }

    inline int32 TrendBonusUSD(EMarketTrend T, bool bIsDrift, bool bClockTuned = false)
    {
        if (bIsDrift && T == EMarketTrend::QuietRig) return 35;
        if (!bIsDrift && T == EMarketTrend::EcoWave) return 35;
        if (T == EMarketTrend::StudioCrunch && bClockTuned) return 35;
        return 25;
    }

    inline const TCHAR* TrendHeadline(EMarketTrend T)
    {
        switch (T)
        {
        case EMarketTrend::QuietRig:     return TEXT("Buyers favor whisper-quiet GPUs");
        case EMarketTrend::StudioCrunch: return TEXT("Animation studios seek peak clocks");
        case EMarketTrend::EcoWave:      return TEXT("Campus labs target low-watt cards");
        default:                         return TEXT("Steady demand across Cecil County");
        }
    }
}
