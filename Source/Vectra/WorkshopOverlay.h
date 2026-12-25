#pragma once

#include "CoreMinimal.h"

class AHUD;
class UCanvas;

namespace Vectra
{
    // The HUD supplies its measured game rate, independent of the simulated card.
    void DrawGameFPS(UCanvas* Canvas, int32 FramesPerSecond);

    // During DrawHUD only. The caller times the tip and owns the H toggle.
    void DrawWorkshopOverlay(AHUD* Hud, UCanvas* Canvas, float Width, float Height,
                             const FString& Prompt, const FString& Status,
                             bool bHints, bool bShowHelpTip, int32 Cash, double Seconds);
}
