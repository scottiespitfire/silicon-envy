#pragma once

#include "CoreMinimal.h"

namespace Vectra::HouseplantShape
{
    // Three basil stems with opposing leaf pairs at three heights. The top
    // pair on stem 2 (I 16 and 17) is reachable without removing the stem.
    inline FVector BasilNode(int32 Stem,int32 Row)
    {
        const double A=.45+Stem*2.0944;
        const double R=1.36+.81*Row;
        return {R*FMath::Cos(A),R*FMath::Sin(A),12.1+Row*(2.14+Stem*.29)+Stem*.42};
    }

    // Local transforms are shared by the initial mesh and every wilt stage.
    // The origin of each plant is the centre of its foot on the support.
    inline FTransform Leaf(bool Desk,int32 I,double Droop=0.)
    {
        const double Side=(I%2) ? -1. : 1.;
        if(Desk)
        {
            // A loose upright fan. The outside blades lean away from the
            // shorter inner shoots, with a slight bias toward the light.
            const double Rank=I/27.;
            const double Sweep=I*137.5;
            const double Angle=Sweep+17.*FMath::Sin(I*1.78);
            const double Lean=16.+42.*Rank+6.*FMath::Cos(I*2.23);
            // Even the driest outer blades clear the rolled lip.
            const double Tilt=FMath::Lerp(Lean,50.+14.*Rank,Droop);
            const double Length=15.34-3.18*Rank+1.08*FMath::Sin(I*2.75);
            const FRotator Axis(Tilt,Angle,Side*8.);
            const FVector Base=FVector(.85,0.,10.75)+FRotator(0.,Angle,0.).RotateVector({-Rank*2.45,0.,0.});
            const FVector At=Base+Axis.RotateVector(FVector::UpVector)*(Length*.46);
            return FTransform(Axis,At,FVector(1.48-.39*Rank,(3.41-.52*Rank)*(1.-.44*Droop),Length)/100.);
        }

        const int32 Stem=(I/2)%3,Row=I/6;
        const double Yaw=Stem*120.+Row*91.+(I%2 ? 180. : 0.)+7.*FMath::Sin(I*2.3);
        const double Pitch=FMath::Lerp(9.+7.*Row+3.7*Side,-12.-Row*13.,Droop);
        const double Length=7.86-Row*.89+.51*FMath::Cos(I*1.87);
        const FRotator Axis(Pitch,Yaw,Side*(8.+5.*Stem));
        const FVector At=BasilNode(Stem,Row)+Axis.Vector()*(Length*.46);
        return FTransform(Axis,At,FVector(Length,Length*(.579-.275*Droop),.58-.17*Droop)/100.);
    }
}
