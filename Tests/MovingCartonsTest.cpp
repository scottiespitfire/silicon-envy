#ifdef NDEBUG
#undef NDEBUG
#endif
#include "MovingCartons.h"
#include "WorkshopMovement.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

namespace
{
    using namespace Vectra::MovingCartons;
    using namespace WorkshopMovement;

    static_assert(Count==7 && All==127u);
    static_assert(BaseZ(4,0)==38. && BaseZ(5,0)==44. && BaseZ(6,0)==46.);
    static_assert(BaseZ(4,2)==0. && BaseZ(5,1)==0. && BaseZ(6,8)==0.);

    void Step(FTravel& P,double DX,double DY,const FSeats& Seats,unsigned char Mask)
    {
        P.Move(DX,DY,true,false,false,EChair::Home,true,0.,0.,0.,0.,&Seats,Mask);
    }

    void CheckRoutes(unsigned char Mask)
    {
        const FSeats Seats{};
        assert(!CartonsHit(Seats.Couch(),Mask) && !CartonsHit(Seats.Swivel(),Mask));
        assert(!CartonsHit(Seats.Desk(),Mask) && !CartonsHit(Seats.Console(),Mask));
        assert(!CartonsHit(FTurned(-400.,102.,0.,24.,22.),Mask)); // Reading table
        assert(!CartonsHit(FTurned(-350.,-194.,0.,49.,21.),Mask)); // Shelf
        assert(!CartonsHit(FTurned(-220.,-190.,0.,23.,16.),Mask)); // Delivery
        FTravel P{-295.,-32.};
        const auto WalkTo=[&](double X,double Y)
        {
            Step(P,X-P.X,Y-P.Y,Seats,Mask);
            assert(std::abs(P.X-X)<.001 && std::abs(P.Y-Y)<.001);
        };
        // Enter and return past the reading table, rug, chair and deliveries.
        WalkTo(-100.,-32.);
        WalkTo(-100.,120.);
        WalkTo(-100.,-32.);
        WalkTo(-295.,-32.);
        WalkTo(-295.,-130.);
        WalkTo(-295.,615.);
        WalkTo(110.,615.);
        WalkTo(-295.,615.);
        WalkTo(-295.,-32.);
    }

    void CheckHits(unsigned Mask)
    {
        for(int I=0;I<Count;++I)
        {
            if(!Packed(I,Mask)) continue;
            const auto& B=Boxes[I];
            const double Top=BaseZ(I,Mask)+B.Height;
            // The three smaller boxes cover the middle of their supports.
            const int Upper=I==0 ? 5 : I==1 ? 4 : I==3 ? 6 : -1;
            const int FromAbove=Packed(Upper,Mask) ? Upper : I;
            assert(Pick(Mask,B.X,B.Y,165.,0.,0.,-1.)==FromAbove);
            // Pick each box from the unobstructed path walked in CheckRoutes.
            const double Yaw=B.Yaw*.017453292519943295;
            const double U=I==0 || I==1 ? B.Length*.499 : 0.;
            const double V=I==3 ? B.Width*.499 : 0.;
            const double X=B.X+U*std::cos(Yaw)-V*std::sin(Yaw);
            const double Y=B.Y+U*std::sin(Yaw)+V*std::cos(Yaw);
            const double EyeY=B.X<-300. ? B.Y : -32.;
            assert(Pick(Mask,-295.,EyeY,165.,X+295.,Y-EyeY,Top-B.Height*.5-165.)==I);
        }
    }

    void CheckStroke(int I)
    {
        const auto& B=Boxes[I];
        const auto Mask=static_cast<unsigned char>(All^(1u<<I));
        const FTurned Solid(B.X,B.Y,B.Yaw,.5*B.Length,.5*B.Width);
        const FSeats Seats{};
        assert(CartonsHit(Solid,Mask) && !CartonsHit(Solid,All));
        const bool West=I==0 || I==1 || I==4 || I==5;
        const double DX=West ? -1. : 0.,DY=West ? 0. : I==2 ? 1. : -1.;
        const FTravel Start{West ? -295. : B.X,West ? B.Y : -32.};
        FTravel Stop=Start;
        Step(Stop,DX*450.,DY*450.,Seats,Mask);
        assert(!Solid.Hits(Stop.X,Stop.Y) && Solid.Hits(Stop.X+DX*.001,Stop.Y+DY*.001));
        // A loaded overlap may walk out. Re-entry must stop at the same edge.
        FTravel Out{B.X,B.Y};
        Step(Out,Start.X-B.X,Start.Y-B.Y,Seats,Mask);
        assert(std::abs(Out.X-Start.X)<.001 && std::abs(Out.Y-Start.Y)<.001);
        Step(Out,DX*450.,DY*450.,Seats,Mask);
        assert(std::abs(Out.X-Stop.X)<.001 && std::abs(Out.Y-Stop.Y)<.001);
        Step(Out,DX*8.,DY*8.,Seats,All);
        assert(Solid.Hits(Out.X,Out.Y));
    }

    void CheckRayEdges()
    {
        const auto& B=Boxes[2];
        constexpr unsigned RugOnly=All^4u;
        const double Yaw=B.Yaw*.017453292519943295;
        const double C=std::cos(Yaw),S=std::sin(Yaw);
        // The end of the long rug carton was outside its old center sphere.
        const double X=B.X+45.99*C,Y=B.Y+45.99*S;
        assert(Pick(RugOnly,X,Y,257.,0.,0.,-17.)==2);
        assert(Pick(RugOnly,X,Y,257.001,0.,0.,-17.)==-1);
        assert(Pick(RugOnly,X,Y,165.,0.,0.,1.)==-1);
        assert(Pick(RugOnly,X,Y,165.,0.,0.,0.)==-1);
        assert(Pick(RugOnly,X,Y,165.,0.,0.,std::numeric_limits<double>::quiet_NaN())==-1);
        assert(Pick(RugOnly,B.X-40.,B.Y+15.,165.,0.,0.,-1.)==-1);
        assert(Pick(RugOnly,B.X+110.*C,B.Y+110.*S,11.,-C,-S,0.)==2);
        assert(Pick(All,X,Y,165.,0.,0.,-1.)==-1);
        assert(Pick(1,-300.,-122.,50.,-1.,0.,0.)==-1);
        assert(Pick(1,-300.,-122.,15.,-1.,0.,0.)==5);
    }
}

int main()
{
    for(unsigned Mask=0;Mask<=Vectra::MovingCartons::All;++Mask)
    {
        CheckHits(Mask);
        CheckRoutes(static_cast<unsigned char>(Mask));
    }
    for(int I=0;I<Vectra::MovingCartons::Count;++I) CheckStroke(I);
    CheckRayEdges();
    std::puts("PASS moving day: 128 masks, 448 visible targets, 7 swept stops, escape and rotated face picks");
}
