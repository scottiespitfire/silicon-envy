#pragma once

#include "CoreMinimal.h"

class UJulesStudio;

namespace Vectra
{
    // One handle per phone. The world owns the studio and the reservation.
    // Never serialize this transient contact as a business or dialogue event.
    struct FJulesBehavior
    {
        void Update(UObject& Owner, bool Open, bool Speaking, double Now);
        void Reset();
        bool HasMic() const;
        bool IsSpeaking() const;
        bool IsTreeActive() const;
        float Lean() const { return Amount; }

    private:
        TWeakObjectPtr<UJulesStudio> Studio;
        uint32 Ticket = 0;
        double Last = 0.;
        float Amount = 0.f;
        bool Requested = false;
    };
}
