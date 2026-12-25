#pragma once

#include <cstdint>

namespace Vectra
{
    // One nibble per placement, newest socket first. Zero marks the end.
    // Keeping order lets Undo lift just the last pad, even after loading.
    struct FPadRun
    {
        std::uint32_t Order=0;
        constexpr bool operator==(const FPadRun&) const = default;
        constexpr int Last() const { return int(Order&15u)-1; }
        constexpr bool Has(int Socket) const
        {
            for (auto Bits=Order;Bits;Bits>>=4)
                if (int(Bits&15u)-1==Socket) return true;
            return false;
        }
        constexpr int Count() const
        {
            int N=0;
            for (auto Bits=Order;Bits;Bits>>=4) ++N;
            return N;
        }
        constexpr bool Valid(int Populated) const
        {
            if (Populated<0 || Populated>8) return false;
            unsigned Seen=0;
            for (auto Bits=Order;Bits;Bits>>=4)
            {
                const int Socket=int(Bits&15u)-1;
                if (Socket<0 || Socket>=Populated || (Seen&(1u<<Socket))) return false;
                Seen|=1u<<Socket;
            }
            return true;
        }
        constexpr int Next(int Populated) const
        {
            for (int I=0;I<Populated && I<8;++I) if (!Has(I)) return I;
            return -1;
        }
        constexpr bool Place(int Socket,int Populated)
        {
            if (Socket<0 || Socket>=Populated || !Valid(Populated) || Has(Socket)) return false;
            Order=(Order<<4)|std::uint32_t(Socket+1);
            return true;
        }
        constexpr void Lift() { Order>>=4; }
        constexpr bool Remove(int Socket)
        {
            std::uint32_t Out=0;
            int Shift=0;
            bool Found=false;
            for (auto Bits=Order;Bits;Bits>>=4)
            {
                const int S=int(Bits&15u)-1;
                if (S==Socket) { Found=true; continue; }
                Out|=(Bits&15u)<<Shift;
                Shift+=4;
            }
            Order=Out;
            return Found;
        }
        static constexpr FPadRun Sequential(int N)
        {
            FPadRun Run;
            for (int I=0;I<N && I<8;++I) Run.Place(I,8);
            return Run;
        }
    };

    enum class EStation { None, Office, Lab };

    // All rays use the same unit gaze in the station's own coordinates, so
    // their hit distances can be compared even when the worktops are turned.
    constexpr double WorktopFace(double X,double Y,double AimX,double AimY,double HalfSpan)
    {
        if(AimX<=.1 || X> -40.) return -1.;
        const double Reach=(-40.-X)/AimX;
        const double Across=Y+Reach*AimY;
        return Across>=-HalfSpan && Across<=HalfSpan ? Reach : -1.;
    }

    // Distance from the centre of the target, in board-local centimetres.
    // The second bank is turned 90 degrees. Its long-side tolerance must
    // stay below half the 2.58 cm pitch, even on a tilted board.
    constexpr bool FitsBenchContact(int Stage, int Socket, double X, double Y)
    {
        if (Stage==1)
        {
            if (Socket<0 || Socket>=8) return false;
            const double ShortAxis=Socket<4 ? X : Y;
            const double LongAxis=Socket<4 ? Y : X;
            return ShortAxis>=-1.08 && ShortAxis<=1.08 && LongAxis>=-1.25 && LongAxis<=1.25;
        }
        if (Stage!=0 && Stage!=2 && Stage!=3) return false;
        // Place the GPU on its own package site. Align larger assemblies
        // over the central contact area rather than their overhanging ends.
        const double Along=Stage==0 ? 3. : 5.25;
        return X>=-3. && X<=3. && Y>=-Along && Y<=Along;
    }

    // Camera position in office-local centimeters and a horizontal unit heading.
    inline EStation NearbyStation(double X, double Y, double ForwardX, double ForwardY, double ShiftX=0., double ShiftY=0., double DeskX=0.)
    {
        constexpr double DividerY = 220.;
        constexpr double Reach = 220.;
        const bool InOffice = Y < DividerY;
        const double DX = (InOffice ? DeskX : ShiftX) - X;
        const double DY = (InOffice ? -15. : 460.+ShiftY) - Y;
        const double DistanceSquared = DX * DX + DY * DY;
        if (DistanceSquared > Reach * Reach) return EStation::None;

        // Measure proximity to the length of the furniture, not just its center.
        // This keeps the far corner usable when standing right beside it.
        const double BenchY = InOffice ? Y : Y - 460. - ShiftY;
        const double PastEnd = (BenchY < 0. ? -BenchY : BenchY) - (InOffice ? 90. : 95.);
        const double GapSquared = DX * DX + (PastEnd > 0. ? PastEnd * PastEnd : 0.);

        // Narrow from a 66-degree half-angle up close to 27 degrees across the room.
        double MinCosSquared = GapSquared / (175. * 175.);
        if (MinCosSquared < 0.16) MinCosSquared = 0.16;
        if (MinCosSquared > 0.80) MinCosSquared = 0.80;
        const double Ahead = DX * ForwardX + DY * ForwardY;
        if (Ahead > 0. && Ahead * Ahead > DistanceSquared * MinCosSquared)
            return InOffice ? EStation::Office : EStation::Lab;
        return EStation::None;
    }
}
