#pragma once
#include "AfterHours.h"
#include "AfterHoursMarket.h"
#include "AfterHoursReef.h"
#include "AfterHoursComedy.h"
#include "AfterHoursSports.h"

namespace Vectra
{
    namespace AfterHours { struct FPhotoStudio; }
    // Local desktop app state. Only the active destination gets a time step.
    // None of these controls can alter an order or advance the company clock.
    struct FEntertainment
    {
        AfterHours::FConsole Console;
        bool CameraActive=false;
        int PhotoCount=0;
        int PinnedPhoto=-1;
#if defined(WITH_ENGINE) && WITH_ENGINE
        TSharedPtr<AfterHours::FPhotoStudio> CameraRoll;
#endif
        int Site=0; // Other app, Drift TV, games
        bool bBroadcast=false;
        int Station=0;
        int ClipIndex=0;
        float ClipTime=0.f;
        bool bPlaying=false;

        static constexpr int Duration(int Film)
        {
            return Film==0 ? 24 : Film==1 ? 18 : 30;
        }

        void PlayClip(int Film)
        {
            bBroadcast=false;
            ClipIndex=Film;
            ClipTime=0.f;
            bPlaying=true;
        }

        void ToggleClip()
        {
            if (ClipTime>=Duration(ClipIndex)) ClipTime=0.f;
            bPlaying=!bPlaying;
        }

        void Watch(float Seconds)
        {
            if (!bPlaying || Seconds<=0.f) return;
            ClipTime+=Seconds;
            if (ClipTime>=Duration(ClipIndex))
            {
                ClipTime=float(Duration(ClipIndex));
                bPlaying=false;
            }
        }

        int Game=0;

        // Circuit puzzle. Each tile has two ports in clockwise bit order.
        static constexpr int Up=1, Right=2, Down=4, Left=8;
        int Ports[12]{};
        bool Lit[12]{};
        int Board=0, Moves=0, Powered=0, Cursor=0, Source=0, Sink=11;
        int GoldTarget=0, LastTurn=-1;
        bool bSolved=false;
        bool GoldCircuit() const { return bSolved && Moves<=GoldTarget; }

        static constexpr int Turn(int Mask) { return ((Mask<<1)&15)|(Mask>>3); }
        static constexpr int Port(int Delta)
        {
            return Delta==-4 ? Up : Delta==1 ? Right : Delta==4 ? Down : Left;
        }

        void Trace()
        {
            for (bool& Cell : Lit) Cell=false;
            Powered=0;
            int Tile=Source, Entry=Left;
            while (Tile>=0 && Tile<12 && !Lit[Tile] && (Ports[Tile]&Entry)!=0)
            {
                Lit[Tile]=true;
                ++Powered;
                const int Exit=Ports[Tile]^Entry;
                if ((Exit==Left && Tile%4==0) || (Exit==Right && Tile%4==3)) break;
                Tile+=Exit==Left ? -1 : Exit==Right ? 1 : Exit==Up ? -4 : 4;
                Entry=Turn(Turn(Exit));
            }
            bSolved=Powered==12 && Lit[Sink] && (Ports[Sink]&Right)!=0;
        }

        void NewBoard(int Number)
        {
            // Start from a complete path and rotate pieces. Every board has
            // a solution, and restarting the same board restores the scramble.
            static constexpr int Paths[][12]={
                {0,1,2,3,7,6,5,4,8,9,10,11},
                {0,4,8,9,5,1,2,6,10,11,7,3},
                {8,4,0,1,2,3,7,6,5,9,10,11},
                {8,9,5,4,0,1,2,6,10,11,7,3}
            };
            Board=Number;
            const auto& Path=Paths[Number%4];
            // Mirror later routes. Reverse a horizontal reflection so IN
            // always stays on the left, even if the endpoints change rows.
            const auto TileAt=[&](int I) {
                const int Tile=Path[(Number&8) ? 11-I : I];
                const int Row=Tile/4, Column=Tile%4;
                return 4*((Number&4) ? 2-Row : Row)+((Number&8) ? 3-Column : Column);
            };
            Cursor=Source=TileAt(0);
            Sink=TileAt(11);
            Moves=GoldTarget=0;
            LastTurn=-1;
            unsigned Seed=1597u+unsigned(Number);
            for (int I=0;I<12;++I)
            {
                const int Tile=TileAt(I);
                const int From=I==0 ? Left : Port(TileAt(I-1)-Tile);
                const int To=I==11 ? Right : Port(TileAt(I+1)-Tile);
                Ports[Tile]=From|To;
                Seed=Seed*1664525u+1013904223u;
                // A short introductory board teaches turns with five clicks.
                const bool Intro=Tile==0 || Tile==3 || Tile==5 || Tile==7 || Tile==10;
                const int Rotations=Number==0 ? (Intro ? 3 : 0) : I==0 ? 1 : int(Seed>>30);
                // A guaranteed clockwise solution. Straights repeat after two turns.
                GoldTarget+=(Turn(Turn(Ports[Tile]))==Ports[Tile]) ? Rotations%2 : (4-Rotations)%4;
                for (int J=0;J<Rotations;++J) Ports[Tile]=Turn(Ports[Tile]);
            }
            Trace();
        }

        void Rotate(int Tile)
        {
            if (bSolved || Tile<0 || Tile>=12) return;
            Cursor=LastTurn=Tile;
            Ports[Tile]=Turn(Ports[Tile]);
            ++Moves;
            Trace();
        }

        bool UndoTurn()
        {
            if (bSolved || LastTurn<0) return false;
            Cursor=LastTurn;
            Ports[Cursor]=Turn(Turn(Turn(Ports[Cursor])));
            --Moves;
            LastTurn=-1;
            Trace();
            return true;
        }

        // Cloud Courier. Distances use the illustrated flight strip's units.
        // Test crossings along the path, so a slow frame cannot skip a ring.
        static constexpr float First=736.f, Spacing=336.f;
        int Lane=1, Wave=0, Hearts=3, Rings=0, Best=0;
        static constexpr int RushLength=3;
        int Streak=0, Charge=0, RushLeft=0, Points=0, BestPoints=0, LastPoints=0;
        float Flight=1.f, Travel=0.f, Flash=0.f;
        bool bRunning=false, bHit=false;

        static int RingLane(int Index)
        {
            static constexpr int Pattern[]={0,2,1,0,1,2,0,2,1,0,2,1,2};
            return (Pattern[Index%13]+Index/13)%3;
        }

        static int StormLane(int Index)
        {
            return (RingLane(Index)+1+(Index/3)%2)%3;
        }

        void StartRun()
        {
            Lane=1;
            Flight=1.f;
            Hearts=3;
            Wave=Rings=0;
            Streak=Charge=RushLeft=Points=LastPoints=0;
            Travel=Flash=0.f;
            bHit=false;
            bRunning=true;
        }

        void ToggleRun()
        {
            if (Hearts==0 || Travel==0.f) StartRun();
            else bRunning=!bRunning;
        }

        bool StartRush()
        {
            if (!bRunning || Charge<RushLength || RushLeft>0) return false;
            Charge=0;
            RushLeft=RushLength;
            return true;
        }

        float Airspeed() const
        {
            return (225.f+float(Wave<36 ? Wave : 36)*6.f)*(RushLeft ? 1.4f : 1.f);
        }

        int NextPoints() const { return 100*(Streak<3 ? Streak+1 : 3)*(RushLeft ? 2 : 1); }

        void Fly(float Seconds)
        {
            // Split at each gate so lane position and the end of a Rush are
            // evaluated at the crossing, even on a slow frame.
            while (bRunning && Seconds>0.f)
            {
                const float Speed=Airspeed();
                const float Gate=First+Spacing*Wave;
                const float UntilGate=(Gate-Travel)/Speed;
                const float Time=Seconds<UntilGate ? Seconds : UntilGate;
                const float Step=Time*5.f;
                if (Flight<Lane) Flight=Flight+Step>Lane ? float(Lane) : Flight+Step;
                else if (Flight>Lane) Flight=Flight-Step<Lane ? float(Lane) : Flight-Step;
                Flash=Flash>Time ? Flash-Time : 0.f;
                if (Seconds<UntilGate) { Travel+=Time*Speed; return; }
                Travel=Gate;
                Seconds-=Time;
                CrossGate();
            }
        }

    private:
        void CrossGate()
        {
            const float Prize=Flight-RingLane(Wave), Storm=Flight-StormLane(Wave);
            LastPoints=0;
            if (Prize>-.42f && Prize<.42f)
            {
                LastPoints=NextPoints();
                Points+=LastPoints;
                if (Points>BestPoints) BestPoints=Points;
                ++Streak;
                if (RushLeft>0) --RushLeft;
                else if (Charge<RushLength) ++Charge;
                ++Rings;
                if (Rings>Best) Best=Rings;
                Flash=.32f;
                bHit=false;
            }
            else
            {
                Streak=Charge=RushLeft=0;
                bHit=Storm>-.46f && Storm<.46f;
                if (bHit)
                {
                    --Hearts;
                    if (Hearts==0) bRunning=false;
                    Flash=.34f;
                }
                else Flash=0.f;
            }
            ++Wave;
        }

    public:
        FEntertainment() { NewBoard(0); }
    };
}
