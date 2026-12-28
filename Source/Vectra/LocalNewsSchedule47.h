#pragma once
#include <cmath>

namespace Vectra::LocalNews
{
    struct FNewsFacts47
    {
        double Jules=-1., Shop=-1.;
    };

    // Only called in slot 1. Anchor events to the start of the complete
    // story so approval during a report cannot change its remaining beats.
    inline int DeskVoice47(double Start,double EditionSeconds,int Market,const FNewsFacts47& Facts)
    {
        const auto Since=[&](double Event){
            return Event<0. || Event>Start ? -1. : std::floor((Start-Event)/EditionSeconds);
        };
        const double Jules=Since(Facts.Jules);
        if(Jules==0. || Jules==4.) return 89;
        const double Shop=Since(Facts.Shop);
        if(Shop==1.) return 90;
        // Two seasonal editions in every four, including both seasonal stories.
        // Introduce Kestrel before the follow-up. Keep market reports current.
        const int Cycle=int(std::fmod(Start/EditionSeconds,12.));
        switch(Cycle)
        {
            case 0: case 7: return Market;
            case 3: return 87;
            case 4: return 84;
            case 8: return 88;
            case 11: return Market==84 ? 0 : Market;
            default: return 0;
        }
    }
}
