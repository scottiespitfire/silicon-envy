#pragma once

#include "CompanySimulation.h"
#include <cmath>

namespace Vectra
{
    // A fictional workload on the player's prototype. No queries of the host GPU.
    inline constexpr float BenchFlightStart = 2.f / FCompanySimulation::BenchmarkSeconds;
    inline constexpr float BenchPeakStart = 10.f / FCompanySimulation::BenchmarkSeconds;

    struct FBenchReading
    {
        float Watts, Celsius, ClockMHz, Usage, FanRPM, FPS, VRAMGB;
        bool operator==(const FBenchReading&) const = default;
    };

    // Sample the same trace for the live display, saved result and comparison
    // graph. Sampling order and the game frame rate never affect the reading.
    inline FBenchReading ReadBenchmark(const FBoardSpec& Board, float Progress)
    {
        const auto Unit = [](float X) { return X > 0.f ? (X < 1.f ? X : 1.f) : 0.f; };
        const float Time = Unit(Progress) * FCompanySimulation::BenchmarkSeconds;
        const auto Ramp = [&](float Start, float End)
        {
            const float T = Unit((Time - Start) / (End - Start));
            return T * T * (3.f - 2.f * T);
        };
        const float Warm = Ramp(0.f, 2.f);
        const float Peak = Ramp(10.f, 10.45f);
        const float Ripple = .6f * std::sin(8.7f * Time) + .4f * std::sin(23.f * Time);

        // Two streaming events during the fly-through. The second exceeds the
        // available texture budget of the smallest board and stalls it longer.
        const float Budget = .96f * Board.MemoryGB;
        const bool Personal=Board.PackageGB==2;
        const float Requested = Personal ?
            .55f + 2.45f * Warm + 1.f * Ramp(3.7f,4.65f) + 2.f * Ramp(7.f,7.85f) + .08f*Warm*Ripple :
            .7f + 8.9f * Warm + 3.8f * Ramp(3.7f, 4.65f)
            + 4.1f * Ramp(7.f, 7.85f) + .12f * Warm * Ripple;
        const float Pressure = Unit((Requested - Budget) / 2.f);
        const float VRAM = Requested > Budget ? Budget : Requested;
        const float StreamA = Ramp(3.87f, 4.14f) - Ramp(4.14f, 4.56f);
        const float StreamB = Ramp(7.13f, 7.49f) - Ramp(7.49f, 7.9f + .52f * Pressure);
        const float Stall = .27f * StreamA + (.19f + .29f * Pressure) * StreamB;
        const float FlightLoad = .93f + .025f * std::sin(3.7f * Time) + .034f * Ripple - Stall;
        const float Load = Warm * (FlightLoad * (1.f - Peak) + (.994f + .006f * Ripple) * Peak);
        const float Usage = 4.f + 96.f * Load;
        const float Clock = Board.BoostMHz * (.13f + .87f * Ramp(.05f, 1.8f)
            - Warm * (.013f * (1.f - Ripple) + .13f * Stall + .056f * Peak));
        const float Watts = 22.f + (Board.PowerWatts - 22.f) * Load * (.91f + .09f * Peak);

        // The heatsink and fan controller respond more slowly than utilization.
        const float Heat = 1.f - std::exp(-.23f * Time * Ramp(0.f, 1.6f));
        const float Celsius = 34.f + (Personal ? 22.f + Board.PowerWatts*.07f : 39.f * (Board.PowerWatts / 360.f)) * Heat
            - .85f * StreamA - 1.2f * StreamB + 3.1f * Ramp(10.f, 12.f);
        const float Fan = 640.f + (1300.f + 3.f * (Board.PowerWatts - 340.f))
            * Ramp(1.25f, 9.7f) + 225.f * Ramp(10.35f, 12.f);
        const float FlightFPS = 1.f + .075f * std::sin(2.9f * Time) + .041f * Ripple - 1.14f * Stall;
        const float FPS = (Board.Score / 140.f) * Warm
            * (FlightFPS * (1.f - Peak) + (.55f + .024f * Ripple) * Peak);
        return {Watts, Celsius, Clock, Usage, Fan, FPS, VRAM};
    }

    // Match the 20 Hz graph. Exclude loading and the final power test.
    inline float SlowestFlyby(const FBoardSpec& Board)
    {
        float Worst = BenchFlightStart;
        float Minimum = ReadBenchmark(Board, Worst).FPS;
        for (int I = 41; I < 200; ++I)
        {
            const float At = I / (20.f * FCompanySimulation::BenchmarkSeconds);
            const float Rate = ReadBenchmark(Board, At).FPS;
            if (Rate < Minimum) { Minimum = Rate; Worst = At; }
        }
        return Worst;
    }
}
