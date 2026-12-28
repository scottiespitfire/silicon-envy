#pragma once
#include "Cast54.h"
#include "Newsroom54.h"

namespace Vectra::Newsroom54
{
    inline const TCHAR* Key(int Id)
    {
        static const TCHAR* const Names[]={
            TEXT("AirFirst"),TEXT("AirReview"),TEXT("AirLot"),TEXT("AirRecall"),TEXT("AirMemory"),
            TEXT("AirGuest"),TEXT("AirJules"),TEXT("AirPizza"),TEXT("AirParts")
        };
        static_assert(UE_ARRAY_COUNT(Names)==End-First);
        return IsCast(Id) ? Names[Id-First] : nullptr;
    }

    inline bool Installed(int Id)
    {
        if(!IsCast(Id)) return false;
        const int Frames=Cast54::Frames(Key(Id));
        if(Frames<=0 || Frames>=12*48000) return false;
        if(Id!=Interview) return true;
        const int Sam=Cast54::Frames(TEXT("AirSam"));
        return Sam>0 && Frames+Pause+Sam<12*48000;
    }

    // Time subtitles against the selected takes, including the short space
    // between turns. The last headline stays visible until the camera cut.
    inline int Beat(double Age,int Id)
    {
        if(Id==Interview)
        {
            const int FirstFrames=Cast54::Frames(Key(Id));
            const int Start=FirstFrames+Pause;
            const int At=int(Age*48000.);
            return At<Start ? int(At>=FirstFrames/2) :
                2+int(At>=Start+Cast54::Frames(TEXT("AirSam"))/2);
        }
        const int Frames=Cast54::Frames(Key(Id));
        return Frames>0 ? FMath::Clamp(int(Age*48000.*3./Frames),0,3) : 0;
    }
}
