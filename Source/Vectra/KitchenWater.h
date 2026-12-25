#pragma once

#include "CoreMinimal.h"

namespace KitchenWater
{
    constexpr double Gravity=981.; // cm/s^2, 1 cubic cm = 1 ml
    inline double Unit(double X){ return FMath::Clamp(X,0.,1.); }
    inline double Ease(double T,double A,double B){ return FMath::SmoothStep(A,B,T); }

    // The ends of the jet travel independently when the tap opens or closes.
    // Time along the trajectory also determines the speed and cross section.
    struct FJet
    {
        FVector Source,Velocity;
        double Start,Duration,Millilitres;

        double Flight(double SurfaceZ) const
        {
            const double Drop=FMath::Max(0.,Source.Z-SurfaceZ);
            return (Velocity.Z+FMath::Sqrt(Velocity.Z*Velocity.Z+2.*Gravity*Drop))/Gravity;
        }
        FVector At(double T) const { return Source+Velocity*T-FVector(0.,0.,.5*Gravity*T*T); }
        double Radius(double T) const
        {
            const double Speed=(Velocity-FVector(0.,0.,Gravity*T)).Size();
            return FMath::Sqrt(Millilitres/(Duration*UE_DOUBLE_PI*Speed));
        }
        double Fill(double T,double FloorZ,double Depth) const
        {
            double Level=0.;
            // Fixed-point intersection with a rising surface. This keeps the
            // last water in flight when the stream has just left the tap.
            for (int32 I=0;I<4;++I)
                Level=Depth*Unit((T-Start-Flight(FloorZ+Level))/Duration);
            return Level;
        }
    };

    // Radial shallow-water waves for a round vessel. The central impact
    // excites a damped wave with a reflecting rim. Subtract the area-weighted
    // mean so ripples cannot change how much is in the cup. Use a separate
    // lateral mode for slosh as the cup or pan accelerates on the counter.
    struct FWater
    {
        static constexpr int32 Rings=14;
        double Height[Rings+1]{},Speed[Rings+1]{};
        FVector2D Position=FVector2D::ZeroVector,Velocity=FVector2D::ZeroVector;
        FVector2D Lean=FVector2D::ZeroVector,LeanRate=FVector2D::ZeroVector;
        bool Started=false;

        // Glass and glazed ceramic pull up a thin wet edge. Water's capillary
        // length is about 2.7 mm. Remove its area mean before adding waves so
        // this change in profile does not move the fill marks.
        void Surface(double (&Z)[Rings+1],double Radius,double Depth) const
        {
            double Mean=0.;
            for (int32 I=0;I<=Rings;++I)
            {
                Z[I]=.14*Ease(Depth,0.,.25)*FMath::Exp(-Radius*(1.-double(I)/Rings)/.27);
                if (I) Mean+=(2.*I-1.)*.5*(Z[I]+Z[I-1]);
            }
            for (int32 I=0;I<=Rings;++I) Z[I]+=Height[I]-Mean/(Rings*Rings);
        }

        void Step(double Seconds,FVector P,double Radius,double Depth,double Flow,double Heat,double T)
        {
            const FVector2D Here(P.X,P.Y);
            if (!Started) { Position=Here; Started=true; }
            const double Dt=FMath::Clamp(Seconds,.0001,.08);
            const FVector2D NextVelocity=(Here-Position)/Dt;
            FVector2D Slope=(Velocity-NextVelocity)/(Dt*Gravity);
            const double Length=Slope.Size();
            if (Length>.23) Slope*=.23/Length;
            Position=Here;
            Velocity=NextVelocity;
            // Limit the wave speed for these short waves and satisfy the
            // explicit radial stability bound even on a slow frame.
            const double Dr=Radius/Rings;
            const double C2=Gravity*FMath::Min(Depth,Radius*.28);
            const int32 N=FMath::Max(1,FMath::CeilToInt(Dt*FMath::Sqrt(C2)/(Dr*.36)));
            const double H=Dt/N;
            for (int32 J=0;J<N;++J)
            {
                LeanRate+=((Slope-Lean)*221.-LeanRate*7.5)*H;
                Lean+=LeanRate*H;
                for (int32 I=0;I<=Rings;++I)
                {
                    const double In=Height[I?I-1:1];
                    const double Out=Height[I<Rings?I+1:Rings-1];
                    const double Lap=I ? In+Out-2.*Height[I]+(Out-In)/double(2*I) : 4.*(Out-Height[0]);
                    const double Phase=T-Dt+H*J;
                    const double Force=I<3 ? -Flow*(394.+198.*FMath::Sin(53.*Phase)) :
                        Heat*(74.*FMath::Sin(43.*Phase+I*.48)+57.*FMath::Sin(67.*Phase-I*.32));
                    Speed[I]+=(C2*Lap/(Dr*Dr)-5.5*Speed[I]+Force)*H;
                }
                double Mean=0.;
                for (int32 I=0;I<=Rings;++I)
                {
                    Height[I]+=H*Speed[I];
                    Mean+=Height[I]*(I==0?.25:I==Rings?Rings-.25:2.*I);
                }
                for (double& Z:Height) Z-=Mean/(Rings*Rings);
            }
        }
    };
}
