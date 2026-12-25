#include "WorkshopYard.h"
#include "YardTree.h"
#include "KitchenGeometry.h"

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
        // Keep the two remaining bays and all the loading equipment together.
        const FVector LoadingOffset{600,45,0};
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
                for(double S : {-1.,1.})
                    Panel(I>0 && S>0. ? PaleGlass : Glass,U+S*27.,-12,Top-H*.5,{50,4,H-5.});
                Panel(Sill,U,-14,Top-H-6.,{132,28,8});
                // Blinds stop at different heights. The exposed glass keeps
                // the same daylight and night treatment as the workshop.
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
                    if(I<3 || (I>=5 && J>=-1))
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
                Put(Stone,{1234,Y,1},{2340,14,32});
                Put(Timber,{1234,Y,97},{2340,5,160});
                for(int I=0; I<167; ++I)
                {
                    const double Depth=Weather.FRandRange(3.1f,4.1f);
                    Lane.Board(Weather.FRand()<=.29f,{72.+14*I,Y-4*S,97.25},{0,-S,0},13.3,Depth,161.);
                }
                for(int I=0; I<=16; ++I)
                {
                    const double X=72.+145*I;
                    Put(Steel,{X,Y-8*S,97},{8,8,162});
                    Put(Hardware,{X,Y-6*S,184},{13,16,4});
                    Put(Hardware,{X,Y-8*S,20},{10,9,11});
                }
                // Below the cap the top and bottom boards fasten to the
                // posts, within the existing fence line and away from play.
                Put(Stained,{1234,Y-7.3*S,40},{2340,3.6,10});
                Put(Stained,{1234,Y-7.3*S,151},{2340,3.6,10});
                Put(Steel,{1234,Y,180},{2340,18,5});
            }
            Lane.Install(Owner,Paint);
            ServiceGate();

            // One service lamp at the bend and a short raised verge. The
            // foundation sits on the asphalt and the arm reaches over the lane.
            Put(Stone,{1830,-240,-7},{810,22,16});
            Put(Stone,{1770,-269,1},{34,34,32});
            Put(Pipe,{1770,-269,198},{9,9,362});
            Put(Steel,{1770,-312,380},{8,96,8});
            Beam(Steel,{1770,-269,347},{1770,-307,380},5,5);
            Put(Steel,{1770,-370,377},{29,50,12});
            Put(Trim,{1770,-370,370},{25,44,3});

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
                const double Y = -1370.+I*104;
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
                    for(double S : {-1.,1.})
                        Put(PaleGlass,{X+89.+S*18.,Y+245.,Eave+88.},{32,3,54});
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
                    for(double S : {-1.,1.})
                    {
                        Put(Glass,{X+Offset+S*30,Y+278,Z-19},{54,3,78});
                        Put(PaleGlass,{X+Offset+S*30,Y+278,Z+41},{54,3,34});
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

        // A glazed roof monitor sits on the older, taller bay. Keep the
        // much lower shutter roof plain behind the basketball backboard.
        void RoofMonitor()
        {
            Put(Stained,{1002,0,309},{258,135,70});
            Put(Hardware,{1002,0,344},{277,153,9});
            for(double S : {-1.,1.})
            {
                Beam(Hardware,{1002,0,374},{1002,S*80.,346},282,7);
                Put(Hardware,{1002,S*66.,308},{254,9,6});
                for(int I=0;I<4;++I)
                    Put(I==0 ? Glass : PaleGlass,{911.+I*61,S*69.,325},{55,3,24});
            }
            Put(Hardware,{1002,0,378},{285,11,6});
            for(int I=0;I<3;++I)
            {
                Put(Stained,{1002,0,351.+I*8.},{258,124.-I*42,8});
                Put(I==2 ? Glass : PaleGlass,{871,-41.+I*41,325},{5,36,25});
            }
            // Sheet-metal exhaust, two joining collars and a raised rain cap.
            Put(Hardware,{1061,-147,279},{48,44,45});
            Put(Hardware,{1061,-147,331},{27,27,100});
            for(double Z : {305.,368.}) Put(Hardware,{1061,-147,Z},{30,30,5});
            for(double S : {-1.,1.}) Put(Hardware,{1061,-147+S*12,386},{21,3,14});
            Put(Hardware,{1061,-147,395},{46,45,6});
        }

        void Windows(double Y, int Columns)
        {
            const double Width = Columns*41.;
            Put(Dark,{796,Y,141},{4,Width+12,133});
            Put(Trim,{791,Y,211},{19,Width+28,11});
            Put(Stone,{788,Y,71},{25,Width+21,9});
            for(int I=0; I<Columns; ++I)
            {
                const double PaneY = Y-Width*.5+20.5+41*I;
                for(int J=0; J<3; ++J)
                {
                    if(J==2 && I==1)
                    {
                        // A top-hung transom left open a few inches.
                        Put(PaleGlass,{785,PaneY,181},{3,39.5,39.5},{-21,0,0});
                        Put(Hardware,{778,PaneY,163},{4,41,4},{-21,0,0});
                        for(double S : {-1.,1.})
                            Put(Hardware,{785,PaneY+S*18.5,181},{4,3,40},{-21,0,0});
                    }
                    else Put(J==2 || (I%4==1 && J==1) ? PaleGlass : Glass,
                             {793,PaneY,99.+41*J},{3,39.5,39.5});
                }
            }
            for(int I=0; I<=Columns; ++I)
                Put(Steel,{790,Y-Width*.5+41*I,140},{5,I%2 ? 2.5 : 5.,126});
            for(int J=0; J<=3; ++J)
                Put(Steel,{789,Y,78.5+41*J},{6,Width+5,3.6});
        }

        void Foundry()
        {
            Put(Stone,{1010,225,-1},{420,900,30});
            auto* Mortar = Finish({.173f,.115f,.084f});
            Put(Mortar,{1010,225,126},{420,900,224});
            FRandomStream Kiln(977);
            for(int Row=0; Row<28; ++Row)
            {
                const double Z = 18.+Row*8;
                for(double Y=-225.+(Row%2)*11.25; Y<=675.; Y+=22.5)
                {
                    // Leave the masonry out of the rough openings.
                    if(Z<=210 && ((Z>=75 && FMath::Abs(Y+74)<105) ||
                        FMath::Abs(Y-113)<52 || FMath::Abs(Y-450)<145)) continue;
                    const bool Half = Y==-225. || Y==675.;
                    const double Center = Half ? (Y<0 ? Y+5.625 : Y-5.625) : Y;
                    Put(Brick[Kiln.RandRange(0,3)],{799,Center,Z},{3.8,Half ? 10.5 : 21.7,7.25});
                }
            }
            Roof(0,65);
            Roof(450,29);
            RoofMonitor();
            Windows(-74,5);

            // A painted personnel door with wired glass, pull and rain hood.
            Put(Dark,{795,113,101},{7,111,216});
            Put(Steel,{790,113,99},{4,98,205});
            Put(Steel,{787,113,142},{3,69,82});
            Put(Glass,{785,113,142},{2,61,73});
            Put(Steel,{783,113,142},{2,3,74});
            Put(Steel,{782.5,113,150},{2,62,3});
            Put(Zinc,{787,113,10},{3,98,22});
            for(double Z : {76.,105.}) Put(Pipe,{783,76,Z},{2.6,2.6,12},{90,0,0});
            Put(Pipe,{777,76,90.5},{3,3,32});
            Put(Stone,{766,113,-9.5},{71,134,11});
            Beam(Steel,{797,113,225},{725,113,216},157,5);
            Put(Hardware,{725,113,214},{7,163,10});
            for(double S : {-1.,1.})
                Beam(Zinc,{796,113+S*66,179},{735,113+S*66,214},4,5);

            // Surface-mounted service cabinet, meter and cable conduit in
            // the narrow brick pier. The personnel door swings clear.
            Put(Hardware,{788,191,118},{20,34,49});
            Put(Hardware,{785,191,144},{26,38,4},{-7,0,0});
            Put(Hardware,{776,191,118},{6,31,45});
            Put(Pickets,{772,191,128},{2,22,9});
            Put(Hardware,{771,191,128},{2,18,5});
            Put(Stained,{772,201,106},{3,3,11});
            Put(Hardware,{793,191,177},{5,5,68});
            Put(Hardware,{793,191,53},{5,5,85});
            for(double Z : {23.,80.,167.}) Put(Hardware,{793,191,Z},{10,11,4});

            // Ribbed loading shutter with a line of high inset lights.
            Put(Dark,{794,450,99},{9,304,228});
            Put(Zinc,{787,450,96},{6,285,221});
            for(int I=0; I<15; ++I)
                Put(Steel,{783,450,-8.+I*14.5},{3,285,2});
            for(int I=-2; I<=2; ++I)
            {
                Put(Dark,{781,450.+I*53,153},{4,48,26});
                Put(PaleGlass,{778,450.+I*53,153},{3,42,20});
            }
            Put(Steel,{778,450,215},{32,314,19});
            // Fixed guides with the spring catches and a weather seal.
            for(double S : {-1.,1.})
            {
                const double Jamb=450.+S*146.;
                Put(Hardware,{778,Jamb,97},{13,12,216});
                Put(Hardware,{771,Jamb,36},{7,16,24});
                Put(Hardware,{771,Jamb,191},{7,16,18});
                Put(Hardware,{778,450.+S*108.,47},{8,26,4});
                for(double End : {-11.,11.})
                    Put(Hardware,{780,450.+S*108.+End,47},{9,4,8});
            }
            Put(Hardware,{781,450,-9},{9,281,9});
            for(int I=0;I<2;++I)
            {
                // A pair of high, hooded vents between the shutter lintel
                // and eaves. Neither needs an active light or ticking actor.
                const double Y=264.+I*366.;
                Put(Hardware,{792,Y,184},{11,32,48});
                Put(Hardware,{786,Y,210},{18,36,5},{-12,0,0});
                for(int J=0;J<5;++J)
                    Put(Hardware,{784,Y,167.+J*8},{9,29,4},{-34,0,0});
            }
            for(double Y : {-216.,225.,666.})
            {
                Put(Stone,{793,Y,108},{17,25,246});
                Put(Pipe,{779,Y,111},{9,9,252});
                for(double Z : {19.,164.,227.}) Put(Zinc,{780,Y,Z},{14,13,4});
                Put(Steel,{782,Y,238},{51,26,13});
            }
        }

        void LoadingArea(UStaticMesh* Cylinder)
        {
            // Two guard posts and a pair of painted guide lines.
            auto* Safety = Finish({.829f,.437f,.06f},Cylinder);
            for(double S : {-1.,1.})
            {
                const double Y = 450.+S*167.;
                Put(Ochre,{644,Y,-13.85},{196,6,.5});
                Put(Steel,{697,Y,-13},{29,29,4});
                Put(Safety,{697,Y,35},{14,14,92});
                Put(Pipe,{697,Y,56},{14.5,14.5,13});
                Put(Pipe,{697,Y,82},{15,15,3});
            }

            // Stagger the pallets against the lane verge, clear of the door.
            for(int I=0; I<3; ++I)
            {
                const double X = 905.-I*2.5;
                const double Y = -362.+I*4;
                const double Z = -15.+I*15;
                for(double Offset : {-45.,0.,45.})
                {
                    Put(Cedar,{X,Y+Offset,Z+1.5},{82,15,3});
                    for(double End : {-33.,0.,33.})
                        Put(Timber,{X+End,Y+Offset,Z+7.5},{13,14,9});
                }
                for(int J=-3; J<=3; ++J)
                    Put(J%3 ? Cedar : Timber,{X+J*12.,Y,Z+13.5},{10,114,3});
            }

            // Timber reel standing on its flange, with a short length of cable.
            auto* Endgrain = Finish({.395f,.25f,.135f},Cylinder);
            auto* Rubber = Finish({.023f,.031f,.038f},Cylinder);
            for(double Z : {-11.,50.}) Put(Endgrain,{681,-128,Z},{86,86,6});
            Put(Rubber,{681,-128,19.5},{58,58,55});
            for(int I=0; I<11; ++I) Put(Pipe,{681,-128,-6.+5*I},{59,59,1.7});
            Put(Rubber,{681,-128,53},{11,11,.6});
            for(double S : {-1.,1.})
                for(double T : {-1.,1.})
                    Put(Pipe,{681+S*14,-128+T*14,53.5},{3.2,3.2,1.8});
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
    Yard.Origin = Yard.LoadingOffset;
    Yard.Foundry();
    Yard.LoadingArea(Cylinder);
    for(auto* M : Yard.Batches) { M->RegisterComponent(); }
    Yard.Illuminate();
    Vectra::PlantYard(Rig,Cube,Cylinder,Sphere,Paint);
}
