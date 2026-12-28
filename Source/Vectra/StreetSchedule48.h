#pragma once

#include <cmath>

// Save-clock schedules only. Derive every choice from the departure slot so
// resting, loading a save or skipping midnight never rerolls a moving actor.
namespace Vectra::Yard::Street
{
    inline double Ramp(double A,double B,double X)
    {
        const double U=X<=A ? 0. : X>=B ? 1. : (X-A)/(B-A);
        return U*U*(3.-2.*U);
    }

    struct FPass
    {
        enum EKind { None, Hatchback, Saloon, Walker, Dog, Cycle };
        EKind Kind=None;
        double X=0.,Speed=0.,Direction=1.,Distance=0.;
        int Style=0;
    };

    inline FPass Pass(double Seconds,bool Traffic)
    {
        const double Period=Traffic ? 39. : 48.;
        const double Clock=Seconds+(Traffic ? 6. : 17.);
        const double Trip=std::floor(Clock/Period);
        const int N=int(std::fmod(Trip,84.));
        const double Delay=double((N*11)%7);
        const double Age=std::fmod(Clock,Period)-Delay;
        const double Start=Seconds-Age;
        const double Hour=std::fmod(Start/3.+583.,1440.)/60.;
        if(Age<0. || ((Hour<6. || Hour>=22.) && (!Traffic || N%4!=1))) return {};
        const double Direction=((N*3)%7)<4 ? -1. : 1.;
        const int Style=(N*13)%5;
        const auto Kind=Traffic ? (N%2 ? FPass::Saloon : FPass::Hatchback)
                                : (N%3==0 ? FPass::Dog : N%3==1 ? FPass::Cycle : FPass::Walker);
        const double Speed=Traffic ? 355.+Style*28. : Kind==FPass::Cycle ? 306. : 128.+Style*5.;
        const double Travel=Age*Speed;
        if(Travel>=5160.) return {};
        return {Kind,1300.+Direction*(Travel-2580.),Speed,Direction,Travel,Style};
    }

    struct FRoute { double X,Y,Heading,Height; };
    inline FRoute Lane(double TravelX,bool Sidewalk)
    {
        // The two quarter circles continue behind the fence returns.
        const double Bend=TravelX<-180. ? -180. : TravelX>2520. ? 2520. : TravelX;
        const double Radius=Sidewalk ? 255. : 450.;
        const double Arc=TravelX-Bend;
        const double Quarter=Radius*1.5707963267948966;
        const double Angle=Arc<-Quarter ? -Quarter/Radius : Arc>Quarter ? Quarter/Radius : Arc/Radius;
        const double Exit=std::abs(Arc)>Quarter ? std::abs(Arc)-Quarter : 0.;
        const double X=Bend+Radius*std::sin(Angle);
        return {X,-1450.+Radius*std::cos(Angle)-Exit,-Angle,Sidewalk ? -5. : -15.};
    }

    // Enough time to hear one tail decay before another strike. One smooth
    // pulse replaces the fast repeated white flashes of a real discharge.
    inline double AgeAt(double Seconds)
    {
        const int Slot=int(std::fmod(std::floor(Seconds/57.),13.));
        const double Age=std::fmod(Seconds,57.)-5.-double((Slot*17)%25);
        return Age>=0. && Age<24. ? Age : -1.;
    }
    inline float Flash(double Age)
    {
        return float(Ramp(0.,.26,Age)*(1.-Ramp(.26,1.73,Age)));
    }

    inline double Snowpack(int SeasonDay,int Weekday,double Hour)
    {
        // Yesterday's crust survives a cold night. Snowless days thaw slowly.
        const bool Today=Weekday!=1 && Weekday!=4;
        const bool Yesterday=SeasonDay>1 && Weekday!=2 && Weekday!=5;
        const double Base=(Yesterday ? .56 : SeasonDay>2 ? .24 : 0.);
        if(!Today) return Base-.32*Ramp(8.,19.,Hour);
        const double Shift=Hour-(10.-Weekday*.5);
        return Base+(1.-Base)*Ramp(-1.61,1.35,Shift)-.44*Ramp(2.,10.,Shift);
    }

    inline double Occupied(int Group,double Hour)
    {
        const double Wake=5.62+.27*((Group*5)%8);
        const double TurnIn=20.53+.43*((Group*3)%8);
        const double Evening=16.56+.39*((Group*7)%8);
        return Ramp(Wake,Wake+.04,Hour)*(1.-Ramp(8.92,9.32,Hour))
            +Ramp(Evening,Evening+.04,Hour)*(1.-Ramp(TurnIn,TurnIn+.04,Hour));
    }
}
