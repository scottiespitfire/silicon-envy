#pragma once

#include "CoreMinimal.h"
#include "HouseplantShape.h"
#include "ProceduralMeshComponent.h"

namespace Vectra::BotanicalLeaves
{
    // Normalized [-50..+50] leaf geometry matching the original 100 cm sphere
    // bounds so HouseplantShape::Leaf() transforms, wilt droop, and basil harvest
    // clearances remain exact while replacing sphere blobs with curved blades.

    inline void AddBasilLeaf(TArray<FVector>& Pts,TArray<FVector>& Norms,TArray<FVector2D>& UVs,
                             TArray<int32>& Tris,const FTransform& Pose)
    {
        constexpr int32 Rows=10, Cols=6;
        const double Twist=FMath::Sin(Pose.GetLocation().X*1.38+Pose.GetLocation().Y*.86);
        const auto Eval=[&](double U,double V,double ThicknessOffset) -> FVector
        {
            // U in [0..1] base->tip, V in [-1..1] across width.
            const double WidthProfile=U==1. ? 0. : FMath::Sin(FMath::Pow(U,.72)*UE_DOUBLE_PI);
            const double Edge=V*V;
            const double Side=V<0. ? -1. : 1.;
            const double Ripple=FMath::Sin(21.*U+Side*Twist);
            const double X=-46.+96.*U;
            const double Y=51.*WidthProfile*V*(1.+Edge*(.046*Ripple+.067*V*Twist))+4.6*Twist*U*U;
            // Cupped upward margins + gently arched length + recessed midrib.
            const double Arch=24.*FMath::Sin(U*UE_DOUBLE_PI)-12.*U*U;
            const double Cup=WidthProfile*(Edge*(24.+5.8*Ripple)+V*Twist*12.*U-10.*(1.-FMath::Abs(V)));
            // The two skins meet along both edges and the pointed tip.
            const double Z=Arch+Cup+ThicknessOffset*WidthProfile*(1.-Edge);
            return Pose.TransformPosition(FVector(X,Y,Z));
        };
        const auto AddSheet=[&](double Offset,bool Flip)
        {
            const int32 Start=Pts.Num();
            for(int32 R=0;R<=Rows;++R)
            {
                const double U=double(R)/Rows;
                for(int32 C=0;C<=Cols;++C)
                {
                    const double V=-1.+2.*double(C)/Cols;
                    const FVector P=Eval(U,V,Offset);
                    const FVector DU=Eval(FMath::Min(1.,U+.05),V,Offset)-Eval(FMath::Max(0.,U-.05),V,Offset);
                    const double Interior=FMath::Clamp(U,.025,.975);
                    const FVector DV=Eval(Interior,FMath::Min(1.,V+.1),Offset)-Eval(Interior,FMath::Max(-1.,V-.1),Offset);
                    FVector N=(DU^DV).GetSafeNormal();
                    if(Flip) N=-N;
                    Pts.Add(P);
                    Norms.Add(N);
                    // The leaf shader samples length on U, midrib at V=.5.
                    UVs.Emplace(U,.5+.5*V*FMath::Sin(FMath::Pow(U,.72)*UE_DOUBLE_PI));
                }
            }
            for(int32 R=0;R<Rows;++R)
            {
                for(int32 C=0;C<Cols;++C)
                {
                    const int32 A=Start+R*(Cols+1)+C;
                    const int32 B=A+1;
                    const int32 D=A+(Cols+1);
                    const int32 E=D+1;
                    if(R>0) Tris.Append({A,Flip ? D : B,Flip ? B : D});
                    if(R<Rows-1) Tris.Append({B,Flip ? D : E,Flip ? E : D});
                }
            }
        };
        // Both upper and lower leaf surfaces with slight fleshy thickness.
        AddSheet(2.2,false);
        AddSheet(-2.2,true);
    }

    inline void AddSucculentBlade(TArray<FVector>& Pts,TArray<FVector>& Norms,TArray<FVector2D>& UVs,
                                  TArray<int32>& Tris,const FTransform& Pose)
    {
        constexpr int32 Rows=9, Sides=12;
        const int32 Start=Pts.Num();
        for(int32 R=0;R<=Rows;++R)
        {
            const double U=double(R)/Rows;
            // Broad fleshy base swelling subtly then tapering sharply to tip.
            const double Width=R==Rows ? 0. :
                7.*(1.-U)+43.*FMath::Pow(FMath::Sin(FMath::Pow(U,.58)*UE_DOUBLE_PI),.75);
            const double Thick=42.*(1.-U*U)*FMath::Clamp(.65+.55*FMath::Sin(U*UE_DOUBLE_PI*.9),0.,1.);
            const double Z=-48.+98.*U;
            // Slight graceful outward curve along X.
            const double CurveX=14.*U*U;
            for(int32 S=0;S<=Sides;++S)
            {
                const double A=(double(S)/Sides)*UE_DOUBLE_TWO_PI;
                const double CosA=FMath::Cos(A), SinA=FMath::Sin(A);
                // Flatten inner (upper) face and ridge outer keel slightly.
                const double Keel=CosA<0. ? 1.18 : .72;
                const FVector Local(CurveX+CosA*Thick*Keel,SinA*Width,Z);
                Pts.Add(Pose.TransformPosition(Local));
                UVs.Emplace(U,.5+SinA*Width*.01);
            }
        }
        // Measure the actual transformed cross-section. Long narrow leaves
        // change width as they wilt, so rotating a unit normal is insufficient.
        for(int32 R=0;R<=Rows;++R)
        for(int32 S=0;S<=Sides;++S)
        {
            const int32 Ring=Start+FMath::Min(R,Rows-1)*(Sides+1);
            const FVector Across=Pts[Ring+(S+1)%Sides]-Pts[Ring+(S+Sides-1)%Sides];
            const FVector Along=Pts[Start+FMath::Min(R+1,Rows)*(Sides+1)+S]
                -Pts[Start+FMath::Max(0,R-1)*(Sides+1)+S];
            Norms.Add((Across^Along).GetSafeNormal());
        }
        for(int32 R=0;R<Rows;++R)
        {
            for(int32 S=0;S<Sides;++S)
            {
                const int32 A=Start+R*(Sides+1)+S;
                const int32 B=A+1;
                const int32 C=A+(Sides+1);
                const int32 D=C+1;
                Tris.Append({A,C,B});
                if(R<Rows-1) Tris.Append({B,C,D});
            }
        }
    }

    inline void RebuildLayer(UProceduralMeshComponent* Mesh,bool Desk,int32 Layer,double Droop=0.,bool Trimmed=false)
    {
        if(!Mesh) return;
        TArray<FVector> Pts,Norms;
        TArray<FVector2D> UVs;
        TArray<int32> Tris;
        const int32 Capacity=Desk ? 20*130 : 12*154;
        Pts.Reserve(Capacity);
        Norms.Reserve(Capacity);
        UVs.Reserve(Capacity);
        Tris.Reserve(Capacity*6);
        if(Desk)
        {
            for(int32 I=0;I<28;++I)
                if((I%3==0 ? 1 : 0)==Layer)
                    AddSucculentBlade(Pts,Norms,UVs,Tris,HouseplantShape::Leaf(true,I,Droop));
        }
        else
        {
            const int32 Begin=Layer==0 ? 0 : 12;
            const int32 End=Layer==0 ? 12 : 18;
            for(int32 I=Begin;I<End;++I)
            {
                if(Trimmed && I>=16) continue;
                AddBasilLeaf(Pts,Norms,UVs,Tris,HouseplantShape::Leaf(false,I,Droop));
            }
        }
        Mesh->CreateMeshSection_LinearColor(0,Pts,Tris,Norms,UVs,{},{},false);
    }
}
