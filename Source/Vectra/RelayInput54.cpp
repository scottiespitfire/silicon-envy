#include "RelayInput54.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputTriggers.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"

namespace Vectra
{
    void FRelayInput54::Reset()
    {
        if (Owner.IsValid() && Context.IsValid()) Owner->RemoveMappingContext(Context.Get());
        Context.Reset();
        Owner.Reset();
        bActive=false;
        for(int32 I=0; I<2; ++I)
        {
            Actions[I].Reset();
            Hit[I]=false;
            Edges[I]={};
        }
    }

    void FRelayInput54::Sample(APlayerController* Player,const FWorkshopBindings& Keys,bool Active)
    {
        if (!Active || !Player)
        {
            if (bActive) Reset();
            return;
        }
        auto* Input=Cast<UEnhancedPlayerInput>(Player->PlayerInput);
        auto* Sub=Input ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer()) : nullptr;
        const FKey Run=Keys.Relay(EKeys::SpaceBar), Pin=Keys.Relay(EKeys::M);
        if(!bActive || Owner.Get()!=Sub || Bound[0]!=Run || Bound[1]!=Pin || (Sub && !Context.IsValid()))
        {
            Reset();
            bActive=true;
            Owner=Sub;
            Bound[0]=Run;
            Bound[1]=Pin;
            if(Sub) Context=NewObject<UInputMappingContext>(Sub,NAME_None,RF_Transient);
            for(int32 I=0; I<2; ++I)
            {
                Edges[I].bWaitRelease=Player->IsInputKeyDown(Bound[I]);
                if(!Sub) continue;
                auto* A=NewObject<UInputAction>(Context.Get(),NAME_None,RF_Transient);
                A->bConsumeInput=false;
                A->ValueType=EInputActionValueType::Boolean;
                A->Triggers.Add(NewObject<UInputTriggerPressed>(A));
                Context->MapKey(A,Bound[I]);
                Actions[I]=A;
            }
            if(Sub) Sub->AddMappingContext(Context.Get(),30);
            return;
        }
        for(int32 I=0;I<2;++I)
        {
            const auto* Instance=Input && Actions[I].IsValid() ? Input->FindActionInstanceData(Actions[I].Get()) : nullptr;
            // Commandlets and synthetic controllers may lack a local player.
            const bool Started=Instance ? Instance->GetTriggerEvent()==ETriggerEvent::Triggered :
                Player->WasInputKeyJustPressed(Bound[I]);
            Hit[I]=Edges[I].Step(Player->IsInputKeyDown(Bound[I]),Started);
        }
    }

    bool FRelayInput54::Pressed(const FKey& Action) const
    {
        return bActive && (Action==EKeys::SpaceBar ? Hit[0] : Action==EKeys::M && Hit[1]);
    }
}
