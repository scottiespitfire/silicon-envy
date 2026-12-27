#pragma once

#include <algorithm>
#include <cmath>
#include "MovingCartons.h"

// Shared by the pawn, the diagnostic log and the standalone movement tests.
// All distances are centimetres, relative to the apartment actor.
namespace WorkshopMovement
{
    // The office meshes are decorative. Sweep the player center against expanded
    // footprints, leaving room for fixtures along the walls and divider faces.
    constexpr double Radius = 28.;
    constexpr double WallClearance = Radius + 25.;
    struct FFootprint { double MinX, MaxX, MinY, MaxY; };
    // Reference pose for earlier layouts. The cabinet moves independently
    // of whether the TV itself is on the stand or on the wall.
    constexpr FFootprint TVConsole{-119.,33.,-215.,-185.};
    constexpr double ConsoleHalfX=(TVConsole.MaxX-TVConsole.MinX)*.5;
    constexpr double ConsoleHalfY=(TVConsole.MaxY-TVConsole.MinY)*.5;
    constexpr FFootprint TVConsoleClearance{TVConsole.MinX-Radius,TVConsole.MaxX+Radius,
                                           TVConsole.MinY-Radius,TVConsole.MaxY+Radius};
    // Player is an axis-aligned 56 cm square. A fixed orientation lets us
    // solve four separating axes for the first contact of each axis step.
    struct FTurned
    {
        double X,Y,C,S,HX,HY;
        FTurned(double x,double y,double degrees,double w=40.,double h=95.) : X(x),Y(y),
            C(std::cos(degrees*.017453292519943295)),S(std::sin(degrees*.017453292519943295)),HX(w),HY(h) {}
        bool Hits(double x,double y,double hx=Radius,double hy=Radius) const
        {
            const double a=std::abs(C),b=std::abs(S);
            x-=X; y-=Y;
            return std::abs(x)<hx+HX*a+HY*b-1.e-7 && std::abs(y)<hy+HY*a+HX*b-1.e-7 &&
                std::abs(x*C+y*S)<HX+hx*a+hy*b-1.e-7 && std::abs(y*C-x*S)<HY+hx*b+hy*a-1.e-7;
        }
        bool Hits(const FFootprint& Box) const
        {
            return Hits((Box.MinX+Box.MaxX)*.5,(Box.MinY+Box.MaxY)*.5,
                        (Box.MaxX-Box.MinX)*.5,(Box.MaxY-Box.MinY)*.5);
        }
        bool Overlaps(const FTurned& Other) const
        {
            // Run the same four-axis test in this piece's local frame.
            FTurned Local=Other;
            const double DX=Other.X-X,DY=Other.Y-Y;
            Local.X=DX*C+DY*S;
            Local.Y=DY*C-DX*S;
            Local.C=C*Other.C+S*Other.S;
            Local.S=C*Other.S-S*Other.C;
            return Local.Hits(0.,0.,HX,HY);
        }
        double Clip(double start,double across,double end,bool alongX) const
        {
            if(start==end) return end;
            const double a=std::abs(C),b=std::abs(S);
            double entry=-1.e9,exit=1.e9;
            const auto slab=[&](double x,double y,double half)
            {
                const double step=alongX ? x : y;
                const double base=x*X+y*Y-across*(alongX?y:x);
                if(std::abs(step)<1.e-9) return std::abs(base)<half-1.e-7;
                const double mid=base/step, span=half/std::abs(step);
                entry=std::max(entry,mid-span);
                exit=std::min(exit,mid+span);
                return entry<exit-1.e-7;
            };
            if(!slab(1.,0.,Radius+HX*a+HY*b) || !slab(0.,1.,Radius+HX*b+HY*a) ||
                !slab(C,S,HX+Radius*(a+b)) || !slab(-S,C,HY+Radius*(a+b))) return end;
            if(start<=entry+1.e-7 && end>entry) return entry;
            if(start>=exit-1.e-7 && end<exit) return exit;
            return end;
        }
    };

    inline FTurned CartonShape(int Index)
    {
        const auto& B=Vectra::MovingCartons::Boxes[Index];
        return FTurned(B.X,B.Y,B.Yaw,.5*B.Length,.5*B.Width);
    }
    inline bool CartonsHit(const FTurned& Piece,unsigned Mask)
    {
        for(int I=0;I<Vectra::MovingCartons::Count;++I)
            if(Vectra::MovingCartons::Packed(I,Mask) && Piece.Overlaps(CartonShape(I))) return true;
        return false;
    }

    // Defaults retain the original stops. A custom seat replaces its old blocker.
    struct FSeats
    {
        double X=-391.,Y=0.,Yaw=0.,ChairX=-80.5,ChairY=-131.,ChairYaw=0.;
        bool CustomChair=false;
        double ConsoleX=-43.,ConsoleY=-200.,ConsoleYaw=0.;
        bool CustomDesk=false;
        double DeskX=0.,DeskY=0.,DeskYaw=0.;
        // Desk-local centimetres. The printer never adds a floor blocker.
        double PrinterX=-20.,PrinterY=53.;
        // Workbench-local offsets, indexed by delivery item. Slot 0 belongs
        // to the workbench itself and must stay zero.
        double ToolX[7]{},ToolY[7]{};
        // Desk-local pot centres. Right plant first, then left. An unmounted
        // plant uses its own room support and has no desk offset.
        bool OnDesk[2]{};
        double PotX[2]{},PotY[2]{};
        bool operator==(const FSeats&) const = default;
        FTurned Couch() const {return {X,Y,Yaw,37.,77.};}
        FTurned Swivel() const {return {ChairX,ChairY,ChairYaw,33.5,33.};}
        FTurned Console() const {return {ConsoleX,ConsoleY,ConsoleYaw,ConsoleHalfX,ConsoleHalfY};}
        FTurned Desk(double fallbackX=0.) const
        {
            return CustomDesk ? FTurned(DeskX,DeskY,DeskYaw,40.,90.) : FTurned(fallbackX,0.,0.,40.,90.);
        }
    };

    // In the desk presets the chair travels along Y. Reserve its entire swept footprint from
    // the first frame until all four corners have reached their destination.
    enum class EChair { Home, Rolling, Aside };
    constexpr double ChairTravel=130.;
    constexpr FFootprint ChairBody{-114.,-47.,-164.,-98.};
    constexpr FFootprint ChairBounds(EChair State)
    {
        return {ChairBody.MinX-Radius,ChairBody.MaxX+Radius,
                ChairBody.MinY-Radius+(State==EChair::Aside ? ChairTravel : 0.),
                ChairBody.MaxY+Radius+(State==EChair::Home ? 0. : ChairTravel)};
    }
    constexpr bool CanRollChair(double X,double Y)
    {
        constexpr auto Path=ChairBounds(EChair::Rolling);
        // Reject the pocket between the sill and the desk as well. Closing
        // the aisle would otherwise trap someone standing beyond the chair.
        return X<=Path.MinX || Y<=Path.MinY || Y>=Path.MaxY;
    }

    constexpr int ChairIndex=8;
    constexpr int DeskIndex=7;
    // The chair runs on the desk's left rail. The player, carrier and room
    // preview all use this origin. No placement can extend into the entry.
    constexpr double HomeOffset(int Step) { return -15. * Step; }

    // The chair model faces 35 degrees off its base. The saved angle is the
    // base rotation, so align the seat itself with the desk's local forward.
    inline void AlignChair(FSeats& P,double Rail)
    {
        const auto D=P.Desk(Rail);
        P.CustomChair=true;
        P.ChairX=D.X-60.*D.C;
        P.ChairY=D.Y-60.*D.S;
        P.ChairYaw=(P.CustomDesk ? P.DeskYaw : 0.)-35.;
        if(P.ChairYaw< -180.) P.ChairYaw+=360.;
    }
    inline FTurned ChairPose(const FSeats& P,double Rail,bool Aside)
    {
        return P.CustomChair ? P.Swivel() : FTurned(Rail-80.5,-131.+(Aside ? ChairTravel : 0.),0.,33.5,33.);
    }
    inline bool ChairInReach(const FTurned& Seat,double X,double Y)
    {
        // Aim at the chair back, 81 cm above the floor. Even the far side of
        // this stance range is within the interaction ray from eye height.
        const double DX=Seat.X-17.5*Seat.C+13.*Seat.S-X;
        const double DY=Seat.Y-17.5*Seat.S-13.*Seat.C-Y;
        return DX*DX+DY*DY<=124.*124.;
    }
    constexpr bool RoomForDesk(int Step,double X,double Y)
    {
        if(Step<0 || Step>2) return false;
        X-=HomeOffset(Step);
        return CanRollChair(X,Y) && (X<=-68. || Y<=-118. || Y>=118.);
    }
    constexpr FFootprint Blockers[] = {
        // Sofa, reading table and bed along the back walls.
        {-450., -324., -103., 153.},
        {-450., -324., 292., 598.},
        {-144., 50., 130., 242.}, // Kitchenette
        {-286., -154., -220., -139.},
        {-427., -273., -220., -145.},
        {-430., -350. + Radius, 220. - WallClearance, 220. + WallClearance},
        {-125. - Radius, 60., 220. - WallClearance, 220. + WallClearance},
        {-40. - Radius, 40. + Radius, -90. - Radius, 90. + Radius},
        // Office chair at (-78, -130), including the angled back and armrests.
        ChairBounds(EChair::Home),
        {-40. - Radius, 40. + Radius, 460. - 95. - Radius, 460. + 95. + Radius}
    };

    // The planter has a second pocket around the tree root. The pole base
    // stands behind the backboard. These include the pawn's 28 cm clearance.
    constexpr FFootprint YardBlockers[] = {
        {299.,446.,-451.,436.},
        {381.,510.,-339.,-131.},
        {1068.,1160.,534.,626.}
    };

    enum class EArea { Apartment, Slider, Patio, Gate, Yard };

    constexpr EArea Area(double X)
    {
        return X<=7. ? EArea::Apartment : X<101. ? EArea::Slider :
               X<=292. ? EArea::Patio : X<360. ? EArea::Gate : EArea::Yard;
    }

    inline double Sweep(double Start,double Across,double Delta,bool AlongX,bool Yard,bool ThroughGate,EChair Chair=EChair::Home,bool HasBench=true,double BenchX=0.,double BenchY=0.,double DeskX=0.,double BenchYaw=0.,const FSeats* Seats=nullptr,unsigned char MoveInBits=0x7F)
    {
        double End=Yard ?
            (AlongX ? std::clamp(Start+Delta,ThroughGate ? 292. : 360.,1146.) :
                      std::clamp(Start+Delta,-778.,778.)) :
            (AlongX ? std::clamp(Start+Delta,-430.+WallClearance,60.-WallClearance) :
                      std::clamp(Start+Delta,-220.+WallClearance,700.-WallClearance));
        const auto* Boxes=Yard ? YardBlockers : Blockers;
        const int Count=Yard ? int(sizeof(YardBlockers)/sizeof(FFootprint)) : int(sizeof(Blockers)/sizeof(FFootprint));
        const auto ClipBox=[&](const FFootprint& Box)
        {
            if (Across <= (AlongX ? Box.MinY : Box.MinX) || Across >= (AlongX ? Box.MaxY : Box.MaxX)) return;
            const double NearEdge=AlongX ? Box.MinX : Box.MinY;
            const double FarEdge=AlongX ? Box.MaxX : Box.MaxY;
            if (Start<=NearEdge && End>NearEdge) End=NearEdge;
            if (Start>=FarEdge && End<FarEdge) End=FarEdge;
        };
        if (!Yard && MoveInBits!=Vectra::MovingCartons::All)
        {
            // The upper boxes still obstruct the pawn if the base has gone.
            // Clip accepts a step out of an existing overlap after a load.
            for(int I=0;I<Vectra::MovingCartons::Count;++I)
            {
                if(!Vectra::MovingCartons::Packed(I,MoveInBits)) continue;
                End=CartonShape(I).Clip(Start,Across,End,AlongX);
            }
        }
        if (!Yard && Seats && (MoveInBits & 2))
        {
            // Preserve exact edge contact for the original axis-aligned case.
            if (Seats->ConsoleYaw==0.)
            {
                constexpr double W=ConsoleHalfX+Radius,H=ConsoleHalfY+Radius;
                ClipBox({Seats->ConsoleX-W,Seats->ConsoleX+W,Seats->ConsoleY-H,Seats->ConsoleY+H});
            }
            else End=Seats->Console().Clip(Start,Across,End,AlongX);
        }
        for(int I=0;I<Count;++I)
        {
            if (!Yard && I==0 && (Seats || MoveInBits!=Vectra::MovingCartons::All))
            {
                if (MoveInBits & 1) End=(Seats ? Seats->Couch() : FSeats{}.Couch()).Clip(Start,Across,End,AlongX);
                // The lamp and reading table only block once unpacked (bit 4).
                if (MoveInBits & 16) End=FTurned(-400.,102.,0.,24.,22.).Clip(Start,Across,End,AlongX);
                continue;
            }
            if (!Yard && I==ChairIndex && !(MoveInBits & 8)) continue;
            if (!Yard && I==ChairIndex && Seats && Seats->CustomChair)
            {
                End=Seats->Swivel().Clip(Start,Across,End,AlongX);
                continue;
            }
            if (!Yard && I==DeskIndex && Seats && Seats->CustomDesk)
            {
                // DeskX is still the independent chair rail for old presets.
                End=Seats->Desk().Clip(Start,Across,End,AlongX);
                continue;
            }
            if (!Yard && I==Count-1)
            {
                if(HasBench) End=FTurned(BenchX,460.+BenchY,BenchYaw).Clip(Start,Across,End,AlongX);
                continue;
            }
            auto Box=!Yard && I==ChairIndex ? ChairBounds(Chair) : Boxes[I];
            if (!Yard && (I==ChairIndex || I==DeskIndex))
            {
                Box.MinX+=DeskX; Box.MaxX+=DeskX;
            }
            ClipBox(Box);
        }
        return End;
    }

    struct FTravel
    {
        double X,Y;
        bool BlockedX=false,BlockedY=false;
        double Drop() const
        {
            const double T=std::clamp((X-303.)/48.,0.,1.);
            return 14.*T*T*(3.-2.*T);
        }

        void Move(double DX,double DY,bool SliderOpen,bool GateOpen,bool HoldingBall,EChair Chair=EChair::Home,bool HasBench=true,double BenchX=0.,double BenchY=0.,double DeskX=0.,double BenchYaw=0.,const FSeats* Seats=nullptr,unsigned char MoveInBits=0x7F)
        {
            BlockedX=BlockedY=false;
            // Subdivide long frames so a diagonal cannot cut a post or wall.
            const double Length=std::sqrt(DX*DX+DY*DY);
            if (!(Length>0.) || !std::isfinite(Length)) return;
            if (Length>1100.) { DX*=1100./Length; DY*=1100./Length; }
            const int Steps=int(std::ceil(std::min(Length,1100.)/6.));
            DX/=Steps;
            DY/=Steps;
            for (int I=0;I<Steps;++I)
            {
                const bool Passage=SliderOpen && Y>=592. && Y<=647.;
                const bool Gate=GateOpen && !HoldingBall && Y>=585. && Y<=647.;
                const double NextX=X>=360. ? Sweep(X,Y,DX,true,true,Gate)
                    : X>7. ? std::clamp(X+DX,Passage ? 1. : 101.,Gate ? 360. : 292.)
                    : Passage && DX>0. && X+DX>7. ? X+DX : Sweep(X,Y,DX,true,false,false,Chair,HasBench,BenchX,BenchY,DeskX,BenchYaw,Seats,MoveInBits);
                BlockedX |= NextX!=X+DX;
                X=NextX;
                const double NextY=X>=360. ? Sweep(Y,X,DY,false,true,Gate)
                    : X>292. ? std::clamp(Y+DY,585.,647.)
                    : X>=101. ? std::clamp(Y+DY,306.,704.)
                    : X>7. ? std::clamp(Y+DY,592.,647.)
                    : Sweep(Y,X,DY,false,false,false,Chair,HasBench,BenchX,BenchY,DeskX,BenchYaw,Seats,MoveInBits);
                BlockedY |= NextY!=Y+DY;
                Y=NextY;
            }
        }
    };
}
