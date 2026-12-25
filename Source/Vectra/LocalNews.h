#pragma once

#include "WorldClock.h"

namespace Vectra::LocalNews
{
    // Four game minutes per story. There is no separate queue to replay
    // after sleep, a station change or restoring a company.
    inline constexpr double StorySeconds=4.*SecondsPerMinute;
    inline constexpr int32 StoriesPerEdition=6;
    inline constexpr int32 ForecastSlot=3;

    inline int32 Slot(double Seconds)
    {
        return int32(FMath::Fmod(Seconds,1440.*SecondsPerMinute)/StorySeconds);
    }

    // Three complete maker slots after approval. Never interrupt a weather
    // report or carry a pending event across saves.
    inline double FirstAiring(double ApprovedAt)
    {
        constexpr double Edition=StorySeconds*StoriesPerEdition;
        return ApprovedAt<0. ? -1. : (FMath::FloorToDouble(ApprovedAt/Edition)+1.)*Edition;
    }
    inline int32 Airing(double Seconds,double ApprovedAt)
    {
        if(ApprovedAt<0.) return INDEX_NONE;
        const double Age=Seconds-FirstAiring(ApprovedAt);
        constexpr double Edition=StorySeconds*StoriesPerEdition;
        if(Age<0. || Age>=Edition*3. || FMath::Fmod(Age,Edition)>=StorySeconds) return INDEX_NONE;
        return int32(Age/Edition);
    }

    inline FString Guide(double Seconds,double ApprovedAt)
    {
        const double First=FirstAiring(ApprovedAt);
        if(First<0.) return {};
        if(Airing(Seconds,ApprovedAt)!=INDEX_NONE) return TEXT("Cecil News   /   On air now");
        for(int32 I=0;I<3;++I)
        {
            const double Air=First+I*StorySeconds*StoriesPerEdition;
            if(Air>Seconds)
            {
                const auto Next=WorldTime(Air);
                return FString(Next.Day>WorldTime(Seconds).Day ?
                    TEXT("Cecil News tomorrow   /   ") : TEXT("Cecil News   /   "))+Next.ClockText();
            }
        }
        return {};
    }

    using Vectra::ShowerNight;
    using Vectra::Meteors;
    inline FString SkyGuide(const FInWorldTime& T)
    {
        if(Meteors(T)) return TEXT("Meteors now   /   Balcony until 23:00");
        for(int I=0;I<=4;++I)
        {
            if(I==0 && T.Hour>=23.) continue;
            const auto Next=WorldTime(T.Seconds+I*1440.*SecondsPerMinute);
            if(ShowerNight(Next)) return FString(TEXT("Meteors   /   "))+
                (I==0 ? FString(TEXT("Tonight")) : Next.CalendarDate())+TEXT(" at 21:00");
        }
        return {};
    }

    struct FBulletin
    {
        const TCHAR* Place;
        const TCHAR* Headline;
        const TCHAR* Detail;
        int32 Shot; // Court, trees, neighborhood or sky.
        int32 Slot=0;
    };

    inline FBulletin Current(const FInWorldTime& Now)
    {
        static constexpr FBulletin Makers[]={
            {TEXT("CHERRY HILL"),TEXT("Repair cafe saves nine PCs"),TEXT("One still had a floppy drive"),2},
            {TEXT("ELKTON, MD"),TEXT("Students restore arcade cabinet"),TEXT("The top score survived the fix"),2},
            {TEXT("CECIL COUNTY"),TEXT("Library lends out microscopes"),TEXT("A chip lab donated the first six"),2},
            {TEXT("ELKTON, MD"),TEXT("Teen builds PC in a lunchbox"),TEXT("The handle doubles as a stand"),2},
            {TEXT("CHERRY HILL"),TEXT("Two sisters rebuild a radio"),TEXT("It was their dad's first kit"),2}
        };
        static constexpr FBulletin Neighbors[]={
            {TEXT("CHERRY HILL"),TEXT("A cat gets three names"),TEXT("Three families fed the same tabby"),1},
            {TEXT("ELKTON, MD"),TEXT("Baker trades pies for bike parts"),TEXT("His delivery trike rides again"),2},
            {TEXT("CECIL COUNTY"),TEXT("School band borrows a barn"),TEXT("The cows get front row seats"),2},
            {TEXT("CHERRY HILL"),TEXT("Free book box gets a second roof"),TEXT("The first one houses a wren"),1},
            {TEXT("ELKTON, MD"),TEXT("Local gardener finds lost ring"),TEXT("A carrot grew through the band"),2}
        };
        static constexpr FBulletin Court[]={
            {TEXT("CHERRY HILL"),TEXT("Pickup game goes to overtime"),TEXT("A bank shot settles it, 23 to 21"),0},
            {TEXT("CHERRY HILL"),TEXT("New record at the foul line"),TEXT("Lee hit 37 shots in a row"),0},
            {TEXT("CHERRY HILL"),TEXT("Twins split the skills contest"),TEXT("One won on speed, one on aim"),0},
            {TEXT("CHERRY HILL"),TEXT("Coach brings back the sky hook"),TEXT("Six rookies try it on film"),0}
        };
        static constexpr FBulletin Woods[]={
            {TEXT("FAIR HILL"),TEXT("Bird count adds a red-tailed hawk"),TEXT("A kid spotted it from the trail"),1},
            {TEXT("ELKTON, MD"),TEXT("Creek footbridge gets new planks"),TEXT("Local volunteers finished by noon"),1},
            {TEXT("FAIR HILL"),TEXT("Trail crew repairs footbridge"),TEXT("Old fence posts did the trick"),1},
            {TEXT("CHERRY HILL"),TEXT("Lost parrot lands in an oak"),TEXT("Its owner heard the doorbell"),1}
        };
        static constexpr FBulletin Night[]={
            {TEXT("CHERRY HILL"),TEXT("Owl count runs past midnight"),TEXT("Two calls came from one oak"),1},
            {TEXT("ELKTON, MD"),TEXT("Night shift gets hot breakfast"),TEXT("A diner kept its grill running"),2},
            {TEXT("CECIL COUNTY"),TEXT("Night radio club hears Iceland"),TEXT("A wire in a tree caught the signal"),1},
            {TEXT("CHERRY HILL"),TEXT("Last bus brings the team home"),TEXT("The trophy took its own seat"),0},
            {TEXT("ELKTON, MD"),TEXT("Midnight pie contest ends in tie"),TEXT("Apple and cherry split the prize"),2}
        };
        // Two local stories per season. These are fictional reports, not
        // promises of a timed quest or an accessible service.
        static constexpr FBulletin Seasonal[]={
            {TEXT("FAIR HILL"),TEXT("Spring peepers start their chorus"),TEXT("Kids recorded them by the creek"),1},
            {TEXT("CHERRY HILL"),TEXT("Spring seed swap fills the hall"),TEXT("Basil ran out before the beans"),2},
            {TEXT("CHERRY HILL"),TEXT("Fireflies win the summer poll"),TEXT("Dragonflies came a close second"),1},
            {TEXT("CECIL COUNTY"),TEXT("Sweet corn wins a blue ribbon"),TEXT("The winning grower is eleven"),2},
            {TEXT("CHERRY HILL"),TEXT("Fall pumpkin race gets a twist"),TEXT("The smallest pumpkin won it"),2},
            {TEXT("FAIR HILL"),TEXT("Autumn photo prize goes to a fox"),TEXT("A trail camera caught the shot"),1},
            {TEXT("CHERRY HILL"),TEXT("Winter coat drive tops 200"),TEXT("A tailor fixed every zipper"),2},
            {TEXT("ELKTON, MD"),TEXT("Skaters start a mitten exchange"),TEXT("Left hands are in short supply"),2}
        };
        // Keep the second line paired with the first even if the clock
        // crosses midnight or a shower starts halfway through a report.
        const auto Time=WorldTime(Now.Seconds-FMath::Fmod(Now.Seconds,StorySeconds));
        const int32 Index=Slot(Time.Seconds);
        const int32 Edition=Index/StoriesPerEdition+Time.Day-1;
        const bool Late=Time.Hour>=20. || Time.Hour<6.;
        FBulletin Item=Makers[Edition%UE_ARRAY_COUNT(Makers)];
        switch(Index%StoriesPerEdition)
        {
        case 1: Item=Seasonal[Time.Season*2+Edition%2]; break;
        case 2:
            if(Time.Snow>.05f)
                Item={TEXT("CHERRY HILL"),TEXT("Snow falls across the court"),TEXT("Indoor practice gets a full house"),0};
            else if(Time.Rain>.05f)
                Item={TEXT("CHERRY HILL"),TEXT("Rain breaks up the pickup game"),TEXT("Play stopped with the score tied"),0};
            else if(Late) Item=Night[(Edition+2)%UE_ARRAY_COUNT(Night)];
            else Item=Court[Edition%UE_ARRAY_COUNT(Court)];
            break;
        case ForecastSlot:
            Item={TEXT("ELKTON, MD"),TEXT("Cecil County weather"),TEXT("Three-hour outlook"),3};
            break;
        case 4:
            if(ShowerNight(Time) && Time.Hour>=17. && Time.Hour<23.)
            {
                Item={TEXT("CHERRY HILL"),Meteors(Time) ? TEXT("Meteors over Cherry Hill now") : TEXT("Meteor shower tonight at 21:00"),
                    TEXT("Balcony telescope until 23:00"),2};
                break;
            }
            Item=Late ? Night[Edition%UE_ARRAY_COUNT(Night)] : Woods[Edition%UE_ARRAY_COUNT(Woods)]; break;
        case 5: Item=Neighbors[Edition%UE_ARRAY_COUNT(Neighbors)]; break;
        default: break;
        }
        Item.Slot=Index;
        return Item;
    }

    inline const TCHAR* Conditions(const FInWorldTime& Time)
    {
        return Time.Snow>.05f ? TEXT("Snow") : Time.Rain>.05f ? TEXT("Rain") :
            Time.Overcast>.4f ? TEXT("Cloudy") : TEXT("Clear");
    }

    inline FInWorldTime Outlook(const FInWorldTime& Time,int32 Hours)
    {
        return WorldTime(Time.Seconds+FMath::Clamp(Hours,0,6)*60.*SecondsPerMinute);
    }
    inline const TCHAR* Surface(const FInWorldTime& Time)
    {
        if(Time.Snow>.05f) return TEXT("Snow showers");
        if(Time.Rain>.05f) return TEXT("Wet pavement");
        if(Time.Damp>.05f) return TEXT("Wet pavement");
        if(Time.Heat>.1f) return TEXT("Hot outside");
        return TEXT("Dry outside");
    }

    // Each shower lasts over three hours. Bracket the next change using
    // half-hour samples, then find the first wet or dry minute.
    inline FString NextChange(const FInWorldTime& Time)
    {
        const auto Wet=[](const FInWorldTime& T){return T.Rain>.05f || T.Snow>.05f;};
        const bool Started=Wet(Time);
        const auto AtMinute=[&Time](int M){
            return WorldTime((FMath::FloorToDouble(Time.Seconds/SecondsPerMinute)+M)*SecondsPerMinute);
        };
        for(int I=30;I<=360;I+=30)
        {
            if(Wet(AtMinute(I))==Started) continue;
            int Lo=I-30, Hi=I;
            while(Hi-Lo>1)
            {
                const int Mid=(Lo+Hi)/2;
                if(Wet(AtMinute(Mid))==Started) Lo=Mid;
                else Hi=Mid;
            }
            const auto Then=AtMinute(Hi);
            const bool Snow=Started ? Time.Snow>.05f : Then.Snow>.05f;
            return FString(Snow ? TEXT("Snow ") : TEXT("Rain "))+
                (Started ? TEXT("ends ") : TEXT("from "))+Then.ClockText();
        }
        return Started ? TEXT("Through next 6h") : TEXT("Dry for 6 hours");
    }

    inline FString Forecast(const FInWorldTime& Time)
    {
        const auto Next=Outlook(Time,3);
        return FString::Printf(TEXT("Now %d F %s  /  %s %d F %s"),
            Time.TemperatureF(),Conditions(Time),*Next.ClockText(),Next.TemperatureF(),Conditions(Next));
    }

    inline FString Caption(const FInWorldTime& Time,const FBulletin& Item)
    {
        if(Item.Shot==3) return Forecast(Time);
        return FString(FMath::Fmod(Time.Seconds,StorySeconds)<StorySeconds*.5 ? Item.Headline : Item.Detail);
    }

    inline FString Caption(const FInWorldTime& Time)
    {
        return Caption(Time,Current(Time));
    }

    // Shared deterministic weather telemetry matching the balcony weather station.
    inline float WindMph(const FInWorldTime& T)
    {
        const double H=T.Day*24.+T.Hour;
        const float Base=4.5f+3.5f*FMath::Sin(float(H*.37))+4.f*T.Overcast;
        const float Storm=11.f*FMath::Max(T.Rain,T.Snow);
        return FMath::Clamp(Base+Storm,2.f,34.f);
    }
    inline float GustMph(const FInWorldTime& T)
    {
        const double H=T.Day*24.+T.Hour;
        return WindMph(T)+3.5f+5.f*FMath::Max(0.f,FMath::Sin(float(H*.93)))+6.f*FMath::Max(T.Rain,T.Snow);
    }
    inline float WindRad(const FInWorldTime& T)
    {
        return float(FMath::Fmod(T.Day*.58+T.Hour*.09+.4,2.*UE_DOUBLE_PI));
    }
    inline const TCHAR* CompassDir(const FInWorldTime& T)
    {
        static constexpr const TCHAR* Dirs[8]={TEXT("N"),TEXT("NE"),TEXT("E"),TEXT("SE"),TEXT("S"),TEXT("SW"),TEXT("W"),TEXT("NW")};
        const int32 Idx=FMath::RoundToInt(FMath::RadiansToDegrees(WindRad(T))/45.f)&7;
        return Dirs[Idx];
    }
    inline int32 HumidityPct(const FInWorldTime& T)
    {
        const float Base=42.f+24.f*T.Overcast+30.f*FMath::Max(T.Rain,T.Snow)+12.f*T.Damp-14.f*T.Heat;
        return FMath::Clamp(FMath::RoundToInt(Base),24,98);
    }
    inline float BarometerInHg(const FInWorldTime& T)
    {
        return FMath::Clamp(30.18f-.38f*T.Overcast-.44f*FMath::Max(T.Rain,T.Snow),29.20f,30.48f);
    }
    inline int32 PrecipChancePct(const FInWorldTime& T)
    {
        const float Wet=FMath::Max(T.Rain,T.Snow);
        if(Wet>.05f) return FMath::Clamp(FMath::RoundToInt(65.f+35.f*Wet),65,100);
        return FMath::Clamp(FMath::RoundToInt(T.Overcast*42.f),0,55);
    }
    inline const TCHAR* ShortCond(const FInWorldTime& T)
    {
        return T.Snow>.05f ? TEXT("SNOW") : T.Rain>.05f ? TEXT("RAIN") :
            T.Overcast>.4f ? TEXT("CLD") : T.Overcast>.18f ? TEXT("PTCL") : TEXT("CLR");
    }
    inline const TCHAR* MeteorologistNote(const FInWorldTime& T)
    {
        if(Meteors(T)) return TEXT("Clear upper air — ideal sky viewing.");
        if(ShowerNight(T) && T.Hour>=17. && T.Hour<23.) return TEXT("Meteor shower starts at 21:00 tonight.");
        if(T.Snow>.15f) return TEXT("Slick rails & roofs. Allow extra time.");
        if(T.Rain>.25f) return TEXT("Steady front crossing Cecil County.");
        if(T.Heat>.12f) return TEXT("Warm afternoon — check PC airflow.");
        if(GustMph(T)>20.f) return TEXT("Brisk gusts across the open court.");
        return TEXT("Calm pressure ridge holding steady.");
    }
    inline void DayHiLo(const FInWorldTime& Live,int32 DayOffset,int32& OutHi,int32& OutLo,bool& OutWet,bool& OutSnow)
    {
        int32 Hi=-999,Lo=999;
        OutWet=OutSnow=false;
        const double DayStart=FMath::FloorToDouble(Live.Seconds/(1440.*SecondsPerMinute)+DayOffset)*1440.*SecondsPerMinute;
        for(int32 H=0;H<24;H+=3)
        {
            const auto S=WorldTime(DayStart+H*60.*SecondsPerMinute);
            const int32 TF=S.TemperatureF();
            Hi=FMath::Max(Hi,TF);
            Lo=FMath::Min(Lo,TF);
            if(S.Rain>.05f) OutWet=true;
            if(S.Snow>.05f) OutSnow=true;
        }
        OutHi=Hi; OutLo=Lo;
    }

    // Expanded industry & neighborhood ticker headlines for News CH 1.
    struct FTickerFeed
    {
        FString Text;
        bool Highlight=false;
    };
    struct FCompanyNewsContext
    {
        FString Company=TEXT("Cherry Hill GPU");
        FString LatestModel;
        int32 LatestScore=0;
        int32 Cash=750;
        int32 Valuation=0;
        int32 OrdersPaid=0;
        int32 UnitsSold=0;
        int32 RailOwnedBits=0;
        bool bBuyerTesting=false;
        bool bHasStation=false;
        bool bHasScope=false;
    };
}
