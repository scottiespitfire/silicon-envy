#pragma once

#include "KitchenGeometry.h"

// Surfaces for the fixed furnishings. Each finish is uploaded once in local
// apartment space so even a long stitch or louver row stays a single section.
namespace InteriorJoinery
{
    struct FSurface : KitchenGeometry::FShape
    {
        void Install(AActor* Owner,UMaterialInterface* Finish,bool Shadow=false,FName Group=NAME_None) const
        {
            if(!Points.Num()) return;
            KitchenGeometry::FBuilder Maker{Owner,Finish,nullptr};
            auto* Mesh=Maker.Skin(Owner->GetRootComponent(),Finish,*this);
            Mesh->SetCastShadow(Shadow);
            if (!Group.IsNone()) Mesh->ComponentTags.Add(Group);
        }

        void Pose(int32 First,FVector Origin,FRotator Rotation)
        {
            const FQuat Q=Rotation.Quaternion();
            for(int32 I=First; I<Points.Num(); ++I)
            {
                Points[I]=Origin+Q.RotateVector(Points[I]);
                Normals[I]=Q.RotateVector(Normals[I]);
                Tangents[I].TangentX=Q.RotateVector(Tangents[I].TangentX);
            }
        }

        void Ring(FVector Center,double Radius,double Wire,int32 Sides=32)
        {
            TArray<FVector> Line;
            for(int32 I=-1;I<=Sides+1;++I)
            {
                const double A=(I*2.*UE_DOUBLE_PI)/Sides;
                Line.Add(Center+FVector(Radius*FMath::Cos(A),Radius*FMath::Sin(A),0.));
            }
            Tube(Line,Wire,FVector::UpVector,6);
        }

        // Sweep a shallow ogee along a backing board. The last two strips
        // turn into the wall. Only the exposed profile needs triangles.
        void Moulding(FVector A,FVector B,FVector Face,double Height)
        {
            const FVector Up=FVector::UpVector;
            if(((B-A)^Face).Z<0.) Swap(A,B);
            const FVector2D Profile[]={
                {-.07,0.},{.17,.04},{.23,.09},{.24,.16},{.21,.22},{.13,.24},
                {.12,.38},{.17,.54},{.31,.72},{.42,.78},{.43,.92},{.4,.98},{-.09,1.}
            };
            constexpr int Count=UE_ARRAY_COUNT(Profile);
            const FVector Along=(B-A).GetSafeNormal();
            for(int J=0;J<2;++J)
                for(int I=0;I<Count;++I)
                {
                    const FVector2D D=Profile[FMath::Min(I+1,Count-1)]-Profile[FMath::Max(0,I-1)];
                    const FVector N=(Face*D.Y-Up*D.X).GetSafeNormal();
                    Vertex((J ? B : A)+(Face*Profile[I].X+Up*Profile[I].Y)*Height,
                        N,Along,I,Count-1,J);
                }
        }

        // A cable takes the tangent of the plug at each end. A fixed
        // cross-section keeps contact leads in the same material section.
        void Lead(FVector A,FVector Out,FVector In,FVector B,double Radius,FVector Across)
        {
            TArray<FVector> Run;
            Run.Reserve(17);
            for(int I=0;I<=16;++I)
            {
                const double T=I/16., S=1.-T;
                Run.Add(A*(S*S*S)+Out*(3.*T*S*S)+In*(3.*S*T*T)+B*(T*T*T));
            }
            Tube(Run,Radius,Across,8);
        }

        // Drawn stainless steel, with a sloped base, rolled rim and rebate.
        // Profiles run from the outside in so normals face the water.
        void Basin()
        {
            // The last few rings pitch toward a real 5 cm drain opening.
            // Keep the lip square to the counter cutout, then draw the
            // floor toward the offset drain behind the centre of the bowl.
            struct FLip { double X,Y,Z,Corner,Shift=0.; };
            constexpr FLip Cross[]={{22.15,19.15,90.75,2.3},{22.15,19.15,91.05,2.3},
                {21.95,18.95,91.35,2.25},{21.55,18.55,91.42,2.3},{20.8,17.8,91.4,2.3},
                {20.15,17.15,91.17,2.4},{19.75,16.75,90.62,2.6},{19.5,16.5,89.45,2.9},
                {18.92,15.92,74.15,3.6},{18.61,15.61,72.07,3.9},
                {17.85,14.85,70.64,4.2},{16.42,13.42,69.49,4.5},
                {14.62,11.62,69.08,4.6},{10.7,8.7,68.88,5.1,2.45},
                {6.15,5.84,68.65,4.95,5.13},{3.76,3.76,68.55,3.76,7.},
                {3.47,3.47,68.37,3.47,7.},{2.5,2.5,68.34,2.5,7.},
                {2.5,2.5,67.22,2.5,7.}};
            constexpr int32 Sides=44;
            for(int32 I=0; I<int32(UE_ARRAY_COUNT(Cross)); ++I)
            {
                const auto& L=Cross[I];
                const auto& A=Cross[FMath::Max(0,I-1)];
                const auto& B=Cross[FMath::Min(I+1,int32(UE_ARRAY_COUNT(Cross))-1)];
                for(int32 J=0;J<=Sides;++J)
                {
                    const int32 K=J%Sides,C=K/11;
                    const bool Round=L.X==L.Corner;
                    const double T=Round ? K*2.*UE_DOUBLE_PI/Sides : (C+(K%11)*.1)*UE_DOUBLE_PI*.5;
                    const FVector Radial(FMath::Cos(T),FMath::Sin(T),0.);
                    const FVector P=FVector(-38.,184.+L.Shift,L.Z)+Radial*L.Corner+
                        FVector((C==0||C==3 ? 1. : -1.)*(L.X-L.Corner),(C<2 ? 1. : -1.)*(L.Y-L.Corner),0.);
                    const FVector N=(Radial*(B.Z-A.Z)+FVector(0.,0.,A.X-B.X)).GetSafeNormal();
                    Vertex(P,N,{-Radial.Y,Radial.X,0.},J,Sides,I);
                    // Use centimetres on the broad sloped floor instead of
                    // squeezing the brushed steel texture into concentric rings.
                    if(L.Z<70.) UV.Last()={(P.X+38.)/38.,(P.Y-184.)/38.};
                }
            }
        }

        // Molded chair back. The rear shell and upholstered front bow
        // inward at the shoulders and meet a prominent lumbar return.
        void ChairBack(FVector Origin,FRotator Facing,bool Shell)
        {
            const int32 First=Points.Num();
            constexpr int32 N=48;
            for(int32 J=0;J<=28;++J)
            {
                const double T=J/28.,Z=48.3+T*59.7;
                const double Bend=-20.5-5.*T+3.1*FMath::Exp(-FMath::Square((T-.21)*6.));
                const double Width=19.7+2.2*FMath::Sin(T*UE_DOUBLE_PI)-3.2*FMath::Pow(T,12.);
                const double Edge=FMath::Min(1.,FMath::Min(T,1.-T)*11.);
                const double Radius=FMath::Sqrt(Edge*(2.-Edge));
                for(int32 I=0;I<=N;++I)
                {
                    const double A=I*2.*UE_DOUBLE_PI/N, C=FMath::Cos(A),S=FMath::Sin(A);
                    const double Y=(Width-(Shell ? 0. : .45)*Edge)*S;
                    const double Thickness=Shell ? 1.5 : 3.4;
                    const double X=Bend+3.*S*S-1.1+(Shell ? -1.63 : 1.1)*Edge+Thickness*C*Radius;
                    const double Shoulder=3.7*FMath::Pow(FMath::Abs(S),6.)*FMath::Pow(T,8.);
                    const FVector Normal=FVector(C,.17*S-.25*S*C,(T-.5)*(1.-Edge)*12.+.1*C).GetSafeNormal();
                    Vertex({X,Y,Z-Shoulder},Normal,FVector(-S,.9*C,0.).GetSafeNormal(),I,N,J);
                }
            }
            Pose(First,Origin,Facing);
        }
    };
}
