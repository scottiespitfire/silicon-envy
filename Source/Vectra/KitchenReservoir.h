#pragma once

#include "KitchenGeometry.h"

namespace KitchenDetail
{
    // The half-widths describe the wetted section, in cm. Glass, gasket,
    // moving waterline and outer trim use parallel offsets of this contour.
    struct FReservoir
    {
        static constexpr int32 Doses=4, Sides=40;
        // A narrow metering column sits inside a larger clear cartridge.
        // Four fills of 105 ml reach the upper graduation. The top aligns
        // with the machine's brushed lid at 123.66 cm above the floor.
        static constexpr double Dose=105., X=1.5, Y=3., Radius=.48;
        static constexpr double Floor=1.49, Rim=28.71;
        static constexpr double Area=4.*X*Y-(4.-UE_DOUBLE_PI)*Radius*Radius;
        static constexpr double Full=Doses*Dose/Area;

        struct FRim
        {
            FVector Position,Normal;
        };

        static FRim Edge(int32 Side,double HalfX=X,double HalfY=Y,double Curve=Radius)
        {
            const int32 Corner=(Side%Sides)/10, Part=Side%10;
            const double A=.5*UE_DOUBLE_PI*(Corner+.25*FMath::Min(Part,4));
            const FVector N(FMath::Cos(A),FMath::Sin(A),0.);
            FVector Offset((Corner==0 || Corner==3) ? HalfX-Curve : Curve-HalfX,
                Corner<2 ? HalfY-Curve : Curve-HalfY,0.);
            if (Part>4)
            {
                const double Fraction=1.-(Part-4)/3.;
                if (Corner%2) Offset.Y*=Fraction;
                else Offset.X*=Fraction;
            }
            return {Offset+N*Curve,N};
        }

        static void Band(KitchenGeometry::FShape& Mesh,std::initializer_list<FVector2D> Profile,
                         double HalfX=X,double HalfY=Y,double Curve=Radius)
        {
            const auto* V=Profile.begin();
            const int32 Rows=int32(Profile.size());
            for (int32 I=0;I<Rows;++I)
            {
                const FVector2D D=(V[FMath::Min(I+1,Rows-1)]-V[FMath::Max(I-1,0)]).GetSafeNormal();
                for (int32 J=0;J<=Sides;++J)
                {
                    const FRim RimPoint=Edge(J,HalfX,HalfY,Curve);
                    const FVector N=RimPoint.Normal;
                    Mesh.Vertex(RimPoint.Position+N*V[I].X+FVector::UpVector*V[I].Y,
                        N*D.Y-FVector::UpVector*D.X,{-N.Y,N.X,0.},J,Sides,I);
                }
            }
        }

        static void Build(const KitchenGeometry::FBuilder& B,USceneComponent* Tank,
            UMaterialInstanceDynamic* Metal,UMaterialInstanceDynamic* Ink,UMaterialInstanceDynamic* Enamel)
        {
            using namespace KitchenGeometry;
            // The check valve, guide rails and return bend stay on the chassis
            // when the cartridge lifts off its seat. The pipe clears the grip.
            auto* Root=B.Owner->GetRootComponent();
            const FVector Seat=Tank->GetRelativeLocation();
            FShape Dock,Pipe,Rubber;
            Dock.Housing(Seat+FVector(.81,0.,-.87),{9.98,13.4,1.7},.77);
            Dock.Housing(Seat+FVector(4.92,2.,13.39),{1.61,9.63,28.14},.48);
            Dock.Revolve(Seat,{{1.71,-.05},{1.68,.24},{.91,.34},{.91,0.}},24);
            Pipe.Revolve(Seat,{{.91,.07},{.86,.39},{.69,.51},{.42,.51},{.42,0.}},24);
            for (double Side:{-1.,1.})
                Pipe.Housing(Seat+FVector(4.03,1.76+Side*3.77,13.5),{.35,.75,26.94},.16);
            const FVector Link=Seat+FVector(-1.82,6.4,-.86);
            Rubber.Tube({Link,Link+FVector(0.,3.,0.),Link+FVector(0.,4.1,.4),
                Link+FVector(0.,4.55,1.47),Link+FVector(0.,4.55,7.67),
                Link+FVector(.44,4.55,8.74),Link+FVector(1.47,4.55,9.2),
                Link+FVector(7.87,4.55,9.2)},.58,FVector(1.,-1.,1.),12);
            Pipe.Tube({Link,Link+FVector(0.,1.64,0.)},.81);
            Pipe.Tube({Link+FVector(5.77,4.55,9.2),Link+FVector(7.79,4.55,9.2)},.94);
            for (double H:{1.53,7.05})
                Pipe.Tube({Link+FVector(0.,4.55,H),Link+FVector(0.,4.55,H+.54)},.71,FVector::ForwardVector);
            B.Skin(Root,Ink,Dock);
            B.Skin(Root,Metal,Pipe);
            B.Skin(Root,B.Finish({.046f,.135f,.152f},.25f),Rubber);

            FShape Glass,Frame,Marks;
            constexpr double Wide=3.51,Deep=5.94,Corner=.91;
            Band(Glass,{{.18,1.31},{.18,Rim-.37},{.02,Rim-.37},{.02,Floor}},Wide,Deep,Corner);
            Band(Glass,{{.18,1.31},{.18,Rim-.45},{.02,Rim-.45},{.02,Floor}});
            Frame.Housing({0.,0.,Floor*.5},{7.72,12.58,Floor},1.03);
            Band(Frame,{{.12,Rim-1.15},{.32,Rim-1.03},{.32,Rim-.14},{.21,Rim},
                {-.17,Rim},{-.27,Rim-.12},{-.27,Rim-.77}},Wide,Deep,Corner);
            // Open funnel into the measured liner. Connect the two rounded
            // rectangles directly so the jet never hits a closed cover.
            for(int32 Row=0; Row<2; ++Row)
                for(int32 J=0; J<=Sides; ++J)
                {
                    const auto E=Row ? Edge(J,X+.13,Y+.13,Radius+.13) : Edge(J,Wide-.22,Deep-.22,Corner-.22);
                    const FVector N=E.Normal;
                    Frame.Vertex(E.Position+FVector::UpVector*(Rim-(Row ? 1.47 : .21)),
                        (FVector::UpVector-N*.42).GetSafeNormal(),{-N.Y,N.X,0.},J,Sides,Row);
                }
            // Front pull and rear stiffener travel with the cartridge.
            Frame.Housing({0.,5.24,14.24},{4.42,1.43,26.61},.54);
            Frame.Housing({0.,-6.52,21.06},{5.42,1.14,6.33},.51);
            for(double H : {18.44,23.68})
                Frame.Housing({0.,-7.28,H},{5.38,2.12,1.22},.56);
            for(int32 I=0;I<4;++I)
                Marks.Housing({0.,-7.14,19.96+I*.72},{3.62,.17,.17},.07);
            for (int32 I=1;I<=Doses;++I)
            {
                const double Width=I==Doses ? 4.91 : 2.54;
                for (double Side:{-1.,1.})
                    Marks.Housing({Side*(Wide+.21),4.37-Width*.5,Floor+Full*I/Doses},{.14,Width,.24},.07);
            }
            // Polished edges catch the room light at grazing angles. Keep
            // these narrow bevels on the outer jacket clear of the scale.
            FShape Edges;
            for (int32 K : {11,14,20,23,31,34})
            {
                const auto E=Edge(K,Wide,Deep,Corner);
                const FVector Along(-E.Normal.Y,E.Normal.X,0.);
                for (int32 Row=0;Row<4;++Row)
                {
                    const double Z=Row==0 ? Floor : Row==1 ? Floor+3. : Row==2 ? Rim-6. : Rim-1.13;
                    const double Width=(Row==0 || Row==3) ? .008 : (K%2 ? .045 : .022);
                    const FVector P=E.Position+E.Normal*.193+FVector::UpVector*Z;
                    Edges.Vertex(P-Along*Width,E.Normal,Along,0,1,Row);
                    Edges.Vertex(P+Along*Width,E.Normal,Along,1,1,Row);
                }
            }
            B.Skin(Tank,B.Finish({.20f,.286f,.30f,.071f}),Glass)->SetTranslucentSortPriority(1);
            B.Skin(Tank,B.Finish({.68f,.79f,.82f,.21f}),Edges)->SetTranslucentSortPriority(2);
            B.Skin(Tank,Ink,Frame);
            B.Skin(Tank,Enamel,Marks);
        }
    };
}
