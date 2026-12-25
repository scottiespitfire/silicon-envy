#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Vectra::Stray
{
    struct FPath { double X,Y,Yaw,Pace,Stride; };

    inline double Ease(double A,double B,double T)
    {
        const double U=std::clamp((T-A)/(B-A),0.,1.);
        return U*U*(3.-2.*U);
    }

    // A new visit starts after a delay. A cat that has already reached
    // the bowl can eat now without repeating the walk or teleporting.
    inline double MealDelay(bool Present,double Age)
    {
        if(!Present) return 4.5;
        return Age>=26. ? -Age : -std::clamp(Age,0.,10.);
    }

    inline FPath Route(double T)
    {
        constexpr double Pi=std::numbers::pi;
        const double Approach=Ease(0.,9.,T), Leave=Ease(29.2,38.,T);
        const double F=Approach-Leave;
        const double Retreat=Ease(26.,27.,T);
        const double Turn=Ease(27.,29.2,T);
        const double Moving=std::min(1.,5.36*F*(1.-F));
        const double Backstep=4.*Retreat*(1.-Retreat);
        const double Pivot=4.*Turn*(1.-Turn);
        const double Pace=Moving+.46*Backstep+.37*Pivot;
        const double X=462.+90.*std::sin(F*Pi)-78.*(1.-Ease(0.,.19,F));
        const double Y=-738.+951.*F-12.*Retreat*F;
        const double Heading=90.-16.*std::cos(F*Pi)*Moving+180.*Turn;
        // One foot cycle per ~44 cm of travel. Resting feet stay planted.
        const double Travel=951.*Approach-12.*Retreat+939.*Leave+35.*Turn;
        return {X,Y,Heading,Pace,Travel*2.*Pi/44.};
    }
}
