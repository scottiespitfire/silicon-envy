#pragma once

#include "AfterHoursSpeed.h"
#include "AfterHoursWater.h"
#include "AfterHoursStrategy.h"
#include "AfterHoursAim.h"
#include "AfterHoursBoard.h"
#include "AfterHoursLeisure.h"
#include "AfterHoursCards.h"
#include "AfterHoursTank.h"
#include "AfterHoursKeys.h"
#include "AfterHoursHouse.h"
#include "AfterHoursPaper.h"
#include <cmath>
#include <type_traits>

namespace Vectra::AfterHours
{
    // Save order is independent of focus, selected screen and the running round.
    // Old companies start at zero. Cartridges have no access to the economy.
    struct FConsole
    {
        static constexpr int Count=6;
        static constexpr int GameCount=18; // Only the original six have save slots.
        static constexpr int Limit=99999999;
        static constexpr double Step=1./60.;
        int Selected=0, Active=-1;
        bool Paused=false;
        int Best[GameCount]{};
        bool Started[GameCount]{};

        static bool ValidBest(const int (&Values)[Count])
        {
            for (int V : Values) if (V<0 || V>Limit) return false;
            return true;
        }
        void ExportBest(int (&Values)[Count]) const
        {
            for (int I=0; I<Count; ++I) Values[I]=Best[I];
        }
        bool ImportBest(const int (&Values)[Count])
        {
            if (!ValidBest(Values)) return false;
            for (int I=0; I<Count; ++I) Best[I]=Values[I];
            return true;
        }
        bool IsOpen() const { return Visible; }
        bool Playing() const { return Visible && Active>=0 && Active<GameCount && !Paused && !Finished(Active); }
        bool Finished(int Which) const
        {
            bool Ended=false;
            Visit(*this,Which,[&](const auto& Cartridge){ Ended=Cartridge.Over; });
            return Ended;
        }
        int Score(int Which) const
        {
            int Result=0;
            Visit(*this,Which,[&](const auto& Cartridge){ Result=Cartridge.Score; });
            return Result;
        }
        void Open() { Visible=true; Shelf(); }
        void Close() { Shelf(); Visible=false; }
        void Back()
        {
            if (Active>=0) Shelf();
            else Close();
        }
        void Move(int X,int Y)
        {
            if (!Visible || Active>=0) return;
            const int Col=(Selected%3+(X<0 ? 2 : X>0 ? 1 : 0))%3;
            const int Row=(Selected/3+(Y!=0 ? 1 : 0))%2;
            Selected=Selected/6*6+Row*3+Col;
        }
        void NextPage()
        {
            if (Visible && Active<0) Selected=(Selected+6)%GameCount;
        }
        void Hobbies()
        {
            if (Visible && Active<0) Selected=12;
        }
        void Strike(int Key) { if(Active==14 && Playing()) Piano.Strike(Key); }
        int TakeSound() { return Piano.TakeSound(); }
        const FTank& Aquarium() const { return Tank; }
        void Launch(int Which)
        {
            if (!Visible || Which<0 || Which>=GameCount) return;
            CancelCharge();
            Selected=Active=Which;
            if (Finished(Which)) ResetRound();
            Started[Which]=true;
            Paused=false;
            ClearInput();
            IgnoreLaunchKey=true;
        }
        // Releasing Space in another view must not spend a dart or a pool
        // turn. Leave committed shots, table positions and aiming untouched.
        void CancelCharge()
        {
            if (Active==6) { Darts.Drawing=false; Darts.Hold=0.f; }
            else if (Active==7) { Pool.Drawing=false; Pool.Hold=0.f; }
            else if (Active==15) { Plane.Drawing=false; Plane.Hold=0.f; }
            else if (Active==16) { Basket.Drawing=false; Basket.Hold=0.f; }
            else if (Active==14) { Piano.TakeSound(); }
            else return;
            Pending&=~16;
            IgnoreLaunchKey=true;
        }
        void Pause()
        {
            if (!Visible || Active<0 || Finished(Active)) return;
            CancelCharge();
            Paused=!Paused;
            ClearInput();
        }
        void Restart()
        {
            if (!Visible || Active<0 || (!Paused && !Finished(Active))) return;
            ResetRound();
            Paused=false;
            ClearInput();
        }
        void Tick(float Delta,int Held,int Pressed)
        {
            if (!Playing() || !(Delta>0.f) || !std::isfinite(Delta)) return;
            if (IgnoreLaunchKey)
            {
                if ((Pressed&16) || !(Held&16)) IgnoreLaunchKey=false;
                else Held&=~16;
            }
            // Keep single taps on high refresh displays. Never repeat an edge
            // while catching up after a slow frame. Cap stalls at six ticks.
            Pending|=Pressed&31;
            Accumulator+=Delta>.1f ? .1 : double(Delta);
            while (Accumulator+1.e-9>=Step)
            {
                Accumulator-=Step;
                Visit(*this,Active,[&](auto& Cartridge)
                {
                    Cartridge.Tick(float(Step),(Held|Pending)&31,Pending);
                    if ((Active!=12 || Cartridge.Over) && Cartridge.Score>Best[Active])
                        Best[Active]=Cartridge.Score>Limit ? Limit : Cartridge.Score;
                });
                Pending=0;
                if (Finished(Active)) { ClearInput(); break; }
            }
        }
        template<class T> void Draw(int Which,T& Painter) const
        {
            Visit(*this,Which,[&](const auto& Cartridge){ Cartridge.Draw(Painter); });
        }

    private:
        FTurbo Turbo;
        FDeep Deep;
        FKingdoms Kingdoms;
        FNeon Neon;
        FBass Bass;
        FOrbital Orbital;
        FDarts Darts;
        FPool Pool;
        FChess Chess;
        FDominoes Dominoes;
        FSolitaire Solitaire;
        FJigsaw Jigsaw;
        FHighWire Cards;
        FTank Tank;
        FKeys Piano;
        FPlane Plane;
        FBasket Basket;
        FHouse House;
        bool IgnoreLaunchKey=false;
        bool Visible=false;
        double Accumulator=0.;
        int Pending=0;
        void ClearInput() { Accumulator=0.; Pending=0; }
        void Shelf() { CancelCharge(); Active=-1; Paused=false; ClearInput(); }
        void ResetRound()
        {
            if (Active==12) { Cards.NewDeal(); return; }
            if (Active==9) { Dominoes.NewDeal(); return; }
            if (Active==10)
            {
                const unsigned NextDeal=Solitaire.Deal+1u;
                Solitaire=FSolitaire{};
                Solitaire.Deal=NextDeal;
                Solitaire.NewDeal();
                return;
            }
            Visit(*this,Active,[](auto& Game){ Game=std::remove_reference_t<decltype(Game)>{}; });
        }
        template<class T, class F>
        static void Visit(T& Self,int Which,F&& Fn)
        {
            switch (Which)
            {
                case 0: Fn(Self.Turbo); break;
                case 1: Fn(Self.Deep); break;
                case 2: Fn(Self.Kingdoms); break;
                case 3: Fn(Self.Neon); break;
                case 4: Fn(Self.Bass); break;
                case 5: Fn(Self.Orbital); break;
                case 6: Fn(Self.Darts); break;
                case 7: Fn(Self.Pool); break;
                case 8: Fn(Self.Chess); break;
                case 9: Fn(Self.Dominoes); break;
                case 10: Fn(Self.Solitaire); break;
                case 11: Fn(Self.Jigsaw); break;
                case 12: Fn(Self.Cards); break;
                case 13: Fn(Self.Tank); break;
                case 14: Fn(Self.Piano); break;
                case 15: Fn(Self.Plane); break;
                case 16: Fn(Self.Basket); break;
                case 17: Fn(Self.House); break;
                default: break;
            }
        }
    };
}
