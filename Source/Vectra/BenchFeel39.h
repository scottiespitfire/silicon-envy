#pragma once

// Shared by the HUD, cable geometry and offline interaction checks.
// All offsets are in centimetres in the board's local frame.
namespace Vectra::Bench39
{
    constexpr double Abs(double V) { return V < 0. ? -V : V; }
    constexpr double Ease(double T)
    {
        return T<=0. ? 0. : T>=1. ? 1. : T*T*(3.-2.*T);
    }

    // Centre a near miss gently. Outside the lip the tweezer remains 1:1
    // with the pointer, so players can still fit and fix an overhanging pad.
    struct FPadFit
    {
        double X, Y;
        float Coverage;
        bool Overhang;
        constexpr bool Clean() const { return !Overhang && Coverage>=95.f; }
    };
    constexpr FPadFit PadFit(double X, double Y, bool Sideways)
    {
        const double A=Abs(X), B=Abs(Y);
        const double Blend=Ease(((A>B ? A : B)-.095)/.13);
        X*=Blend; Y*=Blend;
        const double W=Sideways ? 2.09 : 1.65;
        const double H=Sideways ? 1.65 : 2.09;
        const double Area=(W-Abs(X))*(H-Abs(Y));
        return {X,Y,Abs(X)>=W || Abs(Y)>=H ? 0.f : float(100.*Area/(W*H)),Abs(X)>.28 || Abs(Y)>.30};
    }

    // A shared edge cannot select a neighbour by iteration order. Occupied
    // sockets still participate so releasing over one never fills another.
    struct FPadPick
    {
        int Nearest=-1;
        double Best=1.e9, Second=1.e9;
        bool Taken=false;
        constexpr void Consider(int Index,double X,double Y,bool Filled)
        {
            if(Abs(Index<4 ? X : Y)>1.35 || Abs(Index<4 ? Y : X)>1.55) return;
            const double D=X*X+Y*Y;
            if(D<Best)
            {
                Second=Best; Best=D; Nearest=Index; Taken=Filled;
            }
            else if(D<Second) Second=D;
        }
        constexpr bool Between() const { return Nearest>=0 && Second-Best<.26; }
        constexpr int Target() const { return Taken || Between() ? -1 : Nearest; }
    };

    // The stored peak never cools. Use it to distinguish joints which
    // conduct at Relay from those eligible for the workmanship mark.
    enum class EHeat { Cold, Target, High, Scorched };
    constexpr EHeat Joint(float C)
    {
        return C<215.f ? EHeat::Cold : C<=235.f ? EHeat::Target :
               C<=250.f ? EHeat::High : EHeat::Scorched;
    }
    constexpr bool Service(float Peak,bool ColdFlag)
    {
        return ColdFlag || Joint(Peak)==EHeat::Cold || Joint(Peak)==EHeat::Scorched;
    }
    // Press through the connector's detent, then bottom out against the
    // housing at the existing 240 ms mechanical click. No overshoot.
    constexpr double PlugTravel(double Age)
    {
        if(Age<=.20) return 1.-.92*Ease((Age-.09)/.11);
        return .08*(1.-Ease((Age-.20)/.04));
    }
    constexpr double LatchLift(double Travel)
    {
        return Ease((.52-Travel)/.42)*Ease(Travel/.10);
    }
    enum class EDrop { Carry, Latch, Seat, Miss };
    constexpr EDrop Drop(bool Latched,bool Down,bool Clicked,double TravelSquared,bool OnTarget)
    {
        if(Latched ? !Clicked : Down) return EDrop::Carry;
        if(!Latched && TravelSquared<=14.*14.) return EDrop::Latch;
        return OnTarget ? EDrop::Seat : EDrop::Miss;
    }

    // One continuous stroke should sound like one movement. Replaying
    // the contact sample every frame while stationary is distracting.
    constexpr bool StrokeSound(bool First,double TravelSquared,double Elapsed)
    {
        return Elapsed>=.18 && (First || (TravelSquared>1.e-6 && Elapsed>=.42));
    }
    constexpr int AfterPaste(int Pads,int Banks)
    {
        return Pads<Banks ? 1 : 3;
    }
    constexpr int AfterPad(int Pads,int Banks,float Coverage,bool Shorted)
    {
        return Pads<Banks ? 1 : (Coverage>=.90f && !Shorted ? 3 : 2);
    }
}
