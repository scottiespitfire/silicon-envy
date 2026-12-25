#pragma once
#include "Math/Color.h"

// Author swatches in sRGB. Canvas and Slate consume linear light.
namespace VectraUI
{
    inline FLinearColor Swatch(uint32 RGB)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB),255));
    }
    inline const FLinearColor Signal=Swatch(0x76B900);
    inline const FLinearColor HoverLime=Swatch(0x8CE000);
    inline const FLinearColor Graphite=Swatch(0x0B0D0E);
    inline const FLinearColor SurfaceUI=Swatch(0x16191C);
    inline const FLinearColor Hairline=Swatch(0x282D32);
    inline const FLinearColor MutedUI=Swatch(0x8E96A0);
    inline const FLinearColor ReadoutWhite=Swatch(0xF2F4F7);
    inline const FLinearColor WarnAmber=Swatch(0xFFB300);
    inline const FLinearColor FaultRed=Swatch(0xFF3B30);

    // Dark-glass obsidian telemetry tokens (NVIDIA App + precision industrial lab)
    inline const FLinearColor GlassBase=Swatch(0x0B0D0E);
    inline const FLinearColor GlassCard=Swatch(0x13171C);
    inline const FLinearColor GlassWell=Swatch(0x1B2027);
    inline const FLinearColor GlassSpec=Swatch(0x2D353F);
    inline const FLinearColor GlassEdge=Swatch(0x1E242B);
    inline const FLinearColor GlassMicro=Swatch(0x8A949E);
    inline const FLinearColor KeycapTop=Swatch(0x222830);
    inline const FLinearColor KeycapBevel=Swatch(0x0E1115);
    inline const FLinearColor KeycapEdge=Swatch(0x36404D);
}
