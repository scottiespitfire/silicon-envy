#pragma once

#include "WorldClock.h"
#include "MarketTrend.h"
#include "LocalNewsSchedule47.h"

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
        const TCHAR* Lines[4];
        int32 Shot; // Court, trees, neighborhood or sky.
        int32 Voice=0; // Stable clip key, even when stories share a camera.
        int32 Slot=0;
    };

    inline FBulletin Current(const FInWorldTime& Now,bool Sponsors=false,
                              const FNewsFacts47& Facts={},unsigned DeskMask=0)
    {
        static constexpr FBulletin Makers[]={
            {TEXT("CHERRY HILL"),{TEXT("Nine PCs saved in Cherry Hill"),TEXT("Volunteers ran a repair cafe"),TEXT("One still had a floppy drive"),TEXT("They even found a disk to test it")},2,1},
            {TEXT("ELKTON, MD"),{TEXT("An arcade is back in Elkton"),TEXT("Students fixed a dead cabinet"),TEXT("The game rebooted with a surprise"),TEXT("The high score was still there")},2,2},
            {TEXT("CECIL COUNTY"),{TEXT("Microscopes at the county library"),TEXT("A local chip lab donated six"),TEXT("Borrow one for a closer look"),TEXT("All it takes is a library card")},2,3},
            {TEXT("ELKTON, MD"),{TEXT("An Elkton teen built a PC"),TEXT("The case is a metal lunchbox"),TEXT("The PC fits in a backpack"),TEXT("Fold the handle back for a stand")},2,4},
            {TEXT("CHERRY HILL"),{TEXT("Two sisters rebuild a radio"),TEXT("Their dad made it from a kit"),TEXT("He was a kid when he soldered it"),TEXT("Tonight he picks the station")},2,5}
        };
        static constexpr FBulletin Spots[]={
            {TEXT("SPONSOR"),{TEXT("Still hearing your computer?"),TEXT("Meet the Hushfin Eighty"),TEXT("Bigger blades, slower spins"),TEXT("Give your ears a night off")},2,75},
            {TEXT("SPONSOR"),{TEXT("That tiny screw you lost?"),TEXT("Check your sleeve"),TEXT("Pin Harbor magnetic parts tray"),TEXT("Every screw has a spot")},2,76},
            {TEXT("SPONSOR"),{TEXT("Three minutes into a render"),TEXT("Fans already screaming?"),TEXT("Blue Heron thermal paste"),TEXT("One tube, many quiet evenings")},2,77},
            {TEXT("SPONSOR"),{TEXT("One more cable"),TEXT("Save a trip across town"),TEXT("Dockside Components in Elkton"),TEXT("Open late for early deadlines")},2,78},
            {TEXT("SPONSOR"),{TEXT("What's in that mystery box?"),TEXT("We have no idea either"),TEXT("Cherry Hill Parts Swap, Saturday"),TEXT("Bring a board and a good story")},2,79},
            {TEXT("SPONSOR"),{TEXT("Take the guesswork out"),TEXT("Pocket Rail power meter"),TEXT("See what your card draws"),TEXT("Right on your desk")},2,80},
            {TEXT("SPONSOR"),{TEXT("Hear that?"),TEXT("A back panel that actually fits"),TEXT("Look for the new Bayframe case"),TEXT("At your local computer shop")},2,81},
            {TEXT("SPONSOR"),{TEXT("Put down the soldering iron"),TEXT("Your pizza is here"),TEXT("Cherry Hill Slice delivers"),TEXT("Even on benchmark night")},2,82}
        };
        static constexpr FBulletin Neighbors[]={
            {TEXT("CHERRY HILL"),{TEXT("One Cherry Hill cat, three names"),TEXT("A family met two neighbors"),TEXT("All three were feeding one tabby"),TEXT("Dinner was never in doubt")},1,6},
            {TEXT("ELKTON, MD"),{TEXT("An Elkton baker traded two pies"),TEXT("A neighbor had spare bike parts"),TEXT("The deal fixed a delivery trike"),TEXT("Fresh bread is back on the road")},2,7},
            {TEXT("CECIL COUNTY"),{TEXT("A school band borrows a barn"),TEXT("The first rehearsal is underway"),TEXT("There is room for every instrument"),TEXT("The cows got front row seats")},2,8},
            {TEXT("CHERRY HILL"),{TEXT("A tiny library gets a new roof"),TEXT("The old one is still in place"),TEXT("A wren built a nest underneath"),TEXT("The books are staying dry too")},1,9},
            {TEXT("ELKTON, MD"),{TEXT("An Elkton gardener finds her ring"),TEXT("It had been missing for years"),TEXT("She dug it up with the carrots"),TEXT("One grew right through the band")},2,10}
        };
        static constexpr FBulletin Court[]={
            {TEXT("CHERRY HILL"),{TEXT("Overtime on the Cherry Hill court"),TEXT("Both teams were tied at 21"),TEXT("A bank shot broke the tie"),TEXT("Final score, 23 to 21")},0,11},
            {TEXT("CHERRY HILL"),{TEXT("A record at the free throw line"),TEXT("Lee sank the first ten shots"),TEXT("Then another ten, and ten more"),TEXT("The streak ended at 37")},0,12},
            {TEXT("CHERRY HILL"),{TEXT("Twins split the skills contest"),TEXT("One won the speed round"),TEXT("The other barely missed a shot"),TEXT("Two trophies went to one house")},0,13},
            {TEXT("CHERRY HILL"),{TEXT("The sky hook returns to practice"),TEXT("A coach brought back the old move"),TEXT("Six rookies gave it a try"),TEXT("The whole session is on film")},0,14}
        };
        static constexpr FBulletin Woods[]={
            {TEXT("FAIR HILL"),{TEXT("A late entry at Fair Hill"),TEXT("The bird count was almost over"),TEXT("A child looked up from the trail"),TEXT("A red-tailed hawk made the list")},1,15},
            {TEXT("ELKTON, MD"),{TEXT("Elkton footbridge reopens"),TEXT("The worn planks are gone"),TEXT("Volunteers brought new boards"),TEXT("They finished the job by noon")},1,16},
            {TEXT("FAIR HILL"),{TEXT("A footbridge saved at Fair Hill"),TEXT("The trail crew needed supports"),TEXT("A stack of fence posts was handy"),TEXT("Now they hold up the crossing")},1,17},
            {TEXT("CHERRY HILL"),{TEXT("A parrot turns up in Cherry Hill"),TEXT("Its owner heard the doorbell"),TEXT("The sound came from an oak tree"),TEXT("The missing bird knew it by ear")},1,18}
        };
        static constexpr FBulletin Night[]={
            {TEXT("CHERRY HILL"),{TEXT("Owl count runs past midnight"),TEXT("A listener heard a low call"),TEXT("Then a second voice answered"),TEXT("Both came from the same oak")},1,19},
            {TEXT("ELKTON, MD"),{TEXT("An Elkton diner stays open late"),TEXT("The night shift was still at work"),TEXT("The cook kept the grill hot"),TEXT("The last crew got breakfast")},2,20},
            {TEXT("CECIL COUNTY"),{TEXT("County radio club hears Iceland"),TEXT("The signal came in overnight"),TEXT("The antenna was homemade"),TEXT("A tree held up a length of wire")},1,21},
            {TEXT("CHERRY HILL"),{TEXT("The last bus reached Cherry Hill"),TEXT("The team made it home together"),TEXT("There was one passenger of honor"),TEXT("The trophy got its own seat")},0,22},
            {TEXT("ELKTON, MD"),{TEXT("Midnight pie contest in Elkton"),TEXT("Two pies made the final round"),TEXT("The judges could not pick one"),TEXT("Apple and cherry share the prize")},2,23}
        };
        // Two local stories per season. These are fictional reports, not
        // promises of a timed quest or an accessible service.
        static constexpr FBulletin Seasonal[]={
            {TEXT("FAIR HILL"),{TEXT("Spring peepers return to Fair Hill"),TEXT("Listen down by the creek"),TEXT("Kids took a recorder to the bank"),TEXT("They caught the first chorus")},1,24},
            {TEXT("CHERRY HILL"),{TEXT("Spring seed swap fills the hall"),TEXT("Cherry Hill gardeners traded seeds"),TEXT("Basil was the first to run out"),TEXT("There were plenty of beans left")},2,25},
            {TEXT("CHERRY HILL"),{TEXT("Summer poll results are in"),TEXT("Cherry Hill voted on insects"),TEXT("Dragonflies came a close second"),TEXT("Fireflies took first place")},1,26},
            {TEXT("CECIL COUNTY"),{TEXT("Sweet corn wins a blue ribbon"),TEXT("A local grower took the prize"),TEXT("The grower surprised the crowd"),TEXT("The winner is just 11 years old")},2,27},
            {TEXT("CHERRY HILL"),{TEXT("Fall pumpkin race ends in an upset"),TEXT("The favorites fell behind"),TEXT("The lightest entry rolled ahead"),TEXT("The smallest pumpkin won")},2,28},
            {TEXT("FAIR HILL"),{TEXT("Autumn photo prize at Fair Hill"),TEXT("The winning subject was a fox"),TEXT("No one was behind the lens"),TEXT("A trail camera got the shot")},1,29},
            {TEXT("CHERRY HILL"),{TEXT("Winter coat drive passes 200"),TEXT("Cherry Hill donors filled the racks"),TEXT("A tailor checked each coat"),TEXT("Every broken zipper is fixed")},2,30},
            {TEXT("ELKTON, MD"),{TEXT("Skaters swap mittens in Elkton"),TEXT("Lost a glove at the rink?"),TEXT("The exchange has plenty of rights"),TEXT("Left hands are in short supply")},2,31}
        };
        // Keep all four caption beats together even if the clock
        // crosses midnight or a shower starts halfway through a report.
        const auto Time=WorldTime(Now.Seconds-FMath::Fmod(Now.Seconds,StorySeconds));
        const int32 Index=Slot(Time.Seconds);
        const int32 Edition=Index/StoriesPerEdition+Time.Day-1;
        const bool Late=Time.Hour>=20. || Time.Hour<6.;
        FBulletin Item=Makers[Edition%UE_ARRAY_COUNT(Makers)];
        switch(Index%StoriesPerEdition)
        {
        case 1:
        {
            Item=Seasonal[Time.Season*2+Edition%2];
            if(!DeskMask) break;
            const auto Trend=CurrentMarketTrend(Time.Seconds);
            const int Market=Trend==EMarketTrend::QuietRig ? 83 : Trend==EMarketTrend::StudioCrunch ? 85 :
                             Trend==EMarketTrend::EcoWave ? 86 : 84;
            const int Voice=DeskVoice47(Time.Seconds,StorySeconds*StoriesPerEdition,Market,Facts);
            if(!Voice || !(DeskMask&(1u<<(Voice-83)))) break;
            static constexpr FBulletin Desk[]={
                {TEXT("LOCAL TECH"),{TEXT("Quiet builds are in demand."),TEXT("Local editors are paying extra"),TEXT("for cards that won't drown out"),TEXT("a microphone.")},2,83},
                {TEXT("LOCAL TECH"),{TEXT("A shipment of graphics memory"),TEXT("is running late."),TEXT("Local shops say the delay is"),TEXT("limited to prebuilt machines.")},2,84},
                {TEXT("LOCAL TECH"),{TEXT("Animation crews are racing"),TEXT("a deadline. Builders who tune"),TEXT("their cards for speed can earn"),TEXT("a premium this week.")},2,85},
                {TEXT("CECIL COUNTY"),{TEXT("Campus labs are cutting power use."),TEXT("Efficient graphics cards"),TEXT("are getting a second look"),TEXT("from buyers across the county.")},2,86},
                {TEXT("LOCAL TECH"),{TEXT("Rival builder Kestrel has"),TEXT("unveiled a compact graphics card."),TEXT("The firm says it fits a case"),TEXT("smaller than a shoebox.")},2,87},
                {TEXT("LOCAL TECH"),{TEXT("Kestrel has withdrawn its latest"),TEXT("speed claims after reviewers"),TEXT("found the test ran at a lower"),TEXT("resolution than advertised.")},2,88},
                {TEXT("NIGHT DRIVE"),{TEXT("Night Drive is back in the"),TEXT("main studio. A locally built"),TEXT("graphics card ended weeks of"),TEXT("fan noise on the evening show.")},2,89},
                {TEXT("CHERRY HILL"),{TEXT("A small local graphics workshop"),TEXT("has shipped another custom card."),TEXT("Neighborhood builders say word"),TEXT("of mouth is bringing in new work.")},2,90}
            };
            Item=Desk[Voice-83];
            break;
        }
        case 2:
            if(Time.Snow>.05f)
                Item={TEXT("CHERRY HILL"),{TEXT("Snow covers the Cherry Hill court"),TEXT("Practice has moved indoors"),TEXT("Fans followed the team inside"),TEXT("The gym is full")},0,32};
            else if(Time.Rain>.05f)
                Item={TEXT("CHERRY HILL"),{TEXT("Rain stops play in Cherry Hill"),TEXT("A pickup game was underway"),TEXT("The teams called it a draw"),TEXT("The score was tied at the break")},0,33};
            else if(Late) Item=Night[(Edition+2)%UE_ARRAY_COUNT(Night)];
            else Item=Court[Edition%UE_ARRAY_COUNT(Court)];
            break;
        case ForecastSlot:
            Item={TEXT("ELKTON, MD"),{},3,Time.Snow>.05f ? 39 : Time.Rain>.05f ? 38 : Time.Overcast>.4f ? 37 : 36};
            break;
        case 4:
            if(ShowerNight(Time) && Time.Hour>=17. && Time.Hour<23.)
            {
                Item=Meteors(Time) ?
                    FBulletin{TEXT("CHERRY HILL"),{TEXT("Meteors over Cherry Hill now"),TEXT("Look up from the balcony"),TEXT("Watch with the telescope"),TEXT("Viewing ends at 23:00")},2,34} :
                    FBulletin{TEXT("CHERRY HILL"),{TEXT("Meteor shower tonight at 21:00"),TEXT("Watch the sky over Cherry Hill"),TEXT("Look for meteors from the balcony"),TEXT("Telescope open until 23:00")},2,35};
                break;
            }
            Item=Late ? Night[Edition%UE_ARRAY_COUNT(Night)] : Woods[Edition%UE_ARRAY_COUNT(Woods)]; break;
        case 5:
            if(Sponsors && Edition%2) Item=Spots[(Edition/2)%UE_ARRAY_COUNT(Spots)];
            else Item=Neighbors[Edition%UE_ARRAY_COUNT(Neighbors)];
            break;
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

    inline int CaptionBeat47(double Seconds,int Voice)
    {
        const double Age=FMath::Fmod(Seconds,StorySeconds);
        if(Voice<83 || Voice>90) return FMath::Clamp(int(Age/SecondsPerMinute),0,3);
        static constexpr double Beats[][3]={
            {2.15,3.88,5.25},{1.52,2.69,4.35},{1.47,3.32,4.80},{2.46,3.72,5.02},
            {1.52,4.09,5.62},{1.84,3.66,5.12},{1.29,3.35,4.86},{1.81,3.98,5.57}
        };
        const auto& At=Beats[Voice-83];
        return int(Age>=At[0])+int(Age>=At[1])+int(Age>=At[2]);
    }

    inline FString Caption(const FInWorldTime& Time,const FBulletin& Item)
    {
        if(Item.Shot==3) return Forecast(Time);
        const int32 Beat=CaptionBeat47(Time.Seconds,Item.Voice);
        return FString(Item.Lines[Beat]);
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
