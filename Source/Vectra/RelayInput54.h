#pragma once

#include "CoreMinimal.h"
#include "WorkshopBindings.h"

class APlayerController;
class UInputAction;
class UInputMappingContext;
class UEnhancedInputLocalPlayerSubsystem;

namespace Vectra
{
    struct FRelayEdge54
    {
        bool bWaitRelease=false;
        bool Step(bool Down, bool Started)
        {
            if (bWaitRelease)
            {
                bWaitRelease=Down;
                return false;
            }
            if (!Started) return false;
            bWaitRelease=Down;
            return true;
        }
    };

    // The bench, menus, text entry and physical power switch retain their
    // existing routes. Only Relay and its probe panel have this context.
    class FRelayInput54
    {
    public:
        void Sample(APlayerController* Player, const FWorkshopBindings& Keys, bool Active);
        void Reset();
        bool Pressed(const FKey& Action) const;
    private:
        TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> Owner;
        TWeakObjectPtr<UInputMappingContext> Context;
        TWeakObjectPtr<UInputAction> Actions[2];
        FKey Bound[2];
        FRelayEdge54 Edges[2];
        bool Hit[2]{};
        bool bActive=false;
    };
}
