#pragma once

#include "GPUHardware.h"

namespace Vectra::ESD
{
    using VectraHardware::FMetalwork;

    // Sections follow a moulding from the underside out, up and back down
    // inside a pocket. A square transition partitions the deck between wells.
    struct FMould : FMetalwork
    {
        static constexpr int32 Steps=5, Count=4*(Steps+1);
        struct FRing
        {
            double Left,Right,Near,Far,Radius,Z,Out,Up;
        };

        void Sweep(std::initializer_list<FRing> Profile)
        {
            int32 Last=INDEX_NONE;
            for(const FRing& R : Profile)
            {
                const int32 Start=Points.Num();
                for(int32 I=0;I<Count;++I)
                {
                    const int32 C=I/(Steps+1);
                    const double A=.5*UE_DOUBLE_PI*(C+(I%(Steps+1))/double(Steps));
                    const FVector Radial(FMath::Cos(A),FMath::Sin(A),0.);
                    const FVector P=FVector(C==0 || C==3 ? R.Right-R.Radius : R.Left+R.Radius,
                        C<2 ? R.Far-R.Radius : R.Near+R.Radius,R.Z)+Radial*R.Radius;
                    const FVector N=(R.Out*Radial+R.Up*FVector::UpVector).GetSafeNormal();
                    Points.Add(P);
                    Normals.Add(N);
                    Tangents.Emplace(FVector(-Radial.Y,Radial.X,0.),false);
                    // Local coordinates keep the fine stipple fixed while carried.
                    UV.Emplace((P.X+.41*P.Z)*.125,(P.Y+.53*P.Z)*.125);
                }
                if(Last!=INDEX_NONE)
                {
                    for(int32 I=0;I<Count;++I)
                    {
                        const int32 J=(I+1)%Count;
                        // A rectangular corner and the centre of a cap each
                        // collapse an arc. Leave out the zero-area triangles.
                        if(!Points[Last+I].Equals(Points[Last+J],1.e-6))
                            Indices.Append({Last+I,Start+I,Last+J});
                        if(!Points[Start+I].Equals(Points[Start+J],1.e-6))
                            Indices.Append({Last+J,Start+I,Start+J});
                    }
                }
                Last=Start;
            }
        }

        // A single deep-drawn edge. The entire top inside the last ring
        // consists of the adjacent pocket flanges below, with no buried lid.
        void Shell()
        {
            Sweep({{0,0,0,0,0,-4.,0,-1},
                   {-14.13,14.13,-21.23,21.23,1.02,-4.,0,-1},
                   {-14.32,14.32,-21.42,21.42,1.21,-3.90,1,-1},
                   {-14.42,14.42,-21.52,21.52,1.31,-3.68,1,0},
                   {-14.77,14.77,-21.76,21.76,1.46,.36,1,0},
                   {-14.78,14.78,-21.77,21.77,1.47,.45,1,-1},
                   {-14.94,14.94,-21.93,21.93,1.63,.52,1,-1},
                   {-15.,15.,-22.,22.,1.69,.61,1,0},
                   {-15.,15.,-22.,22.,1.69,.98,1,0},
                   {-14.94,14.94,-21.94,21.94,1.63,1.10,1,1},
                   {-14.81,14.81,-21.81,21.81,1.50,1.16,0,1},
                   {-14.12,14.12,-20.44,20.44,0.,1.16,0,1}});
        }

        void Well(FMould& Liner,FRing Deck,double X,double Y,double Width,double Length,
                  double Radius,double Floor,double Draft=.10)
        {
            const auto Lip=[&](double Extra,double Z,double In,double Up)
            {
                const double W=Width*.5+Extra,H=Length*.5+Extra;
                return FRing{X-W,X+W,Y-H,Y+H,Radius+Extra,Z,-In,Up};
            };
            constexpr double Edge=.075;
            Sweep({Deck,Lip(Draft+Edge,Deck.Z,0,1),Lip(Draft+.022,Deck.Z-.022,1,1),
                   Lip(Draft,Deck.Z-Edge,1,0),Lip(0.,Floor+.085,1,0),
                   Lip(-.025,Floor+.025,1,1),Lip(-.085,Floor,0,1)});
            Liner.Sweep({Lip(-.085,Floor,0,1),{X,X,Y,Y,0.,Floor,0,1}});
        }
    };

    // Flat pad printing on the 13.7 mm end rails. Read across the bench
    // (+X in tray space) with the top of each glyph pointing toward -Y.
    inline void Legend(FMetalwork& Ink,double X,double Y,const char* Name,double Scale=.10)
    {
        const int32 N=FCStringAnsi::Strlen(Name);
        for(int32 I=0;I<N;++I)
        {
            const auto Stroke=[&](std::initializer_list<FVector2D> Path)
            {
                FVector Last{};
                for(auto It=Path.begin();It!=Path.end();++It)
                {
                    const FVector P(X+((I-(N-1)*.5)*8.7+It->X-3.)*Scale,Y+(It->Y-4.)*Scale,1.174);
                    if(It!=Path.begin())
                    {
                        const FVector Tip=(P-Last).GetSafeNormal()*(.41*Scale);
                        Ink.Line(Last-Tip,P+Tip,1.40*Scale);
                    }
                    Last=P;
                }
            };
            switch(Name[I])
            {
            case 'A': Stroke({{0,8},{2.7,0},{3.3,0},{6,8}}); Stroke({{1,5},{5,5}}); break;
            case 'B': Stroke({{0,0},{4.7,0},{6,1.2},{6,2.8},{4.7,4},{6,5.2},{6,6.8},{4.7,8},{0,8},{0,0}});
                      Stroke({{0,4},{4.7,4}}); break;
            case 'C': Stroke({{6,1.5},{4.6,0},{1.4,0},{0,1.5},{0,6.5},{1.4,8},{4.6,8},{6,6.5}}); break;
            case 'D': Stroke({{0,0},{4.3,0},{6,1.8},{6,6.2},{4.3,8},{0,8},{0,0}}); break;
            case 'F': Stroke({{6,0},{0,0},{0,8}}); Stroke({{0,4},{4.6,4}}); break;
            case 'G': Stroke({{6,1.5},{4.6,0},{1.4,0},{0,1.5},{0,6.5},{1.4,8},{4.6,8},{6,6.5},{6,4},{3.4,4}}); break;
            case 'H': Stroke({{0,0},{0,8}}); Stroke({{6,0},{6,8}}); Stroke({{0,4},{6,4}}); break;
            case 'I': Stroke({{.8,0},{5.2,0}}); Stroke({{3,0},{3,8}}); Stroke({{.8,8},{5.2,8}}); break;
            case 'M': Stroke({{0,8},{0,0},{3,4.8},{6,0},{6,8}}); break;
            case 'N': Stroke({{0,8},{0,0},{6,8},{6,0}}); break;
            case 'O': Stroke({{0,1.5},{1.5,0},{4.5,0},{6,1.5},{6,6.5},{4.5,8},{1.5,8},{0,6.5},{0,1.5}}); break;
            case 'P': case 'R':
                Stroke({{0,8},{0,0},{4.7,0},{6,1.3},{6,3.1},{4.7,4.4},{0,4.4}});
                if(Name[I]=='R') Stroke({{3,4.4},{6,8}});
                break;
            case 'S': Stroke({{6,1.3},{4.7,0},{1.3,0},{0,1.3},{0,2.8},{1.2,4},{4.8,4},{6,5.2},{6,6.7},{4.7,8},{1.3,8},{0,6.7}}); break;
            case 'U': Stroke({{0,0},{0,6.4},{1.5,8},{4.5,8},{6,6.4},{6,0}}); break;
            case 'V': Stroke({{0,0},{2.7,8},{3.3,8},{6,0}}); break;
            }
        }
    }

    struct FInsert
    {
        FMould Body,Pad;
        FMetalwork Trim,Metal,Print;

        void Organizer(FVector Board,FVector Die,FVector Ram,FVector Cooler,FVector Shroud)
        {
            Body.Shell();
            // The upright cooler reaches below every shallow well. The PCB
            // rests on its mounting lands, clear of the edge connector.
            Body.Well(Pad,{-14.12,-.96,-10.30,20.44,0,1.16,0,1},
                Board.X-.385,Board.Y,12.79,30.00,.17,Board.Z-.28,.075);
            Body.Well(Pad,{-.96,10.57,-10.30,20.44,0,1.16,0,1},
                Shroud.X+.04,Shroud.Y,11.08,29.86,.30,Shroud.Z-.13);
            Body.Well(Pad,{10.57,14.12,-10.30,20.44,0,1.16,0,1},
                Cooler.X,Cooler.Y,2.99,29.09,.32,Cooler.Z,.09);
            Body.Well(Pad,{-14.12,-2.47,-20.44,-10.30,0,1.16,0,1},
                Die.X,Die.Y,9.44,9.66,.38,Die.Z-.46);
            Body.Well(Pad,{-2.47,14.12,-20.44,-10.30,0,1.16,0,1},
                Ram.X+.58,Ram.Y,15.72,9.36,.37,Ram.Z-.305);
            for(double S : {-1.,1.})
            {
                for(double T : {-1.,1.})
                {
                    const FVector Centre=Board+FVector(S*5.1,T*13.95,0.);
                    Trim.Revolve(Centre,{{.60,-.28},{.52,-.06},{.46,0.},{.24,0.},{.22,-.28}},16);
                    const FVector Boss(S*13.91,T*21.03,1.16);
                    Trim.PadFace(Boss+FVector(0,0,.01),.39,16);
                    Metal.Revolve(Boss,{{.32,.01},{.26,.075},{.13,.075},{.12,.018}},16);
                    Pad.PadFace(Boss+FVector(0,0,.019),.125,6);
                }
                // Rounded elastomer saddles support the shroud by the rails.
                Trim.Housing(Shroud+FVector(S*5.05,0,-.075),{.53,28.1,.178},.18);
                Trim.Housing(Board+FVector(S*4.45,0,-.16),{.54,19.,.24},.24);
                const FVector Fan=Shroud+FVector(0.,S*7.02,0.);
                Trim.Revolve(Fan,{{4.74,-.13},{4.58,-.035},{4.49,-.02},{4.22,-.02},{4.08,-.13}},36);
                Trim.Revolve(Fan,{{1.31,-.13},{1.19,-.025},{1.,-.025},{.88,-.13}},20);
                for(double T : {-1.,1.})
                    Trim.Housing(Cooler+FVector(S*1.344,T*8.65,2.15),{.28,1.44,4.39},.13);
                // Tactile grippers on the outer lip.
                for(int I=-4;I<=4;++I)
                    Trim.Joint({S*14.47,I*.55,1.16},.46,.23,.081,.05);
            }
            Trim.Housing(Shroud+FVector(0,0,-.075),{8.6,1.60,.15},.47);
            Legend(Print,Board.X,21.11,"PCB");
            Legend(Print,Shroud.X,21.11,"SHROUD");
            Legend(Print,Cooler.X-.25,21.11,"FIN",.087);
            Legend(Print,Die.X,-21.11,"GPU");
            Legend(Print,Ram.X,-21.11,"VRAM");
        }

        // Removable memory cassette. All eight individual footprints are
        // derived from the manifest centres, even for a four-chip order.
        void Cassette(FVector First,FVector Last)
        {
            Body.Sweep({{0,0,0,0,0,-.305,0,-1},
                        {-6.98,6.98,-4.365,4.365,.29,-.305,0,-1},
                        {-7.08,7.08,-4.465,4.465,.39,-.19,1,0},
                        {-7.08,7.08,-4.465,4.465,.39,.33,1,0},
                        {-7.05,7.05,-4.435,4.435,.36,.39,1,1},
                        {-6.99,6.99,-4.375,4.375,.30,.415,0,1},
                        {-6.88,6.88,-4.265,4.265,0,.415,0,1}});
            for(int I=0;I<4;++I)
            {
                const double X=FMath::Lerp(First.X,Last.X,I/3.);
                const double HalfStep=(Last.X-First.X)/6.;
                const double Left=I==0 ? -6.88 : X-HalfStep;
                const double Right=I==3 ? 6.88 : X+HalfStep;
                for(double Y : {First.Y,Last.Y})
                {
                    Body.Well(Pad,{Left,Right,Y<0 ? -4.265 : 0.,Y<0 ? 0. : 4.265,0,.415,0,1},
                        X,Y,2.47,2.97,.34,.01,.10);
                    // Pin-one index is on the same corner as the chip dot.
                    Print.PadFace({X+1.13,Y+1.70,.427},.092,10);
                }
            }
            Trim.Housing({7.63,0,.056},{1.18,3.28,.23},.29);
            for(int I=-1;I<=1;++I)
                Pad.Joint({7.66,.49*I,.17},.61,.15,.071,.036);
        }

        void Install(AActor* Owner,FVector Origin,bool Shadows,UMaterialInterface* Skin,
                     UMaterialInterface* Foam,UMaterialInterface* Rubber,UMaterialInterface* Steel,
                     UMaterialInterface* Ivory) const
        {
            auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
            Mesh->SetupAttachment(Owner->GetRootComponent());
            Mesh->SetRelativeLocation(Origin);
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetLightingChannels(true,true,false);
            Mesh->SetCastShadow(Shadows);
            Mesh->SetVisibleInRayTracing(Shadows);
            int32 Index=0;
            const auto Section=[&](const FMetalwork& Shape,UMaterialInterface* Material)
            {
                if(Shape.Points.IsEmpty()) return;
                Mesh->SetMaterial(Index,Material);
                Mesh->CreateMeshSection(Index++,Shape.Points,Shape.Indices,Shape.Normals,Shape.UV,
                    TArray<FColor>(),Shape.Tangents,false);
            };
            Section(Body,Skin);
            Section(Pad,Foam);
            Section(Trim,Rubber);
            Section(Metal,Steel);
            Section(Print,Ivory);
            Mesh->RegisterComponent();
        }
    };
}
