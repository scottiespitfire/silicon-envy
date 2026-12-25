#pragma once

#include "DesignSession.h"
#include "PartsCatalog.h"

namespace Vectra
{
    class FFirstOrder
    {
    public:
        FDesignSession Lab;

        static constexpr int Quantity = 1;
        // Maximum catalog cost. The active contract determines the actual basket.
        static constexpr int KitCost = KitPrice(Parts[MemoryItem].Required);

        static constexpr int UnitPrice(int Score)
        {
            if (Score == StarterBoards[0].Score) return 149;
            if (Score == StarterBoards[1].Score) return 199;
            return 660 + (Score >= 20000 ? 80 : 0) + (Score >= 21000 ? 30 : 0);
        }

        static constexpr int Profit(const FBoardSpec& Board)
        {
            return UnitPrice(Board.Score) - Board.CostUSD;
        }

        constexpr bool HasReference() const { return Snapshot.MemoryGB != 0; }
        constexpr const FBoardSpec& Reference() const { return Snapshot; }
        constexpr bool IsShipped() const { return Fulfilled.MemoryGB != 0; }
        constexpr const FBoardSpec& ShippedBoard() const { return Fulfilled; }

        constexpr bool Mount()
        {
            if (IsShipped() || Lab.LastScore() == 0)
                return false;
            Snapshot = Lab.Board();
            return true;
        }

    private:
        friend class FCompanySimulation;
        // A comparison pin is optional and can differ from the card sold.
        FBoardSpec Snapshot{};
        FBoardSpec Fulfilled{};
    };
}
