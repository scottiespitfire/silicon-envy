#pragma once

#include "CoreMinimal.h"

namespace Vectra
{
    // Only calendar time is accelerated. Timers and animation keep real seconds.
    inline constexpr double SecondsPerMinute=3.;
    inline constexpr double StartMinute=9.*60.+43.;
    inline constexpr int32 DaysPerWeek=7;
    inline constexpr int32 WeeksPerSeason=4;
    inline constexpr int32 DaysPerSeason=DaysPerWeek*WeeksPerSeason;

    struct FInWorldTime
    {
        double Seconds = 0.;
        double Hour = 0.;
        int32 Day = 1;
        int32 Season = 0;
        int32 TemperatureC = 0;
        float Rain = 0.f;
        float Snow = 0.f;
        float Overcast = 0.f;
        float Damp = 0.f;
        float Heat = 0.f;
        // Local forecasts use Fahrenheit. GPU telemetry and the weather model stay in Celsius.
        int32 TemperatureF() const { return FMath::RoundToInt(TemperatureC*1.8f+32.f); }
        int32 SeasonDay() const { return (Day-1)%DaysPerSeason+1; }
        int32 SeasonWeek() const { return (SeasonDay()-1)/DaysPerWeek+1; }
        int32 WeekdayIndex() const { return (Day-1)%DaysPerWeek; }
        FString CalendarDate() const
        {
            static const TCHAR* Names[] = {TEXT("Spring"),TEXT("Summer"),TEXT("Autumn"),TEXT("Winter")};
            return FString::Printf(TEXT("%s %d"), Names[Season], SeasonDay());
        }
        FString ClockText() const
        {
            const int32 Minute=FMath::FloorToInt(FMath::Fmod(Seconds/SecondsPerMinute+StartMinute,1440.));
            return FString::Printf(TEXT("%02d:%02d"), Minute/60,Minute%60);
        }
    };

    // Shared by the outdoor sky, eyepiece, calendar and broadcasts.
    inline bool ShowerNight(const FInWorldTime& T)
    {
        return T.WeekdayIndex()==0 || T.WeekdayIndex()==4;
    }
    inline bool Meteors(const FInWorldTime& T)
    {
        return ShowerNight(T) && T.Hour>=21. && T.Hour<23.;
    }
    inline double MeteorPhase(const FInWorldTime& T,int32 Index,bool Still)
    {
        if(Still) return .46+.14*Index;
        return FMath::Fmod(T.Seconds/(Index==0 ? 4.1 : Index==1 ? 6.9 : 5.3)+Index*.37,1.);
    }

    inline FInWorldTime WorldTime(double Seconds)
    {
        FInWorldTime T;
        T.Seconds=FMath::Clamp(Seconds,0.,1.e12);
        const double Minutes=T.Seconds/SecondsPerMinute+StartMinute;
        T.Hour=FMath::Fmod(Minutes,1440.)/60.;
        T.Day=1+FMath::FloorToInt(Minutes/1440.);
        T.Season=((T.Day-1)/DaysPerSeason)%4;
        const int32 Pattern=T.WeekdayIndex();
        const bool Winter=T.Season==3;
        const double Center=Winter ? 10.-Pattern*.5 : 14.75+((Pattern*5)%7-3)*.94+(Pattern==0 ? 2.82 : 0.);
        const bool Showers=Winter ? (Pattern!=1 && Pattern!=4) : (Pattern==0 || Pattern==3 || Pattern==6);
        // A cloud bank arrives before the first drops and the lane dries
        // gradually afterwards. Derive all three from the same saved clock.
        if(Showers)
        {
            const double Offset=T.Hour-Center;
            const float Intensity=float(1.-FMath::SmoothStep(.46,1.75,FMath::Abs(Offset)));
            T.Overcast=float(1.-FMath::SmoothStep(.86,2.54,FMath::Abs(Offset+.17)));
            if (Winter) T.Snow=Intensity;
            else
            {
                T.Rain=Intensity;
                T.Damp=float(FMath::SmoothStep(-1.75,-.39,Offset)*(1.-FMath::SmoothStep(.95,2.75,Offset)));
            }
        }
        static constexpr double Mean[]={15.,27.,11.,-1.};
        const double Temp=Mean[T.Season]+6.5*FMath::Cos((T.Hour-15.)*(UE_DOUBLE_PI/12.))
            +double((Pattern*3)%5)-2.-4.*(T.Rain+T.Snow);
        T.TemperatureC=FMath::RoundToInt(Temp);
        T.Heat=float(FMath::SmoothStep(27.,34.,Temp));
        return T;
    }
}
