#pragma once

#include "WorldClock.h"
#include "StreetSchedule48.h"

namespace Vectra::Yard
{
    inline bool Turf(double X,double Y)
    {
        // Front strip with the maple pocket, then the garden beyond the sash.
        if(X>=335. && X<=410. && Y>=-415. && Y<=400.) return true;
        if(X>=410. && X<=474. && Y>=-303. && Y<=-167.) return true;
        if(X< -1335. || X>65. || Y<710. || Y>1705.) return false;
        if(X>=-690. && X<=2. && Y>=959.5 && Y<=1050.5) return false;
        if(X>=-74.5 && X<=16.5 && Y<=958.5) return false;
        return true;
    }

    inline bool Storm(const FInWorldTime& Time)
    {
        return Time.Rain>=.88f;
    }

    inline double StrikeAge(const FInWorldTime& Time)
    {
        return Storm(Time) ? Street::AgeAt(Time.Seconds) : -1.;
    }

    inline float Lightning(const FInWorldTime& Time)
    {
        return Street::Flash(StrikeAge(Time))*float(Street::Ramp(.88,.96,Time.Rain));
    }

    inline float SettledSnow(const FInWorldTime& Time)
    {
        if(Time.Season==3)
            return float(Street::Snowpack(Time.SeasonDay(),Time.WeekdayIndex(),Time.Hour));
        if(Time.Season==0 && Time.SeasonDay()==1 && Time.Day>1)
            return float(.56*(1.-Street::Ramp(0.,9.,Time.Hour)));
        return 0.f;
    }
}
