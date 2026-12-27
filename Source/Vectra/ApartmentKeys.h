#pragma once

#include "KitchenGeometry.h"
#include "MovingCartons.h"
#include "Components/TextRenderComponent.h"

namespace Vectra
{
    // Local +X is up the card, +Y is the reader's right. The paper stays
    // on the sealed plant carton when the caller lifts the keyring.
    struct FApartmentKeys
    {
        USceneComponent* Root=nullptr;
        USceneComponent* Packet=nullptr;

        FVector At() const
        {
            const auto& Plants=MovingCartons::Boxes[6];
            return FVector(Plants.X-3.,Plants.Y+3.,MovingCartons::BaseZ(6,0)+Plants.Height+.12);
        }

        void Show(bool Visible)
        {
            if(!IsValid(Root) || !IsValid(Packet)) return;
            if(Visible && !Root->GetVisibleFlag())
                Root->SetRelativeTransform(Packet->GetRelativeTransform());
            if(Root->GetVisibleFlag()!=Visible) Root->SetVisibility(Visible,true);
            if(Packet->GetVisibleFlag()!=Visible) Packet->SetVisibility(Visible,true);
        }

        void Build(AActor* Office,UMaterialInterface* Paint)
        {
            if(!Office || !Office->GetRootComponent() || !Paint || IsValid(Root)) return;
            using FSheet=KitchenGeometry::FShape;
            const KitchenGeometry::FBuilder Builder{Office,Paint,nullptr};
            Root=Builder.Group(At());
            Packet=Builder.Group(At());
            Packet->SetRelativeRotation(FRotator(0.,-40.,0.));
            Root->SetRelativeTransform(Packet->GetRelativeTransform());
            FSheet Brass,Nickel,Enamel,Inlay,Paper,Folder,Print;
            const FVector Ring(1.94,0.,0.);

            // Two overlapping turns of sprung wire. The ends stop at the top
            // of the ring, leaving the three attachment points uninterrupted.
            TArray<FVector> Wire;
            for(int32 I=0;I<=84;++I)
            {
                const double A=.19+I*.145;
                Wire.Add(Ring+FVector(1.72*FMath::Cos(A),1.72*FMath::Sin(A),.10+.004*I));
            }
            Nickel.Tube(Wire,.087,FVector::UpVector,8);

            // A hollow stamped bow and an extruded blade. Each station in
            // the cut profile has a real top, bottom, edge bevel and groove.
            const auto Key=[&](FSheet& Metal,double Angle,bool Small)
            {
                const int32 First=Metal.Points.Num();
                const FRotator Rotation(0.,Angle,0.);
                constexpr int32 Sides=32;
                for(int32 Row=0;Row<=8;++Row)
                {
                    const double Z[]={.02,.02,.055,.205,.24,.24,.205,.055,.02};
                    for(int32 I=0;I<=Sides;++I)
                    {
                        const double A=I*(2.*UE_DOUBLE_PI/Sides);
                        const FVector R(FMath::Cos(A),FMath::Sin(A),0.);
                        const double Facet=Small ? 1. : .924/FMath::Cos(FMath::Fmod(A,UE_DOUBLE_PI*.25)-UE_DOUBLE_PI*.125);
                        const bool Outer=Row>=1 && Row<=4;
                        const double Bevel=(Row==0 || Row==8 || Row==5) ? .039 : 0.;
                        const double Radius=Outer ? Facet*(Small ? 1.01 : 1.19)-((Row==1 || Row==4) ? .04 : 0.) : .336+Bevel;
                        const FVector P(Outer ? 2.22 : 1.72,0.,Z[Row]);
                        const FVector N=(Row==0 || Row==1 || Row==8) ? -FVector::UpVector :
                            (Row==4 || Row==5) ? FVector::UpVector : Outer ? R : -R;
                        Metal.Vertex(P+R*Radius,N,FVector::UpVector^R,I,Sides,Row);
                    }
                }
                // The offset rib catches a continuous highlight alongside
                // the individual bittings. The tips taper to a narrow flat.
                constexpr double Station[]={2.85,3.48,3.57,3.76,4.03,4.19,4.46,4.62,4.84,5.12,
                    5.31,5.57,5.84,6.09,6.41,6.58,6.87,7.18,7.49};
                constexpr double Tall[]={.62,.62,.45,.45,.22,.22,.46,.46,.11,.4,.4,.18,.42,.42,.14,.14,.45,.4,.05};
                constexpr double Short[]={.53,.53,.4,.4,.12,.12,.35,.21,.21,.4,.19,.19,.43,.43,.3,.12,.37,.31,.03};
                constexpr int32 Last=UE_ARRAY_COUNT(Station)-1;
                for(int32 I=0;I<=Last;++I)
                {
                    const double X=2.85+(Station[I]-2.85)*(Small ? .81 : 1.);
                    const double L=I==Last ? -.21 : Small ? -.36 : -.407;
                    const double H=Small ? Short[I] : Tall[I];
                    const FVector2D Section[]={{L,.062},{L+.045,.022},{H-.045,.022},{H,.064},
                        {H,.202},{H-.045,.238},{.002,.238},{-.05,.178},{-.12,.178},{-.163,.238},
                        {L+.035,.238},{L,.203},{L,.062}};
                    constexpr int32 Edge=UE_ARRAY_COUNT(Section)-1;
                    for(int32 J=0;J<=Edge;++J)
                    {
                        const FVector2D D=Section[(J+1)%Edge]-Section[(J+Edge-1)%Edge];
                        const FVector Normal=FVector(0.,D.Y,-D.X).GetSafeNormal();
                        Metal.Vertex({X,Section[J].X,Section[J].Y},Normal,{1.,0.,0.},J,Edge,I);
                    }
                    if(I==Last)
                    {
                        // Fan across the small end face. The groove runs out
                        // at the nose, below the two rounded shoulders.
                        const int32 Base=Metal.Points.Num();
                        Metal.Vertex({X,-.08,.10},{1.,0.,0.},{0.,1.,0.},0,1,0);
                        for(int32 J=0;J<=Edge;++J)
                        {
                            Metal.Vertex({X,Section[J].X,Section[J].Y},{1.,0.,0.},{0.,1.,0.},0,1,0);
                            if(J) Metal.Indices.Append({Base,Base+J+1,Base+J});
                        }
                    }
                }
                for(int32 I=0;I<(Small ? 2 : 3);++I)
                    Metal.Tube({{2.49+.15*I,-.39,.24},{2.49+.15*I,.39,.24}},.032);
                for(int32 I=First;I<Metal.Points.Num();++I)
                {
                    Metal.Points[I]=Ring+Rotation.RotateVector(Metal.Points[I]);
                    Metal.Normals[I]=Rotation.RotateVector(Metal.Normals[I]);
                    Metal.Tangents[I].TangentX=Rotation.RotateVector(Metal.Tangents[I].TangentX);
                }
            };
            Key(Brass,226.,false);
            Key(Nickel,134.,true);

            // Hard enamel tag with a turned eyelet and raised cream lettering.
            Enamel.Housing({-2.94,0.,.20},{5.16,3.38,.39},.68);
            Brass.Revolve({.22,0.,0.},{{.30,.02},{.51,.02},{.58,.09},{.58,.31},{.51,.38},
                {.30,.38},{.26,.34},{.26,.06},{.30,.02}},24);
            Enamel.Housing({-.40,0.,.18},{.54,.82,.31},.17);
            Inlay.Tube({{-.99,-1.10,.396},{-.99,1.10,.396}},.035);
            Inlay.Tube({{-4.90,-1.10,.396},{-4.90,1.10,.396}},.035);
            // Round stroke ends are part of the same inlay section.
            const auto Stroke=[&](std::initializer_list<FVector2D> Points)
            {
                TArray<FVector> Path;
                for(const FVector2D& P:Points) Path.Add({P.X,P.Y,.414});
                Inlay.Tube(Path,.115);
                Inlay.Bead(Path[0],.115,.115);
                Inlay.Bead(Path.Last(),.115,.115);
            };
            Stroke({{-2.04,-1.13},{-1.82,-.92},{-1.77,-.55},{-1.86,-.27},{-2.11,-.15},
                {-2.50,-.16},{-2.72,-.37},{-2.83,-.72}});
            Stroke({{-2.83,-.72},{-2.94,-.35},{-3.15,-.14},{-3.56,-.12},{-3.88,-.24},
                {-4.06,-.54},{-4.05,-.90},{-3.83,-1.15}});
            Stroke({{-4.05,.27},{-1.78,.27},{-1.78,.88},{-1.92,1.11},{-2.23,1.20},
                {-2.50,1.16},{-2.75,1.02},{-2.85,.79},{-2.85,.27}});
            Stroke({{-2.85,.79},{-2.96,1.10},{-3.25,1.24},{-3.65,1.23},{-3.94,1.08},
                {-4.05,.85},{-4.05,.27}});

            // An ivory welcome card in a dark green sleeve. These low relief
            // shapes sit above the old lid decal without touching the flaps.
            Folder.Housing({3.,0.,-.101},{18.74,20.55,.103},.27);
            Paper.Housing({3.47,0.,-.026},{17.25,19.73,.052},.19);
            Print.Housing({5.07,0.,.016},{.079,17.22,.027},.035);
            Print.Housing({10.95,0.,.016},{.083,17.22,.027},.035);

            const auto Install=[&](USceneComponent* Parent,const FSheet& Sheet,FLinearColor Tint,float Rough,float Metal)
            {
                auto* Mesh=Builder.Skin(Parent,Builder.Finish(Tint,Rough,Metal),Sheet);
                Mesh->SetVisibleInRayTracing(false);
            };
            Install(Root,Brass,{.83f,.474f,.138f},.31f,.73f);
            Install(Root,Nickel,{.64f,.695f,.73f},.28f,.69f);
            Install(Root,Enamel,{.023f,.345f,.133f},.32f,.05f);
            Install(Root,Inlay,{.99f,.92f,.705f},.39f,.06f);
            Install(Packet,Folder,{.019f,.104f,.073f},.69f,0.f);
            Install(Packet,Paper,{.89f,.82f,.656f},.84f,0.f);
            Install(Packet,Print,{.052f,.215f,.153f},.72f,0.f);
            const auto Letter=[&](double X,float Size,const TCHAR* Message)
            {
                auto* Line=NewObject<UTextRenderComponent>(Office);
                Line->SetupAttachment(Packet);
                Line->SetMobility(EComponentMobility::Movable);
                Line->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Line->SetCanEverAffectNavigation(false);
                Line->SetCastShadow(false);
                Line->SetRelativeLocationAndRotation({X,0.,.044},FRotator(90.,180.,0.));
                Line->SetHorizontalAlignment(EHTA_Center);
                Line->SetVerticalAlignment(EVRTA_TextCenter);
                Line->SetTextRenderColor(FColor(22,56,43));
                Line->SetText(FText::FromString(Message));
                Line->SetWorldSize(Size);
                const double Width=Line->GetTextLocalSize().Y;
                if(Width>17.4) Line->SetWorldSize(float(Size*17.4/Width));
                Line->RegisterComponent();
            };
            Letter(9.02,3.13f,TEXT("Welcome home"));
            Letter(6.96,1.37f,TEXT("CHERRY HILL FLATS    /    APT 3B"));
            Letter(5.80,1.02f,TEXT("Elkton, MD 21921"));
            Show(false);
        }
    };
}
