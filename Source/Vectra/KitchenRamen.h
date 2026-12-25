#pragma once

#include "KitchenGeometry.h"

namespace KitchenDetail
{
    struct FRamen
    {
        // Curved packet panels taper towards the folds and pinch together at
        // the sides. The screen print follows the same surface as the foil.
        static FVector Panel(double X,double Z,double Face,double Print=0.)
        {
            const double U=X/7.85;
            const double Bulge=FMath::Sqrt(FMath::Max(0.,1.-U*U*U*U));
            const double Pinch=FMath::SmoothStep(5.05,8.56,FMath::Abs(Z));
            const double Relief=Face<0. ? .5+.5*FMath::SmoothStep(5.51,7.48,FMath::Max(FMath::Abs(X),FMath::Abs(Z))) : 1.;
            const double Crinkle=Relief*((.085+.18*Pinch)*FMath::Sin(3.03*X+.78*Z)
                +.093*FMath::Sin(4.89*X-.26*Z));
            const double Depth=(2.96+Crinkle)*Bulge*(1.-(Z>0.?.61:.93)*Pinch);
            const double Seam=FMath::SmoothStep(7.66,8.55,Z);
            return {X,Face*(Depth+Print),Z+Seam*(.09*FMath::Sin(7.*X)+.047*FMath::Sin(13.*X))};
        }

        static void PrintBand(KitchenGeometry::FShape& Mesh,double Face,double Layer,
            double Low,double High,double HalfLow,double HalfHigh,double Curve)
        {
            constexpr int32 Sides=40;
            // Subdivide across the diagonal edges of the printed bowl as
            // well as its height, so no triangle spans an entire crease.
            const double Density=FMath::Max((High-Low)*3.,FMath::Abs(HalfHigh-HalfLow)*8.);
            const int32 Rows=FMath::Max(1,int32(FMath::CeilToInt(Density)));
            for (int32 I=0;I<=Rows;++I)
            for (int32 J=0;J<=Sides;++J)
            {
                const double T=double(I)/Rows,U=1.-2.*J/Sides;
                const double X=Face*U*FMath::Lerp(HalfLow,HalfHigh,T);
                const double Z=FMath::Lerp(Low,High,T)+Curve*(1.-U*U);
                const FVector Along=(Panel(X-.03*Face,Z,Face)-Panel(X+.03*Face,Z,Face)).GetSafeNormal();
                const FVector Up=Panel(X,Z+.03,Face)-Panel(X,Z-.03,Face);
                Mesh.Vertex(Panel(X,Z,Face,Layer),(Along^Up).GetSafeNormal(),Along,J,Sides,I);
            }
        }

        static void Wrapper(const KitchenGeometry::FBuilder& B,USceneComponent* Packet,USceneComponent* Seal,
            UMaterialInstanceDynamic* Red,UMaterialInstanceDynamic* Navy,UMaterialInstanceDynamic* Cream,
            UMaterialInstanceDynamic* Gold)
        {
            using namespace KitchenGeometry;
            FShape Foil,Fold,SealCrimp,White,Blue,Yellow,Inside;
            for (double Face:{-1.,1.})
            {
                PrintBand(Foil,Face,0.,-8.63,8.55,7.85,7.85,0.);
                PrintBand(Blue,Face,.042,-7.93,-7.12,7.78,7.78,.16);
                PrintBand(Yellow,Face,.057,-7.15,-6.8,7.75,7.75,.16);
                PrintBand(Yellow,Face,.057,6.14,6.51,7.7,7.7,.25);
            }
            Fold.Housing({0.,0.,-9.22},{15.92,.48,1.34},.15);
            SealCrimp.Housing({0.,0.,9.19},{15.92,.51,1.52},.19);
            // A dark open gusset under the pull strip.
            for (int32 Row=0;Row<2;++Row)
            for (int32 I=0;I<=40;++I)
            {
                const double X=7.85*(I/20.-1.);
                Inside.Vertex(Panel(X,8.48,Row?1.:-1.),FVector::UpVector,FVector::ForwardVector,I,40,Row);
            }
            for (int32 I=-16;I<=16;++I)
            {
                SealCrimp.Tube({{I*.47,0.,8.46},{I*.47,0.,10.02}},.276,FVector::RightVector,6);
                Fold.Tube({{I*.47,0.,-10.03},{I*.47,0.,-8.56}},.261,FVector::RightVector,6);
            }
            // A dark upper banner and a ceramic bowl with a gold broth rim.
            PrintBand(Blue,-1.,.058,2.37,5.84,7.61,7.61,.22);
            PrintBand(White,-1.,.087,-5.7,-2.56,2.45,5.17,-.32);
            PrintBand(Blue,-1.,.138,-5.58,-5.17,2.54,2.92,-.32);
            PrintBand(White,-1.,.127,-2.64,-2.16,5.47,5.47,-.32);
            PrintBand(Yellow,-1.,.079,-2.22,-1.74,4.92,3.88,-.32);
            const auto Stroke=[](FShape& Mesh,double X,double Z,double Width,
                std::initializer_list<FVector2D> Path)
            {
                TArray<FVector> Line;
                // A straight 3D chord can disappear inside the foil. Sample
                // the artwork in print space before mapping it to the bag.
                FVector2D Previous=*Path.begin();
                Line.Add(Panel(-X-Previous.X,Z+Previous.Y,-1.,.174));
                for (const FVector2D& End:Path)
                {
                    const FVector2D Segment=End-Previous;
                    const int32 Steps=int32(FMath::CeilToInt(Segment.Size()/.14));
                    for (int32 I=1;I<=Steps;++I)
                    {
                        const FVector2D Point=Previous+Segment*(double(I)/Steps);
                        Line.Add(Panel(-X-Point.X,Z+Point.Y,-1.,.174));
                    }
                    Previous=End;
                }
                Mesh.Tube(Line,Width,FVector::RightVector,6);
            };
            // Five custom strokes read left to right in the player's hand.
            Stroke(White,-5.29,3.25,.171,{{0.,0.},{0.,1.92},{1.17,1.92},{1.43,1.62},{1.43,1.24},{1.16,1.},{0.,1.}});
            Stroke(White,-5.29,3.25,.171,{{.68,1.},{1.51,0.}});
            Stroke(White,-3.13,3.25,.171,{{0.,0.},{.69,1.92},{1.03,1.92},{1.68,0.}});
            Stroke(White,-3.13,3.25,.162,{{.23,.68},{1.45,.68}});
            Stroke(White,-.76,3.25,.171,{{0.,0.},{0.,1.92},{.92,.76},{1.82,1.92},{1.82,0.}});
            Stroke(White,1.82,3.25,.171,{{1.34,0.},{0.,0.},{0.,1.92},{1.34,1.92}});
            Stroke(White,1.82,3.25,.171,{{0.,.98},{1.16,.98}});
            Stroke(White,3.91,3.25,.171,{{0.,0.},{0.,1.92},{1.42,0.},{1.42,1.92}});
            for (int32 I=0;I<3;++I)
            {
                TArray<FVector> Strand;
                for (int32 J=0;J<=18;++J)
                    Strand.Add(Panel(1.85-I*.94+.21*FMath::Sin(.44*J),-1.96+J*(.155+I*.012),-1.,.12));
                Yellow.Tube(Strand,.158,FVector::RightVector,6);
            }
            Stroke(White,-2.92,.62,.135,{{0.,0.},{6.65,.73}});
            Stroke(White,-2.92,.62,.135,{{0.,0.},{6.65,-.13}});
            // The back is visible when the packet tips. Give it its own
            // sealed fold and a repeating two-tone wave print.
            for (int32 I=0;I<5;++I)
            {
                const double Z=-4.89+I*1.99;
                PrintBand(I%2 ? White : Yellow,1.,.088,Z,Z+.36,7.49,7.49,.76);
            }
            PrintBand(Blue,1.,.154,-8.48,8.31,.68,.68,0.);
            B.Skin(Packet,Red,Foil);
            B.Skin(Packet,Gold,Fold);
            B.Skin(Seal,Gold,SealCrimp);
            B.Skin(Packet,Navy,Inside);
            B.Skin(Packet,Cream,White);
            B.Skin(Packet,Navy,Blue);
            B.Skin(Packet,Gold,Yellow);
        }

        static void Bowl(const KitchenGeometry::FBuilder& B,USceneComponent* Pot,double Radius,
            UMaterialInstanceDynamic* Glaze,UMaterialInstanceDynamic* Enamel,UMaterialInstanceDynamic* Ink)
        {
            using namespace KitchenGeometry;
            // A one-person stovetop bowl. The cylindrical liner preserves the
            // measured volume of the pot while the foot and outside flare.
            FShape Shell,Inside,Stripe;
            Shell.Revolve(FVector::ZeroVector,{{0.,0.},{6.49,0.},{6.78,.24},{6.78,.51},
                {7.55,.65},{8.47,1.14},{8.98,2.27},{9.38,4.53},{9.87,8.14},{9.87,8.54}},56);
            Inside.Revolve(FVector::ZeroVector,{{9.82,8.18},{9.99,8.39},{9.96,8.77},{9.68,8.98},
                {8.88,8.98},{Radius,8.71},{Radius,1.74},{8.12,.89},{0.,.88}},56);
            Stripe.Revolve(FVector::ZeroVector,{{9.64,6.78},{9.77,6.84},{9.83,7.27},{9.72,7.31}},56);
            Inside.Revolve(FVector::ZeroVector,{{9.61,6.42},{9.71,6.49},{9.73,6.64},{9.61,6.65}},56);
            for (double Side:{-1.,1.})
            {
                TArray<FVector> Handle;
                for (int32 J=0;J<=16;++J)
                {
                    const double Angle=UE_DOUBLE_PI*J/16.;
                    const double Arc=FMath::Sin(Angle);
                    Handle.Add({Side*(8.63+4.16*Arc),3.47*FMath::Cos(Angle),6.57+1.59*Arc});
                }
                Shell.Tube(Handle,.81,FVector::UpVector,12);
            }
            B.Skin(Pot,Glaze,Shell);
            B.Skin(Pot,Enamel,Inside);
            B.Skin(Pot,Ink,Stripe);
        }

        // The optional oil sachet sits on the narrow stone strip beside the
        // hob. The pepper and pressed seams identify it even without a hint.
        static void Sachet(const KitchenGeometry::FBuilder& B,USceneComponent* Pouch,
            UMaterialInstanceDynamic* Red,UMaterialInstanceDynamic* White)
        {
            using namespace KitchenGeometry;
            FShape Foil,Print;
            Foil.Housing({0.,0.,0.},{6.2,8.3,.62},.31);
            for(double Side:{-1.,1.})
            {
                for(int I=0;I<4;++I)
                {
                    const double Y=Side*(4.1+.17*I);
                    Foil.Tube({{-3.,Y,0.},{3.,Y,0.}},.13,FVector::UpVector,6);
                }
                Print.Housing({0.,3.46*Side,.322},{5.84,.27,.065},.1);
            }
            // A hooked pepper with a short stem.
            Print.Tube({{1.11,1.6,.32},{.73,.61,.32},{.09,-.4,.32},{-.84,-1.27,.32}},
                .68,FVector::UpVector,10);
            Print.Tube({{-.84,-1.27,.33},{-1.39,-1.56,.33},{-2.15,-1.57,.33}},.29);
            Print.Tube({{1.1,1.48,.34},{1.61,2.21,.34},{1.5,2.7,.34}},.17);
            for(FVector& V:Print.Points) V.Z=.32+(V.Z-.32)*.21;
            B.Skin(Pouch,Red,Foil);
            B.Skin(Pouch,White,Print);
        }

        // A narrow celadon dish fits the stone strip on the left of the hob.
        // Each half moves independently from the plate to the noodle surface.
        static void SlicedEgg(const KitchenGeometry::FBuilder& B,USceneComponent* Dish,
            USceneComponent* (&Halves)[2],UMaterialInstanceDynamic* Glaze,UMaterialInstanceDynamic* Cream)
        {
            using namespace KitchenGeometry;
            FShape Plate,Lip,White,Yolk,Jam,Sesame;
            Plate.Revolve(FVector::ZeroVector,{{0.,.11},{2.24,.08},{2.26,.01},{2.45,.01},
                {2.53,.14},{3.41,.57},{3.51,.82},{3.38,.87},{3.19,.71},{2.49,.38},{0.,.36}},36);
            Lip.Revolve(FVector::ZeroVector,{{3.51,.82},{3.49,.93},{3.32,.94},{3.19,.71}},36);
            B.Skin(Dish,Glaze,Plate)->SetRelativeScale3D({1.,1.82,1.});
            B.Skin(Dish,Cream,Lip)->SetRelativeScale3D({1.,1.82,1.});
            White.Revolve(FVector::ZeroVector,{{0.,-1.63},{.73,-1.55},{1.35,-1.23},{1.77,-.8},
                {2.04,-.26},{2.08,.06},{2.01,.14},{1.62,.16},{0.,.14}},32);
            const FVector Centre(.24,0.,0.);
            Yolk.Revolve(Centre,{{1.28,.13},{1.34,.19},{1.23,.29},{.97,.31},{0.,.28}},30);
            Jam.Revolve(Centre,{{1.1,.29},{.92,.39},{.58,.44},{0.,.42}},28);
            for(double A:{.49,.76,1.98,3.23,4.35,5.7})
            {
                const FVector P(1.82*FMath::Cos(A),1.66*FMath::Sin(A),.175);
                Sesame.Tube({P,P+FVector(.18*FMath::Cos(3.*A),.18*FMath::Sin(3.*A),.018)},
                    .057,FVector::UpVector,6);
            }
            auto* Albumen=B.Finish({.95f,.87f,.69f},.34f);
            auto* Golden=B.Finish({.97f,.4f,.012f},.29f);
            auto* Amber=B.Finish({.85f,.137f,.004f},.13f);
            auto* Toast=B.Finish({.22f,.093f,.028f},.43f);
            for(auto*& Half:Halves)
            {
                Half=B.Group(FVector::ZeroVector);
                B.Skin(Half,Albumen,White)->SetRelativeScale3D({1.24,1.,1.});
                B.Skin(Half,Golden,Yolk);
                B.Skin(Half,Amber,Jam);
                B.Skin(Half,Toast,Sesame);
            }
        }

        static UProceduralMeshComponent* Meal(const KitchenGeometry::FBuilder& B,USceneComponent* Noodles,
            USceneComponent* Garnish,USceneComponent* Spice,UMaterialInstanceDynamic* Pasta,
            UMaterialInstanceDynamic* Oil)
        {
            using namespace KitchenGeometry;
            // A pressed cake comes out edge first. Its corrugations run from
            // end to end until the boiling broth softens the individual curls.
            FShape Cake,Curled,Nori,Greens,Chilli;
            for (int32 I=0;I<23;++I)
            {
                TArray<FVector> Strand;
                for (int32 J=0;J<=48;++J)
                {
                    const double A=J*UE_DOUBLE_PI/4.;
                    Strand.Add({-5.49+.498*I+.211*FMath::Sin(A+.18*I),-5.+J/4.8,
                        .462*FMath::Cos(A+.32*I)+.06*FMath::Sin(I*7.3)});
                }
                Cake.Tube(Strand,.269,FVector::UpVector,5);
            }
            // Offset, crossing strands. Submerge each loose end and leave
            // openings between loops so the soup remains visible.
            for (int32 I=0;I<18;++I)
            {
                const double Angle=I*2.39996;
                const FVector Offset=FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.)*(1.49+.38*(I%6));
                TArray<FVector> Strand;
                for (int32 J=0;J<=56;++J)
                {
                    const double T=J/56.,A=Angle+T*(6.23+.83*(I%4))+.45*I;
                    const double R=3.07+.68*FMath::Sin(3.*A+I)+.35*FMath::Cos(9.2*A-.33*I);
                    const double Z=.08+.27*FMath::Cos(4.3*A+I)+.13*FMath::Sin(9.*A+I)
                        -.74*FMath::SmoothStep(.67,1.,FMath::Abs(2.*T-1.));
                    Strand.Add(Offset+FVector(R*FMath::Cos(A),R*FMath::Sin(A),Z));
                }
                Curled.Tube(Strand,.213+.017*(I%3),FVector::UpVector,6);
            }
            B.Skin(Noodles,Pasta,Curled);
            // Nori sheets stand against the far edge, with a few scallion
            // rings and flakes around the egg. Add only once cooking finishes.
            for (int32 I=0;I<2;++I)
            {
                for (int32 Row=0;Row<=4;++Row)
                for (int32 J=0;J<=8;++J)
                {
                    const double U=J/8.,T=Row*.25;
                    const double Crinkle=7.6*U+T*.42;
                    const FVector P(-4.85+3.55*I+4.12*U-.54*T,
                        4.15+.74*I+1.63*T+.22*FMath::Sin(Crinkle),
                        -.69+T*(3.73+.43*I+.24*FMath::Sin(U*2.9)+.136*FMath::Cos(J*9.4)));
                    const FVector Along(1.,.406*FMath::Cos(Crinkle),0.);
                    Nori.Vertex(P,(Along^FVector(-.54,1.63,3.8)).GetSafeNormal(),Along.GetSafeNormal(),J,8,Row);
                }
            }
            for (int32 I=0;I<26;++I)
            {
                const double A=2.39996*I,R=I%3==0 ? 6.44 : 3.27+.61*(I%5);
                const FVector P(R*FMath::Cos(A),R*FMath::Sin(A),.31+.106*FMath::Sin(A*4.));
                if (P.X>-.38 && P.X<5.23 && P.Y<.74 && P.Y> -4.47) continue;
                if (I%4==0)
                    Chilli.Bead(P,.31,.19);
                else
                {
                    TArray<FVector> Slice;
                    for (int32 J=0;J<=9;++J)
                    {
                        const double BAngle=J*2.*UE_DOUBLE_PI/9.;
                        Slice.Add(P+FVector(.43*FMath::Cos(BAngle),.31*FMath::Sin(BAngle),
                            .17*FMath::Cos(BAngle+A)));
                    }
                    Greens.Tube(Slice,.119,FVector::UpVector,5);
                }
            }
            B.Skin(Garnish,B.Finish({.017f,.041f,.027f},.52f),Nori);
            B.Skin(Garnish,B.Finish({.074f,.29f,.036f}),Greens);
            // Glossy lenses of oil collect near the edge. Red pepper rings
            // sit on the noodles and shrink away with the last bite.
            for(int32 I=0;I<5;++I)
            {
                const double A=.67+I*.89;
                const FVector Center(5.57*FMath::Cos(A),5.57*FMath::Sin(A),.52);
                TArray<FVector> Slice;
                for(int32 J=0;J<=12;++J)
                {
                    const double Angle=J*UE_DOUBLE_PI/6.;
                    Slice.Add(Center+FVector(.71*FMath::Cos(Angle),.54*FMath::Sin(Angle),
                        .13*FMath::Sin(Angle+A)));
                }
                Chilli.Tube(Slice,.18,FVector::UpVector,6);
            }
            for(int32 I=0;I<19;++I)
            {
                const double A=I*2.39996,R=7.25+.44*FMath::Sin(7.28*I);
                // The noodle anchor sits 0.13 cm above the still broth.
                const FVector P(R*FMath::Cos(A),R*FMath::Sin(A),-.126);
                Chilli.Revolve(P,{{.19+.058*(I%5),-.018},{.147+.048*(I%5),.053},{0.,.059}},9);
            }
            B.Skin(Spice,Oil,Chilli);
            return B.Skin(B.Owner->GetRootComponent(),Pasta,Cake);
        }
    };
}
