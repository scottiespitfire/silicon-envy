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

    // Gesture state belongs to one local HUD. Only the measured peaks and
    // finished operations survive leaving the bench or reopening a save.
    struct FGesture40
    {
        bool Peeling=false, ZoomHeld=false;
        float Pull=0.f;
        double PeelX=0.,PeelY=0.,AnchorX=0.,AnchorY=0.,Depth=87.5;
        double StrokeLeft=0.,StrokeRight=0.;
        double TrackX=0.,TrackY=0.;
        int LastJoint=-1;
        int RepairFocus52=-1; // Temporary highlight only. -1 retains the batch action.
        int Lift=-1;
        double HandleY=0.;
        float Live[9]{};

        // Sweep a squeegee between both ends of the guide. A reversal can
        // cover a missed end, but stationary jitter never accumulates.
        float Print(double X,bool Start)
        {
            X=X<0. ? 0. : X>1. ? 1. : X;
            if(Start || X<StrokeLeft) StrokeLeft=X;
            if(Start || X>StrokeRight) StrokeRight=X;
            return float(StrokeRight-StrokeLeft);
        }
        // Lock the two stops at pickup. A camera move under a parked mouse
        // must not print solder. Leaving the track breaks this single pass.
        static constexpr double TrackHalf=108.;
        float Sweep46(double X,double Y,double CentreX,double CentreY,bool Start)
        {
            if(Start) { TrackX=CentreX; TrackY=CentreY; }
            if(Abs(Y-TrackY)>=112.) return -1.f;
            return Print(.5+(X-TrackX)/(2.*TrackHalf),Start);
        }
        void Cool()
        {
            for(float& C:Live) C=25.f;
            LastJoint=-1;
        }
        float Heat(int Which,float Dt,float& Peak)
        {
            const float Step=Dt<0.f ? 0.f : Dt>.08f ? .08f : Dt;
            for(int I=0;I<9;++I)
            {
                float T=Live[I]<25.f ? 25.f : Live[I];
                if(I==Which)
                {
                    T+=(T<195.f ? 95.f : 42.f)*Step;
                    if(T>272.f) T=272.f;
                    if(T>Peak) Peak=T;
                    LastJoint=I;
                }
                else T-=90.f*Step;
                Live[I]=T<25.f ? 25.f : T;
            }
            return LastJoint<0 ? 25.f : Live[LastJoint];
        }
    };

    // Brackets and heat use the same physical patch, even when the
    // long axis is swapped for a sideways VRAM package.
    constexpr double JointHalfX(int Site) { return Site==0 ? 2.79 : Site<=4 ? .905 : 1.135; }
    constexpr double JointHalfY(int Site) { return Site==0 ? 2.79 : Site<=4 ? 1.135 : .905; }
    constexpr bool OnJoint(int Site,double X,double Y)
    {
        return Site>=0 && Site<=8 && Abs(X)<=JointHalfX(Site) && Abs(Y)<=JointHalfY(Site);
    }

    constexpr bool OnSite(int Stage,int Socket,double X,double Y)
    {
        // Manual drops align the centre. The surrounding socket outline is
        // a guide, not a magnet that grabs a part from across the package.
        if(Stage==0) return Abs(X)<=1.28 && Abs(Y)<=1.28;
        if(Stage==1) return Abs(Socket<4 ? X : Y)<=.68 && Abs(Socket<4 ? Y : X)<=.86;
        return Abs(X)<=3.25 && Abs(Y)<=4.5;
    }

    // Pan in the camera plane while dollying and changing the focal length.
    // A point at Depth stays beneath the original zoom press throughout.
    constexpr double PivotPan(double Pixel,double Depth,double Advance,double Base,double Now)
    {
        return Pixel*(Depth/Base-(Depth-Advance)/Now);
    }

    constexpr double PeelProgress(double X,double Y)
    {
        const double Distance=(X*.8-Y*.6)/80.;
        return Distance<0. ? 0. : Distance>1. ? 1. : Distance;
    }

    // Reverse one chosen screw with the existing ratchet. Preserve the
    // order of the seated screws and leave the removed one next in line.
    constexpr unsigned BackOut(unsigned Order,int Count,int Slot)
    {
        if(Count<1 || Count>4 || Slot<0 || Slot>=Count) return Order;
        const unsigned Removed=(Order>>(Slot*2))&3u;
        for(int I=Slot;I<Count;++I)
        {
            const unsigned Next=I+1==Count ? Removed : (Order>>(2*I+2))&3u;
            Order=(Order&~(3u<<(2*I)))|(Next<<(2*I));
        }
        return Order;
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
    // A scorched joint has received heat, but needs repair. It ends a sweep
    // on release without contributing to the number of conducting joints.
    struct FHeatCount50
    {
        int Cold=0, Set=0, Burnt=0;
        constexpr void Read(float Peak)
        {
            switch(Joint(Peak))
            {
                case EHeat::Cold: ++Cold; break;
                case EHeat::Scorched: ++Burnt; break;
                default: ++Set; break;
            }
        }
        constexpr bool Releasable() const { return !Cold && (Set || Burnt); }
    };
    // Peak is a permanent grade. Tool cues follow the temperature at the
    // nozzle, even if this package was already set earlier in the pass.
    enum class EHeatCue40 { Warm, Set, Release, Lift, Burnt, Repair };
    struct FHeatReading40
    {
        float Live,Peak;
        constexpr EHeatCue40 Cue() const
        {
            if(Joint(Live)==EHeat::Scorched) return EHeatCue40::Burnt;
            if(Joint(Live)==EHeat::High) return EHeatCue40::Lift;
            if(Joint(Peak)==EHeat::Scorched) return EHeatCue40::Repair;
            if(Joint(Live)==EHeat::Target) return EHeatCue40::Release;
            return Joint(Peak)==EHeat::Cold ? EHeatCue40::Warm : EHeatCue40::Set;
        }
        constexpr bool ShowFlux() const { return Live>110.f; }
    };
    // The display must stay on the same side of each process threshold.
    constexpr int DisplayC40(float C)
    {
        const int Whole=int(C);
        return C>235.f && float(Whole)<C ? Whole+1 : Whole;
    }
    constexpr bool FinishHeat40(bool Ready,bool Heating,bool ToolDown,bool KeySweep)
    {
        return Ready && !Heating && (!ToolDown || KeySweep);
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
