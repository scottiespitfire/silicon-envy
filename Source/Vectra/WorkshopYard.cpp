#include "WorkshopYard.h"
#include "YardTree.h"
#include "KitchenGeometry.h"
#include "StreetSchedule48.h"

#include "CoreMinimal.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
    struct FWorkshopYard
    {
        using FBatch = UInstancedStaticMeshComponent;
        AActor* Owner;
        UStaticMesh* Box;
        UMaterialInterface* Paint;
        TArray<FBatch*> Batches;
        FBatch *Dark, *Zinc, *Steel, *Pipe, *Stone, *Trim, *Timber, *Cedar, *Ochre, *Glass, *PaleGlass;
        FBatch *Pickets, *Stained, *Hardware;
        FBatch* Brick[4];
        FBatch* Rooms[8]{};
        int NextRoom=0;
        // Brick duplex next to the workshop. The lane stays open for the full court width.
        const FVector HomesOffset{600,194,0};
        FVector Origin = FVector::ZeroVector;

        FBatch* Finish(FLinearColor Color, UStaticMesh* Shape = nullptr, bool Shadows = true,
                       float Roughness = .55f, float Detail = 0.f)
        {
            auto* M = NewObject<FBatch>(Owner);
            M->SetMobility(EComponentMobility::Movable);
            M->SetupAttachment(Owner->GetRootComponent());
            M->SetStaticMesh(Shape ? Shape : Box);
            M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetCanEverAffectNavigation(false);
            M->SetLightingChannels(false,false,true);
            M->SetCastShadow(Shadows);
            if(!Shadows) M->SetAffectDistanceFieldLighting(false);
            auto* Surface = UMaterialInstanceDynamic::Create(Paint,M);
            Surface->SetVectorParameterValue(TEXT("Color"),Color);
            Surface->SetScalarParameterValue(TEXT("Roughness"),Roughness);
            Surface->SetScalarParameterValue(TEXT("Detail"),FMath::Max(.48f,Detail));
            Surface->SetScalarParameterValue(TEXT("World"),1.f);
            if(Roughness>.72f) Surface->SetScalarParameterValue(TEXT("Stone"),.63f);
            M->SetMaterial(0,Surface);
            Batches.Add(M);
            return M;
        }

        FWorkshopYard(AActor* Rig, UStaticMesh* Cube, UStaticMesh* Cylinder, UMaterialInterface* Material)
            : Owner(Rig), Box(Cube), Paint(Material)
        {
            Dark = Finish({.021f,.031f,.037f});
            Zinc = Finish({.155f,.197f,.204f});
            Steel = Finish({.039f,.089f,.095f});
            Pipe = Finish({.124f,.154f,.16f},Cylinder);
            Stone = Finish({.215f,.211f,.19f});
            Trim = Finish({.46f,.409f,.332f});
            Timber = Finish({.155f,.088f,.051f},nullptr,true,.81f,.72f);
            Cedar = Finish({.245f,.145f,.085f},nullptr,true,.76f,.68f);
            // The core of each wall casts its shadow. Facing boards, channel
            // grates and masonry joints only need to catch the sunlight.
            Pickets = Finish({.232f,.155f,.092f},nullptr,false,.84f,.8f);
            Stained = Finish({.162f,.103f,.064f},nullptr,false,.87f,.79f);
            Hardware = Finish({.097f,.119f,.127f},nullptr,false,.62f,.64f);
            Brick[0] = Finish({.252f,.092f,.055f},nullptr,false,.84f,.83f);
            Brick[1] = Finish({.293f,.118f,.070f},nullptr,false,.87f,.86f);
            Brick[2] = Finish({.226f,.081f,.056f},nullptr,false,.81f,.76f);
            Brick[3] = Finish({.261f,.105f,.062f},nullptr,false,.86f,.84f);
            for(auto* Board : {Timber,Cedar,Pickets,Stained})
            {
                auto* FinishMID=CastChecked<UMaterialInstanceDynamic>(Board->GetMaterial(0));
                FinishMID->SetScalarParameterValue(TEXT("Grain"),.89f);
                FinishMID->SetScalarParameterValue(TEXT("Stone"),0.f);
            }
            CastChecked<UMaterialInstanceDynamic>(Stone->GetMaterial(0))->SetScalarParameterValue(TEXT("Stone"),.86f);
            CastChecked<UMaterialInstanceDynamic>(Trim->GetMaterial(0))->SetScalarParameterValue(TEXT("Detail"),.84f);
            Ochre = Finish({.72f,.291f,.047f});
            Glass = Finish({.025f,.071f,.097f},nullptr,false);
            PaleGlass = Finish({.089f,.175f,.214f},nullptr,false);
        }

        void Put(FBatch* M, FVector P, FVector Size, FRotator R = FRotator::ZeroRotator)
        {
            M->AddInstance(FTransform(R,P+Origin,Size/100.),false);
        }

        void Beam(FBatch* M, FVector A, FVector B, double Width, double Thickness)
        {
            const FVector Axis = B-A;
            Put(M,(A+B)*.5,{Axis.Size(),Width,Thickness},Axis.Rotation());
        }

        // Vertical cedar faces are a separate cut of the existing oak scan.
        // The cap, sill and shadow core close each run. Only the exposed
        // faces, side returns and two narrow bevels need triangles.
        struct FFenceFacing
        {
            KitchenGeometry::FShape Boards[2];
            FRandomStream Grain{58213};

            void Board(bool Darker,FVector Centre,FVector Facing,double Width,double Depth,double Height)
            {
                auto& Surface=Boards[Darker ? 1 : 0];
                const FVector Along=FVector::UpVector;
                const FVector Across=Along^Facing;
                const double U=Grain.FRand(),V=Grain.FRand();
                const double W=Width*.5,D=Depth*.5;
                const double Bevel=.19+.12*Grain.FRand();
                const FVector2D Profile[]={{-W,-D},{-W,D-Bevel},{-W+Bevel,D},
                    {W-Bevel,D},{W,D-Bevel},{W,-D}};
                for(int32 Row=0;Row<2;++Row)
                {
                    const double Z=(Row-.5)*Height;
                    double Run=0.;
                    for(int32 I=0;I<=5;++I)
                    {
                        if(I) Run+=(Profile[I]-Profile[I-1]).Size();
                        const double Side=I<3 ? -1. : 1.;
                        const int32 Band=I<3 ? I : 5-I;
                        const FVector N=Band==0 ? Side*Across : Band==2 ? Facing :
                            (Side*Across+Facing).GetSafeNormal();
                        Surface.Vertex(Centre+Across*Profile[I].X+Facing*Profile[I].Y+Along*Z,
                            N,Along,I,5,Row);
                        Surface.UV.Last()={U+Z/106.,V-Run/106.};
                    }
                }
            }

            void Install(AActor* Rig,UMaterialInterface* Paint) const
            {
                KitchenGeometry::FBuilder Maker{Rig,Paint,nullptr};
                for(int32 I=0;I<2;++I)
                {
                    auto* Wood=Maker.Finish(I ? FLinearColor(.162f,.103f,.064f) :
                        FLinearColor(.232f,.155f,.092f),I ? .87f : .84f);
                    Wood->SetScalarParameterValue(TEXT("Grain"),.89f);
                    Wood->SetScalarParameterValue(TEXT("World"),0.f);
                    auto* Surface=Maker.Skin(Rig->GetRootComponent(),Wood,Boards[I]);
                    Surface->SetLightingChannels(false,false,true);
                    Surface->SetAffectDistanceFieldLighting(false);
                    Surface->ComponentTags.Add(TEXT("CedarFacing"));
                }
            }
        };

        void Hills()
        {
            // Continuous irregular ridgelines avoid the hard intersections
            // of the old ellipsoids. The empty batch supplies the same tagged
            // material to YardLife so haze still follows daylight and weather.
            for(int Layer=0; Layer<2; ++Layer)
            {
                auto* Ridge = Finish(Layer ? FLinearColor(.094f,.163f,.181f) :
                    FLinearColor(.048f,.102f,.077f),nullptr,false,.96f,.93f);
                Ridge->ComponentTags.Add(TEXT("YardHills"));
                Ridge->SetAffectDistanceFieldLighting(false);
                Ridge->SetAffectDynamicIndirectLighting(false);
                const double Radius = Layer ? 17400. : 8800.;
                KitchenGeometry::FShape Terrain;
                constexpr int32 Sides=512;
                for(int32 Row=0; Row<3; ++Row)
                {
                    for(int32 I=0; I<=Sides; ++I)
                    {
                        const double A=-2.*UE_DOUBLE_PI*I/Sides;
                        const double U=A+Layer*1.57;
                        // Low wooded rolls beyond the subdivision. Keep
                        // the far ridge soft, break the nearer one into
                        // uneven runs of crowns without alpha cutouts.
                        const double Crown=FMath::Abs(FMath::Sin(71.*U+1.3*FMath::Sin(13.*U)));
                        const double Crest=(Layer ? .058 : .044)+.009*FMath::Sin(U*7.)
                            +.006*FMath::Sin(U*17.+1.)+.0036*FMath::Sin(U*39.)
                            +(Layer ? .0011 : .0057)*Crown+.0014*FMath::Sin(U*186.);
                        const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
                        const FVector Across(Out.Y,-Out.X,0.);
                        const double Run=.71+.145*Row+.021*FMath::Sin(13.*U);
                        const double Rise=Row==0 ? -.17 : Row==1 ? Crest*.52-.023 : Crest;
                        const FVector N=(-Out*.47+Across*(.11*FMath::Cos(17.*U))+FVector::UpVector).GetSafeNormal();
                        Terrain.Vertex((Out*Run+FVector::UpVector*Rise)*Radius,N,
                            FVector::VectorPlaneProject(Across,N).GetSafeNormal(),I,Sides,Row);
                    }
                }
                auto* Slopes=NewObject<UProceduralMeshComponent>(Owner);
                Slopes->SetMobility(EComponentMobility::Movable);
                Slopes->SetupAttachment(Owner->GetRootComponent());
                Slopes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Slopes->SetCanEverAffectNavigation(false);
                Slopes->SetLightingChannels(false,false,true);
                Slopes->SetCastShadow(false);
                Slopes->SetAffectDistanceFieldLighting(false);
                Slopes->SetAffectDynamicIndirectLighting(false);
                Slopes->SetVisibleInRayTracing(false);
                Slopes->SetMaterial(0,Ridge->GetMaterial(0));
                Terrain.Write(Slopes);
                Slopes->RegisterComponent();
            }
        }

        FBatch* Room()
        {
            // Keep the panes of a room together, but stagger its daily routine
            // relative to both neighbors. The workshop has its own circuit.
            const int Index=(NextRoom++*3)%8;
            if(!Rooms[Index])
            {
                Rooms[Index]=Finish({.049f,.095f,.125f},nullptr,false,.36f);
                Rooms[Index]->ComponentTags.Add(FName(TEXT("HomeGlass48"),Index+1));
            }
            return Rooms[Index];
        }

        void ServiceGate()
        {
            // Recess the gate past both fence returns. The dark backing covers
            // the spaces between slats when viewed end-on through the window.
            constexpr double CenterY = -520.;
            Put(Timber,{2400,270,80},{16,1100,190});
            Put(Timber,{2400,-790,80},{16,60,190});
            Put(Steel,{2400,270,178},{23,1100,6});
            Put(Steel,{2400,-790,178},{23,60,6});
            for(int I=0; I<7; ++I)
                Put(Steel,{2390,-280.+I*182,81},{13,12,192});
            Put(Dark,{2498,CenterY,81},{7,480,192});
            for(double Side : {-1.,1.})
            {
                const double Jamb = CenterY+Side*240.;
                Put(Timber,{2448,Jamb,80},{102,13,190});
                Put(Steel,{2448,Jamb,178},{102,16,6});
                Put(Steel,{2393,Jamb,84},{17,17,198});
                const double LeafY = CenterY+Side*119.;
                for(int I=0; I<13; ++I)
                    Put(Steel,{2491,LeafY,1.+I*14},{9,234,11.5});
                for(double Z : {-9.,177.}) Put(Zinc,{2487,LeafY,Z},{12,236,7});
                for(double Edge : {-1.,1.})
                    Put(Zinc,{2485,LeafY+Edge*114,84},{12,8,188});
                Put(Dark,{2477,CenterY+Side*13.,77},{5,5,27});
            }
        }

        void Street(FBatch* Tar,FBatch* Walk)
        {
            // The street is a separate strip behind the fence, entirely outside
            // the traversable court. Both bends disappear behind the houses.
            Put(Tar,{1190,-1610,-24},{4050,1560,18});
            for(int I=0;I<36;++I)
                Put(Walk,{-142.5+75.*I,-1195,-10.2},{74.5,124,10.4});
            Put(Stone,{1170,-1134,-9.6},{2700,9,12});
            Put(Stone,{1170,-1270,-1.},{2700,10,28});
            auto* Verge=Finish({.071f,.102f,.045f},nullptr,false,.95f,.88f);
            Verge->ComponentTags.Add(TEXT("YardSoil"));
            Put(Verge,{1170,-1370,-11.},{2700,203,10.});
            for(double Side : {-1.,1.})
            {
                const double X=Side<0. ? -180. : 2520.;
                Put(Timber,{X+Side*162.,-1920.,80},{10,948,190});
                Put(Stone,{X+Side*648.,-1610.,125},{18,1560,280});
                Put(Timber,{X+Side*324.,-833.,80},{650,8,190});
                Put(Dark,{X+Side*405.,-2385.,125},{490,18,280});
                constexpr double Step=255.*UE_DOUBLE_PI/24.;
                for(int I=0;I<12;++I)
                {
                    const auto P=Vectra::Yard::Street::Lane(X+Side*Step*(I+.5),true);
                    Put(Walk,{P.X,P.Y,-10.4-I*.01},{42,124,10.4},
                        {0.,FMath::RadiansToDegrees(P.Heading),0.});
                }
                Put(Walk,{X+Side*255.,-1924,-10.35},{124,948,10.4});
            }
        }

        // A few occupied upper floors beyond the fence line. Face the near
        // wall toward the lane. Leave breaks between the roofs for the hills.
        // All of this geometry shares existing non-shadowing box batches.
        void Neighbor(double X, double Front, double Eave, double Rise,
                      FBatch* Wall, FBatch* Sill, bool Balcony)
        {
            const double Dir=Front<0. ? -1. : 1.;
            auto Panel=[&](FBatch* FinishBatch,double U,double Depth,double Z,FVector Size)
            {
                Put(FinishBatch,{X+U,Front+Dir*Depth,Z},Size);
            };
            Panel(Wall,0,235,Eave*.5,{594,470,Eave});
            Panel(Sill,0,-3,Eave-227,{598,13,12});
            // Smooth triangular roof gables replacing 6 stair-stepped box slices.
            {
                auto* Gable=NewObject<UProceduralMeshComponent>(Owner);
                Gable->SetupAttachment(Owner->GetRootComponent());
                Gable->SetMobility(EComponentMobility::Movable);
                Gable->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Gable->SetCanEverAffectNavigation(false);
                Gable->SetLightingChannels(false,false,true);
                Gable->SetCastShadow(false);
                Gable->SetRelativeLocation(Origin);
                const double YCenter=Front+Dir*235., HalfD=235., HalfW=296.5;
                const FVector A0(X-HalfW,YCenter-HalfD,Eave), B0(X-HalfW,YCenter+HalfD,Eave), C0(X-HalfW,YCenter,Eave+Rise);
                const FVector A1(X+HalfW,YCenter-HalfD,Eave), B1(X+HalfW,YCenter+HalfD,Eave), C1(X+HalfW,YCenter,Eave+Rise);
                const TArray<FVector> Pts={A0,B0,C0, B1,A1,C1};
                const TArray<FVector> Norms={FVector(-1,0,0),FVector(-1,0,0),FVector(-1,0,0), FVector(1,0,0),FVector(1,0,0),FVector(1,0,0)};
                const TArray<FVector2D> UVs={{0,0},{1,0},{.5,1}, {0,0},{1,0},{.5,1}};
                const TArray<int32> Tris={0,1,2, 0,2,1, 3,4,5, 3,5,4};
                Gable->CreateMeshSection_LinearColor(0,Pts,Tris,Norms,UVs,{},{},false);
                Gable->SetMaterial(0,Wall->GetMaterial(0));
                Gable->RegisterComponent();
            }
            for(double S : {-1.,1.})
                Beam(Hardware,{X,Front+Dir*235.,Eave+Rise+7.},
                    {X,Front+Dir*(235.+S*267.),Eave-7.},642,23);
            Panel(Hardware,0,235,Eave+Rise+16,{647,19,9});
            Panel(Stained,0,-19,Eave-21,{641,34,15});
            Panel(Hardware,0,-39,Eave-19,{643,12,11});
            Panel(Hardware,-261,-9,Eave*.5-11.,{9,12,Eave-22.});
            const double Stack=Balcony ? -186. : 201.;
            Panel(Brick[2],Stack,192,Eave+Rise+30.,{54,63,126});
            Panel(Sill,Stack,192,Eave+Rise+95.,{66,76,8});
            for(double U : {-11.,11.})
                Panel(Brick[1],Stack+U,192,Eave+Rise+112.,{14,17,28});

            for(int I=-1; I<=1; ++I)
            {
                const double U=I*174.;
                const bool French=Balcony && I==0;
                const double Top=Eave-47.;
                const double H=French ? 176. : 125.;
                Panel(Hardware,U,-5,Top-H*.5,{121,11,H+12.});
                auto* Pane=Room();
                for(double S : {-1.,1.})
                    Panel(Pane,U+S*27.,-12,Top-H*.5,{50,4,H-5.});
                Panel(Sill,U,-14,Top-H-6.,{132,28,8});
                // Blinds stop at different heights.
                const double Drop=French ? 9. : 14.+(I+1)*9.+(Dir>0. ? 0. : 12.);
                Panel(Balcony ? Pickets : Sill,U,-15,Top-Drop*.5,{109,3,Drop});
                Panel(Hardware,U,-17,Top-Drop,{111,4,4});
                // Upper meeting rail and two sets of painted shutters.
                // Keep the French doors clear all the way down to the deck.
                if(!French)
                    Panel(Hardware,U,-15,Top-H*.52,{112,3,4});
                if(!Balcony && I!=0)
                {
                    for(double S : {-1.,1.})
                    {
                        const double Jamb=U+S*78.;
                        Panel(Hardware,Jamb,-5,Top-H*.5,{27,8,H});
                        for(double Z:{Top-13.,Top-H+13.})
                            Panel(Stained,Jamb,-10,Z,{26,3,5});
                    }
                }
            }
            if(!Balcony) return;
            const double Deck=Eave-232.;
            Panel(Sill,0,-58,Deck,{251,120,12});
            Panel(Hardware,0,-114,Deck+100,{252,7,6});
            Panel(Hardware,0,-114,Deck+17,{249,5,5});
            for(int I=-6;I<=6;++I)
                Panel(Hardware,I*20.,-114,Deck+52.,{3,4,94});
            for(double S : {-1.,1.})
            {
                Panel(Hardware,S*120.,-57,Deck+100,{6,114,6});
                Beam(Hardware,{X+S*106.,Front,Deck-67.},{X+S*106.,Front-Dir*101.,Deck-6.},6,7);
            }
            // Folding chair behind the rail, facing the shared yard.
            Panel(Stained,-78,-41,Deck+48,{46,43,5});
            for(double U : {-97.,-59.})
            {
                Beam(Stained,{X+U,Front-Dir*25.,Deck+4.},{X+U,Front-Dir*58.,Deck+47.},4,5);
                Beam(Stained,{X+U,Front-Dir*58.,Deck+4.},{X+U,Front-Dir*25.,Deck+47.},4,5);
            }
            Panel(Pickets,-78,-22,Deck+69,{46,5,44});
            // Striped porch throw drying over one end of the railing.
            // Alternate the occupied side on the two overlooking porches.
            const double Drape=X>1000. ? 58. : -43.;
            Panel(Sill,Drape,-114,Deck+104,{56,11,3});
            Panel(Sill,Drape,-119,Deck+80,{56,3,48});
            Panel(Sill,Drape,-109,Deck+92,{56,3,24});
            for(double Z:{60.,65.}) Panel(Brick[2],Drape,-121,Deck+Z,{56,2,2});
        }

        void Surroundings()
        {
            // The side fences meet the back wall above eye height.
            auto* Tar = Finish({.067f,.071f,.076f},nullptr,true,.89f,.98f);
            Tar->ComponentTags.Add(TEXT("YardPaving"));
            CastChecked<UMaterialInstanceDynamic>(Tar->GetMaterial(0))->SetScalarParameterValue(TEXT("SurfaceSlot"),5.f);
            Put(Tar,{1285,0,-24},{2450,1660,18});
            // Give the lane its own finishes. Wetting the shared Stone batch
            // would also turn the sheltered window frames glossy in rain.
            FBatch* Slab[] = {Finish({.215f,.211f,.19f},nullptr,false,.76f,.55f),
                Finish({.190f,.195f,.185f},nullptr,false,.74f,.82f),
                Finish({.234f,.228f,.205f},nullptr,false,.79f,.86f)};
            for(auto* Surface:Slab) Surface->ComponentTags.Add(TEXT("YardPaving"));
            Neighbor(1800.,1490.,487.,111.,Brick[3],Slab[0],true);
            Neighbor(1130.,1920.,418.,82.,Stained,Slab[1],false);
            Neighbor(-1090.,2600.,445.,118.,Brick[0],Slab[2],false);
            Neighbor(338.,2310.,490.,137.,Pickets,Slab[2],true);
            Neighbor(1507.,-1590.,457.,93.,Brick[2],Slab[2],false);
            FRandomStream Weather(843);
            // Recess the asphalt under the two concrete aprons by 1 cm.
            for(int I=0; I<7; ++I)
                for(int J=-4; J<4; ++J)
                    if(I<3 || (I==5 && J>=-1) || (I==6 && J>=0))
                        Put(Slab[Weather.RandRange(0,2)],{167.+I*198,J*206.+103,-15.6},{197.1,205.1,3.2});
            Put(Dark,{654,0,-13.85},{16,1640,.5});
            // The court covers the channel between Y=290 and Y=796.
            for(int I=-90; I<=90; ++I)
                if(I<33 || I>88) Put(Hardware,{654,I*9.,-13.46},{15,3,.38});
            for (double X : {646.5,661.5})
                Put(Hardware,{X,0,-13.4},{1.6,1640,.53});
            for(int I=-9; I<=9; ++I)
                Put(Hardware,{654,I*90.,-13.32},{15,5,.45});

            // The planting sits at grade. A wider pocket to the left makes
            // space for the tree's root flare without moving the grass line.
            auto* Soil = Finish({.064f,.041f,.024f},nullptr,false,.98f,.97f);
            Soil->ComponentTags.Add(TEXT("YardSoil"));
            Put(Soil,{372.5,-7.5,-14.6},{75,815,3.2});
            Put(Soil,{442,-235,-14.6},{64,136,3.2});
            Put(Stone,{331,-7.5,-11.5},{8,831,8});
            Put(Stone,{414,-359,-11.5},{8,112,8});
            Put(Stone,{414,116.5,-11.5},{8,567,8});
            Put(Stone,{478,-235,-11.5},{8,152,8});
            for(double Y : {-419.,404.}) Put(Stone,{376.5,Y,-11.5},{83,8,8});
            for(double Y : {-307.,-163.}) Put(Stone,{446,Y,-11.5},{56,8,8});

            // Board fence along each side of the lane.
            FFenceFacing Lane;
            for(double S : {-1.,1.})
            {
                const double Y = S*820.;
                // Low cedar at the roadside, full privacy at the court.
                const double H=S<0. ? 43. : 160.;
                const double Z=17.+H*.5;
                Put(Stone,{1234,Y,1},{2340,14,32});
                Put(Timber,{1234,Y,Z},{2340,5,H});
                for(int I=0; I<167; ++I)
                {
                    const double Depth=Weather.FRandRange(3.1f,4.1f);
                    Lane.Board(Weather.FRand()<=.29f,{72.+14*I,Y-4*S,Z+.25},{0,-S,0},13.3,Depth,H+1.);
                }
                for(int I=0; I<=16; ++I)
                {
                    const double X=72.+145*I;
                    Put(Steel,{X,Y-8*S,Z},{8,8,H+2.});
                    Put(Hardware,{X,Y-6*S,H+24.},{13,16,4});
                    Put(Hardware,{X,Y-8*S,20},{10,9,11});
                }
                // Below the cap the top and bottom boards fasten to the
                // posts, within the existing fence line and away from play.
                Put(Stained,{1234,Y-7.3*S,S<0. ? 26. : 40.},{2340,3.6,10});
                Put(Stained,{1234,Y-7.3*S,S<0. ? 50. : 151.},{2340,3.6,10});
                Put(Steel,{1234,Y,H+20.},{2340,18,5});
            }
            Lane.Install(Owner,Paint);
            ServiceGate();
            Street(Tar,Slab[1]);

            // The sconce and lamp stay outside both the working garage and
            // the entrance lane. Leave clearance between garage and homes.
            Put(Stone,{1223,46,0},{41,41,30});
            Put(Pipe,{1223,46,183},{9,9,340});
            Beam(Steel,{1223,46,338},{1168,46,361},6,6);
            Put(Steel,{1152,46,362},{49,27,10});
            Put(Trim,{1152,46,355},{42,21,5});

            // A shallow standing-seam awning just above the office lintel.
            Beam(Zinc,{71,0,259},{156,0,247},458,5);
            Put(Steel,{156,0,245},{7,460,9});
            for(int I=-4; I<=4; ++I)
                Beam(Steel,{73,I*54.,255},{155,I*54.,243},4,5);
            for(double S : {-1.,1.})
            {
                Put(Steel,{76,202*S,227},{7,6,55});
                Beam(Steel,{76,202*S,204},{143,202*S,245},4,5);
            }

            // Fictional paired homes past the herb rail. Gabled slate roofs,
            // masonry stacks, sash blinds and a shallow dormer break up the
            // old flat skyline. Keep both original roof decks for occlusion.
            for(int I=0; I<2; ++I)
            {
                const double X = 5.+508*I;
                const double Y = -1715.+I*104;
                const double Eave = 480.-74*I;
                Put(I ? Stone : Trim,{X,Y,Eave*.5},{510,540,Eave});
                Put(Steel,{X,Y,Eave+4},{536,587,11});
                Put(Zinc,{X,Y,Eave+12},{522,567,6});
                const double Rise=I ? 91. : 136.;
                const double Peak=Eave+Rise+15.;
                for(double S : {-1.,1.})
                    Beam(Hardware,{X,Y,Peak},{X,Y+S*293.,Eave+15.},541,13);
                Put(Stained,{X,Y,Peak+6.},{547,15,6});
                // Smooth triangular roof gables replacing 11 stair-stepped box courses.
                {
                    auto* Gable=NewObject<UProceduralMeshComponent>(Owner);
                    Gable->SetupAttachment(Owner->GetRootComponent());
                    Gable->SetMobility(EComponentMobility::Movable);
                    Gable->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Gable->SetCanEverAffectNavigation(false);
                    Gable->SetLightingChannels(false,false,true);
                    Gable->SetCastShadow(false);
                    Gable->SetRelativeLocation(Origin);
                    const double HW=256.5, HD=293., Z0=Eave+15., Z1=Eave+15.+Rise;
                    const FVector L0(X-HW,Y-HD,Z0), L1(X-HW,Y+HD,Z0), L2(X-HW,Y,Z1);
                    const FVector R0(X+HW,Y-HD,Z0), R1(X+HW,Y+HD,Z0), R2(X+HW,Y,Z1);
                    const TArray<FVector> Pts={L0,L1,L2, R1,R0,R2};
                    const TArray<FVector> Norms={FVector(-1,0,0),FVector(-1,0,0),FVector(-1,0,0), FVector(1,0,0),FVector(1,0,0),FVector(1,0,0)};
                    const TArray<FVector2D> UVs={{0,0},{1,0},{.5,1}, {0,0},{1,0},{.5,1}};
                    const TArray<int32> Tris={0,1,2, 0,2,1, 3,4,5, 3,5,4};
                    Gable->CreateMeshSection_LinearColor(0,Pts,Tris,Norms,UVs,{},{},false);
                    Gable->SetMaterial(0,(I ? Stained : Pickets)->GetMaterial(0));
                    Gable->RegisterComponent();
                }
                Put(Brick[I],{X-160,Y-41.,Eave+Rise*.5+33.},{51,63,Rise+57.});
                Put(Hardware,{X-160,Y-41.,Peak+47.},{60,72,9});
                Put(Brick[2],{X-160,Y-41.,Peak+58.},{27,33,17});
                if(!I)
                {
                    Put(Pickets,{X+89.,Y+177.,Eave+80.},{126,125,85});
                    Put(Hardware,{X+89.,Y+183.,Eave+126.},{140,166,10},{0.,0.,-5.});
                    Put(Hardware,{X+89.,Y+241.,Eave+88.},{82,6,64});
                    auto* Pane=Room();
                    for(double S : {-1.,1.})
                        Put(Pane,{X+89.+S*18.,Y+245.,Eave+88.},{32,3,54});
                }
                Put(Hardware,{X,Y+271,Eave-13},{511,6,7});
                Put(Pipe,{X+214,Y+277,(Eave+148)*.5},{9,9,Eave-176});
                for(double Z : {198.,Eave-33.}) Put(Hardware,{X+214,Y+277,Z},{12,14,5});
                Put(Hardware,{X+214,Y+277,Eave-15},{14,17,18});
                for(double Offset : {-124.,124.})
                {
                    const double Z = Eave-114;
                    Put(Timber,{X+Offset,Y+272,Z},{129,9,137});
                    Put(Trim,{X+Offset,Y+282,Z-71},{140,29,8});
                    Put(Hardware,{X+Offset,Y+279,Z+70},{144,18,5});
                    const double Drop=(Offset>0. ? 18. : 46.)+I*17.;
                    Put(I ? Stained : Pickets,{X+Offset,Y+281,Z+60.-Drop*.5},{116,3,Drop});
                    Put(Hardware,{X+Offset,Y+283,Z+59.-Drop},{118,3,4});
                    Put(Hardware,{X+Offset,Y+281,Z-12},{116,3,4});
                    auto* Pane=Room();
                    for(double S : {-1.,1.})
                    {
                        Put(Pane,{X+Offset+S*30,Y+278,Z-19},{54,3,78});
                        Put(Pane,{X+Offset+S*30,Y+278,Z+41},{54,3,34});
                    }
                    if(!I && Offset>0.)
                    {
                        // A single through-window air conditioner with its
                        // slope bracket and three broad vent rows.
                        Put(Hardware,{X+Offset,Y+298,Z-44},{78,39,43});
                        Put(Stained,{X+Offset,Y+319,Z-44},{69,4,34});
                        for(int32 K=0;K<3;++K)
                            Put(Hardware,{X+Offset,Y+322,Z-54.+K*10.},{68,4,5});
                        Beam(Hardware,{X+Offset,Y+272,Z-111},{X+Offset,Y+312,Z-65},6,5);
                    }
                }
            }
        }

        void Patio(UStaticMesh* Cylinder)
        {
            // Ground-floor patio, continuous with the apartment floor and 14 cm
            // above the common lane. Keep the entry axis free for the walk test.
            auto* Paving = Finish({.234f,.215f,.186f},nullptr,false,.82f,.91f);
            Paving->ComponentTags.Add(TEXT("YardPaving"));
            Glass->ComponentTags.Add(TEXT("YardWindows"));
            PaleGlass->ComponentTags.Add(TEXT("YardWindows"));
            Put(Dark,{196,505,-9.5},{252,460,14});
            for(int X=0;X<5;++X)
                for(int Y=0;Y<9;++Y)
                    Put(Paving,{95.2+X*50.4,275.+(Y+.5)*(460./9.),-1.35},
                        {49.9,460./9.-.5,2.85});
            for(double Y : {275.,735.})
            {
                Put(Steel,{196,Y,8},{252,4,5});
                Put(Timber,{196,Y,96},{262,10,4});
                for(int I=0; I<=18; ++I)
                    Put(Steel,{70.+I*14,Y,47},{I%9 ? 2. : 5.,5,94});
            }
            // Keep the shelf at 98 cm. The rolling gate runs on the outer
            // face of the rail, clear of both the shelf and the door axis.
            for(double Y : {554.,678.}) Put(Steel,{322,Y,49},{6,6,98});
            for(int I=0;I<2;++I)
            {
                const double Start=I ? 678. : 275.;
                const double Width=I ? 57. : 279.;
                const int Count=I ? 4 : 21;
                Put(Steel,{322,Start+Width*.5,8},{4,Width,5});
                Put(Timber,{322,Start+Width*.5,96},{10,Width,4});
                for(int J=1;J<Count;++J)
                    Put(Steel,{322,Start+Width*J/Count,47},{4,J%7 ? 2. : 5.,94});
            }
            Put(Zinc,{323,616,-1},{9,120,2.3});
            Put(Stone,{337,616,-10.5},{30,120,7});
            Put(Steel,{351,616,-7.4},{3,120,1.6});

            // Render the outside of the apartment on the sun channel too.
            // The door slides inside this casing, never through the trim.
            Put(Trim,{70.5,392,137},{1,344,304});
            Put(Trim,{70.5,696,137},{1,28,304});
            Put(Trim,{70.5,623,254},{1,118,72});
            Put(Zinc,{70,459,296},{26,510,15});
            Put(Trim,{74,0,31},{2,443,92});
            Put(Stone,{74,0,79},{12,445,4});
            Put(Trim,{73,0,259},{3,444,64});
            for(double Sign : {-1.,1.})
                Put(Trim,{73,Sign*208.,153},{3,28,151});
            Put(Zinc,{74,221,137},{9,8,306});
            Put(Zinc,{75,392,8},{8,341,16});
            // Drain the canopy into a short downpipe at the wall return.
            // Keep the lamp, sliding door, herb shelf and walking line free.
            Put(Pipe,{80,231,131},{8.2,8.2,252});
            Put(Hardware,{80,231,256},{14,14,17});
            for(double Z : {24.,138.,230.})
            {
                Put(Hardware,{74,231,Z},{7,6,5});
                Put(Hardware,{80,231,Z},{9.4,9.4,2.8});
            }
            Put(Stone,{74,392,18},{7,339,5});
            Put(Hardware,{74,302,189},{5,38,31});
            Put(Zinc,{78,302,205},{14,43,3},{-9,0,0});
            for(int I=0;I<6;++I)
                Put(Hardware,{79,302,177.+I*4.5},{8,35,1.6},{-24,0,0});
            for(double Y : {283.,321.}) Put(Hardware,{77,Y,189},{7,2.6,31});
            Put(Stone,{68,-520,80},{8,600,190});
            Put(Steel,{68,-520,177},{12,600,6});
            // A return links the privacy screen to the north corner.
            Put(Timber,{70,722,81},{7,26,192});
            Put(Timber,{195,744,81},{255,5,192});
            for(int I=0; I<10; ++I)
                Put(Cedar,{82.+I*24,740,88},{22,3,175});
            Put(Steel,{196,740,179},{250,8,6});

            // A shielded porch light beside the pocket. Warm glass, no extra
            // shadow-casting light or per-frame animation on the patio.
            auto* Frost = Finish({.83f,.53f,.26f},Cylinder,false,.46f,.44f);
            CastChecked<UMaterialInstanceDynamic>(Frost->GetMaterial(0))->SetScalarParameterValue(TEXT("Emission"),.7f);
            Put(Steel,{73,526,177},{5,14,28});
            Put(Dark,{77,526,181},{12,6,6});
            Put(Frost,{84,526,177},{11,11,20});
            for(double Z : {166.,188.}) Put(Pipe,{84,526,Z},{14,14,3});
            for(double S : {-1.,1.}) Put(Steel,{86,526+S*6,177},{1,1,20});

            // The matching six planters are batched with the trees in PlantYard().
            Put(Timber,{193,257,70},{164,36,5});
            for(double X : {138.,245.})
            {
                Put(Steel,{X,258,66},{4,39,4});
                Beam(Steel,{X,274,37},{X,242,66},3,3);
            }

            // Garden beyond the north sash. Enclose sightlines back to both
            // ends of the hedge so steep downward looks cannot see under the lot.
            auto* Turf = Finish({.067f,.116f,.042f},nullptr,true,.91f,.97f);
            Turf->ComponentTags.Add(TEXT("YardSoil"));
            Put(Turf,{-635,1212,-24},{1410,1004,18});
            Put(Timber,{-1335,1212,80},{9,1004,190});
            Put(Timber,{65,1212,80},{9,1004,190});
            // A shared cedar fence, right up to the corner visible through
            // the sash. Break up the long uniform wall at a grazing angle.
            FFenceFacing Garden;
            FRandomStream Cut(4192);
            for(int I=0;I<68;++I)
                Garden.Board(Cut.FRand()<.27f,{58,718.+I*14.75,80},{-1,0,0},14.,5.5,190.);
            for(int I=0;I<7;++I)
                Put(Steel,{53,717.+I*158,81},{7,9,192});
            Put(Steel,{59,1212,178},{19,1004,6});
            Put(Timber,{-635,1705,80},{1400,9,190});
            Put(Steel,{-635,1705,178},{1400,14,6});
            for(int I=0;I<94;++I)
                Garden.Board(Cut.FRand()<.27f,{-1324.+I*14.75,1699.,80},{0,-1,0},14.,3.4,190.);
            Garden.Install(Owner,Paint);
            for(int I=-7;I<2;++I)
                Put(Steel,{I*160.-145,1698,81},{7,7,193});
            for(double Z : {22.,139.})
            {
                Put(Stained,{-635,1696,Z},{1394,3,11});
                Put(Stained,{54,1212,Z},{3,1000,11});
            }
            // Small roofed nest box tucked against the rear fence beyond
            // the common bench, away from the squirrel's running line.
            Put(Stained,{-286,1691,153},{9,9,107});
            Put(Pickets,{-286,1679,187},{23,19,32});
            Put(Hardware,{-286,1670,193},{6,2,6},{45.,0.,0.});
            Put(Stained,{-286,1677,171},{26,25,3});
            for(double S : {-1.,1.})
                Beam(Hardware,{-286,1677,211},{-286.+S*16.,1677,201},29,3);
            Put(Pickets,{-286,1679,204},{13,19,5});
            for(int I=0;I<11;++I)
                Put(Paving,{-659.+I*63,1005,-13},{62,91,4});
            for(int I=0;I<4;++I)
                Put(Paving,{-29,927.5-I*63.,-13},{91,62,4});
            // A common garden bench opposite the aperture provides scale.
            for(double X : {-305.,-169.})
            {
                for(double Y : {1080.,1117.}) Put(Steel,{X,Y,6},{6,6,42});
                Put(Steel,{X,1099,25},{6,49,5});
                Beam(Steel,{X,1117,23},{X,1128,82},6,6);
                for(double Y : {1080.,1117.}) Put(Hardware,{X,Y,-13.8},{13,12,2.5});
                for(int I=0;I<3;++I)
                    Put(Hardware,{X,1114.6+2.8*I,47.+15*I},{2.,1.6,2.},{0,0,10});
            }
            for(int I=0;I<4;++I) Put(Cedar,{-237,1082.+I*11,30},{164,10,5});
            for(int I=0;I<3;++I) Put(Timber,{-237,1117.+2.8*I,47.+15*I},{164,4,13},{0,0,10});
        }

        // A shallow loading bay joins the taller original brick shop.
        void Roof(double Y, double Rise)
        {
            // Smooth triangular timber gable replacing 45 stair-stepped slices.
            {
                auto* Gable=NewObject<UProceduralMeshComponent>(Owner);
                Gable->SetupAttachment(Owner->GetRootComponent());
                Gable->SetMobility(EComponentMobility::Movable);
                Gable->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Gable->SetCanEverAffectNavigation(false);
                Gable->SetLightingChannels(false,false,true);
                Gable->SetCastShadow(false);
                Gable->SetRelativeLocation(Origin);
                const double Z0=237., Z1=237.+Rise+1., HD=225., X0=796.5, X1=811.5;
                const TArray<FVector> Pts={
                    {X0,Y-HD,Z0},{X0,Y+HD,Z0},{X0,Y,Z1},
                    {X1,Y+HD,Z0},{X1,Y-HD,Z0},{X1,Y,Z1}
                };
                const TArray<FVector> Norms={
                    {-1,0,0},{-1,0,0},{-1,0,0},
                    {1,0,0},{1,0,0},{1,0,0}
                };
                const TArray<FVector2D> UVs={{0,0},{1,0},{.5,1},{0,0},{1,0},{.5,1}};
                const TArray<int32> Tris={0,1,2, 0,2,1, 3,4,5, 3,5,4};
                Gable->CreateMeshSection_LinearColor(0,Pts,Tris,Norms,UVs,{},{},false);
                Gable->SetMaterial(0,Timber->GetMaterial(0));
                Gable->RegisterComponent();
            }
            Put(Steel,{794,Y,237},{12,450,9});
            for(double S : {-1.,1.})
            {
                Beam(Zinc,{998,Y,240+Rise},{998,Y+S*225,240},474,6);
                Beam(Steel,{759,Y,240+Rise},{759,Y+S*225,240},7,13);
                for(int I=1; I<10; ++I)
                    Beam(Steel,{764.+I*46,Y,244+Rise},{764.+I*46,Y+S*225,244},2.6,3);
            }
            Put(Steel,{996,Y,244+Rise},{480,11,7});
            // High louver to ventilate the roof space.
            if(Rise<58.) return;
            Put(Dark,{795,Y,270},{4,76,34});
            for(int I=0; I<5; ++I)
                Put(Zinc,{792,Y,259.+I*5.5},{6,70,2.6},{18,0,0});
        }

        // Two homes on the old paired gable footprint. Each window uses one
        // clock-driven room finish so its upper/lower panes light together.
        void Sash(double Y,double Bottom,double W,double H,bool Cream,int Drop)
        {
            auto* Frame=Cream ? Trim : Zinc;
            auto* Pane=Room();
            const double Z=Bottom+H*.5;
            Put(Dark,{795,Y,Z},{9,W+12.,H+14.});
            Put(Pane,{789,Y,Z},{4,W,H});
            Put(Frame,{784,Y,Bottom-4.},{21,W+22.,8});
            Put(Frame,{787,Y,Bottom+H+4.},{14,W+16.,8});
            for(double S:{-1.,1.})
            {
                Put(Frame,{786,Y+S*(W*.5+2.),Z},{10,6,H});
                Put(Frame,{785,Y+S*W*.25,Z},{5,2.4,H});
            }
            Put(Frame,{784,Y,Z},{6,5,H});
            Put(Frame,{783,Y,Z+7.},{7,W,4});
            Put(Frame,{784,Y,Bottom+H-18.},{6,W,2});
            if(Drop)
            {
                Put(Cream ? Pickets : Stone,{785,Y,Bottom+H-Drop*.5},{3,W-4.,double(Drop)});
                Put(Steel,{781,Y,Bottom+H-Drop},{5,W,3});
            }
        }

        void Homes(UStaticMesh* Cylinder)
        {
            FRandomStream Kiln(977);
            auto* Sage=Finish({.115f,.213f,.204f},nullptr,false,.72f,.73f);
            auto* Glaze=Finish({.39f,.133f,.079f},Cylinder,false,.49f,.6f);
            auto* Leaf=Finish({.084f,.203f,.061f},nullptr,false,.78f);
            for(int I=0;I<2;++I)
            {
                const double Y=I*450.;
                const double D=I ? -1. : 1.;
                const double H=I ? 484. : 514.;
                const double Entry=Y+D*126.;
                const double Bay=Y-D*75.;
                Put(Stone,{1010,Y,-3},{420,450,29});
                Put(Timber,{1010,Y,H*.5},{420,450,H});
                // Flemish bond lower floor, clapboard above a projecting cornice.
                for(int Row=0;Row<28;++Row)
                {
                    const double Z=16.+Row*8.5;
                    for(int J=0;J<20;++J)
                    {
                        const double U=Y-213.75+22.5*J+(Row%2)*10.;
                        if((Z<218. && FMath::Abs(U-Entry)<52.) ||
                           (Z>67. && Z<210. && FMath::Abs(U-Bay)<98.)) continue;
                        Put(Brick[Kiln.RandRange(0,3)],{799,U,Z},{4,21.8,8.});
                    }
                }
                Put(Trim,{793,Y,252},{18,451,13});
                for(double Z=264.;Z<H;Z+=13.)
                    Put(I ? Pickets : Sage,{798,Y,Z},{6,448,13.4},{-8,0,0});
                for(double Side:{-1.,1.})
                    Put(Trim,{792,Y+Side*219.,H*.5},{13,11,H});
                Put(Stone,{789,Entry,-1},{53,131,25});
                Put(Stone,{749,Entry,-8.},{31,139,13});
                Put(Trim,{792,Entry,115},{15,108,213});
                Put(I ? Stained : Steel,{781,Entry,112},{8,94,204});
                for(double Z:{53.,109.})
                    Put(I ? Timber : Sage,{776,Entry,Z},{4,73,47});
                Put(Glass,{775,Entry,176},{5,73,52});
                Put(Trim,{772,Entry,176},{3,72,3});
                Put(Trim,{772,Entry,176},{3,3,54});
                Put(Ochre,{771,Entry+D*37.,105},{9,4,17});
                Put(Dark,{787,Entry-D*66.,177},{19,16,31});
                Put(PaleGlass,{775,Entry-D*66.,177},{7,12,22});
                Put(Steel,{780,Entry+D*68.,111},{21,26,33});
                Put(Hardware,{768,Entry+D*68.,125},{7,28,5});
                Sash(Bay,70,180,133,true,I ? 24 : 47);
                Sash(Bay,H-189.,130,126,I!=0,18+I*39);
                Sash(Entry,H-216.,106,164,true,0);
                // A small usable-looking balcony above each covered entrance.
                const double Deck=H-223.;
                Put(Steel,{741,Entry,Deck},{120,185,11});
                Put(Cedar,{741,Entry,Deck+6.},{119,185,4});
                Put(Steel,{685,Entry,Deck+102.},{6,188,6});
                for(int K=-6;K<=6;++K)
                    Put(Steel,{685,Entry+K*15.,Deck+54.},{3,3,94});
                for(double S:{-1.,1.})
                {
                    Put(Steel,{741,Entry+S*90.,Deck+102.},{114,6,6});
                    for(int K=1;K<8;++K) Put(Steel,{685.+K*14,Entry+S*90.,Deck+54.},{3,3,94});
                    Beam(Steel,{792,Entry+S*82.,Deck-52.},{699,Entry+S*82.,Deck-5.},6.,7.);
                }
                if(I)
                {
                    Put(Trim,{680,Entry,Deck+78.},{6,59,53});
                    for(double Z:{60.,66.,94.}) Put(Sage,{676,Entry,Deck+Z},{3,59,3});
                }
                else
                {
                    Put(Cedar,{726,Entry,Deck+51.},{45,51,6});
                    Put(Cedar,{747,Entry,Deck+73.},{6,51,44});
                    for(double S:{-1.,1.})
                        Beam(Timber,{706,Entry+S*21.,Deck+8.},{744,Entry+S*21.,Deck+51.},5.,5.);
                }
                for(int K=0;K<3;++K)
                {
                    const double U=K==0 ? Entry+D*70. : Bay+(K==1 ? -64. : 44.);
                    const double X=K==0 ? 715. : 744.;
                    const double B=K==0 ? Deck+8. : -14.;
                    Put(Glaze,{X,U,B+16.},{33,33,32});
                    Put(Glaze,{X,U,B+32.},{39,39,7});
                    Put(Dark,{X,U,B+36.},{33,33,2});
                    for(int N=0;N<11;++N)
                    {
                        const double A=N*2.4;
                        Beam(Leaf,{X,U,B+36.},{X+19.*FMath::Cos(A),U+19.*FMath::Sin(A),B+46.+(N%4)*7.},7.,2.);
                    }
                }
                Put(Pipe,{778,Y-D*213.,H*.5},{8,8,H});
                Origin.Z+=H-237.;
                Roof(Y,I ? 73. : 102.);
                Origin.Z-=H-237.;
                Put(Brick[I],{1062,Y-119.,H+86.},{45,55,140});
                Put(Stone,{1062,Y-119.,H+157.},{54,64,9});
            }
        }

        void Illuminate()
        {
            // No sky meshes, including at grazing angles through the side panes.
            // Let the same channel-2 sun drive sky scattering and yard shadows.
            auto* Sky = NewObject<USkyAtmosphereComponent>(Owner);
            Sky->SetMobility(EComponentMobility::Movable);
            Sky->SetupAttachment(Owner->GetRootComponent());
            Sky->SetSkyLuminanceFactor({.86f,1.08f,1.36f});
            Sky->SetAerialPerspectiveStartDepth(.03f);
            Sky->RegisterComponent();

            // A low sun rakes the brick and casts the branches across the yard.
            auto* Sun = NewObject<UDirectionalLightComponent>(Owner);
            Sun->SetMobility(EComponentMobility::Movable);
            Sun->SetupAttachment(Owner->GetRootComponent());
            Sun->SetRelativeRotation(FRotator(-33,37,0));
            Sun->SetLightingChannels(true,true,true);
            Sun->SetAtmosphereSunLight(true);
            Sun->SetCastShadows(true);
            Sun->SetLightSourceAngle(2.65f);
            Sun->ContactShadowLength = 0.085f;
            Sun->ComponentTags.Add(TEXT("ApartmentSun"));
            Sun->SetLightColor({1.f,.884f,.746f});
            Sun->SetIntensity(3.45f);
            Sun->SetIndirectLightingIntensity(1.02f);
            Sun->RegisterComponent();

            // Broad sky and reflected pavement fills stay local to channel 2.
            auto Fill = [&](FVector P, FLinearColor Color, float Power, float Radius)
            {
                auto* Lamp = NewObject<UPointLightComponent>(Owner);
                Lamp->SetMobility(EComponentMobility::Movable);
                Lamp->SetupAttachment(Owner->GetRootComponent());
                Lamp->SetRelativeLocation(P);
                Lamp->SetLightingChannels(false,false,true);
                Lamp->SetCastShadows(false);
                Lamp->bUseInverseSquaredFalloff = false;
                Lamp->SetLightFalloffExponent(2.f);
                Lamp->SetLightColor(Color);
                Lamp->SetSourceRadius(110.f);
                Lamp->SetIntensity(Power);
                Lamp->SetAttenuationRadius(Radius);
                Lamp->SetIndirectLightingIntensity(0.f);
                Lamp->RegisterComponent();
            };
            Fill({510,316,940},{.59f,.771f,1.f},1.86f,3300.f);
            Fill({835,-469,117},{1.f,.883f,.714f},.65f,2140.f);
        }
    };
}

void Vectra::BuildYard(AActor* Rig, UStaticMesh* Cube, UStaticMesh* Cylinder, UStaticMesh* Sphere, UMaterialInterface* Paint)
{
    FWorkshopYard Yard(Rig,Cube,Cylinder,Paint);
    Yard.Hills();
    Yard.Surroundings();
    Yard.Patio(Cylinder);
    Yard.Origin = Yard.HomesOffset;
    Yard.Homes(Cylinder);
    for(auto* M : Yard.Batches) { M->RegisterComponent(); }
    Yard.Illuminate();
    Vectra::PlantYard(Rig,Cube,Cylinder,Sphere,Paint);
}
