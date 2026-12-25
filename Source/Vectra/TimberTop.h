#pragma once

#include "KitchenGeometry.h"

namespace Vectra
{
    // Bake the 106 cm wood tile in the plank's own coordinates. Even a
    // diagonal move must carry its grain and normal basis with the mesh.
    // Caps use the length of the plank. Edge tape follows the perimeter.
    inline void InstallTimberTop(AActor* Owner,UMaterialInterface* Surface,FName Tag,
        FVector Centre,FVector Size,double Radius,FLinearColor Tint,float Grain,
        float Roughness,float Detail,bool RoomLight)
    {
        KitchenGeometry::FShape Top;
        constexpr int32 Sides=28;
        constexpr double Tile=106.;
        const FVector Half=Size*.5;
        const double Edge=FMath::Min(Radius*.36,Half.Z*.46);
        const FVector2D Core(Half.X-Radius,Half.Y-Radius);
        // Bottom bevel, two vertical rims, top bevel. Duplicate the seam.
        for(int32 Row=0;Row<6;++Row)
        {
            const double Sign=Row<3 ? -1. : 1.;
            const int32 Band=Row<3 ? Row : 5-Row;
            const double R=Radius-(Band==2 ? 0. : Band==1 ? .293 : 1.)*Edge;
            const double Z=Sign*(Half.Z-(Band==2 ? 1. : Band==1 ? .293 : 0.)*Edge);
            double Run=0.;
            for(int32 J=0;J<=Sides;++J)
            {
                const int32 K=J%Sides,Corner=K/7;
                const double A=.5*UE_DOUBLE_PI*(Corner+(K%7)/6.);
                const FVector Radial(FMath::Cos(A),FMath::Sin(A),0.);
                const FVector Offset((Corner==0 || Corner==3) ? Core.X : -Core.X,Corner<2 ? Core.Y : -Core.Y,Z);
                const FVector P=Centre+Offset+Radial*R;
                if(J) Run+=(P-Top.Points.Last()).Size();
                const FVector N=Band==2 ? Radial : Band==0 ? FVector::UpVector*Sign :
                    (Radial+FVector::UpVector*Sign).GetSafeNormal();
                Top.Vertex(P,N,{-Radial.Y,Radial.X,0.},J,Sides,Row);
                Top.UV.Last()={Run/Tile,(Z+Half.Z)/Tile+.16};
            }
        }
        for(int32 Face=0;Face<2;++Face)
        {
            const double Sign=Face ? 1. : -1.;
            const int32 Base=Top.Points.Num();
            const int32 Ring=Face ? 5*(Sides+1) : 0;
            for(int32 J=-1;J<Sides;++J)
            {
                const FVector P=J<0 ? Centre+FVector(0.,0.,Sign*Half.Z) : Top.Points[Ring+J];
                Top.Vertex(P,{0.,0.,Sign},{0.,1.,0.},0,1,0);
                Top.UV.Last()={.5+(P.Y-Centre.Y)/Tile,.5-Sign*(P.X-Centre.X)/Tile};
            }
            for(int32 J=0;J<Sides;++J)
            {
                const int32 A=Base+1+J,B=Base+1+(J+1)%Sides;
                Top.Indices.Append({Base,Face ? B : A,Face ? A : B});
            }
        }
        KitchenGeometry::FBuilder Maker{Owner,Surface,nullptr};
        auto* Finish=Maker.Finish(Tint,Roughness);
        Finish->SetScalarParameterValue(TEXT("World"),0.f);
        // Explicit local oak enables the satin contact strip, without
        // applying it to fixed joinery or the kitchen cabinet doors.
        Finish->SetScalarParameterValue(TEXT("SurfaceSlot"),0.f);
        Finish->SetScalarParameterValue(TEXT("MinRoughness"),.24f);
        Finish->SetScalarParameterValue(TEXT("DetailTier"),1.f);
        Finish->SetScalarParameterValue(TEXT("Grain"),Grain);
        Finish->SetScalarParameterValue(TEXT("Detail"),Detail);
        auto* Mesh=Maker.Skin(Owner->GetRootComponent(),Finish,Top);
        Mesh->SetLightingChannels(true,RoomLight,false);
        Mesh->SetCastShadow(true);
        Mesh->ComponentTags.Add(Tag);
        Mesh->ComponentTags.Add(TEXT("LocalTimberTop"));
    }
}
