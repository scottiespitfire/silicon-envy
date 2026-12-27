#pragma once

#include "PartsCatalog.h"

namespace Vectra
{
    // Illustrative game balance values. None of these numbers describe the host GPU.
    struct FBoardSpec
    {
        int MemoryGB;
        int CostUSD;
        int PowerWatts;
        int BoostMHz;
        int Score;

        int PackageGB = 4;
        constexpr bool operator==(const FBoardSpec&) const = default;
        constexpr int ChipsRequired() const { return MemoryGB / PackageGB; }
    };

    inline constexpr FBoardSpec Boards[] = {
        { 16, KitPrice(4), 340, 2800, 18450 },
        { 24, KitPrice(6), 360, 2800, 20160 },
        { 32, KitPrice(8), 380, 2800, 21010 }
    };
    inline constexpr int BoardCount = sizeof(Boards) / sizeof(Boards[0]);

    // The third position previews the next platform. It cannot be fitted
    // on a starter PCB. Beginning the first retail order changes the family.
    inline constexpr FBoardSpec StarterBoards[] = {
        { 4, KitPrice(2,true), 60, 1650, 8400, 2 },
        { 8, KitPrice(4,true), 120, 2180, 11200, 2 },
        Boards[0]
    };
    inline constexpr int StarterCount = 2;
    class FDesignSession
    {
    public:
        constexpr int Selection() const { return Selected; }
        constexpr const FBoardSpec& BoardAt(int I) const { return ExpandedIndex==I ? Expanded : (StarterFamily ? StarterBoards[I] : Boards[I]); }
        constexpr const FBoardSpec& Board() const { return BoardAt(Selected); }
        constexpr int Fitted() const { return Samples[Selected].Stage; }
        constexpr int ChipsFitted() const { return Samples[Selected].Chips; }
        constexpr int ChipsRequired() const { return Board().ChipsRequired(); }
        constexpr int InstalledMemoryGB() const { return ChipsFitted() * Board().PackageGB; }
        static constexpr int CompleteStage = 4;
        constexpr bool Assembled() const { return Fitted() == CompleteStage; }
        constexpr int LastScore() const { return (Assembled() && Samples[Selected].ResultValid) ? Samples[Selected].Score : 0; }
        constexpr bool WasTested(int Index) const
        {
            return Index >= 0 && Index < BoardCount && Samples[Index].Score > 0;
        }

        constexpr bool Select(int Index)
        {
            if (Index < 0 || Index >= (StarterFamily ? StarterCount : BoardCount)) return false;
            Selected = Index;
            return true;
        }

        constexpr bool FitNext()
        {
            if (Assembled()) return false;
            auto& Sample = Samples[Selected];
            if (Sample.Stage == 1)
            {
                ++Sample.Chips;
                if (Sample.Chips == ChipsRequired()) Sample.Stage = 2;
            }
            else ++Sample.Stage;
            Sample.ResultValid = false;
            return true;
        }

        constexpr bool UndoFit()
        {
            if (Fitted() == 0) return false;
            auto& Sample = Samples[Selected];
            if (Sample.Stage <= 2 && Sample.Chips > 0)
            {
                --Sample.Chips;
                Sample.Stage = 1;
            }
            else --Sample.Stage;
            Sample.ResultValid = false;
            return true;
        }

        constexpr void Benchmark(int RecordedScore = -1)
        {
            if (Assembled())
            {
                Samples[Selected].Score = RecordedScore > 0 ? RecordedScore : Board().Score;
                Samples[Selected].ResultValid = true;
            }
        }

        constexpr void InvalidateResult()
        {
            Samples[Selected].ResultValid = false;
        }

    private:
        friend class FCompanySimulation;
        // Each immutable Boards entry identifies one complete design. Historical
        // Score stays in the log for WasTested() and references; ResultValid tracks
        // whether the current assembly passed a fresh benchmark.
        struct FSample
        {
            int Stage = 0; // Bare PCB, GPU with 0..N-1 chips, full VRAM, heatsink, fans.
            int Chips = 0;
            int Score = 0;
            bool ResultValid = false;
        };
        FSample Samples[BoardCount]{};
        int Selected = 0;
        bool StarterFamily = false;
        int ExpandedIndex=-1;
        FBoardSpec Expanded{};
    };
}
