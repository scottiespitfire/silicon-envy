#pragma once

#include <cmath>

namespace Vectra
{
    // Garage-local centimetres. The same 56 cm square pawn as the apartment.
    struct FGaragePlan44
    {
    private:
        static constexpr double Radius=28.;
        // Reserve the steel post feet, north sills and east electrical drops.
        static constexpr double West=-480.+Radius, East=480.-10.-Radius;
        static constexpr double North=-360.+16.+Radius, South=360.-16.-Radius;
        struct FBox { double X0,X1,Y0,Y1; };
        // Physical footprints, in prompt order. Sam's near heel (-268) and
        // the cart handles (-265.35) are inside the staff bay, hired or vacant.
        static constexpr FBox Boxes[]={
            {-480.,-467.,-63.,63.}, // exit, including the panic bar
            {-270., -70.,-343.,-263.},
            {  30., 260.,-343.,-263.},
            { 378., 462.,-290., -40.},
            { 378., 462.,  40., 290.},
            {-260.,  40., 252., 343.},
            {-480.,-455.,-217.,-145.}, // breaker panel, no interaction
            {-480.,-467.,84.,324.}    // shallow sample cabinet beside exit
        };

    public:
        static constexpr double CartX(int Cart) {return Cart==1 ? 280. : Cart==2 ? -355. : 150.;}
        static constexpr FBox CartBox(int Cart) {return {CartX(Cart)-42.5,CartX(Cart)+42.5,279.5,332.5};}
        static constexpr bool Clear(double X,double Y,int Cart=-1)
        {
            if(!(X>=West && X<=East && Y>=North && Y<=South)) return false;
            if(Cart>=0 && std::abs(X-CartX(Cart))<42.5+Radius && std::abs(Y-306.)<26.5+Radius) return false;
            for(const FBox& B:Boxes)
                if(X>B.X0-Radius && X<B.X1+Radius && Y>B.Y0-Radius && Y<B.Y1+Radius)
                    return false;
            return true;
        }

        static void Move(double& X,double& Y,double Dx,double Dy,int Cart=-1)
        {
            if(!Clear(X,Y,Cart) || !std::isfinite(Dx) || !std::isfinite(Dy)) return;
            // Sweep the whole displacement, then its unspent tangential
            // component. At most two independent contact normals in 2D.
            for(int Pass=0;Pass<2 && (Dx!=0. || Dy!=0.);++Pass)
            {
                double First=1., Edge=0.;
                bool AlongX=false;
                const auto Hit=[&](double T,bool OnX,double Face)
                {
                    if(T>=0. && T<First) { First=T; AlongX=OnX; Edge=Face; }
                };
                if(Dx!=0.)
                {
                    const double Limit=Dx>0. ? East : West;
                    Hit((Limit-X)/Dx,true,Limit);
                }
                if(Dy!=0.)
                {
                    const double Limit=Dy>0. ? South : North;
                    Hit((Limit-Y)/Dy,false,Limit);
                }
                constexpr int StaticCount=int(sizeof(Boxes)/sizeof(Boxes[0]));
                for(int Index=0; Index<StaticCount+int(Cart>=0); ++Index)
                {
                    const FBox B=Index==StaticCount ? CartBox(Cart) : Boxes[Index];
                    // A tangent lies on a legal boundary. Only a nonempty
                    // interval strictly inside both expanded slabs blocks.
                    double Enter=-1.,Leave=First,Face=0.;
                    bool OnX=false;
                    const auto Slab=[&](double P,double D,double Lo,double Hi,bool AxisX)
                    {
                        if(D==0.) return P>Lo && P<Hi;
                        const double Near=D>0. ? Lo : Hi;
                        const double T=(Near-P)/D,Far=((D>0. ? Hi : Lo)-P)/D;
                        if(T>Enter) { Enter=T; OnX=AxisX; Face=Near; }
                        if(Far<Leave) Leave=Far;
                        return Enter<Leave;
                    };
                    if(Slab(X,Dx,B.X0-Radius,B.X1+Radius,true) &&
                       Slab(Y,Dy,B.Y0-Radius,B.Y1+Radius,false))
                        Hit(Enter,OnX,Face);
                }
                // Snap the contact coordinate exactly, so repeated input
                // along a long table cannot accumulate penetration.
                const double NextX=First<1. && AlongX ? Edge : X+Dx*First;
                const double NextY=First<1. && !AlongX ? Edge : Y+Dy*First;
                if(!Clear(NextX,NextY,Cart)) return;
                X=NextX;
                Y=NextY;
                if(First==1.) return;
                Dx=AlongX ? 0. : Dx*(1.-First);
                Dy=AlongX ? Dy*(1.-First) : 0.;
            }
        }

        static int Station(double X,double Y,double YawDegrees,int Cart=-1)
        {
            if(!Clear(X,Y,Cart) || !std::isfinite(YawDegrees)) return -1;
            const double Angle=std::remainder(YawDegrees,360.)*.017453292519943295;
            const double U=std::cos(Angle), V=std::sin(Angle);
            // Aim at the nearest operator-facing edge, not the centre of a
            // long bench. The clear lane between the two racks stays neutral.
            double Best=166.;
            int Pick=-1;
            const auto Face=[&](int Index,double Distance,double Forward,double Side,
                                double Across,double Lo,double Hi)
            {
                if(Forward<.45 || Distance<0.) return;
                const double T=Distance/Forward;
                const double Aim=Side+T*Across;
                if(T<=165. && T<Best && Aim>=Lo-4. && Aim<=Hi+4.) { Pick=Index; Best=T; }
            };
            Face(0,X-Boxes[0].X0,-U,Y,V,-55.,55.);
            for(int I=1;I<=2;++I) Face(I,Y-Boxes[I].Y1,-V,X,U,Boxes[I].X0,Boxes[I].X1);
            for(int I=3;I<=4;++I) Face(I,Boxes[I].X0-X,U,Y,V,Boxes[I].Y0,Boxes[I].Y1);
            Face(5,Boxes[5].Y0-Y,V,X,U,Boxes[5].X0,Boxes[5].X1);
            return Pick;
        }
    };
}
