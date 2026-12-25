#pragma once

#include "CherryQuiz.h"
#include <algorithm>
#include <random>

namespace Vectra::CherryQuiz
{
    // One local game follows the viewer through station changes and breaks.
    class FGame
    {
    public:
        static constexpr int Rounds=5;

        FGame()
        {
            for(int I=0;I<Count;++I)
            {
                Deck[I]=I;
                Layout[I]=I%6;
            }
            std::shuffle(Deck,Deck+Count,Random);
            std::shuffle(Layout,Layout+Count,Random);
        }

        int Index() const { return Deck[Position]; }
        int Round() const { return Number; }
        int Score() const { return Points; }
        bool Revealed() const { return Pick>=0; }
        bool Finished() const { return Summary; }
        int Selected() const { return Pick; }
        int CorrectSlot() const { return (Layout[Index()]+Rotation)%3; }

        int Choice(int Slot) const
        {
            if(Slot<0 || Slot>=3) return 0;
            // Three possible correct slots and two orders for the distractors.
            const int Direction=Layout[Index()]<3 ? 1 : -1;
            return (At(Index()).Correct+3+Direction*(Slot-CorrectSlot()))%3;
        }

        bool Answer(int Slot)
        {
            if(Summary || Revealed() || Slot<0 || Slot>=3) return false;
            Pick=Slot;
            if(Pick==CorrectSlot()) ++Points;
            return true;
        }

        bool Advance()
        {
            if(!Summary && !Revealed()) return false;
            Pick=-1;
            if(!Summary && Number==Rounds)
            {
                Summary=true;
                return true;
            }
            if(Summary)
            {
                Summary=false;
                Number=1;
                Points=0;
            }
            else ++Number;

            if(++Position==Count)
            {
                // The next ten draws exclude the previous ten, so even games
                // straddling a deck boundary cannot repeat the last game.
                constexpr int Gap=2*Rounds;
                static_assert(Count>=2*Gap);
                std::shuffle(Deck,Deck+Count-Gap,Random);
                std::shuffle(Deck+Gap,Deck+Count,Random);
                Position=0;
                // Each question visits all three correct slots in three decks.
                Rotation=(Rotation+1)%3;
            }
            return true;
        }

    private:
        std::minstd_rand Random{18036};
        int Deck[Count]{},Layout[Count]{};
        int Position=0,Rotation=0,Number=1,Points=0,Pick=-1;
        bool Summary=false;
    };
}
