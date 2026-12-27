#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Fonts/SlateFontInfo.h"

namespace VectraUI
{
    // Game thread. Height is the design em in pixels, before the HUD scale.
    // 500 for measurements, 600 for controls, 700 for headings.
    FSlateFontInfo StudioFace(float Scale, float Height, int32 Weight);

    // Official game artwork only. Draw in white with translucent blending.
    // Null if unavailable. Caller may substitute plain text.
    UTexture2D* StudioLogo(bool Icon);

    // Mipmapped studio product renders (null if absent; callers fall back cleanly).
    UTexture2D* CustomerSnapshot(int32 Index);
    UTexture2D* StudioPartArt(int32 PartId);
    UTexture2D* StudioPantryArt(int32 GoodId);
}
