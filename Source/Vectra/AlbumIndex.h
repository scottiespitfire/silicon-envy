#pragma once

#include "CoreTypes.h"
#include "Misc/Guid.h"

namespace Vectra
{
    // The image files live outside the company record. A missing file must
    // not invalidate a company or cause another frame to take its place.
    struct FAlbumIndex
    {
        static constexpr int32 Capacity=8;
        uint8 Count=0, Fridge=0, Wall=0; // One-based display pins, zero clears the display.
        FGuid Frames[Capacity]{};

        bool operator==(const FAlbumIndex&) const = default;

        bool Valid() const
        {
            if (Count>Capacity || Fridge>Count || Wall>Count) return false;
            for (int32 I=0; I<Capacity; ++I)
            {
                if (Frames[I].IsValid()!=(I<Count)) return false;
                if (I<Count)
                    for (int32 J=0; J<I; ++J)
                        if (Frames[I]==Frames[J]) return false;
            }
            return true;
        }
    };
}
