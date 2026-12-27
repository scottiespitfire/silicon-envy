#pragma once

#include "CoreMinimal.h"
#include "KitchenGeometry.h"
#include "MovingCartons.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace Vectra
{
    struct FMoveInBoxSpec
    {
        int32 Bit;
        const TCHAR* Name;
        const TCHAR* Label;
        FVector Pos; // Base-center in apartment cm.
        FVector Size; // Length(X), Width(Y), Height(Z) cm.
        float Yaw;
    };

    inline FMoveInBoxSpec CartonSpec(int32 I,const TCHAR* Name,const TCHAR* Label)
    {
        const auto& B=MovingCartons::Boxes[I];
        return {I,Name,Label,FVector(B.X,B.Y,MovingCartons::BaseZ(I,0)),
            FVector(B.Length,B.Width,B.Height),float(B.Yaw)};
    }
    inline const FMoveInBoxSpec MoveInBoxSpecs[7] = {
        CartonSpec(0,TEXT("Sofa & Throw"),TEXT("SOFA &\nTHROW")),
        CartonSpec(1,TEXT("TV, Console & Radio"),TEXT("TV + MEDIA\nRADIO")),
        CartonSpec(2,TEXT("Area Rug"),TEXT("AREA RUG")),
        CartonSpec(3,TEXT("Desk Chair"),TEXT("DESK\nCHAIR")),
        CartonSpec(4,TEXT("Lamps & Side Table"),TEXT("LAMPS +\nTABLE")),
        CartonSpec(5,TEXT("Art & Books"),TEXT("ART +\nBOOKS")),
        CartonSpec(6,TEXT("Houseplants"),TEXT("PLANTS")),
    };

    struct FMoveInProps
    {
        USceneComponent* Roots[7]{};
        USceneComponent* Flaps[7][2]{};
        USceneComponent* Seals[7]{};

        void Build(AActor* Office, UStaticMesh* Cube, UMaterialInterface* Paint)
        {
            if (!Office || !Office->GetRootComponent() || !Cube || !Paint) return;
            auto MakeMat = [&](FLinearColor Color, float Rough, float Detail)
            {
                auto* M = UMaterialInstanceDynamic::Create(Paint, Office);
                M->SetVectorParameterValue(TEXT("Color"), Color);
                M->SetScalarParameterValue(TEXT("Roughness"), Rough);
                M->SetScalarParameterValue(TEXT("Detail"), Detail);
                M->SetScalarParameterValue(TEXT("World"), 1.f);
                M->SetScalarParameterValue(TEXT("Grain"), 0.f);
                M->SetScalarParameterValue(TEXT("Metallic"), 0.f);
                M->SetScalarParameterValue(TEXT("Emission"), 0.f);
                return M;
            };
            // Different batches of kraft. The tape colour repeats on the address
            // panel, pairing soft goods, fragile items, desk gear and the plant.
            UMaterialInterface* const Kraft[]={
                MakeMat({.466f,.267f,.128f},.84f,.72f),
                MakeMat({.385f,.206f,.102f},.89f,.67f),
                MakeMat({.53f,.326f,.178f},.82f,.69f)};
            UMaterialInterface* const Seal[]={
                MakeMat({.22f,.089f,.036f},.40f,.20f),
                MakeMat({.047f,.162f,.188f},.38f,.18f),
                MakeMat({.23f,.195f,.124f},.45f,.18f),
                MakeMat({.102f,.278f,.073f},.41f,.25f)};
            auto* Sticker=MakeMat({.84f,.802f,.687f},.73f,.28f);
            auto* Print=MakeMat({.034f,.029f,.022f},.86f,.29f);
            const KitchenGeometry::FBuilder Builder{Office,Paint,nullptr};

            for (int32 I = 0; I < 7; ++I)
            {
                const auto& Spec = MoveInBoxSpecs[I];
                auto* Root = NewObject<USceneComponent>(Office);
                Root->SetupAttachment(Office->GetRootComponent());
                Root->SetMobility(EComponentMobility::Movable);
                Root->SetRelativeLocationAndRotation(Spec.Pos, FRotator(0.f, Spec.Yaw, 0.f));
                Root->RegisterComponent();
                Roots[I] = Root;

                const FVector S = Spec.Size;
                // Rounded folds and two distinct flaps. Keep the paper, ink and
                // tape below the support plane so stacked cartons sit flush.
                using FSheet=KitchenGeometry::FShape;
                FSheet Board,Tape,Paper,Ink,LidTape,LidPaper;
                const double X=S.X*.5,Y=S.Y*.5,H=S.Z;
                Board.Housing({0.,0.,(H-5.4)*.5},{S.X,S.Y,H-5.4},.44);
                // One patch per printed shape, all sharing a section. In-plane
                // axes are ordered so their cross product points out of the box.
                const auto Patch=[](FSheet& Layer,FVector Center,FVector Across,FVector Up)
                {
                    const FVector N=(Across^Up).GetSafeNormal(),T=Across.GetSafeNormal();
                    Layer.Vertex(Center-Across-Up,N,T,0,1,0);
                    Layer.Vertex(Center+Across-Up,N,T,1,1,0);
                    Layer.Vertex(Center-Across+Up,N,T,0,1,1);
                    Layer.Vertex(Center+Across+Up,N,T,1,1,1);
                };
                const FVector FX=FVector::ForwardVector,FY=FVector::RightVector,FZ=FVector::UpVector;
                // A shallow open collar with an inside return and a real lip.
                for(double Side:{-1.,1.})
                {
                    for(int32 Long=0;Long<2;++Long)
                    {
                        const FVector Normal=Side*(Long ? FY : FX);
                        const FVector Tangent=FZ^Normal;
                        const double Radius=Long ? Y : X,Span=Long ? X : Y;
                        Patch(Board,Normal*Radius+FZ*(H-3.02),Tangent*Span,FZ*2.58);
                        Patch(Board,Normal*(Radius-.43)+FZ*(H-3.02),Tangent*(-Span+.43),FZ*2.58);
                        Patch(Board,Normal*(Radius-.215)+FZ*(H-.44),Tangent*(Span-(Long ? .43 : 0.)),Normal*(-.215));
                    }
                    const int32 Leaf=Side<0. ? 0 : 1;
                    FSheet Flap;
                    Flap.Housing({0.,-Side*(Y*.5-.065),0.},{S.X-.10,Y-.13,.37},.16);
                    auto* Panel=Builder.Skin(Root,Kraft[I%3],Flap);
                    Panel->SetRelativeLocation({0.,Side*(Y-.05),H-.30});
                    Panel->SetVisibleInRayTracing(false);
                    Flaps[I][Leaf]=Panel;
                }
                // Creased protective paper just below the lid. A shallow
                // irregular grid has no separate component or update cost.
                for(int32 Row=0;Row<=6;++Row)
                    for(int32 Col=0;Col<=10;++Col)
                    {
                        const bool Rim=Row==0 || Row==6 || Col==0 || Col==10;
                        const double Ripple=FMath::Sin(2.3*Col+1.72*Row+I);
                        // Nest the exposed article in a low central pocket. The
                        // taller, uneven outside folds still cover its edges.
                        const bool Pocket=Row>=2 && Row<=4 && Col>=2 && Col<=8;
                        const double Lift=Rim ? -5.24 : Pocket ? -5.04+.17*Ripple :
                            -3.03+.84*Ripple+.65*FMath::Cos(Col*4.1-Row);
                        const FVector P((X-.44)*(Col*.2-1.),(Y-.44)*(Row/3.-1.),H+Lift);
                        const FVector N=FVector(.35*Ripple,.22*FMath::Sin(1.94*Col+Row),1.).GetSafeNormal();
                        Paper.Vertex(P,N,(FY^N).GetSafeNormal(),Col,10,Row);
                    }
                // One glimpse of each packed set. Reuse the four existing
                // finishes and leave at least 5 mm under the closed lid.
                const FVector Bed(0.,0.,H-5.12);
                if(I==6)
                {
                    // A folded nursery sleeve flares around the basil. The
                    // inner return is visible between the two pairs of leaves.
                    constexpr int32 Pleats=24;
                    for(int32 Row=0;Row<4;++Row)
                        for(int32 J=0;J<=Pleats;++J)
                        {
                            const double A=J*(2.*UE_DOUBLE_PI/Pleats);
                            const FVector R(FMath::Cos(A),FMath::Sin(A),0.);
                            const double Fold=J%2 ? .46 : -.24;
                            const double Lip=2.82+.56*FMath::Cos(A*3.)+Fold;
                            const bool High=Row==1 || Row==2;
                            const double Radius=(High ? 7.15+Fold : 5.36)-(Row>=2 ? .14 : 0.);
                            const FVector N=Row==1 || Row==2 ? (R*(Row==1 ? 1. : -1.)+FZ).GetSafeNormal() :
                                (Row ? -R : R);
                            Board.Vertex(Bed+R*Radius+FZ*(High ? Lip : 0.),N,FZ^R,J,Pleats,Row);
                        }
                    Ink.Revolve(Bed,{{5.55,.02},{5.64,.69},{0.,.69}},24);
                    Tape.Revolve(Bed,{{.32,.5},{.23,3.25},{0.,3.37}},10);
                    for(int32 J=0;J<6;++J)
                    {
                        const double A=.36+J*UE_DOUBLE_PI+(J/2)*1.43;
                        const FVector R(FMath::Cos(A),FMath::Sin(A),0.),Across=FZ^R;
                        const double Reach=6.98-(J/2)*1.37-.25*(J%2);
                        // The slight dip at the midrib catches a second
                        // highlight on each side of the curved blade.
                        for(int32 Row=0;Row<=8;++Row)
                        {
                            const double T=Row/8.,Bow=FMath::Sin(T*UE_DOUBLE_PI);
                            for(int32 K=0;K<=4;++K)
                            {
                                const double U=(2-K)*.5;
                                const double Lift=1.04+(J/2)*.74+T*(2.77-.70*(J/2))+
                                    Bow*(.71-.27*FMath::Abs(U*U-.25));
                                const FVector P=Bed+R*(Reach*T)+Across*(.25*Bow+U*(.035+Reach*.29*Bow))+FZ*Lift;
                                const FVector N=(FZ+Across*(U*.65)+R*(T*.8-.74)).GetSafeNormal();
                                // Rows advance radially, columns run back
                                // across the blade so the green faces up.
                                Tape.Vertex(P,N,-Across,K,4,Row);
                            }
                        }
                    }
                }
                else if(I==3)
                {
                    // Twin detached casters, each resting on its inner wheel.
                    for(double Side:{-1.,1.})
                    {
                        const FVector P=Bed+FX*(Side*5.8)-FY*1.34;
                        Ink.Revolve(P,{{2.48,.02},{2.84,.26},{2.84,1.25},{2.56,1.56},
                            {1.41,1.56},{1.41,2.02},{2.56,2.02},{2.84,2.26},{2.84,3.49},
                            {2.56,3.78},{1.91,3.78},{1.76,3.54},{0.,3.54}},24);
                        Tape.Revolve(P,{{.98,3.53},{.92,3.76},{0.,3.76}},16);
                        Paper.Revolve(P,{{.42,3.73},{.37,3.86},{0.,3.86}},10);
                        const FVector Axle=P+FVector(-Side*1.43,2.91,1.81);
                        Ink.Tube({P+FZ*1.81,Axle,Axle+FY*1.47},.86,FX,10);
                        Paper.Tube({Axle+FY*1.26,Axle+FY*4.14},.47,FX,10);
                    }
                }
                else if(I==5)
                {
                    // Colour-blocked cloth spines with paired bands and a
                    // small publisher's lozenge at the foot of each volume.
                    for(int32 J=0;J<3;++J)
                    {
                        const FVector P=Bed+FVector(1.1*(J-1),3.76*(J-1),1.72-.13*J);
                        FSheet& Cover=J==0 ? Ink : J==1 ? Tape : Board;
                        Cover.Housing(P,{23.-J,3.61,3.93},.51);
                        for(double Side:{-1.,1.})
                            for(int32 K=0;K<2;++K)
                                Patch(Paper,P+FX*(Side*(9.46-J*.5-K*.46))+FZ*1.99,FX*.093,FY*1.54);
                        Patch(Paper,P+FX*6.91+FZ*1.99,(FX+FY)*.38,(FY-FX)*.38);
                        for(int32 K=0;K<3;++K)
                            Patch(Paper,P-FX*(1.2+K*.29)+FY*((K-1)*.53)+FZ*1.99,FX*(3.59-.65*K),FY*.115);
                    }
                }
                else if(I==0 || I==2)
                {
                    // Patterned folded throw or a bound carpet roll.
                    const bool Roll=I==2;
                    const double Length=Roll ? X*.73 : X*.57;
                    for(int32 Row=0;Row<=12;++Row)
                    {
                        const double A=(Row-6)*UE_DOUBLE_PI/12.;
                        const double V=(Roll ? 4.79 : 9.34)*FMath::Sin(A);
                        const double Lift=.12+3.8*FMath::Cos(A);
                        for(int32 J=0;J<=12;++J)
                        {
                            const double U=(J-6)*Length/6.;
                            const FVector N=FZ*FMath::Cos(A)+FY*FMath::Sin(A);
                            Board.Vertex(Bed+FVector(U,V,Lift+.15*FMath::Sin(J*2.31)),N,FX,J,12,Row);
                        }
                    }
                    for(double End:{-1.,1.})
                        for(int32 J=0;J<2;++J)
                        {
                            FSheet& Band=J ? Paper : Tape;
                            for(int32 Row=0;Row<=12;++Row)
                            {
                                const double A=(Row-6)*UE_DOUBLE_PI/12.;
                                for(int32 K=0;K<2;++K)
                                {
                                    const FVector N=FZ*FMath::Cos(A)+FY*FMath::Sin(A);
                                    const FVector P(End*(Length*.72+1.52*J)+(K-.5)*(J ? .55 : 1.68),
                                        (Roll ? 4.87 : 9.42)*FMath::Sin(A),.32+3.8*FMath::Cos(A));
                                    Band.Vertex(Bed+P,N,FX,K,1,Row);
                                }
                            }
                        }
                }
                else if(I==1)
                {
                    // Remote packed face up, with a ring of navigation keys.
                    Ink.Housing(Bed+FZ*1.47,{16.4,5.34,3.26},.84);
                    const FVector Dial=Bed+FVector(-3.38,0.,3.08);
                    Tape.Revolve(Dial,{{1.94,0.},{1.83,.28},{1.06,.28},{.96,0.}},24);
                    Paper.Revolve(Dial,{{.74,0.},{.69,.23},{0.,.23}},14);
                    for(int32 J=0;J<12;++J)
                        Paper.Revolve(Bed+FVector(.15+1.72*(J/3),1.25*(J%3-1),3.08),
                            {{.41,0.},{.36,.18},{0.,.18}},8);
                }
                else if(I==4)
                {
                    // A shade lying rim-up with the spider and socket nested
                    // in its centre. Radial facets read even from standing.
                    for(int32 Row=0;Row<3;++Row)
                        for(int32 J=0;J<=40;++J)
                        {
                            const double A=J*(2.*UE_DOUBLE_PI/40.);
                            const FVector R(FMath::Cos(A),FMath::Sin(A),0.);
                            const double Radius=(Row==0 ? 5.31 : Row==1 ? 8.07 : 7.72)+(J%2)*.29;
                            const FVector N=Row==0 ? (R-FZ*.74).GetSafeNormal() : FZ;
                            Tape.Vertex(Bed+R*Radius+FZ*(Row ? 3.58 : .15),N,FZ^R,J,40,Row);
                            if(Row<2)
                                Paper.Vertex(Bed+R*((Row ? 5.19 : 7.72)+(J%2)*.29)+FZ*(Row ? .18 : 3.58),
                                    (FZ*.74-R).GetSafeNormal(),FZ^R,J,40,Row);
                        }
                    Ink.Revolve(Bed,{{1.29,.02},{1.29,2.94},{.74,2.94},{.74,1.43},{0.,1.43}},16);
                    for(int32 J=0;J<3;++J)
                    {
                        const double A=J*(2.*UE_DOUBLE_PI/3.);
                        const FVector R(FMath::Cos(A),FMath::Sin(A),0.);
                        Ink.Tube({Bed+R*1.21+FZ*2.51,Bed+R*7.95+FZ*3.39},.095,FZ,6);
                    }
                }
                const double Offset=(I%3-1)*.37;
                for(double Side:{-1.,1.})
                    Patch(LidTape,{0.,Side*(1.28+Side*Offset*.5),H-.084},FX*(X+.032),FY*(1.2+Side*Offset*.5));
                for(double Side:{-1.,1.})
                {
                    const double Drop=5.8+((Spec.Bit+1)%3)+Side*.47;
                    Patch(Tape,{Side*(X+.032),Offset,H-.44-Drop*.5},FY*(Side*2.48),FZ*(Drop*.5));
                    Patch(LidTape,{Side*(X+.032),Offset,H-.262},FY*(Side*2.48),FZ*.178);
                    // Dark compressed fold line at the base, also visible in a stack.
                    Patch(Ink,{Side*(X+.021),0.,.54},FY*(Side*(Y-.57)),FZ*.067);
                    Patch(Ink,{0.,Side*(Y+.021),.54},FX*(-Side*(X-.57)),FZ*.067);
                }
                // Face the room from each group. The rug presents its long
                // edge to the walking path, as do the chair and plant.
                const double Facing=I==2 ? -90. : (I==3 || I==6) ? 90. : 0.;
                const double HalfWidth=Facing==0. ? Y : X;
                const double HalfDepth=Facing==0. ? X : Y;
                const FVector Out=FRotator(0.,Facing,0.).Vector();
                const FVector Along=FZ^Out;
                const bool DoubleLine=FCString::Strchr(Spec.Label,TEXT('\n'))!=nullptr;
                const double W=FMath::Min(I==2 ? 36. : 31.,2.*HalfWidth-4.4);
                const double LabelH=DoubleLine ? 14.8 : 9.8;
                const double CenterZ=H*.44;
                // Soft die-cut handholds on both unlabelled faces. A rolled
                // lip picks up the light without another material or actor.
                if(H>=26.)
                {
                    for(double Side:{-1.,1.})
                    {
                        const FVector P=Along*(Side*(HalfWidth+.075))+FZ*(H*.7);
                        const FVector U=Out*(-Side);
                        Patch(Tape,P,U*5.71,FZ*1.6);
                        const FVector Slot=P+Along*(Side*.017)+FZ*.10;
                        Patch(Ink,Slot,U*4.14,FZ*1.27);
                        for(double End:{-1.,1.})
                            for(int32 J=0;J<6;++J)
                            {
                                const double A=(J-3)*(UE_DOUBLE_PI/6.);
                                const double B=A+UE_DOUBLE_PI/6.;
                                const FVector Start=Slot+U*(End*4.14);
                                const FVector A0=Start+U*(End*1.27*FMath::Cos(A))+FZ*(1.27*FMath::Sin(A));
                                const FVector A1=Start+U*(End*1.27*FMath::Cos(B))+FZ*(1.27*FMath::Sin(B));
                                const FVector N=Along*Side;
                                const int32 Base=Ink.Points.Num();
                                Ink.Vertex(Start,N,U,0,2,0);
                                Ink.Vertex(End>0. ? A0 : A1,N,U,1,2,0);
                                Ink.Vertex(End>0. ? A1 : A0,N,U,2,2,0);
                                Ink.Indices.Append({Base,Base+2,Base+1});
                            }
                    }
                }
                constexpr int32 Group[]={0,1,0,2,1,1,3};
                const auto Section=[](UProceduralMeshComponent* Mesh,int32 Index,const FSheet& Part,UMaterialInterface* Mat)
                {
                    Mesh->SetMaterial(Index,Mat);
                    Mesh->CreateMeshSection(Index,Part.Points,Part.Indices,Part.Normals,Part.UV,
                        TArray<FColor>(),Part.Tangents,false);
                };
                auto* Strip=NewObject<UProceduralMeshComponent>(Office);
                Builder.Configure(Strip,Root,Seal[Group[I]]);
                Strip->SetVisibleInRayTracing(false);
                Seals[I]=Strip;
                for(int32 Lid=0;Lid<2;++Lid)
                {
                    const FVector Normal=Lid ? FZ : Out;
                    const FVector Up=Lid ? -Out : FZ;
                    const FVector Center=Lid ? FZ*(H-.043)+Out*(HalfDepth*.26) :
                        Out*(HalfDepth+.060)+FZ*CenterZ;
                    FSheet& Stock=Lid ? LidPaper : Paper;
                    Patch(Stock,Center,Along*(W*.5),Up*(LabelH*.5));
                    Patch(Lid ? LidTape : Tape,Center+Normal*.018+Up*(LabelH*.5-.62),Along*(W*.5),Up*.62);
                    // Two short parcel register bars on the coloured header.
                    for(int32 J=0;J<2;++J)
                        Patch(Stock,Center+Normal*.032+Up*(LabelH*.5-.62)+Along*(W*.5-1.14-J*.72),
                            Along*.19,Up*.32);
                    if(Lid)
                    {
                        Section(Strip,0,LidTape,Seal[Group[I]]);
                        Section(Strip,1,LidPaper,Sticker);
                        Strip->RegisterComponent();
                    }
                    auto* Text=NewObject<UTextRenderComponent>(Office);
                    Text->SetupAttachment(Lid ? Strip : Root);
                    Text->SetMobility(EComponentMobility::Movable);
                    Text->SetRelativeLocationAndRotation(Center+Normal*.041-Up*.59,FRotator(Lid ? 90. : 0.,Facing,0.));
                    Text->SetHorizontalAlignment(EHTA_Center);
                    Text->SetVerticalAlignment(EVRTA_TextCenter);
                    Text->SetTextRenderColor(FColor(22,25,24));
                    Text->SetWorldSize(7.2f);
                    Text->SetCastShadow(false);
                    Text->SetCanEverAffectNavigation(false);
                    Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Text->SetText(FText::FromString(Spec.Label));
                    const FVector Span=Text->GetTextLocalSize();
                    const double Fit=FMath::Min((W-2.)/FMath::Max(1.,Span.Y),(LabelH-2.4)/FMath::Max(1.,Span.Z));
                    Text->SetWorldSize(float(7.2*FMath::Min(1.,Fit)));
                    Text->RegisterComponent();
                }
                // Shadow only the stock. Combine decals and folds into three
                // non-shadow sections, independent of the number of stamps.
                auto* Shell=Builder.Skin(Root,Kraft[I%3],Board);
                Shell->SetCastShadow(true);
                auto* DetailMesh=NewObject<UProceduralMeshComponent>(Office);
                Builder.Configure(DetailMesh,Root,Seal[Group[I]]);
                DetailMesh->SetVisibleInRayTracing(false);
                Section(DetailMesh,0,Tape,Seal[Group[I]]);
                Section(DetailMesh,1,Ink,Print);
                Section(DetailMesh,2,Paper,Sticker);
                DetailMesh->RegisterComponent();
            }
        }

        // The caller owns timing. Returning to zero restores an intact seal
        // even if Sync has temporarily hidden the whole stack.
        void Open(int32 Index,float Progress) const
        {
            if(Index<0 || Index>=7 || !IsValid(Seals[Index])) return;
            const float T=FMath::Clamp(Progress,0.f,1.f);
            Seals[Index]->SetHiddenInGame(T>.001f,true);
            for(int32 Side=0;Side<2;++Side)
            {
                const float Phase=FMath::Clamp((T-.09f*Side)/.91f,0.f,1.f);
                const float Angle=Phase*Phase*(3.f-2.f*Phase)*(Side ? 78.f : -82.f);
                if(IsValid(Flaps[Index][Side]))
                    Flaps[Index][Side]->SetRelativeRotation(FRotator(0.,0.,Angle));
            }
        }

        void Sync(uint8 Bits) const
        {
            for(int32 I=0;I<7;++I)
                if(IsValid(Roots[I]))
                {
                    Open(I,0.f);
                    const auto& B=MovingCartons::Boxes[I];
                    Roots[I]->SetRelativeLocation(FVector(B.X,B.Y,MovingCartons::BaseZ(I,Bits)));
                    Roots[I]->SetVisibility(MovingCartons::Packed(I,Bits),true);
                }
        }

        int32 Aim(FVector Eye,FVector Dir,uint8 Bits) const
        {
            return MovingCartons::Pick(Bits,Eye.X,Eye.Y,Eye.Z,Dir.X,Dir.Y,Dir.Z);
        }
    };
}
