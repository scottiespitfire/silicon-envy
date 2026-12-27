#pragma once

#include <algorithm>
#include <cmath>

namespace Vectra::MovingCartons
{
    // Apartment-local centimetres. Each set bit means that box is unpacked.
    // Support is the box beneath this one, or -1 for the floor.
    struct FBox
    {
        double X,Y,Length,Width,Height,Yaw;
        int Support;
    };
    inline constexpr FBox Boxes[]={
        {-365.,-122.,62.,48.,44.,  6.,-1}, // Sofa
        {-370., 155.,56.,38.,38., -8.,-1}, // Media cabinet
        {-206.,  88.,92.,22.,22., 14.,-1}, // Rug
        {-188.,-124.,50.,44.,46., 18.,-1}, // Chair
        {-370., 155.,36.,32.,30.,  9., 1}, // Lamps
        {-365.,-122.,46.,34.,26.,-12., 0}, // Art and books
        {-186.,-124.,34.,32.,32., -9., 3}  // Plants
    };
    inline constexpr int Count=sizeof(Boxes)/sizeof(Boxes[0]);
    inline constexpr unsigned All=(1u<<Count)-1u;
    inline constexpr double Reach=235.;
    inline constexpr bool Packed(int Index,unsigned Mask)
    {
        return Index>=0 && Index<Count && (Mask&(1u<<Index))==0;
    }
    inline constexpr double BaseZ(int Index,unsigned Mask)
    {
        if(Index<0 || Index>=Count) return 0.;
        const int Below=Boxes[Index].Support;
        return Packed(Below,Mask) ? Boxes[Below].Height : 0.;
    }

    // Intersect in each carton's own axes. A ray aimed through a lid must
    // select that lid before it can reach the larger box underneath.
    inline int Pick(unsigned Mask,double X,double Y,double Z,double DX,double DY,double DZ)
    {
        if((Mask&All)==All || X>7. || Y>220. ||
           !std::isfinite(X) || !std::isfinite(Y) || !std::isfinite(Z)) return -1;
        const double Length=std::hypot(DX,DY,DZ);
        if(!(Length>0.) || !std::isfinite(Length)) return -1;
        DX/=Length; DY/=Length; DZ/=Length;
        int Hit=-1;
        double Nearest=Reach;
        for(int I=0;I<Count;++I)
        {
            if(!Packed(I,Mask)) continue;
            const auto& B=Boxes[I];
            const double Angle=B.Yaw*.017453292519943295;
            const double C=std::cos(Angle),S=std::sin(Angle);
            double Enter=0.,Leave=Nearest;
            const auto Axis=[&](double Origin,double Direction,double Half)
            {
                if(std::abs(Direction)<1.e-12) return std::abs(Origin)<=Half;
                const double A=(-Half-Origin)/Direction,D=(Half-Origin)/Direction;
                Enter=std::max(Enter,std::min(A,D));
                Leave=std::min(Leave,std::max(A,D));
                return Enter<=Leave;
            };
            const double U=X-B.X,V=Y-B.Y;
            if(Axis(U*C+V*S,DX*C+DY*S,B.Length*.5) &&
               Axis(V*C-U*S,DY*C-DX*S,B.Width*.5) &&
               Axis(Z-BaseZ(I,Mask)-B.Height*.5,DZ,B.Height*.5))
            {
                Hit=I;
                Nearest=Enter;
            }
        }
        return Hit;
    }
}
