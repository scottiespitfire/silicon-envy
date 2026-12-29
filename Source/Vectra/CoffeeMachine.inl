#pragma once

#include "CoffeeProfile.h"
#include "KitchenAudio.h"
#include "KitchenGeometry.h"
#include "KitchenWater.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace Vectra
{
    struct FCoffeeMachine : FCoffeeProfile
    {
        // Two banks under the cup glyphs. A single segment shows each
        // setting without altering the central green ready lamp.
        UStaticMeshComponent* Indicators[2]{};
        void Mount(KitchenGeometry::FBuilder& Builder,UStaticMesh* Cube)
        {
            auto* Root=Builder.Owner->GetRootComponent();
            auto* Ground=Builder.Finish({.088f,.103f,.117f},.5f);
            auto* Amber=Builder.Finish({1.f,.42f,.08f},.27f,0.f,.89f);
            auto* Cream=Builder.Finish({1.f,.83f,.58f},.27f,0.f,.81f);
            for (int I=0;I<2;++I)
            {
                const double X=I ? 12.4 : 5.;
                Builder.Part(Root,Cube,Ground,{X,163.79,115.65},{3.57,.15,.6});
                Indicators[I]=Builder.Part(Root,Cube,I ? Cream : Amber,{X,163.64,115.65},{1.03,.16,.41});
            }
        }
        void Apply(KitchenWater::FJet& Jet) const
        {
            Jet.Start=Start();
            Jet.Duration=Duration();
            if (Indicators[0]) Indicators[0]->SetRelativeLocation({5.+Grind()*1.16,163.64,115.65});
            if (Indicators[1]) Indicators[1]->SetRelativeLocation({12.4+Strength()*1.16,163.64,115.65});
        }
        void Tune(EKitchenCue Cue,UAudioComponent* Voice) const
        {
            if (Cue==EKitchenCue::Grinder && Grind()) Voice->SetPitchMultiplier(GrinderPitch());
            if (Cue==EKitchenCue::Pour && Code()) Voice->SetPitchMultiplier(PumpPitch());
        }
        FLinearColor CupColor() const
        {
            const float Shade=1.f/static_cast<float>(Concentration());
            return FLinearColor(.051f*Shade,.012f*Shade,.003f*Shade);
        }
        FLinearColor JetColor() const
        {
            const float Shade=1.f/static_cast<float>(Concentration());
            return FLinearColor(.062f*Shade,.013f*Shade,.003f*Shade,.995f);
        }
        const TCHAR* Grain() const { return Grind()<0 ? TEXT("Coarse") : Grind()>0 ? TEXT("Fine") : TEXT("Medium"); }
        const TCHAR* Blend() const { return Strength()<0 ? TEXT("Mild") : Strength()>0 ? TEXT("Bold") : TEXT("Regular"); }
        FString Description() const
        {
            return FString::Printf(TEXT("%s espresso    /    %s grind    /    90 ml"),Blend(),Grain());
        }
        void Dial(UWorld* World,bool Brewing,KitchenWater::FJet& Jet,FString& Prompt,FString& Status)
        {
            const auto* Player=World ? World->GetFirstPlayerController() : nullptr;
            if (Player && !Brewing)
            {
                const auto Press=[Player](const FKey& Key){const auto* Owner54=Cast<AWorkshopPawn>(Player->GetPawn()); return Player->WasInputKeyJustPressed(Owner54 ? Owner54->Bindings.Pointer(Key) : Key);};
                const bool Finer=Press(EKeys::MouseScrollUp) || Press(EKeys::Equals) || Press(EKeys::Add);
                const bool Coarser=Press(EKeys::MouseScrollDown) || Press(EKeys::Hyphen) || Press(EKeys::Subtract);
                if (Adjust(int(Finer)-int(Coarser),int(Press(EKeys::RightBracket))-int(Press(EKeys::LeftBracket))))
                    Apply(Jet);
            }
            Prompt=TEXT("Brew espresso");
            const auto* Cook54=Player ? Cast<AWorkshopPawn>(Player->GetPawn()) : nullptr;
            Status=FString::Printf(TEXT("%s or +/-   %s grind    /    [ ]   %s strength    /    %.1f s"),
                Cook54 ? *Cook54->Bindings.PointerLabel() : TEXT("Wheel"),Grain(),Blend(),Finish());
        }
    };
}
