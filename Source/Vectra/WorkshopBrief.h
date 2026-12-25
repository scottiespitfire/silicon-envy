#pragma once

#include "CoreMinimal.h"
#include "FirstOrder.h"

namespace Vectra
{
    inline FString DesignReason(const FBoardSpec& Board, int Purchased)
    {
        const int Needed = Board.ChipsRequired();
        if (Needed == Purchased)
            return FString::Printf(TEXT("%d GB uses all %d modules in the tray."), Board.MemoryGB, Needed);
        return FString::Printf(TEXT("%d GB uses %d modules and leaves %d spare."),
            Board.MemoryGB, Needed, Purchased - Needed);
    }

    inline FString BuildReason(int Fitted)
    {
        switch (Fitted)
        {
        case 0: return TEXT("Align the GPU on the prepared PCB.");
        case 1: return TEXT("Align the chip with its marked pads.");
        case 2: return TEXT("Lower the cold plate onto the paste.");
        case 3: return TEXT("The fans move air through the fin stack.");
        case 4: return TEXT("The assembled card is ready for testing.");
        default: return {};
        }
    }

    // Show only after testing this design against the first order.
    inline FString ResultReason(const FBoardSpec& Spec)
    {
        return FString::Printf(TEXT("Your buyer offers $%d for this card."),
            FFirstOrder::UnitPrice(Spec.Score));
    }
}
