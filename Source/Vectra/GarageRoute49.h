#pragma once

#include "GaragePlan44.h"
#include <algorithm>
#include <cmath>

namespace Vectra
{
    // Apartment-space cm. Garage 03 occupies the north lot, to the left
    // of both homes from the player's window. Keep all entry, step, sign
    // and playback positions relative to this origin.
    struct FGarageRoute49
    {
        static constexpr double CenterX=1880., CenterY=-420., Yard=1146.;
        static constexpr double Outer=1334., Inner=CenterX-439., Door=CenterX-480.;
        static constexpr double Mouth=87., Throat=24.;
        static constexpr double RailGap=Mouth+32.;
        static constexpr double RailLeft=CenterY-RailGap, RailRight=CenterY+RailGap;
        static bool RailContact(double Y,double Radius)
        {
            return Y< RailLeft+Radius || Y> RailRight-Radius;
        }
        static bool Inside(double X) {return X>=Door;}
        static bool Spur(double X,double Y)
        {
            return X>=Yard && X<=Inner && std::abs(Y-CenterY)<=
                (X>Outer && X<Inner ? Throat : Mouth);
        }
        // Substep both sides of the seam. Use the same yard and interior
        // sweeps as normal movement, including the selected stock trolley.
        template<class YardStep>
        static void Move(double& X,double& Y,double DX,double DY,bool Open,int Cart,const YardStep& Outside)
        {
            const double Distance=std::hypot(DX,DY);
            if(!(Distance>0.) || !std::isfinite(Distance)) return;
            const int Steps=1+int(std::min(Distance,10000.)/4.);
            DX/=Steps; DY/=Steps;
            for(int I=0;I<Steps;++I)
            {
                const double Side=std::abs(Y-CenterY);
                if(X<Yard || (X==Yard && (DX<=0. || Side>Mouth)))
                {
                    Outside(X,Y,DX,DY);
                    continue;
                }
                if(X>Inner || (X>=Door && Side>Throat) || (X==Inner && (DX>=0. || Side>Throat)))
                {
                    double U=X-CenterX,V=Y-CenterY;
                    FGaragePlan44::Move(U,V,DX,DY,Cart);
                    X=U+CenterX; Y=V+CenterY;
                    continue;
                }
                // Once a player has entered the threshold they can always
                // clear it in either direction, even after a failed save.
                const double Limit=X<=Outer && (!Open || Side>Throat) ? Outer : Inner;
                X=std::clamp(X+DX,Yard,Limit);
                const double Wall=X<=Outer ? Mouth : Throat;
                Y=std::clamp(Y+DY,CenterY-Wall,CenterY+Wall);
            }
        }
    };
}
