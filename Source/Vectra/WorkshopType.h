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

    // Oversized Bold tabular numerals (36-44px hero metrics) and crisp wide-tracked micro-labels.
    inline FSlateFontInfo HeroFace(float Scale, float Height)
    {
        static const FName Bold(TEXT("Bold"));
        const float Size=Scale*Height*0.65f;
        FSlateFontInfo Info(GEngine->GetLargeFont(),FMath::Max(12.f,FMath::RoundToFloat(Size)),Bold);
        Info.LetterSpacing=15;
        return Info;
    }

    inline FSlateFontInfo MicroFace(float Scale, float Height=12.5f)
    {
        static const FName Medium(TEXT("Medium"));
        const float Size=Scale*Height*0.66f;
        FSlateFontInfo Info(GEngine->GetLargeFont(),FMath::Max(8.f,FMath::RoundToFloat(Size)),Medium);
        Info.LetterSpacing=110;
        return Info;
    }

    inline FSlateFontInfo KeycapFace(float Scale, float Height=13.5f)
    {
        static const FName Mono(TEXT("Mono"));
        const float Size=Scale*Height*0.66f;
        FSlateFontInfo Info(GEngine->GetMonospaceFont(),FMath::Max(8.f,FMath::RoundToFloat(Size)),Mono);
        Info.LetterSpacing=35;
        return Info;
    }
}
