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
        constexpr int32 Rows=6, Cols=4;
        const int32 Base=Pts.Num();
        const auto Eval=[&](double U,double V,double ThicknessOffset) -> FVector
        {
            // U in [0..1] base->tip, V in [-1..1] across width.
            const double WidthProfile=FMath::Sin(FMath::Pow(U,.72)*UE_DOUBLE_PI);
            const double X=-46.+96.*U;
            const double Y=52.*WidthProfile*V;
            // Cupped upward margins + gently arched length + recessed midrib.
            const double Arch=24.*FMath::Sin(U*UE_DOUBLE_PI)-12.*U*U;
            const double Cup=26.*WidthProfile*FMath::Abs(V)*FMath::Abs(V)-10.*WidthProfile*(1.-FMath::Abs(V));
            const double Z=Arch+Cup+ThicknessOffset;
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
                    const FVector DV=Eval(U,FMath::Min(1.,V+.1),Offset)-Eval(U,FMath::Max(-1.,V-.1),Offset);
                    FVector N=(DV^DU).GetSafeNormal();
                    if(Flip) N=-N;
                    Pts.Add(P);
                    Norms.Add(N);
                    UVs.Emplace(double(C)/Cols,U);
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
                    if(!Flip) Tris.Append({A,D,B,B,D,E});
                    else Tris.Append({A,B,D,B,E,D});
                }
            }
        };
        // Both upper and lower leaf surfaces with slight fleshy thickness.
        AddSheet(2.2,false);
        AddSheet(-2.2,true);
        (void)Base;
    }

    inline void AddSucculentBlade(TArray<FVector>& Pts,TArray<FVector>& Norms,TArray<FVector2D>& UVs,
                                  TArray<int32>& Tris,const FTransform& Pose)
    {
        constexpr int32 Rows=6, Sides=8;
        const int32 Start=Pts.Num();
        for(int32 R=0;R<=Rows;++R)
        {
            const double U=double(R)/Rows;
            // Broad fleshy base swelling subtly then tapering sharply to tip.
            const double Width=48.*FMath::Pow(FMath::Sin(FMath::Pow(U,.58)*UE_DOUBLE_PI),.75);
            const double Thick=42.*(1.-U*.88)*FMath::Clamp(.65+.55*FMath::Sin(U*UE_DOUBLE_PI*.9),0.,1.);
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
                const FVector NLocal(CosA/FMath::Max(.15,Thick*Keel),SinA/FMath::Max(.15,Width),U*.35);
                Pts.Add(Pose.TransformPosition(Local));
                Norms.Add(Pose.TransformVectorNoScale(NLocal).GetSafeNormal());
                UVs.Emplace(double(S)/Sides,U);
            }
        }
        for(int32 R=0;R<Rows;++R)
        {
            for(int32 S=0;S<Sides;++S)
            {
                const int32 A=Start+R*(Sides+1)+S;
                const int32 B=A+1;
                const int32 C=A+(Sides+1);
                const int32 D=C+1;
                Tris.Append({A,B,C,B,D,C});
            }
        }
    }

    inline void RebuildLayer(UProceduralMeshComponent* Mesh,bool Desk,int32 Layer,double Droop=0.,bool Trimmed=false)
    {
        if(!Mesh) return;
        TArray<FVector> Pts,Norms;
        TArray<FVector2D> UVs;
        TArray<int32> Tris;
        if(Desk)
        {
            Pts.Reserve(28*63);
            for(int32 I=0;I<28;++I)
                if((I%3==0 ? 1 : 0)==Layer)
                    AddSucculentBlade(Pts,Norms,UVs,Tris,HouseplantShape::Leaf(true,I,Droop));
        }
        else
        {
            Pts.Reserve(18*70);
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
