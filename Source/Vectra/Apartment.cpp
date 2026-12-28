#include "Apartment.h"
#include "BotanicalLeaves.h"
#include "HouseplantShape.h"
#include "Kitchen.h"
#include "ApartmentProps.h"
#include "InteriorJoinery.h"
#include "CoreMinimal.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace HomeInterior
{
    using FParts=UInstancedStaticMeshComponent;

    static UMaterialInstanceDynamic* Dye(UObject* Outer,UMaterialInterface* Paint,FLinearColor Color,float Grain,float Glow)
    {
        auto* M=UMaterialInstanceDynamic::Create(Paint,Outer);
        M->SetVectorParameterValue(TEXT("Color"),Color);
        M->SetScalarParameterValue(TEXT("Roughness"),Grain<0.f ? .88f : .55f);
        M->SetScalarParameterValue(TEXT("Detail"),Grain<0.f ? 1.f : .45f);
        M->SetScalarParameterValue(TEXT("Grain"),FMath::Max(Grain,0.f));
        M->SetScalarParameterValue(TEXT("Fabric"),Grain<0.f ? 1.f : 0.f);
        M->SetScalarParameterValue(TEXT("World"),Grain!=0.f ? 1.f : 0.f);
        M->SetScalarParameterValue(TEXT("Metallic"),0.f);
        M->SetScalarParameterValue(TEXT("Emission"),Glow);
        return M;
    }

    // Filter-local right hand. The pads meet the fixed cork section, so even
    // the last draw leaves the paper and ember clear of both fingertips.
    static void BreakGrip(AActor* Owner,UMaterialInterface* Paint)
    {
        struct FSection { FVector At; double Width,Height; };
        KitchenGeometry::FShape Skin,Nail;
        auto Sweep=[](KitchenGeometry::FShape& Shape,std::initializer_list<FSection> Rows)
        {
            constexpr int32 Sides=18;
            const int32 Last=int32(Rows.size())-1;
            const FSection* Row=Rows.begin();
            FVector Axis=FVector::RightVector,Wide=FVector::ForwardVector;
            for(int32 I=0;I<=Last;++I)
            {
                const auto& A=Row[FMath::Max(0,I-1)];
                const auto& B=Row[FMath::Min(Last,I+1)];
                const FVector Delta=B.At-A.At;
                const FVector Next=Delta.GetSafeNormal();
                Wide=FQuat::FindBetweenNormals(Axis,Next).RotateVector(Wide);
                Axis=Next;
                const FVector Across=Axis^Wide;
                for(int32 J=0;J<=Sides;++J)
                {
                    const double Angle=J*2.*UE_DOUBLE_PI/Sides;
                    const double C=FMath::Cos(Angle),S=FMath::Sin(Angle);
                    const FVector Rim=Wide*(C*Row[I].Width)+Across*(S*Row[I].Height);
                    const double Slope=(C*C*(B.Width-A.Width)+S*S*(B.Height-A.Height))/Delta.Size();
                    const FVector N=((Wide*(C*Row[I].Height)+Across*(S*Row[I].Width)).GetSafeNormal()
                        -Axis*Slope).GetSafeNormal();
                    Shape.Vertex(Row[I].At+Rim,N,Axis^N,J,Sides,I);
                }
            }
        };
        // Index over the filter. The small return at the distal joint also
        // breaks up the highlight on the bent knuckle.
        Sweep(Skin,{{{-3.94,-1.37,.9},.01,.01},{{-3.91,-1.23,.96},.44,.4},
            {{-3.85,-.89,1.05},.7,.61},{{-3.84,-.28,1.105},.81,.75},
            {{-3.85,.32,1.12},.805,.766},{{-3.84,.94,1.25},.75,.7},
            {{-3.8,1.11,1.28},.79,.75},{{-3.78,1.29,1.32},.82,.77},
            {{-3.58,2.96,1.37},.81,.78},{{-3.54,3.49,1.3},.91,.86},
            {{-3.51,3.87,1.19},.89,.85},{{-3.42,5.61,.47},.91,.88},
            {{-3.53,7.62,-.68},1.06,.94},{{-3.62,8.64,-1.72},.04,.04}});
        // Opposing thumb pad and the shallow nail bed facing the player.
        Sweep(Skin,{{{-3.99,-1.39,-1.28},.01,.01},{{-3.99,-1.17,-1.23},.54,.48},
            {{-4.01,-.71,-1.21},.86,.79},{{-4.07,-.13,-1.255},.956,.93},
            {{-4.24,.69,-1.41},.95,.94},{{-4.72,1.57,-1.79},.91,.89},
            {{-4.8,1.89,-1.93},1.03,.986},{{-4.92,2.18,-2.11},.983,.97},
            {{-5.3,3.93,-3.29},1.06,1.13},{{-5.43,5.93,-4.29},1.39,1.56},
            {{-5.19,7.33,-4.89},1.49,1.74},{{-4.7,10.51,-5.3},.04,.04}});
        Sweep(Nail,{{{-4.55,-1.17,-1.18},.01,.03},{{-4.73,-.95,-1.19},.12,.43},
            {{-4.89,-.56,-1.22},.15,.57},{{-5.04,.04,-1.29},.15,.615},
            {{-5.13,.44,-1.37},.13,.56},{{-5.18,.65,-1.42},.077,.4},
            {{-5.19,.74,-1.45},.01,.07}});
        // Middle, ring and little finger curl into the palm behind the pinch.
        for(int32 I=0;I<3;++I)
        {
            const double Z=-2.07-1.58*I;
            const double Y=I*.56;
            const double R=.86-.071*I;
            Sweep(Skin,{{{-4.87,4.67+Y,Z-.89},.04,.04},{{-4.54,4.13+Y,Z-1.01},R*.86,R*.86},
                {{-3.61,3.23+Y,Z-.85},R*.92,R*.91},{{-2.79,3.14+Y,Z-.61},R,R},
                {{-2.19,3.43+Y,Z-.4},R,R},{{-1.9,4.31+Y,Z-.13},R,R},
                {{-2.02,5.07+Y,Z},R*1.08,R*1.04},{{-2.44,6.31+Y,Z},R,R},
                {{-3.17,7.86+Y,Z-.09},R*1.22,R*1.16},{{-3.55,9.27+Y,Z-.27},.01,.01}});
        }
        Sweep(Skin,{{{-3.59,6.11,-3.38},.13,.16},{{-3.58,6.92,-3.07},1.13,2.84},
            {{-3.74,7.75,-2.99},1.57,3.53},{{-3.94,9.52,-3.55},1.96,3.78},
            {{-4.06,11.21,-4.38},2.07,3.56},{{-4.16,12.84,-5.37},1.94,3.21},
            {{-4.43,14.36,-6.74},1.87,2.81},{{-4.55,14.77,-7.12},1.99,2.85},
            {{-4.87,16.14,-8.6},2.09,2.83},{{-6.84,23.,-18.},2.89,3.51},
            {{-9.22,26.8,-27.4},3.64,4.15},{{-12.,28.,-42.},3.38,3.62}});
        KitchenGeometry::FBuilder Maker{Owner,Paint,nullptr};
        auto Add=[&](const KitchenGeometry::FShape& Shape,FLinearColor Tone,float Rough,float Slot)
        {
            auto* Mat=Dye(Owner,Paint,Tone,0.f,0.f);
            Mat->SetScalarParameterValue(TEXT("SurfaceSlot"),Slot);
            Mat->SetScalarParameterValue(TEXT("Roughness"),Rough);
            Mat->SetScalarParameterValue(TEXT("Detail"),.085f);
            auto* Mesh=Maker.Skin(Owner->GetRootComponent(),Mat,Shape);
            Mesh->SetLightingChannels(false,false,true);
        };
        Add(Skin,{.515f,.216f,.112f},.49f,11.f);
        Add(Nail,{.61f,.321f,.213f},.32f,0.f);
    }

    // Each fabric section shares a material and a single draw across the room.
    struct FCloth
    {
        TArray<FVector> Points,Normals;
        TArray<FVector2D> UV;
        TArray<FProcMeshTangent> Tangents;
        TArray<int32> Indices;

        void Vertex(FVector Point,FVector Normal,FVector U,double S,double T)
        {
            Points.Add(Point);
            Normals.Add(Normal);
            UV.Emplace(S,T);
            Tangents.Emplace(FVector::VectorPlaneProject(U,Normal).GetSafeNormal(),false);
        }

        void Quad(int32 ID,int32 Row)
        {
            Indices.Append({ID,ID+Row,ID+1,ID+1,ID+Row,ID+Row+1});
        }

        // A rounded seam around a soft, gently crowned face. Bias vertices
        // toward the seams so the silhouette stays smooth in close-up.
        void Pad(FVector P,FVector Size,double Radius,FRotator Angle=FRotator::ZeroRotator,double Crown=.7)
        {
            const auto Rot=Angle.Quaternion();
            const FVector Half=Size*.5;
            const FVector Core=Half-FVector(Radius);
            constexpr int32 N=24;
            for (int32 K=0;K<6;++K)
            {
                const int32 Axis=K%3;
                FVector H(0.),U(0.),V(0.);
                H[Axis]=K<3 ? 1. : -1.;
                U[(Axis+1)%3]=1.;
                V=H^U;
                for (int32 J=0;J<=N;++J)
                for (int32 I=0;I<=N;++I)
                {
                    const double S=FMath::Sin(UE_DOUBLE_PI*(I/double(N)-.5));
                    const double T=FMath::Sin(UE_DOUBLE_PI*(J/double(N)-.5));
                    const FVector Box=(H+U*S+V*T)*Half;
                    const FVector Anchor=Box.BoundToBox(-Core,Core);
                    const FVector Out=(Box-Anchor).GetSafeNormal();
                    // Pinched creases spread in from the edge seam. Give every
                    // cushion a distinct shape and match the shading to its folds.
                    const auto Height=[&](double A,double B){
                        const double Edge=FMath::Max(FMath::Abs(A),FMath::Abs(B));
                        const double Pleat=FMath::Sin(19.*A+4.*B+.34*P.Y)+.53*FMath::Sin(28.*B-6.*A+.5*P.Z);
                        const double End=FMath::Max(0.,(1.-A*A)*(1.-B*B));
                        const double Pull=FMath::Exp(-FMath::Square((A-.32)*4.)-FMath::Square((B+.42)*6.));
                        // Sewn-in pulls only affect the front of each sofa
                        // back. Match the normal derivative to the depression.
                        double Gather=0.;
                        if(K==0 && Half.X<10. && Half.Y>25. && Half.Z>22.)
                        {
                            const double DX=FMath::Abs(A)-.41;
                            const double DY=B-.13-.065*A;
                            const double R=DX*DX+DY*DY;
                            Gather=2.65*FMath::Exp(-R*28.)+.26*FMath::Cos(29.*DX+12.*DY)*FMath::Exp(-R*9.);
                        }
                        return Crown*FMath::Pow(End,1.38)*
                            (1.+.092*FMath::Sin(5.*A+3.*B)+.71*Edge*Edge*Edge*Pleat-.21*Pull-Gather);
                    };
                    const double Bulge=Height(S,T);
                    const FVector Normal=(Out-U*((Height(S+.01,T)-Height(S-.01,T))/(.02*FMath::Abs(Half|U)))
                        -V*((Height(S,T+.01)-Height(S,T-.01))/(.02*FMath::Abs(Half|V)))).GetSafeNormal();
                    if (I<N && J<N) Quad(Points.Num(),N+1);
                    Vertex(P+Rot.RotateVector(Anchor+Out*Radius+H*Bulge),Rot.RotateVector(Normal),
                        Rot.RotateVector(U),(Box|U)/40.,(Box|V)/40.);
                }
            }
        }

        // Throw folded lengthwise over the arm, one corner trailing onto
        // the seat. The selvage and fringe follow the same deformed mesh.
        void Throw(InteriorJoinery::FSurface& Tassel)
        {
            const auto Sample=[](double U,double V){
                // Fit the cloth to the arm's 4 cm corner and crowned upholstery.
                // Keep folds shallow where the fabric is pulled over the arm.
                const double Slack=FMath::Clamp((30.-V)/18.,0.,1.);
                const double Ripple=(.42+.44*Slack)*FMath::Sin(14.*U+V*.13)+.22*FMath::Sin(26.*U-.19*V);
                const double Seat=FMath::SmoothStep(56.,63.,V);
                const double X=-392.+U*29.+FMath::Sin(V*.16+U*1.3)+Seat*3.2*(1.-U);
                const double Corner=FMath::Clamp((V-31.)/6.,0.,1.)*.5*UE_DOUBLE_PI;
                const double Roll=FMath::Clamp((V-41.)/6.,0.,1.)*.5*UE_DOUBLE_PI;
                const double Tail=FMath::Max(0.,V-47.);
                const double Turn=FMath::Clamp((V-57.)/6.,0.,1.)*.5*UE_DOUBLE_PI;
                const double Y=-73.8+5.8*(1.-FMath::Cos(Corner))+FMath::Clamp(V-37.,0.,4.)+
                    5.8*FMath::Sin(Roll)+.12*Tail+2.4*(1.-FMath::Cos(Turn))+
                    FMath::Max(0.,V-63.)*(.21+.82*U*U)-.45*Slack;
                const double Z=26.65+FMath::Min(31.,V)+5.8*FMath::Sin(Corner)-
                    5.8*(1.-FMath::Cos(Roll))-FMath::Min(10.,Tail)-1.48*FMath::Sin(Turn)+.19*FMath::Sin(X*.35);
                const double Arc=Corner+Roll;
                // Ease the trailing corner onto the crown of the left seat.
                // Keep the short end tucked beside the loose pillow.
                const double ClothY=Y-Ripple*FMath::Cos(Arc);
                const double Cushion=FMath::Max(0.,(1.-FMath::Square((X+381.5)/25.5))*
                    (1.-FMath::Square((ClothY+29.8)/29.5)));
                const double Contact=45.14+.7*FMath::Pow(Cushion,1.38)+.14*Ripple;
                return FVector(X,ClothY,FMath::Lerp(Z+Ripple*FMath::Sin(Arc),Contact,Seat));
            };
            constexpr int32 Columns=35,Rows=76;
            for(int J=0;J<=Rows;++J)
            for(int I=0;I<=Columns;++I)
            {
                const double U=I/double(Columns),V=J;
                const FVector A=(Sample(U+.001,V)-Sample(U-.001,V)).GetSafeNormal();
                const FVector B=(Sample(U,V+.01)-Sample(U,V-.01)).GetSafeNormal();
                if(I<Columns && J<Rows)
                {
                    const int32 A0=Points.Num(),B0=A0+Columns+1;
                    Quad(A0,Columns+1);
                    Indices.Append({A0,A0+1,B0,A0+1,B0+1,B0});
                }
                Vertex(Sample(U,V),(A^B).GetSafeNormal(),A,U,V/32.);
                if(J==0)
                {
                    const FVector Edge=Sample(U,0.);
                    Tassel.Tube({Edge,Edge+FVector(.25,-.3,-1.4),Edge+FVector(.55*FMath::Sin(I*2.),0.,-4.-.5*(I%3))},
                        .21,FVector::ForwardVector,5);
                }
            }
            for(double V:{3.,4.1,7.})
            {
                TArray<FVector> Line;
                for(int I=0;I<=Columns;++I)
                    Line.Add(Sample(I/double(Columns),V)-FVector(0.,.14,0.));
                Tassel.Tube(Line,.24,FVector::UpVector,6);
            }
            for(double V:{72.7,75.8})
            {
                TArray<FVector> Binding;
                for(int I=0;I<=Columns;++I)
                    Binding.Add(Sample(I/double(Columns),V)+FVector(0.,0.,.08));
                Tassel.Tube(Binding,.15,FVector::UpVector,6);
            }
        }

        // Continuous quilt from the wall edge across the mattress, around
        // the rolled shoulder and down to a naturally uneven free hem.
        void Cover(double Start,double Width,double Height,double Drop,double Offset,bool Quilted,
                   InteriorJoinery::FSurface& Hem)
        {
            constexpr int32 Across=72;
            const int32 Rows=Quilted ? 130 : 44;
            const auto Sample=[&](double S,double T){
                const double Y=Start+T*Width, D=FMath::Max(0.,S-60.)/12.;
                const double X=-426.+FMath::Min(S,54.)*1.316+Offset;
                const double A=FMath::Clamp((S-54.)/6.,0.,1.)*.5*UE_DOUBLE_PI;
                const double Flute=FMath::Sin(Y*.31+.09*S)+.52*FMath::Cos(.51*Y-.15*S);
                const double Billow=1.2*FMath::Sin(.08*Y+.063*S)+.74*Flute;
                const double Lines=Quilted ? .53*FMath::Pow(.5+.5*FMath::Cos(T*16.*UE_DOUBLE_PI),7.)+
                    .42*FMath::Pow(.5+.5*FMath::Cos(S*UE_DOUBLE_PI/7.),7.) : 0.;
                const double EdgeDistance=FMath::Min(T,1.-T)*Width;
                const double Rolled=.42*FMath::Exp(-FMath::Square(EdgeDistance-1.));
                const double Tension=1.3*FMath::Cos(Y*.132+S*.081)*FMath::Sin(T*UE_DOUBLE_PI);
                const double Rise=Billow*.58-Lines+Rolled+Tension;
                return FVector(X+(4.+Rise)*FMath::Sin(A)+D*.95*Flute,
                    Y+.68*FMath::Sin(S*.26+T*3.),
                    Height-4.+(4.+Rise)*FMath::Cos(A)-D*(Drop+1.05*Flute));
            };
            for(int J=0;J<=Rows;++J)
            for(int I=0;I<=Across;++I)
            {
                const double S=I,T=double(J)/Rows;
                const FVector U=(Sample(S+.02,T)-Sample(S-.02,T)).GetSafeNormal();
                const FVector V=(Sample(S,T+.001)-Sample(S,T-.001)).GetSafeNormal();
                if(I<Across && J<Rows) Quad(Points.Num(),Across+1);
                Vertex(Sample(S,T),(U^V).GetSafeNormal(),U,S/32.,T*Width/32.);
            }
            // Bound lower hem follows the same pattern as the cloth. The
            // folded throw has two woven stripes that turn over the edge.
            TArray<FVector> Edge;
            for(int J=0;J<=Rows;++J) Edge.Add(Sample(Across,double(J)/Rows));
            Hem.Tube(Edge,.23,FVector::ForwardVector,6);
            if(!Quilted)
                for(double Inset:{1.4,2.35})
                {
                    Edge.Reset();
                    for(int I=0;I<=Across;++I)
                    {
                        const double A=FMath::Clamp((I-54.)/6.,0.,1.)*.5*UE_DOUBLE_PI;
                        Edge.Add(Sample(I,1.-Inset/Width)+FVector(.11*FMath::Sin(A),0.,.11*FMath::Cos(A)));
                    }
                    Hem.Tube(Edge,.19,FVector::RightVector,6);
                }
        }

        static FVector Fold(double Side,double S,double T)
        {
            const double Knot=.527+Side*.024;
            const double Tight=FMath::Exp(-FMath::Square((T-Knot)*4.9));
            const double Arch=FMath::Sin(T*UE_DOUBLE_PI);
            // Break up uniform sinusoidal pleats with natural linen gravity and offset secondary creases.
            const double Skew=S+.045*FMath::Sin(3.1*S+Side*.8)*T;
            const double Gathers=T*FMath::Sin(7.2*S+Side)+.38*FMath::Sin(9.8*T+S*5.4);
            const double Wave=9.6*UE_DOUBLE_PI*Skew+Gathers+.42*FMath::Sin(13.3*S+Side*.9);
            const double Secondary=.72*FMath::Cos(5.2*UE_DOUBLE_PI*S-Side*.7+.5*T)*(.35+.65*T);
            const double Ripple=.85*FMath::Sin(16.*S+10.5*T+Side)*FMath::Sin(T*17.);
            const double Tie=FMath::Exp(-FMath::Square((T-Knot)*14.));
            const double Weight=(.78+.44*T)*(4.4+FMath::Sin(3.8*T+S*6.5)-2.0*Tie);
            const double X=38.-Weight*FMath::Cos(Wave)-Secondary
                +3.1*FMath::Sin(T*5.8)-1.8*Arch+1.0*Ripple;
            const double Width=33.+T*14.-Tight*22.;
            const double Y=Side*(177.+5.7*Arch-5.9*Tight+Width*(S-.5)+1.35*FMath::Sin(T*7.8));
            const double Z=235.-T*(230.+1.9*FMath::Sin(S*13.5)-3.8*S)-2.0*Arch*(1.-S);
            return {X,Y,Z};
        }

        void Drapes(double Side,bool Lower)
        {
            // A short overlap hidden under the tie lets just the free hem move.
            constexpr int32 Segments=96,Rows=26;
            const double Knot=.527+Side*.024;
            for (int32 J=0;J<=Rows;++J)
            for (int32 I=0;I<=Segments;++I)
            {
                const double S=I/double(Segments);
                const double T=FMath::Lerp(Lower ? Knot-.002 : 0.,Lower ? 1. : Knot+.002,J/double(Rows));
                const FVector D=Fold(Side,S+.001,T)-Fold(Side,S-.001,T);
                const FVector Down=Fold(Side,S,T+.001)-Fold(Side,S,T-.001);
                const FVector Normal=(D^Down).GetSafeNormal()*Side;
                if (I<Segments && J<Rows)
                {
                    const int32 A=Points.Num(),B=A+Segments+1;
                    Quad(A,Segments+1);
                    Indices.Append({A,A+1,B,A+1,B+1,B});
                }
                Vertex(Fold(Side,S,T),Normal,D.GetSafeNormal(),S*1.4,T*5.);
            }
        }

        UProceduralMeshComponent* Bake(AActor* Owner,UMaterialInterface* Paint,FLinearColor Color,FName Tag=NAME_None)
        {
            auto* Part=NewObject<UProceduralMeshComponent>(Owner);
            Part->SetupAttachment(Owner->GetRootComponent());
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            Part->SetLightingChannels(true,true,false);
            if(!Tag.IsNone()) Part->ComponentTags.Add(Tag);
            Part->CreateMeshSection(0,Points,Indices,Normals,UV,TArray<FColor>(),Tangents,false);
            Part->SetMaterial(0,Dye(Part,Paint,Color,-1.f,0.f));
            Part->RegisterComponent();
            return Part;
        }
    };

    struct FHome
    {
        AActor* Owner;
        UStaticMesh *Cube,*Tube,*Ball;
        UMaterialInterface* Paint;
        TArray<FParts*> Batches;
        bool Outside=false;

        FParts* Finish(FLinearColor Color,UStaticMesh* Shape=nullptr,float Grain=0.f,float Glow=0.f)
        {
            auto* Part=NewObject<FParts>(Owner);
            Part->SetupAttachment(Owner->GetRootComponent());
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            Part->SetLightingChannels(!Outside,!Outside,Outside);
            Part->SetStaticMesh(Shape ? Shape : Cube);
            Part->SetMaterial(0,Dye(Part,Paint,Color,Grain,Glow));
            Batches.Add(Part);
            return Part;
        }

        void Place(FParts* M,FVector P,FVector Size,FRotator R=FRotator::ZeroRotator)
        {
            M->AddInstance(FTransform(R,P,Size/100.));
        }

        void End()
        {
            for (auto* Batch:Batches) Batch->RegisterComponent();
            Batches.Reset();
        }

        void Rooms()
        {
            auto* Walnut=Finish({.16f,.068f,.031f},nullptr,.85f);
            auto* Honey=Finish({.33f,.151f,.063f},nullptr,.64f);
            auto* Ink=Finish({.021f,.031f,.034f});
            auto* Rod=Finish({.036f,.033f,.029f},Tube);
            auto* Cotton=Finish({.79f,.70f,.53f});
            auto* Ochre=Finish({.74f,.333f,.066f});
            auto* Pine=Finish({.028f,.12f,.105f});
            auto* Clay=Finish({.55f,.116f,.046f});
            auto* LampShade=Finish({.95f,.64f,.30f},Tube,-1.f,.88f);
            LampShade->ComponentTags.Add(TEXT("ReadingShade"));

            const FName SeatTag(TEXT("HomeSofa"));
            auto* SeatBase=Finish({.16f,.068f,.031f},nullptr,.85f);
            SeatBase->ComponentTags.Add(SeatTag);
            FCloth Canvas,Linen,Apricot,Sea,Cloud,Quilt,ThrowCloth,SeatPillow;
            InteriorJoinery::FSurface Fringe;
            InteriorJoinery::FSurface Piping,Hardware,Woodwork,Tiebacks;
            Place(Rod,{38.,0.,238.},{3.,3.,409.},{0,0,90});
            for (double Side:{-1.,1.})
            {
                Canvas.Drapes(Side,false);
                FCloth Hem;
                Hem.Drapes(Side,true);
                auto* Lower=Hem.Bake(Owner,Paint,{.294f,.207f,.133f},
                    Side<0. ? TEXT("HomeCurtainSouth") : TEXT("HomeCurtainNorth"));
                InteriorJoinery::FSurface Stitch;
                // Visible hem stitching follows each fold under the pelmet.
                for(double V:{.024,.971})
                {
                    TArray<FVector> Edge;
                    for(int I=0;I<=96;++I) Edge.Add(FCloth::Fold(Side,I/96.,V)-FVector(.10,0.,0.));
                    (V>.5 ? Stitch : Tiebacks).Tube(Edge,.117,FVector::UpVector,5);
                }
                KitchenGeometry::FBuilder{Owner,Paint,nullptr}.Skin(Lower,Cotton->GetMaterial(0),Stitch);
                Place(Rod,{38.,205.5*Side,238.},{4.8,4.8,2.5},{0.,0.,90.});
                // A cotton waist and short braided ends hold back each panel.
                const FVector Knot=FCloth::Fold(Side,.5,.527+Side*.024);
                const double Y=Knot.Y, Z=Knot.Z;
                for(double Height:{-1.,0.,1.})
                {
                    TArray<FVector> Band;
                    for(int I=0;I<=44;++I)
                    {
                        const double A=I*UE_DOUBLE_PI/22.;
                        Band.Add({36.+7.2*FMath::Cos(A),Y+Side*11.5*FMath::Sin(A),Z+Height+1.64*FMath::Cos(A)});
                    }
                    Tiebacks.Tube(Band,.59,FVector::UpVector,8);
                }
                for(double Tail:{-1.,1.})
                {
                    const double End=Z-16.+Tail*3.;
                    Tiebacks.Tube({{28.9,Y,Z-1.7},{27.3,Y+Tail,Z-4.5},{26.4,Y+1.7*Tail,Z-10.},
                        {26.9,Y+2.*Tail,End}},.55,FVector::RightVector);
                    Tiebacks.Revolve({26.9,Y+Tail*2.,End},{{0.,-5.},{1.25,-5.},{.76,-1.3},{1.04,-.9},
                        {1.05,.42},{.79,.85},{0.,.87}},14);
                }
                Tiebacks.Bead({28.7,Y,Z-1.6},1.75,1.63);
                Place(Walnut,{49.,187.*Side,238.},{23.,2.8,2.8});
                for (int32 I=0;I<6;++I) Place(Cotton,{38.,Side*(161.+6.4*I),235.},{.9,2.5,7.});
                for(double X:{-416.,-361.})
                {
                    Place(SeatBase,{X,Side*63.,7.},{5.2,5.2,14.},{0,0,-Side*6.});
                    Place(Walnut,{X,445.+Side*88.,10.5},{5.,5.,21.});
                }
                Sea.Pad({-391,66.*Side,37.},{72.,12.,49.},4.);
                Sea.Pad({-381.5,29.8*Side,37.8},{51.,59.,14.},4.);
                Sea.Pad({-413.8,29.8*Side,59.},{17.,59.,51.},6.,{9.,0,0},1.4);
                // Welt around the front of each seat.
                for(double SeatZ:{33.6,40.4})
                    Piping.Tube({{-365.,29.8*Side-29.,SeatZ},{-359.,29.8*Side-29.,SeatZ},
                        {-356.9,29.8*Side-27.,SeatZ},{-355.67,29.8*Side-23.,SeatZ},
                        {-355.67,29.8*Side+23.,SeatZ},{-356.9,29.8*Side+27.,SeatZ},
                        {-359.,29.8*Side+29.,SeatZ},{-365.,29.8*Side+29.,SeatZ}},.24);
                for(double X:{-415.,-364.})
                    Place(Rod,{X,445.+Side*88.,1.},{5.9,5.9,1.74});
            }
            Place(SeatBase,{-391,0,14.2},{69,141,4.8});
            Sea.Pad({-391.,0.,23.},{72.,133.,14.4},4.);
            SeatPillow.Pad({-388.,-28.,60.},{12.,34.,36.},5.,{20.,-16.,5.},3.4);
            ThrowCloth.Pad({-385.5,39.,60.},{13.,40.,34.},5.8,{26.,18.,-7.},3.5);
            ThrowCloth.Throw(Fringe);

            // The second room is still a bedroom. Space for one single bed,
            // a bedside cabinet and the previous tenant's lamp.
            Place(Walnut,{-391.,445.,22.},{73.,193.,12.});
            Woodwork.Housing({-391.,349.,45.},{74.,4.4,75.},1.1);
            Woodwork.Housing({-391.,349.,83.},{76.,6.,2.6},.8);
            for(double X:{-424.,-358.}) Woodwork.Housing({X,351.7,48.},{5.5,2.,66.},.46);
            for(int I=0;I<6;++I)
                Woodwork.Housing({-416.+I*10.,351.72,63.},{9.78,1.65,34.},.36);
            Cloud.Pad({-391.,446.,34.},{73.,190.,17.},5.);
            Cloud.Pad({-390.,375.,49.},{55.,38.,13.},5.,{0.,-3.,-7.},2.6);
            TArray<FVector> PillowEdge;
            for(int I=0;I<=64;++I)
            {
                const double A=I*UE_DOUBLE_PI/32.;
                const double X=FMath::Cos(A),Y=FMath::Sin(A);
                const FVector Rim(27.5*FMath::Sign(X)*FMath::Pow(FMath::Abs(X),.24),
                    19.*FMath::Sign(Y)*FMath::Pow(FMath::Abs(Y),.24),.41*FMath::Sin(A*7.));
                PillowEdge.Add(FVector(-390.,375.,49.)+FRotator(0.,-3.,-7.).RotateVector(Rim));
            }
            Tiebacks.Tube(PillowEdge,.29,FVector::UpVector,6);
            Quilt.Pad({-391.,469.,44.1},{71.,146.,6.3},2.9,FRotator::ZeroRotator,.7);
            // Bed linen stays with the bed even before the sofa carton opens.
            Quilt.Cover(395.,147.,50.2,23.,0.,true,Tiebacks);
            Linen.Cover(394.4,17.,52.1,18.,1.25,false,Tiebacks);
            Apricot.Cover(493.,39.,52.6,26.,1.9,false,Tiebacks);
            Place(Walnut,{-394.,558.,25.},{53.,31.,49.});
            for (double Z:{16.,37.})
            {
                Woodwork.Housing({-366.,558.,Z},{3.,29.,19.},.5);
                Hardware.Tube({{-364.6,554.,Z},{-362.,554.,Z},{-361.6,554.6,Z},
                    {-361.6,561.4,Z},{-362.,562.,Z},{-364.6,562.,Z}},.51,FVector::UpVector,12);
            }
            auto* ReadLampRod=Finish({.036f,.033f,.029f},Tube);
            ReadLampRod->ComponentTags.Add(TEXT("MoveInLamps"));
            Place(ReadLampRod,{-390,558,50.},{15.,15.,1.});
            Hardware.Lead({-397.,558.,49.95},{-405.,559.,49.3},{-406.,567.,50.2},{-421.,566.,49.8},
                .31,FVector::UpVector);
            Hardware.Lead({-421.,566.,49.8},{-425.,566.,49.8},{-421.,566.,15.},{-425.,566.,9.},
                .31,FVector::RightVector);
            Woodwork.Housing({-394.,558.,48.91},{54.5,32.,1.22},.57);
            Place(ReadLampRod,{-390,558,66.},{1.8,1.8,32.});
            auto* BedShade=Finish({.95f,.64f,.30f},Tube,-1.f,.88f);
            BedShade->ComponentTags.Add(TEXT("BedShade"));
            auto AddPleatedShade=[&](FVector Center,double BotR,double TopR,double Height,int32 Pleats,double Amp,UMaterialInterface* Mat,FName Tag)
            {
                auto* ShadeMesh=NewObject<UProceduralMeshComponent>(Owner);
                ShadeMesh->SetupAttachment(Owner->GetRootComponent());
                ShadeMesh->SetMobility(EComponentMobility::Movable);
                ShadeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                ShadeMesh->SetCanEverAffectNavigation(false);
                ShadeMesh->SetLightingChannels(true,true,false);
                ShadeMesh->SetCastShadow(false);
                ShadeMesh->ComponentTags.Add(Tag);
                constexpr int32 Segs=84;
                const double BotZ=Center.Z-Height*.5, TopZ=Center.Z+Height*.5;
                TArray<FVector> Pts, Norms;
                TArray<FVector2D> UVs;
                TArray<int32> Tris;
                for (int32 J=0; J<=1; ++J)
                {
                    const double Z=J ? TopZ : BotZ;
                    const double BaseR=J ? TopR : BotR;
                    for (int32 I=0; I<=Segs; ++I)
                    {
                        const double T=double(I)/Segs;
                        const double A=T*2.*UE_DOUBLE_PI;
                        const double R=BaseR+Amp*FMath::Cos(A*Pleats);
                        const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
                        const FVector Tan(-Out.Y,Out.X,0.);
                        const FVector N=(Out+Tan*(Amp*Pleats*FMath::Sin(A*Pleats)/BaseR)).GetSafeNormal();
                        Pts.Add(FVector(Center.X,Center.Y,Z)+Out*R);
                        Norms.Add(N);
                        UVs.Emplace(T*6.,double(J));
                    }
                }
                for (int32 I=0; I<Segs; ++I)
                {
                    const int32 A=I, B=I+1, C=I+Segs+1, D=I+Segs+2;
                    Tris.Append({A,C,B,B,C,D});
                    Tris.Append({A,B,C,B,D,C});
                }
                ShadeMesh->CreateMeshSection_LinearColor(0,Pts,Tris,Norms,UVs,{},{},false);
                ShadeMesh->SetMaterial(0,Mat);
                ShadeMesh->RegisterComponent();
                // Hollow dark-iron trim rings at top & bottom (no solid black cap!).
                auto* RimMesh=NewObject<UProceduralMeshComponent>(Owner);
                RimMesh->SetupAttachment(Owner->GetRootComponent());
                RimMesh->SetMobility(EComponentMobility::Movable);
                RimMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                RimMesh->SetCanEverAffectNavigation(false);
                RimMesh->SetLightingChannels(true,true,false);
                RimMesh->SetCastShadow(false);
                RimMesh->ComponentTags.Add(Tag);
                RimMesh->ComponentTags.Add(TEXT("MoveInLamps"));
                RimMesh->RegisterComponent();
                TArray<FVector> RPts,RNorms; TArray<FVector2D> RUVs; TArray<int32> RTris;
                int32 RV=0;
                for(int32 End=0;End<2;++End)
                {
                    const double RZ=End ? TopZ : BotZ;
                    const double RR=End ? TopR : BotR;
                    const double TubeR=.24;
                    constexpr int32 RS=28, TS=8;
                    const int32 Base=RV;
                    for(int32 I=0;I<=RS;++I)
                    {
                        const double A=double(I)*2.*UE_DOUBLE_PI/RS;
                        const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
                        for(int32 J=0;J<=TS;++J)
                        {
                            const double P=double(J)*2.*UE_DOUBLE_PI/TS;
                            const FVector N=(Out*FMath::Cos(P)+FVector::UpVector*FMath::Sin(P)).GetSafeNormal();
                            RPts.Add(FVector(Center.X,Center.Y,RZ)+Out*(RR+TubeR*FMath::Cos(P))+FVector::UpVector*(TubeR*FMath::Sin(P)));
                            RNorms.Add(N);
                            RUVs.Emplace(double(I)/RS,double(J)/TS);
                            ++RV;
                        }
                    }
                    const int32 Col=TS+1;
                    for(int32 I=0;I<RS;++I) for(int32 J=0;J<TS;++J)
                    {
                        const int32 A0=Base+I*Col+J;
                        RTris.Append({A0,A0+Col,A0+Col+1, A0,A0+Col+1,A0+1, A0,A0+Col+1,A0+Col, A0,A0+1,A0+Col+1});
                    }
                }
                RimMesh->CreateMeshSection_LinearColor(0,RPts,RTris,RNorms,RUVs,{},{},false);
                RimMesh->SetMaterial(0,ReadLampRod->GetMaterial(0));
            };
            AddPleatedShade({-390.,558.,82.},12.2,9.8,17.2,28,.28,BedShade->GetMaterial(0),TEXT("BedShade"));

            // Reading corner with a stack of second-hand paperbacks.
            auto* ReadTableWood=Finish({.33f,.151f,.063f},nullptr,.64f);
            ReadTableWood->ComponentTags.Add(TEXT("MoveInLamps"));
            auto* ReadTableWalnut=Finish({.16f,.068f,.031f},nullptr,.85f);
            ReadTableWalnut->ComponentTags.Add(TEXT("MoveInLamps"));
            Place(ReadTableWood,{-400.5,102.,54.},{47.,44.,3.4});
            // Inset cork and turned rails leave a clear place for a hot bowl.
            const FVector Tray=Vectra::FKitchen::Tray();
            InteriorJoinery::FSurface ReadWoodwork;
            ReadWoodwork.Housing(Tray-FVector(0.,0.,1.45),{31.2,23.4,1.7},.65);
            auto* ReadCork=Finish({.235f,.118f,.052f},Tube);
            ReadCork->ComponentTags.Add(TEXT("MoveInLamps"));
            Place(ReadCork,Tray-FVector(0.,0.,.3),{20.8,20.8,.6});
            for(double Sign : {-1.,1.})
            {
                ReadWoodwork.Housing(Tray+FVector(0.,11.25*Sign,0.),{31.,.8,1.8},.32);
                for(double Offset : {-5.4,5.4})
                    Place(ReadLampRod,Tray+FVector(14.97*Sign,Offset,.72),{.58,.58,2.64});
                Place(ReadLampRod,Tray+FVector(14.97*Sign,0.,2.),{.64,.64,11.4},{0.,0.,90.});
            }
            Place(ReadTableWalnut,{-400.,102.,19.},{44.,41.,2.});
            for(double X:{-420.,-380.}) for(double Y:{84.,120.})
                Place(ReadTableWalnut,{X,Y,26.},{3.,3.,52.});
            ReadWoodwork.Install(Owner,Honey->GetMaterial(0),true,TEXT("MoveInLamps"));
            // Keep each movable still life intact, including the paper edges.
            // The tiny pieces don't participate in the apartment shadow maps.
            auto Group=[this](const TCHAR* Tag){
                auto* Root=NewObject<USceneComponent>(Owner);
                Root->SetupAttachment(Owner->GetRootComponent());
                Root->SetMobility(EComponentMobility::Movable);
                Root->ComponentTags.Add(FName(Tag));
                Root->RegisterComponent();
                return Root;
            };
            auto Piece=[this](USceneComponent* Root,FLinearColor Color,UStaticMesh* Shape=nullptr){
                auto* Batch=Finish(Color,Shape);
                Batch->SetupAttachment(Root);
                Batch->SetCastShadow(false);
                return Batch;
            };
            auto* Stack=Group(TEXT("HomePaperbacks"));
            Shelves(Owner,Stack,Paint);
            auto* ReadLampBase=Finish({.052f,.181f,.16f},Ball);
            ReadLampBase->ComponentTags.Add(TEXT("MoveInLamps"));
            // Keep the lamp footprint and shade inside the tabletop so
            // a carried tray can pass on the aisle side of the table.
            Place(ReadLampRod,{-414.,91.,56.3},{13.6,13.6,1.2});
            Place(ReadLampBase,{-414.,91.,68.5},{16.4,16.4,24.8});
            Place(ReadLampRod,{-414.,91.,82.},{2.,2.,15.});
            AddPleatedShade({-414.,91.,94.},9.64,8.25,18.5,28,.26,LampShade->GetMaterial(0),TEXT("ReadingShade"));
            auto* Light=NewObject<UPointLightComponent>(Owner);
            Light->SetupAttachment(Owner->GetRootComponent());
            Light->SetRelativeLocation({-394.,91.,89.});
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetCastShadows(false);
            Light->SetLightColor({1.f,.57f,.26f});
            Light->SetIntensity(45.f);
            Light->SetSourceRadius(12.f);
            Light->SetAttenuationRadius(132.f);
            Light->RegisterComponent();

            // Screen-printed sunset triptych: continuous smooth curved ridge
            // meshes behind maple frames (replaces 720 stair-stepped box slices).
            auto* Sun=Finish({1.f,.75f,.32f},Tube);
            Sun->ComponentTags.Add(TEXT("HomeTriptych"));
            auto* ArtWalnut=Finish({.16f,.068f,.031f},nullptr,.85f);
            ArtWalnut->ComponentTags.Add(TEXT("HomeTriptych"));
            auto* ArtCotton=Finish({.79f,.70f,.53f});
            ArtCotton->ComponentTags.Add(TEXT("HomeTriptych"));
            auto* ArtOchre=Finish({.74f,.333f,.066f});
            ArtOchre->ComponentTags.Add(TEXT("HomeTriptych"));
            auto* ArtMesh=NewObject<UProceduralMeshComponent>(Owner);
            ArtMesh->SetupAttachment(Owner->GetRootComponent());
            ArtMesh->SetMobility(EComponentMobility::Movable);
            ArtMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            ArtMesh->SetCanEverAffectNavigation(false);
            ArtMesh->SetLightingChannels(true,true,false);
            ArtMesh->SetCastShadow(false);
            ArtMesh->ComponentTags.Add(TEXT("HomeTriptych"));
            ArtMesh->RegisterComponent();
            int32 ArtSection=0;
            const auto AddRidgeLayer=[&](double XCenter,double YCenter,UMaterialInterface* Mat,auto HeightFn)
            {
                constexpr int32 Steps=80;
                constexpr double HalfW=16.0, BaseZ=131.0, HalfThick=0.11;
                const double FrontX=XCenter+HalfThick, BackX=XCenter-HalfThick;
                TArray<FVector> Pts, Norms;
                TArray<FVector2D> UVs;
                TArray<int32> Tris;
                Pts.Reserve((Steps+1)*4);
                Norms.Reserve((Steps+1)*4);
                UVs.Reserve((Steps+1)*4);
                Tris.Reserve(Steps*12);
                const auto AddQuad=[&](FVector A,FVector B,FVector C,FVector D,FVector N)
                {
                    const int32 S=Pts.Num();
                    for(const FVector& P:{A,B,C,D})
                    {
                        Pts.Add(P);
                        Norms.Add(N);
                        UVs.Emplace(P.Y*.02,P.Z*.02);
                    }
                    Tris.Append({S,S+2,S+1,S,S+3,S+2});
                };
                for(int32 J=0;J<Steps;++J)
                {
                    const double Y0=YCenter-HalfW+(2.*HalfW*J)/Steps;
                    const double Y1=YCenter-HalfW+(2.*HalfW*(J+1))/Steps;
                    const double Z0=BaseZ+HeightFn(Y0);
                    const double Z1=BaseZ+HeightFn(Y1);
                    // Front face (+X), exact PhotoTriptych winding.
                    AddQuad({FrontX,Y1,Z1},{FrontX,Y0,Z0},{FrontX,Y0,BaseZ},{FrontX,Y1,BaseZ},{1.,0.,0.});
                    // Crisp top ridge bevel (+Z / tangent normal).
                    const FVector EdgeN=FVector(0.,-(Z1-Z0),Y1-Y0).GetSafeNormal();
                    AddQuad({BackX,Y1,Z1},{BackX,Y0,Z0},{FrontX,Y0,Z0},{FrontX,Y1,Z1},EdgeN);
                }
                ArtMesh->CreateMeshSection_LinearColor(ArtSection,Pts,Tris,Norms,UVs,{},{},false);
                ArtMesh->SetMaterial(ArtSection,Mat);
                ++ArtSection;
            };
            for(int32 I=-1;I<=1;++I)
            {
                const double Y=I*45.;
                Place(ArtWalnut,{-428.,Y,155.},{3.6,40.,63.});
                Place(ArtCotton,{-426.,Y,155.},{.6,37.,60.});
                Place(ArtOchre,{-425.53,Y,155.},{.38,32.,48.});
                if(I==0) Place(Sun,{-425.2,Y+3.,164.},{20.,20.,.36},{90,0,0});
                AddRidgeLayer(-424.9,Y,Clay->GetMaterial(0),[](double At){return 21.+6.*FMath::Cos(At*.062)+5.*FMath::Sin(At*.11);});
                AddRidgeLayer(-424.6,Y,Pine->GetMaterial(0),[](double At){return 13.+5.*FMath::Sin(At*.059);});
                AddRidgeLayer(-424.3,Y,Ink->GetMaterial(0),[](double At){return 7.+4.*FMath::Cos(At*.105);});
            }
            // Wall rail under the bedroom volumes placed by Shelves.
            Place(Honey,{-420.,460.,151.},{19.,111.,2.});
            for(double Y:{410.,505.})
            {
                Hardware.Tube({{-429.,Y,134.},{-429.,Y,149.},{-428.,Y,149.5},{-412.,Y,149.5}},
                    .62,FVector::RightVector);
                Hardware.Tube({{-429.,Y,136.},{-414.,Y,149.5}},.46,FVector::RightVector);
            }
            Piping.Install(Owner,Pine->GetMaterial(0),false,SeatTag);
            Fringe.Install(Owner,Cotton->GetMaterial(0),false,SeatTag);
            Tiebacks.Install(Owner,Cotton->GetMaterial(0));
            Hardware.Install(Owner,Ink->GetMaterial(0));
            Woodwork.Install(Owner,Honey->GetMaterial(0),true);
            auto* Planter=Group(TEXT("HomePlant"));
            KitchenGeometry::FBuilder HerbArt{Owner,Paint,nullptr};
            InteriorJoinery::FSurface PlanterBody,BasilStems;
            PlanterBody.Revolve({},{{0.,.12},{3.9,.12},{4.,0.},{4.4,0.},{4.6,.32},
                {5.78,.36},{6.08,.66},{6.2,1.26},{6.,1.4},{5.78,1.29},{5.67,.9},
                {4.26,.95},{4.34,1.54},{5.38,8.4},{5.66,8.6},{5.75,9.4},{5.55,9.81},
                {5.,9.84},{4.82,9.64},{4.77,9.14},{0.,9.14}},32);
            PlanterBody.Ring({0.,0.,7.99},5.32,.08,32);
            PlanterBody.Ring({0.,0.,7.55},5.25,.055,32);
            auto* Soil=Piece(Planter,{.084f,.041f,.019f},Tube);
            Soil->ComponentTags.Add(TEXT("HomePlantSoil"));
            auto* SoilFinish=CastChecked<UMaterialInstanceDynamic>(Soil->GetMaterial(0));
            SoilFinish->SetScalarParameterValue(TEXT("Roughness"),.92f);
            SoilFinish->SetScalarParameterValue(TEXT("SurfaceSlot"),3.f);
            Place(Soil,{0.,0.,9.36},{9.65,9.65,.48});
            for(int I=0;I<27;++I)
            {
                const double A=I*2.39996,R=4.47*FMath::Sqrt((I+.4)/27.);
                const FVector GrainAt(R*FMath::Cos(A),R*FMath::Sin(A),9.6);
                if(I%6==0) PlanterBody.Revolve(GrainAt,{{.16,-.04},{.19,.05},{0.,.16}},6);
                else Place(Soil,GrainAt,{.33+I%3*.14,.32,.25},{12.,I*41.,10.});
            }
            auto* Glaze=HerbArt.Finish({.74f,.63f,.49f},.32f);
            Glaze->SetScalarParameterValue(TEXT("Detail"),.31f);
            HerbArt.Skin(Planter,Glaze,PlanterBody);
            auto* LeafMat=UMaterialInstanceDynamic::Create(Paint,Planter);
            LeafMat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.075f,.216f,.092f));
            LeafMat->SetScalarParameterValue(TEXT("Roughness"),.42f);
            LeafMat->SetScalarParameterValue(TEXT("Detail"),.28f);
            LeafMat->SetScalarParameterValue(TEXT("SurfaceSlot"),8.f);
            auto* ShootMat=UMaterialInstanceDynamic::Create(Paint,Planter);
            ShootMat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.142f,.328f,.118f));
            ShootMat->SetScalarParameterValue(TEXT("Roughness"),.38f);
            ShootMat->SetScalarParameterValue(TEXT("Detail"),.26f);
            ShootMat->SetScalarParameterValue(TEXT("SurfaceSlot"),8.f);
            for(int32 Stem=0;Stem<3;++Stem)
            {
                const FVector FirstNode=Vectra::HouseplantShape::BasilNode(Stem,0);
                BasilStems.Tube({{FirstNode.X*.7,FirstNode.Y*.7,9.44},FirstNode,
                    Vectra::HouseplantShape::BasilNode(Stem,1),Vectra::HouseplantShape::BasilNode(Stem,2)},
                    .13,FVector::RightVector,8);
                for(int32 Row=0;Row<3;++Row)
                    BasilStems.Revolve(Vectra::HouseplantShape::BasilNode(Stem,Row),
                        {{0.,-.12},{.19,0.},{0.,.14}},8);
            }
            HerbArt.Skin(Planter,LeafMat,BasilStems);
            for(int32 Layer=0;Layer<2;++Layer)
            {
                auto* Foliage=NewObject<UProceduralMeshComponent>(Owner);
                Foliage->SetupAttachment(Planter);
                Foliage->SetMobility(EComponentMobility::Movable);
                Foliage->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Foliage->SetCanEverAffectNavigation(false);
                Foliage->SetLightingChannels(true,true,false);
                Foliage->SetCastShadow(true);
                Foliage->SetMaterial(0,Layer ? ShootMat : LeafMat);
                Foliage->ComponentTags.Add(Layer ? TEXT("HomeShoot") : TEXT("HomeLeaf"));
                Vectra::BotanicalLeaves::RebuildLayer(Foliage,false,Layer,0.,false);
                Foliage->RegisterComponent();
            }

            // An unbranded pack and ceramic dish on a clip-on balcony shelf.
            Outside=true;
            auto* Railing=Finish({.33f,.151f,.063f},nullptr,.64f);
            auto* Black=Finish({.035f,.034f,.03f});
            Place(Railing,{308.,405.,99.},{35.,50.,2.});
            for(double Y:{386.,424.}) Place(Black,{320.,Y,95.},{13.,2.3,7.});
            BalconyShelf(Owner,Paint);
            BalconyScope(Owner,Paint);
            StationKit(Owner,Paint);
            End();
            Canvas.Bake(Owner,Paint,{.294f,.207f,.133f});
            Sea.Bake(Owner,Paint,{.064f,.135f,.122f},SeatTag);
            SeatPillow.Bake(Owner,Paint,{.365f,.107f,.048f},SeatTag);
            ThrowCloth.Bake(Owner,Paint,{.68f,.532f,.35f},SeatTag);
            Apricot.Bake(Owner,Paint,{.365f,.107f,.048f});
            Linen.Bake(Owner,Paint,{.68f,.532f,.35f});
            Cloud.Bake(Owner,Paint,{.77f,.71f,.60f});
            Quilt.Bake(Owner,Paint,{.107f,.163f,.222f});
        }
    };
}

AActor* Vectra::FurnishApartment(AActor* Home,UStaticMesh* Cube,UStaticMesh* Cylinder,UStaticMesh* Ball,UMaterialInterface* Paint)
{
    if (!Home || !Cube || !Cylinder || !Ball || !Paint) return nullptr;
    HomeInterior::FHome Scene{Home,Cube,Cylinder,Ball,Paint,{}};
    Scene.Rooms();
    auto* Item=Home->GetWorld()->SpawnActor<AActor>();
    if (!Item) return nullptr;
    auto* Root=NewObject<USceneComponent>(Item);
    Item->SetRootComponent(Root);
    Root->RegisterComponent();
    Item->SetActorHiddenInGame(true);
    Scene.Owner=Item;
    const FRotator Horizontal(90,0,0);
    // Shorten along the cylinder's local Z before turning it onto the X axis.
    auto* Paper=Scene.Finish({.865f,.786f,.644f},Cylinder);
    Scene.Place(Paper,{0,0,0},{.78,.78,5.8});
    Paper->SetRelativeRotation(Horizontal);
    Paper->ComponentTags.Add(TEXT("Paper"));
    auto* Filter=Scene.Finish({.61f,.255f,.066f},Cylinder);
    Scene.Place(Filter,{-3.98,0,0},{.78,.78,2.17},Horizontal);
    auto* Rim=Scene.Finish({.86f,.715f,.475f},Cylinder);
    Scene.Place(Rim,{-3.13,0,0},{.789,.789,.09},Horizontal);
    auto* Char=Scene.Finish({.056f,.035f,.028f},Cylinder);
    auto* Ember=Scene.Finish({.94f,.093f,.012f},Cylinder,0.f,1.55f);
    Ember->ComponentTags.Add(TEXT("BreakEmber"));
    auto* Ash=Scene.Finish({.33f,.315f,.30f},Ball);
    Scene.Place(Char,{3.03,0,0},{.8,.8,.3},Horizontal);
    Scene.Place(Ember,{3.25,0,0},{.794,.794,.22},Horizontal);
    Scene.Place(Ash,{3.48,0,0},{.48,.747,.73});
    for(int I=0;I<9;++I)
    {
        const double Angle=I*2.*UE_DOUBLE_PI/9.;
        Scene.Place(Ash,{3.43+I%3*.047,.267*FMath::Cos(Angle),.267*FMath::Sin(Angle)},
            {.4-I%3*.04,.226,.221});
    }
    for(auto* Part:{Char,Ember,Ash}) Part->ComponentTags.Add(TEXT("Tip"));
    for(auto* Part:Scene.Batches) Part->SetCastShadow(false);
    Scene.End();
    HomeInterior::BreakGrip(Item,Paint);
    return Item;
}

void Vectra::UpdateBreak(AActor* Item,UCameraComponent* Eyes,double Elapsed,bool ReducedMotion,float Breath,float Used)
{
    if (!Item) return;
    if (!Eyes || Elapsed<0.) { Item->SetActorHiddenInGame(true); return; }
    if (Item->GetRootComponent()->GetAttachParent()!=Eyes)
        Item->AttachToComponent(Eyes,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    const double Burn=5.4*FMath::Clamp(double(Used),0.,1.);
    const double Draw=.78*FMath::SmoothStep(0.,.46,double(Breath))
        +.22*FMath::SmoothStep(.14,.94,double(Breath));
    TInlineComponentArray<HomeInterior::FParts*> Pieces(Item);
    for (auto* Part : Pieces)
    {
        if (Part->ComponentHasTag(TEXT("Paper")))
        {
            Part->SetRelativeScale3D({1.,1.,1.-Burn/5.8});
            Part->SetRelativeLocation({-.5*Burn,0.,0.});
        }
        else if (Part->ComponentHasTag(TEXT("Tip"))) Part->SetRelativeLocation({-Burn,0.,0.});
        if(Part->ComponentHasTag(TEXT("BreakEmber")))
            if(auto* Mat=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0)))
                Mat->SetScalarParameterValue(TEXT("Emission"),float(.85+3.15*Draw));
    }
    const double Ease=ReducedMotion ? 1. : FMath::SmoothStep(0.,.63,Elapsed);
    const double Motion=ReducedMotion ? 0. : FMath::Sin(Elapsed*1.38);
    const double Raise=ReducedMotion ? 0. : Draw;
    // Rotate the wrist as the elbow lifts. The filter moves to just below
    // centre, where the existing exhale begins. This offset keeps the grip
    // in front of the near plane even at the narrow walking lens.
    const double Lens=FMath::Tan(FMath::DegreesToRadians(double(Eyes->FieldOfView)*.5))/.94896;
    const FVector Rest(23.1,14.18*Lens,(-19.+10.1*Ease)*Lens);
    const FVector Lip(13.5,.73*Lens,-5.89*Lens);
    const double Swing=4.*Raise*(1.-Raise);
    const FVector Reach=FMath::Lerp(Rest,Lip,Raise)+FVector(1.42,.85*Lens,1.84*Lens)*Swing;
    const FRotator Angle(12.+Motion*.8+3.*Raise+6.*Swing,-49.+Motion*.67+29.*Raise,
                         9.-17.*Raise-7.*Swing);
    Item->SetActorRelativeLocation(Reach+Angle.Vector()*5.065);
    Item->SetActorRelativeRotation(Angle);
    Item->SetActorHiddenInGame(false);
}
