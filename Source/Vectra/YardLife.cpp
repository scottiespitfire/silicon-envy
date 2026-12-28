#include "YardLife.h"
#include "YardTree.h"
#include "WorldClock.h"
#include "YardWeather.h"
#include "YardWildlife.h"
#include "StreetLife48.h"
#include "StreetWeather48.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Vectra
{
    // Office owns all registered components and their material instances.
    // Capture their original finishes once so reloads always restore dry colors.
    struct FYardScene
    {
        Yard::FWeather Weather;
        FYardWind Wind;
        Yard::FWildlife Wildlife;
        Yard::FStreetLife48 Street;
        Yard::FStreetWeather48 Surfaces;
        UDirectionalLightComponent* Sun = nullptr;
        USkyAtmosphereComponent* Sky = nullptr;
        UVolumetricCloudComponent* CloudLayer=nullptr;
        UExponentialHeightFogComponent* Air=nullptr;
        int DetailLevel=3;
        int AirQuality=1;
        UPointLightComponent *SkyFill=nullptr, *Bounce=nullptr, *Window=nullptr, *Sash=nullptr, *Porch=nullptr;
        struct FFinish { UMaterialInstanceDynamic* Material; FLinearColor Color; float Roughness; };
        TArray<FFinish> Leaves, Paving, GroundCover, Windows, Hills;
        FFinish Rooms[8]{};
        FFinish Pot{}, Soil{};
        bool LastReduced=false;
        float LastFlash=0.f;
        double LastLight = -2.;
        FVector Trunk = {-125.,1370.,-15.};

        void Bind(AActor* Home)
        {
            Sun=Home->FindComponentByClass<UDirectionalLightComponent>();
            Sky=Home->FindComponentByClass<USkyAtmosphereComponent>();
            Air=NewObject<UExponentialHeightFogComponent>(Home);
            Air->SetMobility(EComponentMobility::Movable);
            Air->SetupAttachment(Home->GetRootComponent());
            Air->SetStartDistance(560.f);
            Air->SetFogHeightFalloff(.32f);
            Air->SetFogDensity(.012f);
            Air->SetFogMaxOpacity(.48f);
            Air->SetVolumetricFogDistance(4300.f);
            Air->SetVolumetricFogScatteringDistribution(.56f);
            Air->RegisterComponent();
            if (auto* CloudMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst")))
            {
                CloudLayer=NewObject<UVolumetricCloudComponent>(Home);
                CloudLayer->SetMobility(EComponentMobility::Movable);
                CloudLayer->SetupAttachment(Home->GetRootComponent());
                CloudLayer->SetMaterial(CloudMat);
                CloudLayer->SetLayerBottomAltitude(1.4f);
                CloudLayer->SetLayerHeight(3.3f);
                CloudLayer->SetTracingMaxDistance(65.f);
                CloudLayer->SetViewSampleCountScale(.38f);
                CloudLayer->SetShadowViewSampleCountScale(.25f);
                CloudLayer->SetReflectionViewSampleCountScale(.18f);
                CloudLayer->SetShadowReflectionViewSampleCountScale(.15f);
                CloudLayer->SetVisibleInRealTimeSkyCaptures(false);
                CloudLayer->RegisterComponent();
            }
            TArray<UPointLightComponent*> Lights;
            Home->GetComponents(Lights);
            for(auto* Lamp:Lights)
            {
                const FVector P=Lamp->GetRelativeLocation();
                if(P.Equals({510,316,940})) SkyFill=Lamp;
                if(P.Equals({835,-469,117})) Bounce=Lamp;
                if(P.Equals({-147,119,159})) Window=Lamp;
                if(P.Equals({-188,674,172})) Sash=Lamp;
            }
            Porch=NewObject<UPointLightComponent>(Home);
            Porch->SetupAttachment(Home->GetRootComponent());
            Porch->SetMobility(EComponentMobility::Movable);
            Porch->SetRelativeLocation({103,526,177});
            Porch->SetLightingChannels(false,false,true);
            Porch->SetCastShadows(false);
            Porch->bUseInverseSquaredFalloff=false;
            Porch->SetLightFalloffExponent(2.f);
            Porch->SetLightColor({1.f,.52f,.24f});
            Porch->SetIntensity(0.f);
            Porch->SetIndirectLightingIntensity(0.f);
            Porch->SetAttenuationRadius(335.f);
            Porch->SetSourceRadius(12.f);
            Porch->RegisterComponent();

            TArray<UInstancedStaticMeshComponent*> YardBatches;
            auto FinishFor=[Home](FName Tag)->FFinish
            {
                if(auto* Part=Home->FindComponentByTag<UProceduralMeshComponent>(Tag))
                    if(auto* M=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0)))
                        return {M,M->K2_GetVectorParameterValue(TEXT("Color")),M->K2_GetScalarParameterValue(TEXT("Roughness"))};
                return {};
            };
            Pot=FinishFor(TEXT("YardClay"));
            Soil=FinishFor(TEXT("YardPotSoil"));
            Home->GetComponents(YardBatches);
            for(auto* Mesh:YardBatches)
            {
                for(int I=0;I<8;++I)
                    if(Mesh->ComponentHasTag(FName(TEXT("HomeGlass48"),I+1)))
                        if(auto* M=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0)))
                            Rooms[I]={M,M->K2_GetVectorParameterValue(TEXT("Color")),.36f};
                if(Mesh->ComponentHasTag(TEXT("GardenBark")))
                {
                    // Find the foot of the rightmost full-width sapling by the bench.
                    for(int32 I=0; I<Mesh->GetInstanceCount(); ++I)
                    {
                        FTransform T;
                        if(Mesh->GetInstanceTransform(I,T) && T.GetScale3D().X>.14 && T.GetLocation().X>-200.)
                        {
                            Trunk=T.TransformPosition({0,0,-50});
                            Trunk.Z=-15.;
                            break;
                        }
                    }
                }
                auto* Group=Mesh->ComponentHasTag(TEXT("YardLeaves")) ? &Leaves :
                    Mesh->ComponentHasTag(TEXT("YardPaving")) ? &Paving :
                    Mesh->ComponentHasTag(TEXT("YardSoil")) ? &GroundCover :
                    Mesh->ComponentHasTag(TEXT("YardHills")) ? &Hills :
                    Mesh->ComponentHasTag(TEXT("YardWindows")) ? &Windows : nullptr;
                if(!Group) continue;
                if(auto* M=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0)))
                    Group->Add(FFinish{M,M->K2_GetVectorParameterValue(TEXT("Color")),M->K2_GetScalarParameterValue(TEXT("Roughness"))});
            }
        }

        void Light(const FInWorldTime& Time,bool Reduced)
        {
            const double Season=FMath::Sin(Time.Season*UE_DOUBLE_PI*.5);
            const double Arc=(Time.Hour-12.5)*UE_DOUBLE_PI/12.;
            const double Altitude=45.*FMath::Cos(Arc)+Season*10.;
            const float Day=float(FMath::SmoothStep(-4.,14.,Altitude));
            const float Noon=float(FMath::SmoothStep(0.,30.,Altitude));
            const float Night=1.f-float(FMath::SmoothStep(-11.,1.,Altitude));
            const float Cloud=Time.Overcast, Wet=Time.Damp, Hot=Time.Heat*Day;
            const float Dusk=(1.f-Noon)*Day;
            const double MoonHour=Time.Hour>12. ? Time.Hour-24. : Time.Hour;
            const double MoonYaw=MoonHour*14.;
            const double MoonHeight=26.*FMath::Cos(MoonHour*UE_DOUBLE_PI/12.);
            // The unshadowed sky follows the camera frame rate. Only move the
            // shadow light four times a second to preserve the VSM cache.
            Weather.NightSky(MoonYaw,MoonHeight,Night);
            // A single cloud flash lights the same two apertures that pass
            // daylight, never the workbench channel or the gameplay HUD.
            const float Flash=Reduced ? 0.f : Yard::Lightning(Time);
            const float Wash=.32f+.92f*Day*(1.f-.37f*Cloud);
            if(LastFlash!=Flash || Reduced!=LastReduced || FMath::Abs(Time.Seconds-LastLight)>=.25)
            {
                if(SkyFill) SkyFill->SetIntensity(.39f+Day*(.96f+.34f*Cloud)+2.85f*Flash);
                if(Window) Window->SetIntensity(Wash+1.42f*Flash);
                if(Sash) Sash->SetIntensity(Wash+1.24f*Flash);
                LastFlash=Flash;
            }
            if(FMath::Abs(Time.Seconds-LastLight)<.25 && Reduced==LastReduced) return;
            LastReduced=Reduced;
            LastLight=Time.Seconds;
            if (Air)
            {
                Air->SetFogDensity(.011f+.041f*Cloud+.009f*Hot);
                Air->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.016f,.026f,.054f),FLinearColor(.45f,.57f,.69f),Day));
                Air->SetDirectionalInscatteringColor(FLinearColor(.59f,.41f,.26f)*Dusk);
            }
            if(Sun)
            {
                // One directional source serves both the sun and the moon. Fade
                // to sky fill at twilight before handing it to the other orbit.
                const bool Lunar=Altitude<0.;
                const auto Warm=FMath::Lerp(FLinearColor(1.f,.43f,.19f),FLinearColor(1.f,.884f,.746f),Noon);
                const auto Direct=FMath::Lerp(Warm,FLinearColor(.76f,.84f,1.f),Cloud);
                Sun->SetRelativeRotation(Lunar ? FRotator(-FMath::Max(4.,MoonHeight),MoonYaw+180.,0) :
                    FRotator(-FMath::Max(3.,Altitude), 180.+(12.5-Time.Hour)*11.5,0));
                Sun->SetLightColor(Lunar ? FLinearColor(.42f,.61f,1.f) : Direct);
                Sun->SetIntensity((Lunar ? .17f*Night : (5.38f+.45f*Hot)*Day)*(1.f-.79f*Cloud));
                const float Disc=Lunar ? 0.f : FMath::Square(1.f-Cloud);
                Sun->SetAtmosphereSunDiskColorScale({Disc,Disc,Disc});
            }
            if(Sky)
            {
                // Keep diffuse cloud light when the direct sun dims in a shower.
                Sky->SetSkyLuminanceFactor(FMath::Lerp(FLinearColor(.86f+.28f*Hot,1.08f,1.36f-.35f*Hot),
                    FLinearColor(6.6f,3.74f,1.99f),Cloud));
                Sky->SetMieScatteringScale(.003996f+Cloud*.048f+Hot*.013f);
            }
            if(SkyFill)
            {
                const FLinearColor Clear(.53f+.06f*Day+.2f*Dusk,.716f+.055f*Day,1.f);
                SkyFill->SetLightColor(FMath::Lerp(Clear,FLinearColor(.65f,.756f,.843f),Cloud));
            }
            if(Bounce)
            {
                Bounce->SetLightColor(FMath::Lerp(FLinearColor(.41f,.58f,1.f),FLinearColor(1.f,.883f,.714f),Day));
                Bounce->SetIntensity((.14f+.17f*Day)*(1.f-.38f*Cloud));
            }
            if(Porch) Porch->SetIntensity((1.f-Day)*3.6f);
            // Channel 1 window washes follow the sky. Leave the PC, work light
            // and all product illumination constant for the full shift.
            const auto Tint=FMath::Lerp(FLinearColor(.81f,.90f,1.f),FLinearColor(1.f,.61f,.36f),Dusk);
            if(Window)
            {
                Window->SetLightColor(FMath::Lerp(Tint,FLinearColor(.49f,.66f,1.f),Night));
            }
            if(Sash)
            {
                const auto Cool=FMath::Lerp(FLinearColor(.71f,.84f,1.f),Tint,Dusk);
                Sash->SetLightColor(FMath::Lerp(Cool,FLinearColor(.48f,.62f,1.f),Night));
            }
            // The far slopes sit outside both point lights. A small haze term
            // prevents their shaded sides disappearing into black at low sun.
            for(const auto& Finish:Hills)
            {
                Finish.Material->SetScalarParameterValue(TEXT("Emission"),.016f+Day*(.27f+.12f*Cloud));
            }
            for(const auto& Finish:Windows)
            {
                Finish.Material->SetVectorParameterValue(TEXT("Color"),FMath::Lerp(Finish.Color,FLinearColor(.39f,.203f,.083f),1.f-Day));
                Finish.Material->SetScalarParameterValue(TEXT("Emission"),.82f*(1.f-Day));
            }
            for(int I=0;I<8;++I)
            {
                const auto& Room=Rooms[I];
                if(!Room.Material) continue;
                const float On=(1.f-.87f*Day)*float(Yard::Street::Occupied(I,Time.Hour));
                const bool TV=(I==3 || I==6) && Time.Hour>=18.;
                const float Film=TV && !Reduced ? float(.13*FMath::Sin(Time.Seconds*1.86)+.066*FMath::Sin(Time.Seconds*.71)) : 0.f;
                const FLinearColor Color=TV ? FLinearColor(.115f,.248f,.464f+Film) :
                    FLinearColor(.48f,.21f+.019f*(I%4),.08f+.026f*(I%3));
                Room.Material->SetVectorParameterValue(TEXT("Color"),FMath::Lerp(Room.Color,Color,On));
                Room.Material->SetScalarParameterValue(TEXT("Emission"),On*(.91f+Film));
            }
            Weather.WetSpots(Wet,Time.Rain,DetailLevel);
            // Porous clay and the potting mix stay damp after the film
            // on the paving recedes. Soil retains a coarse, matte finish.
            const float Soaked=FMath::Sqrt(Wet);
            for(const auto* Finish:{&Pot,&Soil})
            {
                if(!Finish->Material) continue;
                const bool Clay=Finish==&Pot;
                Finish->Material->SetVectorParameterValue(TEXT("Color"),Finish->Color*(1.f-(Clay ? .31f : .52f)*Soaked));
                Finish->Material->SetScalarParameterValue(TEXT("Roughness"),
                    FMath::Lerp(Finish->Roughness,Clay ? .56f : .79f,Soaked));
                Finish->Material->SetScalarParameterValue(TEXT("Moisture"),(Clay ? .43f : .16f)*Soaked);
            }
            for(const auto& Finish:Paving)
            {
                Finish.Material->SetVectorParameterValue(TEXT("Color"),Finish.Color*(1.f-.36f*Wet));
                Finish.Material->SetScalarParameterValue(TEXT("Roughness"),FMath::Lerp(Finish.Roughness,DetailLevel>=3 ? .39f : .67f,Wet));
                Finish.Material->SetScalarParameterValue(TEXT("Moisture"),DetailLevel>=3 ? Wet : Wet*.21f);
            }
            const float Snow=Yard::SettledSnow(Time);
            for(const auto& Finish:GroundCover)
            {
                // Soaked earth darkens without turning the flower bed into
                // the glossy pavement or masking silhouettes at the roots.
                Finish.Material->SetVectorParameterValue(TEXT("Color"),FMath::Lerp(Finish.Color*(1.f-.33f*Wet),
                    FLinearColor(.635f,.707f,.764f),Snow));
                Finish.Material->SetScalarParameterValue(TEXT("Moisture"),.41f*Wet);
            }
            const float Transition=float(FMath::SmoothStep(0.,1.,double(Time.SeasonDay()-1)+Time.Hour/24.));
            for(const auto& Finish:Leaves)
            {
                const FLinearColor C=Finish.Color;
                const FLinearColor Palette[]={C,{C.R*.7f,C.G*.78f,C.B*.69f},
                    {C.G*1.9f,C.G*.63f,C.B*.32f},{C.G*.61f,C.G*.65f,C.G*.55f}};
                const FLinearColor Seasonal=Time.Day==1 ? C :
                    FMath::Lerp(Palette[(Time.Season+3)%4],Palette[Time.Season],Transition);
                Finish.Material->SetVectorParameterValue(TEXT("Color"),Seasonal*(1.f-.24f*Wet));
                // Thin foliage transmits some skylight, even from the shaded side.
                Finish.Material->SetScalarParameterValue(TEXT("Emission"),Day*(.14f-.074f*Cloud));
                Finish.Material->SetScalarParameterValue(TEXT("Moisture"),Wet);
            }
        }
    };

    void FYardLife::Setup(AActor* Office,UStaticMesh* Cube,UStaticMesh* Cylinder,UStaticMesh* Sphere,UMaterialInterface* Paint)
    {
        if(!Office || !Cube || !Cylinder || !Sphere || !Paint || Scene) return;
        Scene=MakeShared<FYardScene>();
        Scene->Bind(Office);
        Scene->Wind.Bind(Office);
        Scene->Weather.Build({Office,Cube,Cylinder,Sphere,Paint});
        Scene->Wildlife.Build({Office,Cube,Cylinder,Sphere,Paint});
        Scene->Street.Build({Office,Cube,Cylinder,Sphere,Paint});
        Scene->Surfaces.Build({Office,Cube,Cylinder,Sphere,Paint});
    }

    void FYardLife::Footfall(FVector Foot,FVector Forward,int32 StepIndex,const FInWorldTime& Time)
    {
        if(Scene) Scene->Surfaces.Footfall(Foot,Forward,StepIndex,Time);
    }

    void FYardLife::SetFidelity(int Stage,int Atmosphere,int Shadows)
    {
        if (!Scene) return;
        auto& S=*Scene;
        S.DetailLevel=Stage;
        S.AirQuality=Atmosphere;
        S.LastLight=-2.;
        if (S.Sun)
        {
            S.Sun->SetLightSourceAngle(Stage>=2 ? 1.24f : .39f);
            S.Sun->ContactShadowLength=Shadows>0 && Stage>=2 ? .021f : 0.f;
            S.Sun->MarkRenderStateDirty();
        }
        if (S.Air)
        {
            S.Air->SetVolumetricFog(Atmosphere>=2);
            S.Air->SetVisibility(Atmosphere>0);
        }
        if (S.CloudLayer)
        {
            S.CloudLayer->SetViewSampleCountScale(Atmosphere>=3 ? .88f : Atmosphere==2 ? .52f : .29f);
            S.CloudLayer->SetVisibility(Atmosphere>0);
        }
        UE_LOG(LogTemp,Display,TEXT("ENVY_SKY clouds=%d atmosphere=%d softSun=%d"),int32(S.CloudLayer!=nullptr),Atmosphere,int32(Stage>=2));
    }

    void FYardLife::Update(const FInWorldTime& Time,bool ReducedMotion)
    {
        if(!Scene) return;
        Scene->Light(Time,ReducedMotion);
        const bool Full=Scene->DetailLevel>0 && Scene->AirQuality>0;
        Scene->Street.Update(Time,ReducedMotion,Full);
        Scene->Surfaces.Update(Time,ReducedMotion,Full);
        Scene->Weather.ShootingStars(Time,ReducedMotion);
        Scene->Weather.Shower(Time,ReducedMotion,Scene->AirQuality>0);
        Scene->Weather.Snowfall(Time,ReducedMotion,Scene->AirQuality>0);
        Scene->Wind.Update(Time,ReducedMotion);
        Scene->Wildlife.Animate(Time,Scene->Trunk,ReducedMotion,Yard::SettledSnow(Time));
    }
}
