#pragma once

namespace Vectra
{
    // A shared burner, two timed faces and a cold landing. Breakfast ingredients
    // are house staples. No packet, company transaction or forced need.
    struct FCookingToast
    {
        enum ESide : unsigned { Off, First, Second, Plated, Burnt };
        ESide Side=Off;
        double Time=0.;
        unsigned char Recipe=0; // egg toast, grilled cheese, butter pancakes, bacon and eggs
        static constexpr unsigned Count=4;
        double ReadyAt() const
        {
            switch(Recipe)
            {
            case 1: return Side==First ? 3. : 2.;
            case 2: return Side==First ? 2.5 : 1.5;
            case 3: return Side==First ? 4. : 2.5;
            default: return Golden;
            }
        }
        double BurnAt() const { return Recipe ? ReadyAt()+3. : Limit; }
        void Cycle(int Direction)
        {
            if(Side==Off && Direction)
                Recipe=static_cast<unsigned char>((Recipe+(Direction>0 ? 1u : Count-1u))%Count);
        }
        static constexpr double Golden=2., Limit=6.;
        bool Hot() const { return Side==First || Side==Second; }
        bool Ready() const { return Hot() && Time>=ReadyAt(); }
        bool Act()
        {
            if(Side==Off && Recipe<Count) Side=First;
            else if(Side==Burnt) { Side=Off; Recipe=0; }
            else if(Ready()) Side=Side==First ? Second : Plated;
            else return false;
            Time=0.;
            return true;
        }
        void Advance(double Seconds)
        {
            if(!Hot() || !(Seconds>0.)) return;
            Time+=Seconds;
            if(Time>=BurnAt()) { Side=Burnt; Time=0.; }
        }
        unsigned char Snapshot() const
        {
            return static_cast<unsigned char>(int(Side)+(int(Time*4.)<<3));
        }
        static bool Valid(unsigned Bits,unsigned Code,unsigned Dish=0)
        {
            if(Dish>=Count || Code>255u) return false;
            if(!Code) return Dish==0;
            const unsigned Face=Code&7u;
            if((Bits&0x8040u) || Face<First || Face>Burnt) return false;
            if(Face==Plated) return Code==Plated && (Bits&0x6080u)!=0;
            if(Bits&0x7080u) return false;
            if(Face==Burnt) return Code==Burnt;
            FCookingToast State;
            State.Restore(static_cast<unsigned char>(Code),static_cast<unsigned char>(Dish));
            return State.Time<State.BurnAt();
        }
        void Restore(unsigned char Code,unsigned char Dish=0)
        {
            Recipe=Dish;
            Side=static_cast<ESide>(Code&7);
            Time=(Code>>3)*.25;
        }
    };
}
