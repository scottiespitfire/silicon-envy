#pragma once
#include "CoreMinimal.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "FounderProfile.h"

namespace Vectra
{
    // The portrait and both first-person rigs use the same sRGB swatches.
    inline constexpr uint32 FounderSkin[]={0xF5CCB7,0xE7AE87,0xD8996B,0xBC7650,0x92543B,0x663C32};
    inline constexpr uint32 FounderCotton[]={0x21625C,0x365F9C,0xB35237,0x783F61,0x40444E,0xD3B790};
    struct FFounderMaterials
    {
        TWeakObjectPtr<UMaterialInstanceDynamic> Hand, Nail, Cuff, Crease;
        void Apply(const FFounderProfile& F) const
        {
            const auto Linear=[](uint32 RGB){
                return FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
            };
            const FLinearColor Tone=Linear(FounderSkin[F.Skin]);
            const FLinearColor Cloth=Linear(FounderCotton[F.Shirt]);
            if(Hand.IsValid()) Hand->SetVectorParameterValue(TEXT("Color"),Tone);
            if(Crease.IsValid()) Crease->SetVectorParameterValue(TEXT("Color"),Tone*.75f);
            if(Nail.IsValid()) Nail->SetVectorParameterValue(TEXT("Color"),FMath::Lerp(Tone,FLinearColor(.92f,.54f,.45f),.32f));
            if(Cuff.IsValid()) Cuff->SetVectorParameterValue(TEXT("Color"),Cloth);
        }
    };
}
