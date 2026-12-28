#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include <initializer_list>

namespace KitchenGeometry
{
    // Small lathed and swept shapes. Clockwise winding when viewed from the
    // outside. Reuse topology for the changing water and steam sections.
    struct FShape
    {
        TArray<FVector> Points,Normals;
        TArray<FVector2D> UV;
        TArray<FProcMeshTangent> Tangents;
        TArray<int32> Indices;

        void Vertex(FVector P,FVector N,FVector Along,int32 Side,int32 Sides,int32 Row)
        {
            const int32 A=Points.Num();
            Points.Add(P);
            Normals.Add(N);
            UV.Emplace(double(Side)/Sides,double(Row)*.2);
            Tangents.Emplace(Along,false);
            if (Row && Side)
            {
                const int32 B=A-Sides-1;
                Indices.Append({B-1,A-1,B,B,A-1,A});
            }
        }

        void Revolve(FVector P,std::initializer_list<FVector2D> Profile,int32 Sides=40)
        {
            const auto* V=Profile.begin();
            const int32 Count=int32(Profile.size());
            for (int32 I=0;I<Count;++I)
            {
                const FVector2D D=(V[FMath::Min(I+1,Count-1)]-V[FMath::Max(0,I-1)]).GetSafeNormal();
                for (int32 J=0;J<=Sides;++J)
                {
                    const double A=2.*UE_DOUBLE_PI*J/Sides;
                    const FVector Radial(FMath::Cos(A),FMath::Sin(A),0.);
                    Vertex(P+Radial*V[I].X+FVector::UpVector*V[I].Y,Radial*D.Y-FVector::UpVector*D.X,
                        FVector(-Radial.Y,Radial.X,0.),J,Sides,I);
                }
            }
        }

        void Bead(FVector P,double Radius,double Height)
        {
            Revolve(P,{{0.,-Height},{Radius*.77,-Height*.67},{Radius,0.},{Radius*.77,Height*.67},{0.,Height}},10);
        }

        // Smooth vertical corners, a small bevel and a flat cap. Several
        // parts with the same finish can share one mesh section.
        void Housing(FVector P,FVector Size,double Radius)
        {
            const FVector Half=Size*.5;
            const double Edge=FMath::Min(Radius*.36,Half.Z*.46);
            const FVector2D Core(Half.X-Radius,Half.Y-Radius);
            constexpr int32 Sides=28;
            for (int32 Row=0;Row<8;++Row)
            {
                const double Sign=Row<4 ? -1. : 1.;
                const int32 Band=Row<4 ? Row : 7-Row;
                const double R=Radius-(Band==3 ? 0. : Band==2 ? .29 : 1.)*Edge;
                const double Z=Sign*(Half.Z-(Band==3 ? 1. : Band==2 ? .29 : 0.)*Edge);
                for (int32 J=0;J<=Sides;++J)
                {
                    const int32 K=J%Sides,Corner=K/7;
                    const double A=.5*UE_DOUBLE_PI*(Corner+(K%7)/6.);
                    const FVector Unit(FMath::Cos(A),FMath::Sin(A),0.);
                    const FVector Offset((Corner==0 || Corner==3) ? Core.X : -Core.X,Corner<2 ? Core.Y : -Core.Y,0.);
                    const FVector Point=Band==0 ? FVector::ZeroVector : Offset+Unit*R;
                    const FVector N=Band<=1 ? FVector(0.,0.,Sign) : Band==3 ? Unit : (Unit+FVector(0.,0.,Sign)).GetSafeNormal();
                    Vertex(P+Point+FVector(0.,0.,Z),N,{-Unit.Y,Unit.X,0.},J,Sides,Row);
                }
            }
        }

        void Tube(const TArray<FVector>& Path,double Radius,FVector Ref=FVector::UpVector,int32 Sides=8)
        {
            for (int32 I=0;I<Path.Num();++I)
            {
                const FVector Axis=(Path[FMath::Min(Path.Num()-1,I+1)]-Path[FMath::Max(0,I-1)]).GetSafeNormal();
                const FVector U=(Ref^Axis).GetSafeNormal(),V=Axis^U;
                for (int32 J=0;J<=Sides;++J)
                {
                    const double A=2.*UE_DOUBLE_PI*J/Sides;
                    const FVector N=U*FMath::Cos(A)+V*FMath::Sin(A);
                    Vertex(Path[I]+N*Radius,N,Axis^N,J,Sides,I);
                }
            }
        }

        // Door skins use physical grain spacing. The default lathe UVs spend
        // as much texture on a bevel as on an entire 44 cm cupboard face.
        void Veneer(double Offset=0.)
        {
            for (int32 I=0;I<Points.Num();++I)
            {
                const FVector& P=Points[I];
                UV[I]=FMath::Abs(Normals[I].Z)>.8 ?
                    FVector2D(P.X,P.Y)/46. : FVector2D(P.Z,P.X+P.Y+Offset)/46.;
            }
        }

        // Broken arcs on the room-facing side of the glass. A single faint
        // translucent layer per moving panel, with no texture or decal actor.
        void Fingerprint(FVector At,FVector Across,FVector Up)
        {
            for (int32 I=0;I<5;++I)
            {
                const double Rad=.23+.114*I;
                TArray<FVector> Arc;
                for (int32 J=0;J<=14;++J)
                {
                    const double T=.42+.26*J+.18*I;
                    Arc.Add(At+Across*(Rad*FMath::Cos(T))+
                        Up*(Rad*1.31*FMath::Sin(T)-.047*I));
                }
                Tube(Arc,.029,(Across^Up).GetSafeNormal(),5);
            }
        }

        void Write(UProceduralMeshComponent* Mesh) const
        {
            if (const auto* Current=Mesh->GetProcMeshSection(0);
                Current && Current->ProcVertexBuffer.Num()==Points.Num() && Current->ProcIndexBuffer.Num()==Indices.Num())
                Mesh->UpdateMeshSection(0,Points,Normals,UV,TArray<FColor>(),Tangents);
            else
                Mesh->CreateMeshSection(0,Points,Indices,Normals,UV,TArray<FColor>(),Tangents,false);
        }
    };

    struct FBuilder
    {
        AActor* Owner;
        UMaterialInterface* Surface;
        UMaterialInterface* Mist;

        USceneComponent* Group(FVector P) const
        {
            auto* Root=NewObject<USceneComponent>(Owner);
            Root->SetupAttachment(Owner->GetRootComponent());
            Root->SetMobility(EComponentMobility::Movable);
            Root->SetRelativeLocation(P);
            Root->RegisterComponent();
            return Root;
        }

        UMaterialInstanceDynamic* Finish(FLinearColor Color,float Rough=.4f,float Metal=0.f,float Emission=0.f) const
        {
            const bool Translucent=Color.A<1.f && Mist;
            auto* M=UMaterialInstanceDynamic::Create(Translucent ? Mist : Surface,Owner);
            M->SetVectorParameterValue(TEXT("Color"),Color);
            if (!Translucent)
            {
                M->SetScalarParameterValue(TEXT("Metallic"),Metal);
                M->SetScalarParameterValue(TEXT("Detail"),.08f);
                M->SetScalarParameterValue(TEXT("Roughness"),Rough);
                M->SetScalarParameterValue(TEXT("Emission"),Emission);
            }
            return M;
        }

        void Configure(UMeshComponent* Part,USceneComponent* Parent,UMaterialInterface* Material) const
        {
            Part->SetupAttachment(Parent);
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            Part->SetLightingChannels(true,true,false);
            // Neither the small utensils nor the changing water sections need
            // to dirty the apartment's virtual shadow maps every frame.
            Part->SetCastShadow(false);
            Part->SetMaterial(0,Material);
        }

        UProceduralMeshComponent* Skin(USceneComponent* Parent,UMaterialInterface* Material,
            const FShape& Shape=FShape()) const
        {
            auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
            Configure(Mesh,Parent,Material);
            if (Shape.Points.Num()) Shape.Write(Mesh);
            else Mesh->SetVisibility(false);
            Mesh->RegisterComponent();
            return Mesh;
        }

        UStaticMeshComponent* Part(USceneComponent* Parent,UStaticMesh* Shape,UMaterialInterface* Material,
            FVector P,FVector Size,FRotator R=FRotator::ZeroRotator) const
        {
            auto* Mesh=NewObject<UStaticMeshComponent>(Owner);
            Mesh->SetStaticMesh(Shape);
            Configure(Mesh,Parent,Material);
            Mesh->SetRelativeTransform(FTransform(R,P,Size/100.));
            Mesh->RegisterComponent();
            return Mesh;
        }
    };
}
