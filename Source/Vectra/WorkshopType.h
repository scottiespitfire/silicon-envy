#pragma once

#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Fonts/SlateFontInfo.h"

namespace VectraUI
{
    // The engine's runtime UFont exposes the Slate family, including Medium.
    // Keep that UFont on the descriptor: Canvas checks it before drawing.
    inline FSlateFontInfo TextFace(float Scale, float Height, bool Emphasis=false)
    {
        static const FName Body(TEXT("Regular")), Label(TEXT("Medium")), Heading(TEXT("Bold"));
        const FName Face=Emphasis && Height>=32.f ? Heading : Emphasis || Height>=27.f ? Label : Body;
        const float Size=Scale*Height*(Height>=27.f ? .613f : .65f);
        return FSlateFontInfo(GEngine->GetLargeFont(),FMath::Max(8.f,FMath::RoundToFloat(Size)),Face);
    }

    // Compact telemetry stays fixed width. Larger totals use the same
    // numeral shapes as the rest of the interface, with tabular digits.
    inline FSlateFontInfo NumberFace(float Scale, float Height)
    {
        static const FName Mono(TEXT("Mono")), Display(TEXT("Medium"));
        const bool Large=Height>=25.f;
        const float Size=Scale*Height*(Large ? .64f : .645f);
        return FSlateFontInfo(Large ? GEngine->GetLargeFont() : GEngine->GetMonospaceFont(),
            FMath::Max(8.f,FMath::RoundToFloat(Size)), Large ? Display : Mono);
    }
}
