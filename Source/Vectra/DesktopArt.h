#pragma once

#include "CoreMinimal.h"

class UCanvas;

namespace VectraUI
{
    // 1 Mail, 2 Browser, 3 Orders, 4 Market, 5 Drift TV, 6 Power Path, 7 Cloud Courier, 8 Workshop, 9 After Hours, 10 SecondSpin, 11 Cecil Pantry.
    // Origin is in pixels. Artwork dimensions use the desk's logical units.
    void DrawAppIcon(UCanvas* Screen, int32 App, float X, float Y, float Size, float Scale);
    void DrawRetailPart(UCanvas* Screen, int32 PartId, float X, float Y, float Scale,
                        int32 PackageGB, bool SlotPowered);
}
