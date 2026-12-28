#pragma once

#include "GaragePlan44.h"
#include "Line45.h"
#include <cmath>
#include <initializer_list>

namespace Vectra
{
    // This is a view of the line, never another production clock. It can be
    // sampled after loading, leaving the desk or skipping several minutes.
    struct FGaragePose48
    {
        enum class ETask { Stand, Pick, Assemble, Qualify, Stage, Coffee };
        enum class ELoad { Empty, Kit, Board, Passed };
        double X=145., Y=-282., Yaw=-90.;
        ETask Task=ETask::Stand;
        ELoad Load=ELoad::Empty;
        double Stride=0., Lift=0., Reach=0.;
        double AlongX=0., AlongY=0., Glance=0.;
        bool Yielding=false;
        // Transient conversation weight, independent of the saved line clock.
        double Attention=0.,Mouth=0.,Talking=0.;
    };

    struct FGarageLife48
    {
        using FPose=FGaragePose48;
        using ETask=FPose::ETask;
        using ELoad=FPose::ELoad;
        static constexpr FPose Mat{}, Bins{66.,-235.,-90.}, Tester{348.,165.,0.},
            Scale{2.,224.,90.}, Cup{-242.,-235.,-90.}, Aisle{145.,-221.,-90.};
        static constexpr double Transfer=3.55, Packing=3.1;
        static double Clamp(double T) {return T<0. ? 0. : T>1. ? 1. : T;}

        static FPose Walk(FPose A,FPose B,double T,ELoad Load=ELoad::Empty)
        {
            T=Clamp(T);
            const double DX=B.X-A.X,DY=B.Y-A.Y;
            const double Distance=std::sqrt(DX*DX+DY*DY);
            // A short step out of the recessed work bay is backwards. Only
            // turn once both elbows have cleared the two side cabinets.
            const double Facing=Distance<100. ? A.Yaw : std::atan2(DY,DX)*57.29577951308232;
            const double Start=A.Yaw+std::remainder(Facing-A.Yaw,360.)*Clamp(T*4.);
            const double Yaw=Start+std::remainder(B.Yaw-Facing,360.)*Clamp(4.*T-3.);
            const double Phase=T*Distance*.0561;
            const double Step=std::asin(std::sin(Phase))*.6366197723675814;
            const double Fade=Clamp(T*(1.-T)*12.);
            FPose P{A.X+DX*T,A.Y+DY*T,Yaw,ETask::Stand,Load};
            P.Stride=Step*Fade;
            P.Lift=std::cos(Phase)*Fade;
            if(Distance>0.) {P.AlongX=DX/Distance; P.AlongY=DY/Distance;}
            return P;
        }

        static FPose Sample(const FLine45& Line,double Now,bool Reduced)
        {
            const int Stage=Line.Stage(Now);
            if(Line.Auto && (Stage==FLine45::Assembling || Stage==FLine45::Testing))
            {
                const bool Building=Stage==FLine45::Assembling;
                FPose Work=Mat;
                Work.Task=Building ? ETask::Assemble : ETask::Qualify;
                if(Reduced) return Work;
                const double Age=Now-Line.Started;
                const double Left=Line.Left(Now);
                if(Building)
                {
                    if(Age<.48) return Walk(Mat,Aisle,Age/.48);
                    if(Age<1.1) return Walk(Aisle,Bins,(Age-.48)/.62);
                    if(Age<1.56)
                    {
                        FPose Pick=Bins;
                        Pick.Task=ETask::Pick;
                        Pick.Reach=Clamp((Age-1.1)/.46);
                        if(Pick.Reach>=.5) Pick.Load=ELoad::Kit;
                        return Pick;
                    }
                    if(Age<2.18) return Walk(Bins,Aisle,(Age-1.56)/.62,ELoad::Kit);
                    if(Age<2.66) return Walk(Aisle,Mat,(Age-2.18)/.48,ELoad::Kit);
                    if(Left>=Transfer) return Work;
                    const double Elapsed=Transfer-Left;
                    if(Elapsed<.49) return Walk(Mat,Aisle,Elapsed/.49,ELoad::Board);
                    return Walk(Aisle,Tester,(Elapsed-.49)/(Transfer-.49),ELoad::Board);
                }
                if(Left>=Packing)
                {
                    Work=Tester;
                    Work.Task=ETask::Qualify;
                    return Work;
                }
                const double Elapsed=Packing-Left;
                constexpr FPose Turn{274.,165.,0.}, End{2.,170.,90.};
                if(Elapsed<.55) return Walk(Tester,Turn,Elapsed/.55,ELoad::Passed);
                if(Elapsed<2.55) return Walk(Turn,End,(Elapsed-.55)/2.,ELoad::Passed);
                FPose Place=Walk(End,Scale,(Elapsed-2.55)/.55,ELoad::Passed);
                Place.Task=ETask::Stage;
                Place.Reach=Clamp((Elapsed-2.55)/.55);
                return Place;
            }
            if(Reduced) return Mat;
            if(Line.Auto && Stage==FLine45::Tested) return Scale;
            if(Line.Auto && Stage==FLine45::Shipping)
            {
                const double Age=Now-Line.Started;
                if(Age<3.23) return Walk(Scale,Aisle,Age/3.23);
                if(Age<3.77) return Walk(Aisle,Mat,(Age-3.23)/.54);
            }
            if(Stage==FLine45::Idle)
            {
                const double Age=std::fmod(Now-(Line.PaidAt>=0. ? Line.PaidAt : 0.),90.)-22.;
                if(Age>=0. && Age<14.)
                {
                    if(Age<.55) return Walk(Mat,Aisle,Age/.55);
                    if(Age<4.) return Walk(Aisle,Cup,(Age-.55)/3.45);
                    if(Age<10.)
                    {
                        FPose Rest=Cup;
                        Rest.Task=ETask::Coffee;
                        Rest.Reach=Clamp(Age-4.)*Clamp(10.-Age);
                        return Rest;
                    }
                    if(Age<13.45) return Walk(Cup,Aisle,(Age-10.)/3.45);
                    return Walk(Aisle,Mat,(Age-13.45)/.55);
                }
            }
            return Mat;
        }

        // The technician alone can enter the 110 cm recess between the two
        // tool cabinets. All other steps have the same clearance as the pawn.
        static bool Open(double X,double Y,int Cart)
        {
            return (X==Mat.X && Y>=Mat.Y && Y< -235.) || FGaragePlan44::Clear(X,Y,Cart);
        }

        static FPose GiveWay(FPose P,double X,double Y,int Cart)
        {
            // Keep station interaction available from every angle. Give the
            // owner priority even when they are standing at a handoff point.
            const double DX=P.X-X,DY=P.Y-Y;
            if(DX*DX+DY*DY>=101.*101. || (P.X==Mat.X && P.Y==Mat.Y)) return P;
            // Start a passing arc before reaching the player. Retain the
            // direction of travel even when the owner stands on the path.
            const double Along=DX*P.AlongX+DY*P.AlongY;
            const double Across=DY*P.AlongX-DX*P.AlongY;
            if((P.AlongX!=0. || P.AlongY!=0.) && std::abs(Along)<83. && std::abs(Across)<57.)
            {
                const double Envelope=1.-Along*Along/(83.*83.);
                const double Side=Across< -.01 ? -1. : 1.;
                for(double Sign:{Side,-Side})
                {
                    const double Offset=(57.*Sign-Across)*Envelope;
                    const double AX=P.X-P.AlongY*Offset,AY=P.Y+P.AlongX*Offset;
                    if(!FGaragePlan44::Clear(AX,AY,Cart) ||
                       (AX-X)*(AX-X)+(AY-Y)*(AY-Y)<56.*56.) continue;
                    P.X=AX;
                    P.Y=AY;
                    P.Yielding=true;
                    return P;
                }
            }
            if(DX*DX+DY*DY>=56.*56.) return P;
            const double Facing=std::atan2(DY,DX);
            for(int I=0;I<24;++I)
            {
                const double Angle=Facing+((I+1)/2)*(I%2 ? 1. : -1.)*.2617993877991494;
                const double AX=X+57.*std::cos(Angle),AY=Y+57.*std::sin(Angle);
                if(!FGaragePlan44::Clear(AX,AY,Cart)) continue;
                P.X=AX;
                P.Y=AY;
                P.Yaw=std::remainder(Angle*57.29577951308232+180.,360.);
                P.Yielding=true;
                P.Stride=P.Lift=0.;
                return P;
            }
            return P;
        }
    };
}
