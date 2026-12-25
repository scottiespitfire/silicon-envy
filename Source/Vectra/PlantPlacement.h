#pragma once

#include "WorkshopMovement.h"

namespace WorkshopMovement
{
    // FirstOffice's timber top is centred at 73.5 cm with a 3 cm thickness.
    inline constexpr double PotDeskHeight=75.;

    // Validate in the parent frame so moving the desk never rounds a pot's
    // position or moves its watering target independently of its support.
    inline bool ValidPots(const FSeats& Seats)
    {
        if(!std::isfinite(Seats.PrinterX) || !std::isfinite(Seats.PrinterY)) return false;
        for(int I=0; I<2; ++I)
        {
            const double X=Seats.PotX[I],Y=Seats.PotY[I];
            if(!std::isfinite(X) || !std::isfinite(Y)) return false;
            if(!Seats.OnDesk[I])
            {
                if(X!=0. || Y!=0.) return false;
                continue;
            }

            // A low object must clear the ceramic, a tall one the full leaf
            // spread. Keep the bases on the near half with 1 cm of edge margin.
            const double Rim=I ? 7.32 : 6.2, Leaves=I ? 16. : 13.;
            if(X>0. || X< -38.5+Rim || std::abs(Y)>89.-Rim) return false;
            const auto Touches=[X,Y](const FFootprint& Box,double RadiusCm)
            {
                const double DX=X-std::clamp(X,Box.MinX,Box.MaxX);
                const double DY=Y-std::clamp(Y,Box.MinY,Box.MaxY);
                return DX*DX+DY*DY<RadiusCm*RadiusCm;
            };
            // Same occupied areas as PrinterSpotIssue. Include the lid,
            // mouse lead, monitor stand, notebook, mug and fan.
            if(Touches({-2.5,30.,33.,73.},Leaves) || Touches({5.,39.,-88.,-54.},Leaves) ||
               Touches({15.,35.,-46.,18.},Leaves) || Touches({-8.,39.,-14.5,8.5},Rim) ||
               Touches({-21.5,-6.5,-32.,4.},Rim) || Touches({-20.,-8.,13.,21.},Rim) ||
               Touches({-9.,9.,7.8,17.5},Rim) || Touches({-33.,-13.,-82.,-63.},Rim) ||
               Touches({-13.5,-.5,-66.,-51.5},Rim)) return false;
            const double Mug=Leaves+6.;
            if((X+7.)*(X+7.)+(Y+58.)*(Y+58.)<Mug*Mug) return false;

            // The saved printer spot is also the future quick-install spot
            // while boxed. Keep the entire feed stroke and peel edge clear.
            const double PX=Seats.PrinterX,PY=Seats.PrinterY;
            if(Touches({PX-8.,PX+8.,PY-8.,PY+8.},Leaves) ||
               Touches({PX-18.5,PX-7.8,PY-4.4,PY+4.4},Leaves)) return false;

            // OfficeCamera sits at (-42,-14,111) facing +X. Reserve the
            // horizontal field, including the 10% border around the screen.
            if(std::abs(Y+14.)<Leaves+(X+42.+Leaves)*30./(.90*62.)) return false;

            // RoomIssue verifies reachable frontal stances in these lanes.
            // Even at the far end of one lane, the player's 185 cm watering
            // reach must include the target 4 cm above this pot's soil.
            const double DX=X+160.,DY=std::min(std::abs(Y+14.)+38.,std::abs(Y-53.)+40.);
            const double DZ=165.-(PotDeskHeight+(I ? 10.95 : 9.6)+4.);
            if(DX*DX+DY*DY+DZ*DZ>=185.*185.) return false;
        }
        if(!Seats.OnDesk[0] || !Seats.OnDesk[1]) return true;
        const double DX=Seats.PotX[0]-Seats.PotX[1],DY=Seats.PotY[0]-Seats.PotY[1];
        // Distinct 15 cm watering targets, even when the plants change stage.
        return DX*DX+DY*DY>=30.*30.;
    }

    // Search only on request. A moved printer can occupy either favourite
    // spot. Pick the nearest clear whole centimetre without moving its neighbour.
    inline bool FindPotSpot(FSeats& Seats,int Index)
    {
        if(Index<0 || Index>=2) return false;
        if(Seats.OnDesk[Index] && ValidPots(Seats)) return true;
        FSeats Trial=Seats;
        Trial.OnDesk[Index]=true;
        const int PreferredX=-27,PreferredY=Index ? -47 : 32;
        Trial.PotX[Index]=PreferredX;
        Trial.PotY[Index]=PreferredY;
        if(ValidPots(Trial)) {Seats=Trial; return true;}
        int Best=0;
        for(int X=-32; X<=0; ++X)
            for(int Y=-82; Y<=82; ++Y)
            {
                const int DX=X-PreferredX,DY=Y-PreferredY,Distance=DX*DX+DY*DY;
                if(Best && Distance>=Best) continue;
                Trial.PotX[Index]=X;
                Trial.PotY[Index]=Y;
                if(!ValidPots(Trial)) continue;
                Best=Distance;
                Seats=Trial;
            }
        return Best!=0;
    }
}
