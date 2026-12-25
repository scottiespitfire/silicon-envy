#pragma once

#include <climits>
#include <cmath>

namespace Vectra::CourtPlay
{
    enum class EMode { Free,Stripe,Threes,World,Tricks };
    struct FMark { double X,Y; };
    inline constexpr FMark Marks[5]={{847.,374.},{708.,457.},{657.,580.},{708.,694.},{847.,735.}};

    // Release uses the player's local stance. Ball physics supplies one
    // outcome later, even if the player has since moved to another spot.
    struct FRound
    {
        EMode Mode=EMode::Free;
        int Taken=0,Made=0;

        void Start(EMode Next)
        {
            Mode=Next;
            Taken=Made=0;
            InFlight=false;
        }

        bool Pending() const { return InFlight; }
        bool Finished() const
        {
            if (InFlight || Mode==EMode::Free) return false;
            if (Mode==EMode::World) return Made>=5 || Taken>=10;
            if (Mode==EMode::Tricks) return Made>=3 || Taken>=10;
            return Taken>=5;
        }

        FMark Target() const
        {
            if (Finished()) return {};
            if (Mode==EMode::Stripe) return Marks[2];
            if (Mode==EMode::World && Made>=0 && Made<5) return Marks[Made];
            if (Mode==EMode::Tricks && Made==1) return Marks[0];
            return {};
        }

        bool Legal(double X,double Y) const
        {
            if (InFlight || Finished() || !std::isfinite(X) || !std::isfinite(Y)) return false;
            if (Mode==EMode::Free) return true;
            if (X<437. || X>1072. || Y<306. || Y>780.) return false;
            if (Mode==EMode::Stripe) return X>=620. && X<=695. && std::abs(Y-580.)<=58.;
            if (Mode==EMode::Tricks && Made==0) return true;
            if (Mode==EMode::Threes || (Mode==EMode::Tricks && Made==2))
            {
                const double DX=X-1030., DY=Y-580.;
                return DX*DX+DY*DY>505.*505.;
            }
            if (Mode!=EMode::World && Mode!=EMode::Tricks) return false;
            const auto Spot=Target();
            const double DX=X-Spot.X, DY=Y-Spot.Y;
            return DX*DX+DY*DY<=43.*43.;
        }

        bool Begin(double X,double Y)
        {
            if (!Legal(X,Y)) return false;
            if (Taken<INT_MAX) ++Taken;
            InFlight=true;
            return true;
        }

        void Resolve(bool Basket,bool Bank)
        {
            if (!InFlight) return;
            InFlight=false;
            if (!Basket) return;
            // A make with the wrong finish still uses an attempt. Retry
            // the same trick, with only the opening shot requiring glass.
            if (Mode==EMode::Tricks && Bank!=(Made==0)) return;
            if (Made<INT_MAX) ++Made;
        }

    private:
        bool InFlight=false;
    };
}
