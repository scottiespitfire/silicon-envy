#pragma once
#include "CoreMinimal.h"
#include "Components/SkyLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "RealismGraphics.h"
#include "GameFramework/Actor.h"

namespace VectraLoft
{
    inline void ApplyLightingBudget(UPostProcessComponent* Post,const FRealismGraphics& Graphics)
    {
        if(!Post) return;
        // The room volume otherwise multiplies the cost of the engine's
        // probe and reflection settings even after a lower preset is selected.
        auto& P=Post->Settings;
        const bool StudioGI=Graphics.GI==FRealismGraphics::EfficientLumen;
        P.bOverride_LumenFinalGatherQuality=true;
        P.LumenFinalGatherQuality=StudioGI ? 1.f : 2.f;
        P.bOverride_LumenSceneLightingQuality=true;
        P.LumenSceneLightingQuality=StudioGI ? 1.f : 2.f;
        P.bOverride_LumenReflectionQuality=true;
        P.LumenReflectionQuality=Graphics.Reflections==FRealismGraphics::EfficientLumen ? 1.f : 1.45f;
    }

    inline void LightStage(AActor* Owner,const FRealismGraphics& Graphics)
    {
        auto* Sky=NewObject<USkyLightComponent>(Owner);
        Sky->SetMobility(EComponentMobility::Movable);
        Sky->SetupAttachment(Owner->GetRootComponent());
        Sky->SetRealTimeCaptureEnabled(true);
        Sky->SetIntensity(.79f);
        Sky->SetCastShadows(true);
        Sky->RegisterComponent();

        auto* Post=NewObject<UPostProcessComponent>(Owner);
        Post->SetupAttachment(Owner->GetRootComponent());
        Post->bUnbound=true;
        Post->Priority=1.f;
        auto& P=Post->Settings;
        P.bOverride_BloomIntensity=true; P.BloomIntensity=.102f;
        P.bOverride_BloomThreshold=true; P.BloomThreshold=1.6f;
        P.bOverride_VignetteIntensity=true; P.VignetteIntensity=.24f;
        P.bOverride_ColorSaturation=true; P.ColorSaturation=FVector4(1.,1.,1.,.956);
        P.bOverride_ColorContrast=true; P.ColorContrast=FVector4(1.,1.,1.,1.036);
        P.bOverride_ColorGain=true; P.ColorGain=FVector4(.99,1.,1.02,1.);
        // Grounded contact AO for desk props, cabinets, boxes, and corners.
        P.bOverride_AmbientOcclusionIntensity=true; P.AmbientOcclusionIntensity=.52f;
        P.bOverride_AmbientOcclusionRadius=true; P.AmbientOcclusionRadius=26.f;
        P.bOverride_AmbientOcclusionPower=true; P.AmbientOcclusionPower=1.65f;
        P.bOverride_AmbientOcclusionStaticFraction=true; P.AmbientOcclusionStaticFraction=0.f;
        ApplyLightingBudget(Post,Graphics);
        Post->RegisterComponent();
    }
}
