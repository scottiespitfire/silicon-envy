#pragma once

#include "WorkshopMovement.h"

namespace WorkshopMovement
{
    // Unshifted footprints in cm, measured from (0,460) in WorkshopRooms.
    // Keep the monitor, keyboard, mouse and riser in one PC group. The mains
    // flex bends over the back edge and is checked separately in room space.
    inline constexpr FFootprint WorktopBoxes[7]{
        {},
        {-22.5, 33.6, -91.4, -39.},    // Test PC
        {-36.5, 36.5, -38.,   48.},    // ESD mat, including the working area
        {-33.2,-24.4,  49.8,  84.},    // Both drivers
        {  8.64,11.36, 48.65, 62.15},  // Paste syringe
        {-18.5,-13.5,  56.,   82.},    // Iron and stand
        { 13.35,29.27, 50.,   70.08}   // Heat gun including its angled handle
    };

    // Reserve all six footprints even before purchase so quick installation
    // can always use the untouched rest position of an undelivered item.
    inline const char* WorktopIssue(const FSeats& Seats,int Selected=0)
    {
        if(Seats.ToolX[0]!=0. || Seats.ToolY[0]!=0.) return "Invalid bench offset";
        constexpr FFootprint Trays{-12.325,6.,48.5,88.5}, Lamp{16.5,33.5,72.5,89.5};
        const auto Conflicts=[](const FFootprint& A,const FFootprint& B)
        {
            constexpr double Gap=.25;
            return A.MinX<B.MaxX+Gap && B.MinX<A.MaxX+Gap &&
                   A.MinY<B.MaxY+Gap && B.MinY<A.MaxY+Gap;
        };
        constexpr const char* ConflictsWith[]={"","Clear the test computer","Clear the ESD mat",
            "Leave space for the drivers","Leave space for the paste","Leave space for the iron",
            "Leave space for the heat gun"};
        FFootprint Placed[7]{};
        for(int I=1;I<=6;++I)
        {
            const double X=Seats.ToolX[I],Y=Seats.ToolY[I];
            if(!std::isfinite(X) || !std::isfinite(Y)) return "Invalid tool position";
            const auto& Base=WorktopBoxes[I];
            const FFootprint B{Base.MinX+X,Base.MaxX+X,Base.MinY+Y,Base.MaxY+Y};
            // Leave a small margin on the rounded 79.7 x 190 cm timber top.
            if(B.MinX< -39. || B.MaxX>39. || B.MinY< -94.5 || B.MaxY>94.5)
                return "Keep the whole item on the workbench";
            // The strain relief must clear the rear lip. Keep the socket
            // and card within reach of the two short test leads.
            if(I==1 && (X<0. || X>2. || Y>3.)) return "Keep the PC near the cable opening";
            if(I==2 && (Y< -4. || Y>4.)) return "Keep the mat near the test leads";
            if(Conflicts(B,Trays)) return "Leave room for the parts trays";
            if(Conflicts(B,Lamp)) return "Leave room for the lamp base";
            for(int J=1;J<I;++J)
                if(Conflicts(B,Placed[J])) return ConflictsWith[Selected==J ? I : J];
            Placed[I]=B;
        }
        return nullptr;
    }

    // A shallow tool strip on the operator side of the keyboard. Try the
    // central grip first, then ends and adjacent lanes. Changing hands is
    // only a preview. Never shuffle another item to make room.
    inline bool OtherSide(FSeats& Seats,int Item)
    {
        if(Item<3 || Item>6) return false;
        const bool Left=Seats.ToolY[Item]>-50.;
        constexpr double X[]={0.,0.,0.,-2.,-40.,-15.,-52.25};
        constexpr double Y[]={0.,0.,0.,-135.,-124.,-137.,-128.};
        FSeats Trial=Seats;
        for(double DX : {0.,-4.,4.,-6.,6.,-2.,2.,-1.,1.})
            for(int I=0;I<=56;++I)
            {
                const double DY=(I%2 ? 1. : -1.)*((I+1)/2);
                Trial.ToolX[Item]=(Left ? X[Item] : 0.)+DX;
                Trial.ToolY[Item]=(Left ? Y[Item] : 0.)+DY;
                if(!WorktopIssue(Trial)) { Seats=Trial; return true; }
            }
        return false;
    }
}
