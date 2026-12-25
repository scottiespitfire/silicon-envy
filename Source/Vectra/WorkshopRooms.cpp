#include "WorkshopRooms.h"
#include "WorkshopEquipment.h"
#include "ModularBay.h"
#include "WorkshopMovement.h"
#include "InteriorJoinery.h"
#include "TimberTop.h"

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
    const FName PatioSliderTag(TEXT("ApartmentPatioLeaf"));
    const FName GearTag[] = {TEXT("EquipBench"),TEXT("EquipPC"),TEXT("EquipMat"),TEXT("EquipDriver"),
        TEXT("EquipPaste"),TEXT("EquipIron"),TEXT("EquipHeat")};
    static_assert(UE_ARRAY_COUNT(GearTag)==int32(Vectra::EquipPrinter));
    const FName DriverTag(TEXT("BenchDriverAtRest"));
    const FName TaskLightTag(TEXT("WorkshopTaskLight")),TaskFillTag(TEXT("WorkshopTaskFill"));
    const FName InsetTag(TEXT("WorkshopBayInset"));
    const FName MainsTag[]={TEXT("WorkshopMainsOriginal"),TEXT("WorkshopMainsInset")};
    const FName DeskLeadTag(TEXT("OfficeLeadCustom"));
    const FName LoosePlugTag(TEXT("WorkshopUnplugged"));
    const FName SashTag(TEXT("ApartmentWindowSash"));

    FVector BayPoint(Vectra::Bay::FPoint Point) { return {Point.X,Point.Y,Point.Z}; }

    // Draw the free end on the floor rather than stretching the lead through
    // a wall. The plug, strain relief and blades use the existing cord batch.
    void LooseLead(InteriorJoinery::FSurface& Shape,FVector Tip,FVector Socket)
    {
        const FVector Along=(Socket-Tip).GetSafeNormal2D();
        const FVector Across=FVector::UpVector^Along;
        const bool Raised=Tip.Z>5.;
        const FVector FloorStart=FVector(Tip.X,Tip.Y,.91)+Along*(Raised ? 28. : 8.);
        const FVector End=FloorStart+Along*(Raised ? 174. : 230.);
        const FVector Mid=(FloorStart+End)*.5+Across*5.;
        Shape.Lead(Tip,Tip+Along*5.-FVector::UpVector*(Raised ? 37. : 0.),
            FloorStart-Along*6.,FloorStart,.5,Across);
        Shape.Lead(FloorStart,Mid-Along*29.,Mid+Along*29.,End,.5,Across);
        const int32 First=Shape.Points.Num();
        Shape.Housing({2.65,0.,1.48},{4.25,4.8,3.},.7);
        Shape.Housing({.31,0.,1.12},{1.74,1.93,1.58},.43);
        for(double Side:{-1.,1.}) Shape.Housing({5.47,Side*.64,1.66},{1.57,.18,.62},.07);
        Shape.Pose(First,{End.X,End.Y,.17},Along.Rotation());
    }

    void DeskPlug(InteriorJoinery::FSurface& Shape,double Y)
    {
        Shape.Housing({54.22,Y,22.},{4.54,5.4,6.4},.84);
    }

    // Paint and powder coat remain dielectric. Only exposed metal gets a
    // metallic response. Fixed surfaces share centimeter-scale projection.
    struct FRoomFinish
    {
        float Roughness = .62f;
        float Detail = .32f;
        float Grain = 0.f;
        float Metallic = 0.f;
        float Emission = 0.f;
        float Cloth = 0.f;
        float Stone = 0.f;
    };

    // One instance batch per shape and finish. Fill each before registration.
    struct FWorkshop
    {
        using FBatch = UInstancedStaticMeshComponent;
        AActor* Owner;
        UStaticMesh* Cube;
        UMaterialInterface* Paint;
        TArray<FBatch*> Batches;
        // Shared room finishes need individual draw groups only for furnishings
        // that can be removed. Keep the original material, mesh and channels.
        int32 Group=INDEX_NONE;
        TMap<FBatch*,FBatch*> ItemBatches[Vectra::EquipPrinter+1];

        FBatch* Finish(FLinearColor Tint, FRoomFinish Surface = {}, UStaticMesh* Shape = nullptr, bool Shadows = true)
        {
            auto* Parts = NewObject<FBatch>(Owner);
            Parts->SetMobility(EComponentMobility::Movable);
            Parts->SetupAttachment(Owner->GetRootComponent());
            Parts->SetStaticMesh(Shape ? Shape : Cube);
            Parts->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Parts->SetCanEverAffectNavigation(false);
            Parts->SetCastShadow(Shadows);
            // Channel 0 keeps contact shadows and local task lights. Channel 1
            // receives the room washes without relighting the office or GPU rigs.
            Parts->SetLightingChannels(true,true,false);
            auto* Material = UMaterialInstanceDynamic::Create(Paint, Parts);
            Material->SetVectorParameterValue(TEXT("Color"), Tint);
            Material->SetScalarParameterValue(TEXT("Roughness"), Surface.Roughness);
            Material->SetScalarParameterValue(TEXT("Detail"), Surface.Detail);
            Material->SetScalarParameterValue(TEXT("Grain"), Surface.Grain);
            Material->SetScalarParameterValue(TEXT("Metallic"), Surface.Metallic);
            Material->SetScalarParameterValue(TEXT("Emission"), Surface.Emission);
            Material->SetScalarParameterValue(TEXT("World"),1.f);
            Material->SetScalarParameterValue(TEXT("Fabric"),Surface.Cloth);
            Material->SetScalarParameterValue(TEXT("Stone"),Surface.Stone);
            Parts->SetMaterial(0, Material);
            Batches.Add(Parts);
            return Parts;
        }

        FBatch *Plaster, *Slate, *Ink, *Steel, *Nickel, *Wood, *Oak, *Copper;
        FBatch *Linen, *Lime, *Black, *Hub;
        FBatch *Enamel, *Handle, *Kraft, *Tape, *Putty, *Fabric, *Diffuser, *Shade;
        FBatch *Casement, *Cushion, *Binding, *BedDiffuser, *TaskDiffuser;

        FWorkshop(AActor* Rig, UStaticMesh* Box, UStaticMesh* Round, UStaticMesh* Sphere, UMaterialInterface* Surface)
            : Owner(Rig), Cube(Box), Paint(Surface)
        {
            Plaster = Finish({.35f,.327f,.29f},{.Roughness=.89f,.Detail=.82f});
            Slate = Finish({.144f,.164f,.188f},{.Roughness=.64f,.Detail=.46f});
            Ink = Finish({.014f,.018f,.024f},{.Roughness=.66f,.Detail=.49f});
            Steel = Finish({.051f,.064f,.081f},{.Roughness=.52f,.Detail=.40f});
            Nickel = Finish({.57f,.60f,.63f},{.Roughness=.46f,.Metallic=1.f});
            Wood = Finish({.169f,.071f,.037f},{.Roughness=.70f,.Detail=.45f,.Grain=.91f});
            Oak = Finish({.328f,.163f,.083f},{.Roughness=.54f,.Detail=.37f,.Grain=.67f});
            Copper = Finish({.79f,.413f,.18f},{.Roughness=.43f,.Metallic=1.f});
            Linen = Finish({.71f,.68f,.59f},{.Roughness=.87f,.Detail=.57f});
            Lime = Finish({.56f,.94f,.012f},{.Roughness=.56f,.Detail=.08f,.Emission=.14f},nullptr,false);
            Black = Finish({.013f,.018f,.023f},{.Roughness=.71f,.Detail=.50f},Round);
            Hub = Finish({.54f,.57f,.60f},{.Roughness=.39f,.Metallic=1.f},Round);
            Enamel = Finish({.075f,.149f,.153f},{.Roughness=.57f,.Detail=.42f});
            Handle = Finish({.66f,.115f,.039f},{.Roughness=.49f,.Detail=.28f},Round);
            Kraft = Finish({.42f,.241f,.12f},{.Roughness=.86f,.Detail=.96f});
            Tape = Finish({.71f,.53f,.29f},{.Roughness=.44f,.Detail=.2f});
            Putty = Finish({.394f,.397f,.355f},{.Roughness=.81f,.Detail=.73f});
            Fabric = Finish({.076f,.091f,.105f},{.Roughness=.94f,.Detail=1.f,.Cloth=1.f});
            Diffuser = Finish({.72f,.81f,.88f},{.Roughness=.67f,.Detail=0.f,.Emission=.96f},Round,false);
            BedDiffuser = Finish({.72f,.81f,.88f},{.Roughness=.67f,.Detail=0.f,.Emission=.96f},Round,false);
            TaskDiffuser = Finish({.72f,.81f,.88f},{.Roughness=.67f,.Detail=0.f,.Emission=.96f},Round,false);
            Shade = Finish({.58f,.395f,.224f},{.Roughness=.89f,.Detail=.9f,.Emission=.30f},Round);
            Diffuser->ComponentTags.Add(TEXT("LivingLens"));
            Shade->ComponentTags.Add(TEXT("LivingShade"));
            BedDiffuser->ComponentTags.Add(TEXT("BedroomLens"));
            TaskDiffuser->ComponentTags.Add(TEXT("WorkLens"));
            Casement = Finish({.53f,.48f,.39f},{.Roughness=.58f,.Detail=.27f});
            Cushion = Finish({.047f,.064f,.071f},{.Roughness=.86f,.Detail=.8f,.Cloth=1.f},Sphere ? Sphere : Round);
            Binding = Finish({.345f,.211f,.129f},{.Roughness=.94f,.Detail=1.f},nullptr,false);
        }

        void Part(FBatch* M, FVector P, FVector Size, FRotator Rotation = FRotator::ZeroRotator)
        {
            if (Group!=INDEX_NONE)
            {
                auto*& Batch=ItemBatches[Group].FindOrAdd(M);
                if (!Batch)
                {
                    Batch=NewObject<FBatch>(Owner);
                    Batch->SetMobility(EComponentMobility::Movable);
                    Batch->SetupAttachment(Owner->GetRootComponent());
                    Batch->SetStaticMesh(M->GetStaticMesh());
                    Batch->SetMaterial(0,M->GetMaterial(0));
                    Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Batch->SetCanEverAffectNavigation(false);
                    Batch->SetCastShadow(M->CastShadow);
                    Batch->SetLightingChannels(true,true,false);
                    Batch->ComponentTags=M->ComponentTags;
                    Batch->ComponentTags.Add(Group==Vectra::EquipPrinter ? FName(TEXT("HomeOfficeGroup")) : GearTag[Group]);
                    Batches.Add(Batch);
                }
                M=Batch;
            }
            M->AddInstance(FTransform(Rotation,P,Size/100.0),false);
        }

        UPointLightComponent* Light(FVector P, FLinearColor Color, float Power, float Reach, bool Shadows = false, bool RoomWash = false,
                   float SourceRadius = 12.f)
        {
            auto* Lamp = NewObject<UPointLightComponent>(Owner);
            Lamp->SetMobility(EComponentMobility::Movable);
            Lamp->SetupAttachment(Owner->GetRootComponent());
            Lamp->SetRelativeLocation(P);
            Lamp->SetCastShadows(Shadows);
            Lamp->bUseInverseSquaredFalloff = false;
            if(RoomWash)
            {
                Lamp->SetLightingChannels(false,true,false);
                Lamp->SetLightFalloffExponent(2.f);
                Lamp->SetIndirectLightingIntensity(0.f);
            }
            Lamp->SetLightColor(Color);
            Lamp->SetSourceRadius(SourceRadius);
            Lamp->SetAttenuationRadius(Reach);
            Lamp->SetIntensity(Power);
            Lamp->RegisterComponent();
            return Lamp;
        }

        USceneComponent* Slider(FName Tag)
        {
            auto* Root = NewObject<USceneComponent>(Owner);
            Root->SetMobility(EComponentMobility::Movable);
            Root->SetupAttachment(Owner->GetRootComponent());
            Root->ComponentTags.Add(Tag);
            Root->RegisterComponent();
            return Root;
        }

        // A lightly tinted pane per sash. Regular static meshes avoid creating
        // instanced shader variants for the engine's translucent material.
        void Glaze(USceneComponent* Parent, FVector P, FVector Size)
        {
            UMaterialInterface* Glass = LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Engine/EngineDebugMaterials/M_SimpleUnlitTranslucent.M_SimpleUnlitTranslucent"));
            if(!Glass) return;
            auto* Pane = NewObject<UStaticMeshComponent>(Owner);
            Pane->SetMobility(EComponentMobility::Movable);
            Pane->SetupAttachment(Parent);
            Pane->SetStaticMesh(Cube);
            Pane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Pane->SetCanEverAffectNavigation(false);
            Pane->SetCastShadow(false);
            Pane->SetRelativeTransform(FTransform(FRotator::ZeroRotator,P,Size/100.));
            auto* Film = UMaterialInstanceDynamic::Create(Glass,Pane);
            Film->SetVectorParameterValue(TEXT("Color"),FLinearColor(.151f,.228f,.278f,.086f));
            Pane->SetMaterial(0,Film);
            Pane->RegisterComponent();
        }

        void PatioDoor()
        {
            // Pocket in the exterior wall stays behind the short side of the
            // workbench. The closed leaf clears the jamb by sliding toward -Y.
            Part(Putty,{65,392,142},{10,344,290});
            Part(Putty,{65,696,142},{10,28,290});
            Part(Putty,{65,623,253},{10,118,70});
            for(double Y : {560.,686.})
                Part(Casement,{65,Y,109},{17,8,218});
            Part(Casement,{65,623,221},{17,135,6});
            Part(Nickel,{65,623,.67},{16,118,1.25});
            for(double X : {60.,70.})
                Part(Steel,{X,623,1.65},{1.2,118,.72});

            auto* LeafRoot = Slider(PatioSliderTag);
            auto* Rails = Finish({.154f,.21f,.209f},{.Roughness=.54f});
            auto* Grip = Finish({.55f,.406f,.203f},{.Roughness=.42f,.Metallic=1.f});
            Rails->SetupAttachment(LeafRoot);
            Grip->SetupAttachment(LeafRoot);
            for(double Y : {567.5,678.5}) Part(Rails,{65,Y,110},{5.4,7,216});
            Part(Rails,{65,623,13},{5.4,104,22});
            Part(Rails,{65,623,213},{5.4,104,10});
            Part(Rails,{65,623,97},{5.4,104,7});
            Part(Rails,{65,623,166},{4,104,3});
            Part(Rails,{65,623,116},{3,3,184});
            // Recessed pulls fit inside the wall pocket on both sides.
            for(double S : {-1.,1.})
            {
                Part(Grip,{65+S*2.9,678,108},{.6,5.6,31});
                Part(Rails,{65+S*3.3,678,108},{.4,3.2,27});
                Part(Grip,{65+S*3.7,679.5,108},{.5,1.4,30});
                for(double Z:{94.6,121.4})
                    Part(Rails,{65+S*4.,679.5,Z},{.17,.75,.17},{0.,0.,30.});
                // Narrow glazing beads travel with the slider in its pocket.
                for(double Y:{571.1,674.9})
                    Part(Rails,{65.+S*1.8,Y,116.},{1.15,.85,184.});
            }
            Glaze(LeafRoot,{65,623,116},{.35,104,184});
        }

        void Floor()
        {
            // Staggered oak boards. Keep the original hard-floor and rug heights.
            Part(Finish({.062f,.038f,.027f}),{-185,240,-5},{512,942,10});
            FBatch* Boards[] = {
                Finish({.211f,.119f,.066f},{.Roughness=.59f,.Detail=.42f,.Grain=.62f}),
                Finish({.184f,.105f,.06f},{.Roughness=.64f,.Detail=.39f,.Grain=.58f}),
                Finish({.229f,.138f,.077f},{.Roughness=.61f,.Detail=.35f,.Grain=.56f})
            };
            for(int I=0;I<3;++I) Boards[I]->ComponentTags.Add(FName(*FString::Printf(TEXT("HomeFloor%d"),I)));
            FRandomStream Planks(704);
            for(int Row=0;Row<46;++Row)
            {
                double X=-430.;
                for(double Length=Planks.FRandRange(48.f,154.f); X<60.; Length=166.)
                {
                    const double End = FMath::Min(60.,X+Length);
                    if(End-X>.22)
                        Part(Boards[Planks.RandRange(0,2)],{(X+End)*.5,-210.+20*Row,-.38},
                            {End-X-.18,19.83,1});
                    X=End;
                }
            }
        }

        void Shell()
        {
            Floor();
            auto* LivingTop=Finish({.35f,.327f,.29f},{.Roughness=.89f,.Detail=.82f});
            auto* BedroomTop=Finish({.394f,.397f,.355f},{.Roughness=.81f,.Detail=.73f});
            LivingTop->ComponentTags.Add(TEXT("LivingCeiling"));
            BedroomTop->ComponentTags.Add(TEXT("BedroomCeiling"));
            Part(LivingTop,{-185,0,290},{512,452,10});
            Part(BedroomTop,{-185,466,290},{512,480,10});
            Plaster->ComponentTags.Add(TEXT("LivingWalls"));
            Putty->ComponentTags.Add(TEXT("BedroomWalls"));
            Part(Plaster,{-435,0,142},{10,440,290});
            Part(Plaster,{-190,-225,142},{520,10,290});
            Part(Putty,{-435,460,142},{10,480,290});
            // Real window opening behind the operable sash.
            Part(Putty,{-371.5,705,142},{137,10,290});
            Part(Putty,{-6.5,705,142},{153,10,290});
            Part(Putty,{-193,705,60},{220,10,124});
            Part(Putty,{-193,705,248},{220,10,76});
            PatioDoor();

            Part(Plaster,{66,0,257},{12,440,58});
            Part(Casement,{63,0,228},{12,400,6});
            Part(Plaster,{61,0,40},{4,400,77});
            Part(Plaster,{58,0,40},{2,398,75});
            Part(Casement,{53,0,78},{18,405,3});
            for(double S : {-1.,1.})
            {
                Part(Plaster,{66,208*S,142},{12,27,290});
                Part(Casement,{61,194*S,152},{9,6,155});
            }

            // Painted domestic casing and a worn oak transition at the old portal.
            Part(Plaster,{-390,220,142},{80,12,290});
            Part(Plaster,{-32.5,220,142},{185,12,290});
            Part(Plaster,{-185,220,257},{490,12,58});
            for(double X : {-354.,-121.})
            {
                Part(Casement,{X,220,114},{8,18,229});
                for(double Y:{210.8,229.2})
                    Part(Casement,{X,Y,114},{4.,1.1,227.9});
            }
            Part(Casement,{-237.5,220,232},{241,18,8});
            for(double Y:{210.8,229.2})
                Part(Casement,{-237.5,Y,232},{237.,1.1,4.});
            Part(Oak,{-237.5,220,.14},{225,15,.28});
            for(double Y : {213.,227.}) Part(Wood,{-237.5,Y,.25},{225,1.25,.24});

            for(double X : {-428.,58.})
            {
                Part(Casement,{X,172,5},{4,784,10});
                Part(Casement,{X,172,10.56},{3.14,784,1.12});
                Part(Casement,{X,172,1.12},{5.14,784,1.94});
                if(X<0) Part(Casement,{X,632,5},{4,136,10});
                else Part(Casement,{X,691,5},{4,18,10});
                Part(Casement,{X,240,281},{4,920,8});
            }
            for(double Y : {-217.,697.})
            {
                Part(Casement,{-185,Y,5},{487,6,10});
                Part(Casement,{-185,Y,281},{487,6,8});
            }

            // The upper profile and lower return leave a shadow line even
            // with the lights off. Stop short of both sliding openings.
            InteriorJoinery::FSurface Trim;
            for(double X:{-426.,56.})
            {
                const FVector Normal(X<0. ? 1. : -1.,0.,0.);
                Trim.Moulding({X,-217.,276.},{X,697.,276.},Normal,8.);
                const double Lip=X+Normal.X*.12;
                Trim.Moulding({Lip,-217.,8.2},{Lip,X<0.?697.:558.,8.2},Normal,2.8);
            }
            for(double Y:{-214.,694.})
            {
                const FVector Normal(0.,Y<0. ? 1. : -1.,0.);
                Trim.Moulding({-426.,Y,276.},{56.,Y,276.},Normal,8.);
                Trim.Moulding({-426.,Y,8.2},{Y<0.?-291.:56.,Y,8.2},Normal,2.8);
            }
            Trim.Moulding({-149.,-214.,8.2},{56.,-214.,8.2},{0.,1.,0.},2.8);
            Trim.Moulding({-294.,-206.,227.7},{-146.,-206.,227.7},{0.,1.,0.},4.);
            Trim.Moulding({-310.,686.,118.},{-76.,686.,118.},{0.,-1.,0.},4.);
            Trim.Install(Owner,Casement->GetMaterial(0),true);

            // Warm sculpted pleated linen drum in the living room, shallow flush light above the hobby table.
            Part(Black,{-197,0,281},{19,19,8});
            Part(Black,{-197,0,265},{1.2,1.2,26});
            {
                auto* Drum=NewObject<UProceduralMeshComponent>(Owner);
                Drum->SetupAttachment(Owner->GetRootComponent());
                Drum->SetMobility(EComponentMobility::Movable);
                Drum->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Drum->SetCanEverAffectNavigation(false);
                Drum->SetLightingChannels(true,true,false);
                Drum->SetCastShadow(false);
                Drum->ComponentTags.Add(TEXT("LivingShade"));
                constexpr int32 Segs=96;
                constexpr double BottomR=24.4, TopR=22.4, BotZ=239.8, TopZ=258.2, PleatAmp=0.46;
                TArray<FVector> Pts, Norms;
                TArray<FVector2D> UVs;
                TArray<int32> Tris;
                for (int32 J=0; J<=1; ++J)
                {
                    const double Z=J ? TopZ : BotZ;
                    const double BaseR=J ? TopR : BottomR;
                    for (int32 I=0; I<=Segs; ++I)
                    {
                        const double T=double(I)/Segs;
                        const double A=T*2.*UE_DOUBLE_PI;
                        const double Wave=FMath::Cos(A*32.);
                        const double R=BaseR+PleatAmp*Wave;
                        const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
                        const FVector Tan(-Out.Y,Out.X,0.);
                        const FVector N=(Out+Tan*(PleatAmp*32.*FMath::Sin(A*32.)/BaseR)).GetSafeNormal();
                        Pts.Add(FVector(-197.,0.,Z)+Out*R);
                        Norms.Add(N);
                        UVs.Emplace(T*8.,double(J));
                    }
                }
                for (int32 I=0; I<Segs; ++I)
                {
                    const int32 A=I, B=I+1, C=I+Segs+1, D=I+Segs+2;
                    Tris.Append({A,C,B,B,C,D});
                    Tris.Append({A,B,C,B,D,C}); // double-sided inner warm glow
                }
                Drum->CreateMeshSection_LinearColor(0,Pts,Tris,Norms,UVs,{},{},false);
                Drum->SetMaterial(0,Shade->GetMaterial(0));
                Drum->RegisterComponent();
            }
            Part(Diffuser,{-197,0,239.85},{46.5,46.5,.6});
            InteriorJoinery::FSurface LampRims;
            LampRims.Ring({-197.,0.,240.05},24.35,.26,64);
            LampRims.Ring({-197.,0.,258.05},22.40,.24,64);
            LampRims.Ring({-194.,461.,277.7},19.56,.27,56);
            LampRims.Install(Owner,Copper->GetMaterial(0));
            Part(Hub,{-194,461,282},{42,42,5});
            Part(BedDiffuser,{-194,461,278},{39,39,4});
            Plaster = Finish({.35f,.327f,.29f},{.Roughness=.89f,.Detail=.82f});
        }

        void TaskChair()
        {
            // The parent owns placement and rolling. Only the assembly above
            // the gas lift turns, around the physical column rather than the
            // slightly offset centre of the rectangular walking footprint.
            auto* Chair=Slider(TEXT("HomeDeskChair"));
            const auto ChairBatch=[&](FBatch* Source)
            {
                auto* Batch=NewObject<FBatch>(Owner);
                Batch->SetMobility(EComponentMobility::Movable);
                Batch->SetupAttachment(Chair);
                Batch->SetStaticMesh(Source->GetStaticMesh());
                Batch->SetMaterial(0,Source->GetMaterial(0));
                Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Batch->SetCanEverAffectNavigation(false);
                Batch->SetLightingChannels(true,true,false);
                Batches.Add(Batch);
                return Batch;
            };
            auto* Spokes=ChairBatch(Slate);
            auto* Stems=ChairBatch(Steel);
            auto* Casters=ChairBatch(Black);
            auto* Axles=ChairBatch(Hub);
            const FVector Pivot(-78,-130,0);
            const FRotator Facing(0,35,0);
            auto* Swivel=NewObject<USceneComponent>(Owner);
            Swivel->SetMobility(EComponentMobility::Movable);
            Swivel->SetupAttachment(Chair);
            Swivel->SetRelativeLocation(Pivot);
            Swivel->ComponentTags.Add(TEXT("HomeChairSwivel"));
            Swivel->RegisterComponent();

            // Five sloping spokes and twin casters. The front wheels sit on
            // the thin floor inset while the rear wheels meet the bare floor.
            for(int I=0; I<5; ++I)
            {
                const double Yaw = Facing.Yaw + 72*I;
                const FVector Out = FRotator(0,Yaw,0).Vector();
                const FVector Axle(-Out.Y,Out.X,0);
                const FVector Foot = Pivot + Out*27;
                const double Ground = Foot.Y > -114.5 ? .43 : .12;
                const FVector Center = Foot + FVector(0,0,Ground+3);
                Part(Spokes,Pivot+Out*14+FVector(0,0,11),{28,4.2,3.2},{-11,Yaw,0});
                Part(Stems,Foot+FVector(0,0,6),{3,1.7,6},{0,Yaw,0});
                for(double Side : {-1.,1.})
                    Part(Casters,Center+Axle*(Side*1.8),{6,6,2.1},{0,Yaw,90});
                Part(Axles,Center,{2.1,2.1,5.9},{0,Yaw,90});
            }
            Part(Casters,Pivot+FVector(0,0,19),{9,9,19},Facing);
            Part(Axles,Pivot+FVector(0,0,31),{5,5,12},Facing);

            InteriorJoinery::FSurface Frame,Foam,Trim;
            Frame.Housing({0.,0.,37.},{29.,24.,5.},1.);
            Frame.Housing({-.5,0,40.2},{41.,44.,3.4},6.);
            Frame.Housing({-2,0,37.9},{28.,32.,3.3},2.);
            Foam.Housing({-.4,0.,45.3},{43.5,45.5,8.4},7.6);
            Frame.Tube({{-5.,0.,37.},{-17.,0.,39.},{-22.,0.,42.},{-24.,0.,49.},{-24.,0.,62.}},2.,FVector::RightVector);
            Trim.Tube({{5.,12.,38.},{5.,20.,36.},{8.,23.,35.}},.52);
            Frame.Housing({9.,23.,35.},{7.,3.,1.6},1.2);
            for(double Side : {-1.,1.})
            {
                Frame.Housing({-1.,25.*Side,65.2},{25.,6.8,3.7},3.);
                Frame.Housing({-4.,Side*24.8,59.2},{5.8,3.9,9.9},1.6);
                Trim.Tube({{-4.,14.*Side,39.},{-4.,22.*Side,39.},{-4.,24.8*Side,41.},
                    {-4.,24.8*Side,46.},{-4.,24.8*Side,59.}},1.35,FVector::ForwardVector,14);
                Frame.Housing({-4.,Side*24.8,46.},{5.,3.5,11.},1.4);
                // Keep the release button and indexing holes on the arm
                // itself. They used to share the stationary wheel batches.
                const int32 Button=Trim.Points.Num();
                Trim.Revolve({},{{.75,0.},{.75,.56},{.64,.65},{0.,.65}},12);
                Trim.Pose(Button,{-4.,Side*26.225,60.},{0.,0.,Side*90.});
                for(int J=0;J<3;++J)
                {
                    const int32 Stud=Frame.Points.Num();
                    Frame.Revolve({},{{.23,0.},{.23,.23},{0.,.23}},8);
                    Frame.Pose(Stud,{-4.,26.035*Side,52.3+J},{0.,0.,Side*90.});
                }
            }
            Frame.Pose(0,{},Facing); Foam.Pose(0,{},Facing); Trim.Pose(0,{},Facing);
            Frame.ChairBack({},Facing,true); Foam.ChairBack({},Facing,false);
            KitchenGeometry::FBuilder Maker{Owner,Ink->GetMaterial(0),nullptr};
            Maker.Skin(Swivel,Ink->GetMaterial(0),Frame)->SetCastShadow(true);
            Maker.Skin(Swivel,Cushion->GetMaterial(0),Foam)->SetCastShadow(true);
            Maker.Skin(Swivel,Nickel->GetMaterial(0),Trim);
        }

        void DeskDetails()
        {
            const FName DeskTag(TEXT("HomeOfficeGroup"));
            Group=Vectra::EquipPrinter; // extra batch, independent of gear visibility
            InteriorJoinery::FSurface Edging,Channel,Cords;
            // Half-round lipping at the exposed edges, aligned to the existing work surface.
            Edging.Tube({{-39.,-89.8,74.28},{-39.58,-88.9,74.28},{-39.58,88.9,74.28},
                {-39.,89.8,74.28}},.7,FVector::UpVector,12);
            Part(Wood,{-39.58,0,73.06},{1.,178.,1.27});
            Part(Ink,{-39.34,0,72.22},{1.22,178.,.42});
            Channel.Housing({22.,1.,60.4},{17.,101.,1.},.48);
            Channel.Housing({14.,1.,62.4},{1.,100.,4.},.42);
            for(double S:{-1.,1.})
            {
                Channel.Housing({22.,S*48.,66.},{3.,2.,12.},.44);
                for(double X:{-27.,27.})
                {
                    Part(Steel,{X,77.*S,63.},{5.4,6.2,6.4});
                    Part(Hub,{X-2.75,77.*S,63.},{1.85,1.85,.4},{90.,0.,0.});
                    Part(Ink,{X-2.98,77.*S,63.},{.15,1.2,.22});
                    Part(Black,{X,77.*S,1.05},{5.4,5.4,1.22});
                }
            }
            Channel.Housing({23.,3.,62.3},{6.,48.,3.},1.2);
            // Slots under the desk and padded hooks to retain the cable loom.
            for(int I=0;I<13;++I)
                Part(Ink,{13.45,-40.+I*6.75,62.6},{.11,4.45,.85});
            for(double Y:{-32.,32.})
            {
                Channel.Tube({{36.,Y,72.1},{36.,Y,67.},{34.,Y,65.4},
                    {31.,Y,65.4},{29.,Y,67.8}},.55,FVector::RightVector,8);
                Part(Hub,{36.,Y,71.85},{2.6,2.6,.32});
            }
            for(int I=0;I<3;++I)
            {
                const double Y=-16.+11.*I;
                Cords.Housing({23.,Y,65.},{4.7,5.,3.1},1.);
                const double Neck=-16.+I*1.1;
                Cords.Revolve({23.,Y,66.4},{{1.22,0.},{1.1,.48},{.8,.65},{.39,.92}},12);
                Part(Steel,{26.5,Neck,84.},{1.3,1.04,2.2});
                Cords.Tube({{23.,Y,66.},{27.,Y,68.},{34.,Y+1.,66.},{40.,Y+3.,66.},
                    {41.,Y+3.,69.},{41.,Y+3.,73.6},{40.6,Y+3.,75.6},{39.,Y+2.,76.},
                    {36.,Y,75.5},{33.,.6*Y+.4*Neck,75.45},{28.,Neck,75.42},{26.5,Neck,78.},
                    {26.5,Neck,87.},{25.,Neck,90.},{22.,Neck,93.}},.35,FVector::RightVector);
            }
            // The downlead travels with the frame while the plug stays at the wall.
            Cords.Tube({{23.,27.,62.},{26.,45.,60.},{29.,63.,55.},{29.,72.,41.},
                {29.,74.,10.},{31.,75.,3.1},{37.,79.,1.}},.51,FVector::RightVector);
            Group=INDEX_NONE;
            for(int32 Step=0;Step<3;++Step)
            {
                const double X=37.+WorkshopMovement::HomeOffset(Step);
                InteriorJoinery::FSurface Lead;
                Lead.Tube({{X,79.,1.},{X+6.,84.,1.},{(X+49.)*.5,90.,1.},{49.,93.,2.},
                    {54.,93.,7.},{54.,93.,16.},{53.2,93.,22.}},.51,FVector::RightVector);
                DeskPlug(Lead,93.);
                Lead.Install(Owner,Ink->GetMaterial(0),false,FName(*FString::Printf(TEXT("OfficeLead%d"),Step)));
            }
            // Empty until the desk leaves its preset. The downlead is in the
            // desk group, but the floor run and plug stay in room coordinates.
            auto* Rubber=Ink->GetMaterial(0);
            KitchenGeometry::FBuilder LeadBuilder{Owner,Rubber,nullptr};
            auto* FreeLead=LeadBuilder.Skin(Owner->GetRootComponent(),Rubber);
            FreeLead->ComponentTags.Add(DeskLeadTag);
            FreeLead->SetVisibleInRayTracing(false);
            // The bedroom's exterior wall sits four centimetres behind the
            // living-room kick wall. Recess a backing box behind the plate.
            for(double Y:{Vectra::Bay::DeskOutlet(0.).Y,Vectra::Bay::DeskOutlet(460.).Y})
            {
                if(Y>220.) Part(Linen,{59.,Y,22.},{2.4,8.7,12.7});
                Part(Casement,{57.,Y,22.},{2.,9.,13.});
                for(double Z:{17.,27.}) Part(Hub,{55.87,Y,Z},{.78,.78,.26},{90.,0.,0.});
                for(double Side:{-1.,1.}) Part(Ink,{55.95,Y+Side*.64,22.57},{.17,.23,1.24});
                Part(Black,{55.94,Y,20.65},{.79,.79,.18},{90.,0.,0.});
            }
            Edging.Install(Owner,Wood->GetMaterial(0),false,DeskTag);
            Cords.Install(Owner,Ink->GetMaterial(0),false,DeskTag);
            Channel.Install(Owner,Steel->GetMaterial(0),false,DeskTag);
        }

        // The stand faces +Y. Keep the whole assembly inside the old wall
        // recess, with the books at 34 cm and the TV and radio at 78 cm.
        void MediaConsole()
        {
            const FName StandTag(TEXT("HomeConsole"));
            InteriorJoinery::FSurface Walnut,Graphite,Brass,Anodized;
            // Shape each board separately. Run the veneer down its longest
            // edge and across the returns instead of sampling through space.
            auto Board=[&](FVector P,FVector Size,double Radius)
            {
                const int32 First=Walnut.Points.Num();
                Walnut.Housing(P,Size,Radius);
                const bool Upright=Size.Z>Size.X;
                const FVector LongAxis=Upright ? FVector::UpVector : FVector::ForwardVector;
                const FVector ShortAxis=Upright ? FVector::ForwardVector : FVector::UpVector;
                for(int32 I=First;I<Walnut.Points.Num();++I)
                {
                    const FVector N=Walnut.Normals[I];
                    const FVector Along=FMath::Abs(N|LongAxis)>.84 ? ShortAxis : LongAxis;
                    const FVector Across=(Along^N).GetSafeNormal();
                    const FVector Q=Walnut.Points[I]-P;
                    Walnut.UV[I]={(Q|Across)/106.+P.X*.027,(Q|Along)/106.+P.Z*.019};
                    Walnut.Tangents[I].TangentX=Across;
                }
            };
            // The narrow grille openings and grooves share indexed sections
            // with the receiver and hardware. No individual mesh per slat.
            auto Strip=[](InteriorJoinery::FSurface& S,FVector P,FVector Size)
            {
                for(int32 K=0;K<3;++K)
                for(double Sign:{-1.,1.})
                {
                    FVector N(0.),U(0.);
                    N[K]=Sign;
                    U[(K+1)%3]=1.;
                    const FVector V=N^U;
                    for(int32 J=0;J<2;++J)
                    for(int32 I=0;I<2;++I)
                        S.Vertex(P+(N+U*(I*2.-1.)+V*(J*2.-1.))*Size*.5,N,U,I,1,J);
                }
            };
            Board({-43.,-200.,76.45},{152.,30.,3.1},1.27);
            Board({-43.,-200.,15.3},{149.,28.7,2.6},.74);
            Board({-43.,-199.97,32.85},{144.2,28.16,2.3},.59);
            for(double X:{-116.3,30.3})
                Board({X,-200.,45.75},{2.4,28.7,58.3},.58);
            Board({-55.,-199.67,54.45},{2.1,27.33,40.9},.37);
            // Inset backing with an open 12 by 10 cm slot behind the deck.
            // Both returns are flush with a rolled black cable protector.
            Board({-83.05,-213.92,54.45},{64.1,.96,40.9},.2);
            Board({-4.95,-213.92,54.45},{68.1,.96,40.9},.2);
            Board({-45.,-213.92,45.},{12.,.96,22.},.14);
            Board({-45.,-213.92,70.45},{12.,.96,8.9},.14);
            for(double X:{-51.,-39.}) Strip(Graphite,{X,-213.84,61.},{.67,1.19,10.58});
            for(double Z:{56.,66.}) Strip(Graphite,{-45.,-213.84,Z},{12.,1.19,.68});
            // The socket plate closes only one edge of the opening. Keep the
            // receiver lead captive even when the rear faces the room.
            Strip(Anodized,{-40.2,-213.85,60.},{3.85,1.35,5.1});
            Strip(Graphite,{-40.82,-212.39,60.},{2.14,1.78,2.96});
            Graphite.Lead({-27.,-211.,40.},{-28.,-212.,54.},{-45.,-210.,57.},
                {-40.82,-211.95,60.},.31,FVector::RightVector);

            // Low bent-metal stops support the books without hiding the
            // spines. Their outward toes sit flat on the shelf at Z 34.
            for(double Side:{-1.,1.})
            {
                const double X=-82.47+Side*18.79;
                Strip(Anodized,{X,-199.7,40.75},{.44,10.8,13.5});
                Strip(Anodized,{X+Side*2.79,-199.7,34.18},{5.95,10.8,.36});
            }

            // Matched drawer fronts sit just inside the carcass. Brass finger
            // pulls float above actual finger recesses in the edge rails.
            Strip(Graphite,{-43.,-199.9,24.15},{144.2,24.1,15.1});
            for(double X:{-79.1,-6.9})
            {
                Board({X,-186.89,24.15},{71.55,1.9,14.36},.56);
                Strip(Graphite,{X,-185.89,27.75},{18.,.19,2.08});
                Brass.Housing({X,-185.52,28.74},{18.24,.96,.51},.19);
                for(double Side:{-1.,1.})
                    Strip(Brass,{X+Side*8.82,-185.58,28.38},{.46,.82,.86});
            }
            // Splayed walnut legs on brass ferrules with inset felt pads.
            for(double Side:{-1.,1.})
            for(double End:{-1.,1.})
            {
                const FVector Foot(-43.+Side*67.4,-200.+End*10.43,.12);
                const int32 Start=Walnut.Points.Num();
                Walnut.Revolve({},{{1.33,2.4},{1.47,3.2},{2.39,12.91},{2.56,13.22},
                    {2.56,14.53},{0.,14.53}},18);
                const FVector Axis=FVector(-Side*3.35,-End*1.23,14.).GetSafeNormal();
                const FRotator Tilt=FQuat::FindBetweenNormals(FVector::UpVector,Axis).Rotator();
                Walnut.Pose(Start,Foot,Tilt);
                const int32 Cap=Brass.Points.Num();
                Brass.Revolve({},{{1.31,.48},{1.37,.56},{1.49,2.89},{1.48,3.13},{1.28,3.16}},18);
                Brass.Pose(Cap,Foot,Tilt);
                Graphite.Revolve(Foot,{{0.,0.},{1.28,0.},{1.33,.16},{1.27,.91},{0.,.91}},16);
            }
            // Compact hi-fi component with an unlit tuner scale. Recess the
            // cooling fins between the end cheeks and leave the gaps open.
            Graphite.Housing({-26.,-200.68,39.72},{42.,22.4,9.96},.73);
            for(double X:{-43.8,-8.2})
            for(double Y:{-192.25,-208.9})
                Graphite.Revolve({X,Y,34.},{{0.,0.},{1.47,0.},{1.51,.16},{1.52,.89},{0.,.89}},12);
            Anodized.Housing({-26.,-189.01,40.06},{42.37,1.19,10.46},.38);
            for(double X:{-44.94,-7.06}) Strip(Anodized,{X,-200.74,44.98},{4.12,22.,.57});
            for(int32 I=0;I<22;++I)
                Strip(Anodized,{-42.31+1.55*I,-200.74,44.98},{1.03,22.,.57});
            Strip(Graphite,{-31.,-188.31,41.88},{21.41,.26,3.53});
            for(int32 I=-10;I<=10;++I)
                Strip(Anodized,{-31.+I*.93,-188.14,42.27},{.093,.11,I%5 ? .56 : 1.27});
            Strip(Brass,{-27.85,-188.10,41.88},{.18,.19,2.91});
            const FRotator Front(0.,0.,90.);
            for(double X:{-42.,-36.5,-31.,-12.5})
            {
                const double R=X>-15. ? 3.42 : 1.05;
                const double Z=R>2. ? 40.09 : 37.36;
                const int32 Dial=Anodized.Points.Num();
                Anodized.Revolve({},{{R*.91,.04},{R,.23},{R,1.57},{R*.94,1.74},{0.,1.74}},24);
                Anodized.Pose(Dial,{X,-188.65,Z},Front);
                const int32 Rim=Graphite.Points.Num();
                Graphite.Ring({},R+.12,.15,20);
                Graphite.Pose(Rim,{X,-188.4,Z},Front);
                Strip(Graphite,{X,-186.88,Z+R*.7},{.11,.11,R*.39});
            }
            // The planter fits on the open shelf beside the receiver. Leave
            // the entire top available to the screen, its swivel and radio.
            const FVector Pot(13.,-199.85,34.);
            Graphite.Revolve(Pot,{{0.,0.},{5.29,0.},{5.61,.37},{5.63,1.1},{6.28,1.24},
                {7.62,11.75},{7.57,12.49},{7.33,12.77},{6.9,12.77},{6.8,11.34},{0.,11.34}},28);
            Brass.Ring(Pot+FVector(0.,0.,1.26),6.24,.15,24);
            InteriorJoinery::FSurface Rosette;
            for(int32 I=0;I<17;++I)
            {
                const FRotator Pose(22.+I*3.53,137.51*I,0.);
                const double Length=10.72+I*.26;
                const FVector Along=Pose.Vector();
                const FVector Across=Pose.RotateVector(FVector::RightVector);
                const FVector Normal=Along^Across;
                // A succulent with fleshy, shallowly cupped leaves. Close
                // the lower face against the same edges as the upper face.
                for(double Face:{-1.,1.})
                for(int32 K=0;K<=6;++K)
                {
                    const double T=K/6.;
                    const double Width=.037+(2.17-I*.04)*FMath::Sin(UE_DOUBLE_PI*T)*(.64+.62*T);
                    const FVector Mid=Pot+FVector(0.,0.,11.05)+Along*(Length*T)
                        +Normal*(T*(2.47-3.15*T))+Across*(.53*T*T*FMath::Sin(I*3.));
                    for(int32 J=0;J<=2;++J)
                    {
                        const double Edge=(1.-J)*Face;
                        const double Bulge=J==1 ? Width*(Face*.173-.146) : 0.;
                        const FVector Point=Mid+Across*(Width*Edge)+Normal*Bulge;
                        const FVector N=(Normal*Face+Across*(Edge*.48)).GetSafeNormal();
                        Rosette.Vertex(Point,N,Along,J,2,K);
                        Rosette.UV.Last()={T,.5+Edge*.5};
                    }
                }
            }
            KitchenGeometry::FBuilder Maker{Owner,Paint,nullptr};
            auto* LeafFinish=Maker.Finish({.067f,.204f,.088f},.58f);
            LeafFinish->SetScalarParameterValue(TEXT("SurfaceSlot"),8.f);
            Rosette.Install(Owner,LeafFinish,false,StandTag);
            auto* Veneer=Maker.Finish({.193f,.077f,.033f},.46f);
            Veneer->SetScalarParameterValue(TEXT("Grain"),.93f);
            Veneer->SetScalarParameterValue(TEXT("Detail"),.32f);
            Veneer->SetScalarParameterValue(TEXT("World"),0.f);
            Walnut.Install(Owner,Veneer,true,StandTag);
            Graphite.Install(Owner,Ink->GetMaterial(0),true,StandTag);
            Brass.Install(Owner,Copper->GetMaterial(0),false,StandTag);
            Anodized.Install(Owner,Nickel->GetMaterial(0),false,StandTag);
        }

        void Office()
        {
            // Entry door. The peephole, lock, lever and two recessed panels
            // leave the floor clear for the delivery and the outgoing parcel.
            Part(Casement,{-220,-216,113},{142,8,227});
            for(double X : {-288.,-152.})
            {
                Part(Casement,{X,-211,112},{6,3,224});
                Part(Linen,{X,-209.25,112},{2,.8,224});
                Part(Casement,{X,-210,6},{8,6,12});
            }
            Part(Casement,{-220,-212,224},{145,5,8});
            Part(Linen,{-220,-209,224},{141,1,2});
            Part(Casement,{-220,-211,229},{148,8,2.5});
            Part(Nickel,{-220,-210,.6},{128,5,.9});
            Part(Wood,{-220,-211,110},{128,3,218});
            for(double Z : {23.,110.,197.})
            {
                Part(Hub,{-284,-209,Z},{1.8,1.8,10});
                for(double S:{-1.,1.})
                {
                    Part(Black,{-284,-209,Z+1.72*S},{1.83,1.83,.16});
                    Part(Hub,{-284,-209,Z+5.22*S},{2.,2.,.45});
                }
            }
            for(double Z : {55.,161.})
            {
                Part(Oak,{-220,-209.1,Z},{99,1.8,87});
                Part(Wood,{-220,-207.8,Z},{92,1.4,80});
                for(double S:{-1.,1.})
                {
                    Part(Wood,{-220.+S*47.9,-207.9,Z},{1.34,1.66,84.4});
                    Part(Wood,{-220.,-207.9,Z+S*41.55},{94.6,1.66,1.34});
                    Part(Oak,{-220.+S*45.6,-206.98,Z},{1.04,.42,80.});
                    Part(Oak,{-220.,-206.98,Z+S*39.7},{90.4,.42,1.04});
                }
            }
            Part(Hub,{-220,-206.5,158},{4,4,2},{0,0,90});
            Part(Black,{-220,-205.4,158},{2,2,.35},{0,0,90});
            for(double Z : {95.,117.}) Part(Hub,{-164,-207,Z},{8,8,5},{0,0,90});
            for(double Z:{95.,117.})
            {
                Part(Black,{-164.,-204.43,Z},{6.65,6.65,.24},{0.,0.,90.});
                Part(Hub,{-164.,-204.22,Z},{6.24,6.24,.32},{0.,0.,90.});
                for(double S:{-1.,1.})
                    Part(Steel,{-164.+S*2.52,-203.96,Z},{.68,.19,.16},{0.,-18.,0.});
            }
            Part(Copper,{-164,-204,117},{1.8,2,4.3});
            Part(Copper,{-164,-202,95},{3,7,3});
            Part(Copper,{-170,-199,95},{14,2.6,2.8});
            // The switch beside the door is built with its movable rocker.

            MediaConsole();
            // FurnishApartment builds the bound volumes under the same console tag.
            // Faded woven kilim with two narrow bands and a stitched border.
            auto* Pile = Finish({.062f,.091f,.097f},{.Roughness=.93f,.Detail=1.f,.Cloth=1.f});
            Pile->ComponentTags.Add(TEXT("HomeRug"));
            Binding->ComponentTags.Add(TEXT("HomeBinding"));
            auto* Underlay=Finish({.076f,.091f,.105f},{.Roughness=.94f,.Detail=1.f});
            Underlay->ComponentTags.Add(TEXT("HomeRugBase"));
            Part(Underlay,{-80,0,.17},{202,230,.28});
            Part(Pile,{-80,0,.36},{200,229,.14});
            for(double S : {-1.,1.})
            {
                for(double Band : {0.,4.})
                {
                    Part(Binding,{-80,S*(109.-Band),.45},{188.-2*Band,1.2,.08});
                    Part(Binding,{-80+S*(94.-Band),0,.45},{1.2,218.-2*Band,.08});
                }
                for(int I=-8;I<=8;++I)
                    Part(Binding,{-80+I*10.,S*97,.45},{3.5,3.5,.08},{0,45,0});
                for(int I=-32;I<=32;++I)
                    Part(Binding,{-80+I*3.,S*115,.24},{1.2,3.6+(I%3)*.32,.18});
            }
            TaskChair();
            DeskDetails();
            Kitchenette();
        }

        void Rod(FBatch* M, FVector A, FVector B, double Diameter)
        {
            const FVector Delta = B-A;
            FRotator Axis = Delta.Rotation();
            Axis.Pitch -= 90;
            Part(M,(A+B)*.5,{Diameter,Diameter,Delta.Size()},Axis);
        }

        void Kitchenette()
        {
            // 138 cm rental kitchenette against the solid end of the divider.
            // Keep the 68 cm aisle to the desk and the opening to the left clear.
            auto* Tile = Finish({.41f,.429f,.39f},{.Roughness=.31f,.Detail=.18f,.Stone=.55f});
            auto* Quartz = Finish({.452f,.422f,.369f},{.Roughness=.39f,.Detail=.27f,.Stone=1.f});
            InteriorJoinery::FSurface Mixer,Drainer,Doors,Apron,Ceramic,Soap,Blackware;
            Part(Ink,{-47,190,5},{130,47,10});
            // Leave the centre clear for the pressed bowl. A solid cabinet
            // behind these doors would fill the sink up to the worktop.
            Part(Ink,{-24.5,188,37},{90,52,58});
            Part(Ink,{-64.25,188,77},{10.5,52,22});
            Part(Ink,{1.75,188,77},{37.5,52,22});
            Part(Ink,{-38,164,77},{42,4,22});
            Part(Ink,{-38,208,77},{42,12,22});
            auto* Fronts=Finish({.53f,.48f,.39f},{.Roughness=.58f,.Detail=.27f});
            Fronts->ComponentTags.Add(TEXT("HomeCabinets"));
            for(int I=0;I<3;++I)
            {
                if(I==0) continue; // Leave the left bay open for the drinks fridge.
                const double X = -92.+I*45.;
                Doors.Housing({X,161.,48.},{44.4,2.4,78.6},.46);
                // Shaker frame, with two rails around a recessed panel.
                for(double S:{-1.,1.})
                {
                    Doors.Housing({X+S*19.8,159.37,48.},{4.74,.93,78.5},.22);
                    Doors.Housing({X,159.37,48.+S*36.77},{34.92,.93,4.95},.22);
                    Mixer.Revolve({X+S*6.,158.5,84.6},{{0.,-.4},{.85,-.4},{.79,.24},{0.,.24}},16);
                }
                Blackware.Tube({{X-6.,159.4,84.6},{X-6.,157.,84.6},{X-5.7,156.6,84.6},
                    {X-5.2,156.4,84.6},{X+5.2,156.4,84.6},{X+5.7,156.6,84.6},
                    {X+6.,157.,84.6},{X+6.,159.4,84.6}},.63,FVector::UpVector,14);
            }
            Part(Plaster,{-47,213,120.5},{137,2,59});
            for(int Row=0;Row<6;++Row)
                for(int Col=0;Col<9;++Col)
                    Ceramic.Housing({-107.8+Col*15.2,211.6,96.+9.8*Row},{14.96,.95,9.58},.22);
            Part(Linen,{-47,196,149.6},{109,5,.8});

            // Cut the sink out of the counter so there is a real drop to the
            // drain. A short bent mixer and lever sit on the back ledge.
            Part(Quartz,{-87.5,186,89.5},{57,56,3});
            Part(Quartz,{2.5,186,89.5},{39,56,3});
            Part(Quartz,{-38,162,89.5},{42,8,3});
            Part(Quartz,{-38,208,89.5},{42,12,3});
            Apron.Housing({-47.,157.93,89.47},{137.95,1.05,2.97},.46);
            Apron.Housing({-47.,210.82,92.86},{137.68,1.8,3.74},.61);
            Drainer.Basin();
            // Thin compression seal tucked under the folded steel. Match
            // Basin's corner centres and keep the lip clear of the pour.
            TArray<FVector> Seal;
            for(int32 Corner=0;Corner<4;++Corner)
                for(int32 Step=0;Step<=6;++Step)
                {
                    const double A=(Corner+Step/6.)*UE_DOUBLE_PI*.5;
                    Seal.Emplace(-38.+(Corner==0 || Corner==3 ? 19.85 : -19.85)+2.32*FMath::Cos(A),
                        184.+(Corner<2 ? 16.85 : -16.85)+2.32*FMath::Sin(A),91.02);
                }
            const FVector FirstSeal=Seal[0];
            Seal.Add(FirstSeal);
            Blackware.Tube(Seal,.078,FVector::UpVector,5);
            Drainer.Revolve({-38,191,68.34},{{3.67,.04},{3.7,.21},{3.53,.32},{2.69,.32},
                {2.49,.23},{2.45,-.08},{2.45,-1.15}});
            Part(Black,{-38,191,67.19},{5.,5.,.16});
            for(int I=0;I<10;++I)
            {
                const double A=I*UE_DOUBLE_PI*.2;
                Part(Hub,{-38+1.28*FMath::Cos(A),191+1.28*FMath::Sin(A),68.15},{2.5,.25,.12},{0.,I*36.,0.});
            }
            Mixer.Revolve({-38,206,91},{{0.,0.},{3.,0.},{3.,.47},{2.81,.74},{2.16,.86},{2.16,1.12},
                {2.12,11.1},{1.98,11.69},{1.7,12.},{1.32,12.},{1.32,17.1},{0.,17.1}});
            TArray<FVector> Spout={{-38.,206.,106.}};
            for(int I=0;I<=24;++I)
            {
                const double A=I*UE_DOUBLE_PI/24.;
                Spout.Add({-38.,197.5+8.5*FMath::Cos(A),107.8+8.5*FMath::Sin(A)});
            }
            // End at the original animated jet so the water and nozzle meet.
            for(int I=0;I<=24;++I) Spout[I+1].Z+=2.8*I/24.;
            Mixer.Tube(Spout,1.32,FVector::ForwardVector,20);
            Mixer.Revolve({-38.,189.,109.5},{{0.,0.},{1.57,0.},{1.7,.16},{1.7,1.42},{1.55,1.55},{0.,1.55}});
            Rod(Hub,{-36,206,101},{-33,206,101},3.8);
            Mixer.Tube({{-33.4,206.,101.},{-32.6,205.,101.},{-32.,202.,104.},{-31.,200.,108.}},.54,
                FVector::ForwardVector,16);
            Part(Black,{-38.,189.,109.43},{2.61,2.61,.14});
            Part(Black,{-38.,206.,101.1},{4.28,4.28,.19});
            // Gravity pulls the front layer of linen down over the handle.
            // Bake the contrasting woven bands into the same folds.
            InteriorJoinery::FSurface Towel,Hems;
            const auto ClothPoint=[](double Across,double Down)
            {
                const double A=FMath::Clamp(Down/3.,0.,1.)*UE_DOUBLE_PI;
                const double D=FMath::Max(0.,Down-3.)/34.;
                const double Folds=.63*FMath::Sin(9.7*Across+.25*D)+.34*FMath::Cos(17.*Across-2.4*D);
                return FVector(-47.+Across*(5.01+D*1.4)+.32*D,
                    156.4+.99*FMath::Cos(A)-D*.77+Folds*(.12+.76*D),
                    84.6+.99*FMath::Sin(A)-34.*D+(.39*Across+.17*Folds)*D);
            };
            constexpr int WovenCols=32;
            for(int J=0;J<=30;++J)
            {
                const double Down=J<=8 ? J*3./8. : 3.+34.*(J-8)/22.;
                for(int I=0;I<=WovenCols;++I)
                {
                    const double Across=1.-2.*I/WovenCols;
                    const FVector U=(ClothPoint(Across-.01,Down)-ClothPoint(Across+.01,Down)).GetSafeNormal();
                    const FVector V=ClothPoint(Across,Down+.02)-ClothPoint(Across,Down-.02);
                    Towel.Vertex(ClothPoint(Across,Down),(U^V).GetSafeNormal(),U,I,WovenCols,J);
                }
            }
            for(double Down:{33.4,34.2,36.8})
            {
                TArray<FVector> Path;
                for(int I=0;I<=WovenCols;++I)
                    Path.Add(ClothPoint(1.-2.*I/WovenCols,Down)-FVector(0.,.09,0.));
                Hems.Tube(Path,.16,FVector::UpVector,5);
            }
            auto* TeaLinen=Finish({.289f,.162f,.093f},{.Roughness=.94f,.Detail=1.f,.Cloth=1.f},nullptr,false);
            Towel.Install(Owner,TeaLinen->GetMaterial(0),true);
            Hems.Install(Owner,Linen->GetMaterial(0));

            // A glazed pump bottle occupies the narrow strip between the
            // sink and hotplate, beyond the kettle, pot and water-tank paths.
            const FVector Pump(-65.6,203.,91.);
            Soap.Revolve(Pump,{{0.,0.},{3.1,.02},{3.41,.36},{3.47,1.1},{3.47,10.1},
                {3.25,11.},{2.8,11.65},{1.74,12.4},{1.66,13.1},{0.,13.1}},24);
            Blackware.Revolve(Pump,{{3.14,-.04},{3.26,.025},{3.25,.09},{3.1,.13}},24);
            Blackware.Revolve(Pump,{{0.,12.65},{1.75,12.65},{1.79,12.87},{1.79,14.47},
                {1.62,14.62},{.47,14.64},{.47,16.73},{0.,16.73}},20);
            Mixer.Ring(Pump+FVector(0.,0.,13.1),1.8,.13,24);
            Blackware.Housing(Pump+FVector(0.,-.92,16.9),{2.6,4.85,.87},.78);
            Blackware.Tube({{-65.6,200.,107.9},{-65.6,198.,107.78},{-65.6,197.61,107.18}},
                .37,FVector::ForwardVector);
            // Pressed overflow slots in the rear sink wall and a small
            // gasket under the tap. Neither crosses the animated jet.
            Blackware.Ring({-38.,206.,91.09},3.03,.18,30);
            for(int I=-2;I<=2;++I)
                Blackware.Housing({-38.+I*1.06,200.46,87.6},{.42,.48,1.34},.17);

            // Fixed hardware. Movable cookware is built by FKitchen.
            Blackware.Housing({-90.,183.,92.4},{37.,40.,2.8},1.7);
            Part(Hub,{-90,186,94},{28,28,.5});
            Part(Black,{-90,186,94.36},{26.6,26.6,.38});
            for(double X : {-102.,-96.})
            {
                Part(Black,{X,167,94.9},{4.5,4.5,2.5});
                Mixer.Ring({X,167.,93.96},2.64,.13,20);
                Part(Linen,{X,168.,96.18},{.23,1.55,.11});
                for(int Tick=-3;Tick<=3;++Tick)
                {
                    const double A=Tick*.67;
                    Part(Linen,{X+2.92*FMath::Sin(A),167.+2.92*FMath::Cos(A),93.86},
                        {.11,Tick==0 ? .72 : .4,.06},{0.,-Tick*38.39,0.});
                }
            }
            Mixer.Ring({-90.,186.,94.48},13.64,.18,48);
            for(int I=0;I<5;++I) Blackware.Ring({-90.,186.,94.61},6.7+I*1.2,.105,48);
            Ceramic.Install(Owner,Tile->GetMaterial(0));
            // Only the bottle needs to occlude the pendant, not the tiled wall.
            Soap.Install(Owner,Tile->GetMaterial(0),true);
            Doors.Install(Owner,Fronts->GetMaterial(0),true);
            Apron.Install(Owner,Quartz->GetMaterial(0));
            Mixer.Install(Owner,Nickel->GetMaterial(0),true);
            Drainer.Install(Owner,Hub->GetMaterial(0),true);
            Blackware.Install(Owner,Ink->GetMaterial(0),true);
            Part(Casement,{7,210,114},{14,2.5,9});
            Part(Ink,{10.,208.1,114.},{4.68,2.34,5.9});
            for(double X:{3.21,4.79}) Part(Steel,{X,208.67,114.7},{.32,.22,1.28});
            Part(Black,{4.,208.65,112.54},{.73,.73,.23},{0.,0.,90.});
            for(double X:{1.,13.}) Part(Hub,{X,208.66,114.},{.62,.62,.27},{0.,0.,90.});
            Rod(Black,{6,199,92},{10,207,92},.7);
            Rod(Black,{10,207,92},{10,207,114},.7);
        }

        void TestComputer()
        {
            // A compact horizontal PC under the monitor. Feet bridge the
            // worktop at Z 80 and the ventilated case at Z 80.6.
            for(double X : {9.,29.})
                for(double Y : {379.,403.}) Part(Black,{X,Y,80.3},{2.4,2.4,.6});
            Part(Steel,{19,391,84.3},{24,29,7.4});
            Part(Ink,{6.94,391,84.3},{.2,28.4,6.8});
            for(int I=0; I<22; ++I)
                Part(Slate,{6.63,377.9+I*.72,84.3},{.48,.36,5.5},{0,0,4});
            // Separate power button, two USB sockets and a diagnostic LED.
            Part(Hub,{6.62,403.2,84.35},{1.9,1.9,.48},{90,0,0});
            Part(Lime,{6.35,403.2,84.35},{.1,.74,.22});
            for(double Y : {396.2,398.8})
            {
                Part(Nickel,{6.75,Y,84.35},{.24,1.65,.85});
                Part(Ink,{6.57,Y,84.35},{.18,1.34,.59});
                Part(Enamel,{6.44,Y,84.22},{.12,1.08,.16});
            }
            Part(Lime,{6.75,396.4,82.27},{.22,1.8,.22});

            // The permanent PCIe test lead runs along the side of the PC.
            // The removable lead starts on the +Y face at (0,421,82).
            Part(Ink,{0,417,82},{7,6,4});
            Part(Steel,{0,417,84.12},{6.8,5.8,.24});
            Part(Lime,{0,417,84.31},{4.8,.55,.16});
            Part(Lime,{0,420.23,82},{5.5,.46,2.72});
            Part(Ink,{0,420.73,82},{4.94,.54,2.22});
            Part(Slate,{3.8,417,82},{1.2,2.6,2.3});
            Rod(Black,{4.4,417,82},{10,416,80.65},1.2);
            Rod(Black,{10,416,80.65},{28,413,80.65},1.2);
            Rod(Black,{28,413,80.65},{33,408,82.2},1.2);
            Rod(Black,{33,408,82.2},{33,402,84},1.2);
            Part(Ink,{32,402,84},{2.2,3.4,2.1});
            // Mains strain relief and the bundled display cable at the back.
            Part(Ink,{32,383,84},{2.2,2.9,2.3});
            Rod(Black,{33,383,84},{39,385,83},.95);
            Rod(Black,{39,385,83},{41,388,80},.95);
            Rod(Black,{41,388,80},{42,391,74},.95);
            Rod(Black,{42,391,74},{38,391,74},.95);
            Rod(Black,{31,397,86},{34,397,88},.75);
            Rod(Black,{34,397,88},{30,395,97},.75);
            Rod(Black,{30,395,97},{23,395,102},.75);
            Part(Ink,{22,395,102},{2.4,2,1.5});
        }

        void Monitor()
        {
            TestComputer();
            // The hinge and weighted base sit on the PC lid at Z 88.
            Part(Ink,{20,391,88.34},{14,20,.68});
            Part(Slate,{20,391,88.84},{13.5,19.5,.32});
            Part(Steel,{24,391,97.5},{3.5,5.6,17});
            Part(Slate,{22.2,391,95.3},{.26,3.9,12.4});
            Part(Ink,{22.8,391,106.3},{6.6,10,8});
            Part(Hub,{24,391,106},{3.1,3.1,11.2},{0,0,90});
            // Blank glass faces -X. The overlay owns the entire visible area,
            // from Y 369.4 to 412.6 and Z 96.85 to 121.15 on X 17.5.
            auto* Screen = Finish({.002f,.004f,.008f},{.Roughness=.45f,.Detail=0.f,.Emission=1.3f},nullptr,false);
            Part(Ink,{19.3,391,108.59},{3,44.8,26.72});
            Part(Screen,{17.65,391,109},{.3,43.2,24.3});
            for(double Sign : {-1.,1.})
                Part(Steel,{17.68,391.+Sign*22,109},{.5,.8,24.3});
            Part(Steel,{17.68,391,121.55},{.5,44.8,.8});
            Part(Steel,{17.68,391,96.04},{.5,44.8,1.62});
            Part(Lime,{17.36,411.15,96.02},{.16,1.26,.26});
            Part(Slate,{17.38,391,96.04},{.14,3.8,.4});

            // Keep the keyboard lead clear of the front air intake.
            Part(Steel,{-15,389,80.96},{15,39,1.9});
            for(int Row=0; Row<5; ++Row)
                for(int Key=0; Key<15; ++Key)
                    if(Row!=0 || Key<4 || Key>9)
                        Part(Row==4 ? (Key==0 ? Lime : Slate) : Ink,{-20.+2.4*Row,372.2+2.4*Key,82.4},{2.1,2.1,1.1});
            Part(Ink,{-20,387.8,82.4},{2.1,14,1.1});
            // Raised legends on the desktop keyboard, one shadowless print
            // section. The top row reads from the operator's left to right.
            InteriorJoinery::FSurface Legends;
            const auto Legend=[&](int Row,int Key,uint16 Glyph)
            {
                for(int R=0;R<5;++R)
                    for(int C=0;C<3;++C)
                    {
                        if(!(Glyph&(1<<(14-3*R-C)))) continue;
                        const int First=C;
                        while(C<2 && (Glyph&(1<<(13-3*R-C)))) ++C;
                        const double X=-20.+2.4*Row+.48-.19*R;
                        const double Y=372.2+2.4*Key-.33+First*.22;
                        const double W=(C-First+1)*.22;
                        const int Base=Legends.Points.Num();
                        for(FVector Q:{FVector(X,Y,82.978),FVector(X,Y+W,82.978),
                                       FVector(X-.19,Y+W,82.978),FVector(X-.19,Y,82.978)})
                        {
                            Legends.Points.Add(Q);
                            Legends.Normals.Add(FVector::UpVector);
                            Legends.UV.Emplace(Q.X,Q.Y);
                            Legends.Tangents.Emplace(FVector::RightVector,false);
                        }
                        Legends.Indices.Append({Base,Base+2,Base+1,Base,Base+3,Base+2});
                    }
            };
            constexpr uint16 Numerics[]={0b010110010010111,0b111001111100111,0b111001111001111,
                0b101101111001001,0b111100111001111,0b111100111101111,0b111001010010010,
                0b111101111101111,0b111101111001111,0b111101101101111};
            constexpr uint16 Alphabet[]={
                0b010101111101101,0b110101110101110,0b111100100100111,0b110101101101110,
                0b111100110100111,0b111100110100100,0b111100101101111,0b101101111101101,
                0b111010010010111,0b001001001101111,0b101101110101101,0b100100100100111,
                0b101111111101101,0b110101101101101,0b010101101101010,0b111101111100100,
                0b111101101111001,0b110101110101101,0b111100111001111,0b111010010010010,
                0b101101101101111,0b101101101101010,0b101101111111101,0b101101010101101,
                0b101101010010010,0b111001010100111};
            for(int I=0;I<10;++I) Legend(4,1+I,Numerics[I]);
            const char* Rows[]={"ZXCVBNM","ASDFGHJKL","QWERTYUIOP"};
            for(int I=0;I<3;++I)
                for(int J=0;Rows[I][J];++J) Legend(I+1,J+(I?1:2),Alphabet[Rows[I][J]-'A']);
            Legend(2,14,0b001001101111100);
            Legend(1,13,0b010111010010010);
            Legend(0,12,0b000010100010000);
            Legend(0,13,0b010010010111010);
            Legend(0,14,0b000010001010000);
            Legends.Install(Owner,Linen->GetMaterial(0),false,GearTag[Vectra::EquipComputer]);
            Rod(Black,{-8,389,80.8},{-2,390,80.38},.67);
            Rod(Black,{-2,390,80.38},{1,394,80.38},.67);
            Rod(Black,{1,394,80.38},{2.8,396.2,82.5},.67);
            Rod(Black,{2.8,396.2,82.5},{4.5,396.2,84.35},.67);
            Part(Ink,{5.6,396.2,84.35},{2.2,1.6,.91});
            // Taper the shell around the palm, with separate click paddles
            // ahead of the knuckle and a recessed transverse scroll wheel.
            InteriorJoinery::FSurface Mouse;
            Mouse.Housing({-14.,413.,80.52},{10.85,6.1,.88},2.76);
            const int32 ShellStart=Mouse.Points.Num();
            Mouse.Revolve({},{{0.,0.},{1.15,.05},{2.36,.34},{2.93,.88},{3.,1.42},
                {2.86,2.02},{2.43,2.69},{1.73,3.07},{.87,3.26},{0.,3.32}},32);
            for (int32 I=ShellStart;I<Mouse.Points.Num();++I)
            {
                FVector& Q=Mouse.Points[I];
                Q.X=Q.X*1.41-.44*Q.Z;
                Mouse.Normals[I]=FVector(Mouse.Normals[I].X/1.41,Mouse.Normals[I].Y,
                    Mouse.Normals[I].Z+.44*Mouse.Normals[I].X/1.41).GetSafeNormal();
                Q+=FVector(-14.45,413.,80.62);
            }
            Mouse.Install(Owner,Ink->GetMaterial(0),true,GearTag[Vectra::EquipComputer]);
            InteriorJoinery::FSurface Buttons;
            for(double S:{-1.,1.})
            {
                const int32 First=Buttons.Points.Num();
                Buttons.Housing({0.,0.,0.},{4.95,2.6,1.61},.83);
                Buttons.Pose(First,{-11.18,413.+1.40*S,81.84},{-16,0,0});
            }
            Buttons.Install(Owner,Steel->GetMaterial(0),false,GearTag[Vectra::EquipComputer]);
            Part(Black,{-10.92,413.,82.29},{1.51,1.51,.8},{0,0,90});
            Part(Hub,{-10.92,413.,82.29},{1.54,1.54,.29},{0,0,90});
        }

        void TaskLamp()
        {
            // Small jointed desk light with a stamped metal shade.
            Part(Black,{25,541,81.2},{17,17,2.4});
            const FVector Base(25,541,84), Elbow(28,548,114), Head(10,524,132);
            for(double S : {-1.,1.})
            {
                const FVector Offset(S*1.6,0,0);
                Rod(Black,Base+Offset,Elbow+Offset,1.2);
                Rod(Hub,Elbow+Offset,Head+Offset,1.15);
            }
            for(FVector Joint : {Base,Elbow,Head})
                Part(Black,Joint,{4.6,4.6,5},{90,0,0});
            const FVector Axis = FVector(-.3,-.44,-.85).GetSafeNormal();
            InteriorJoinery::FSurface Bell,Steelwork;
            Bell.Revolve(FVector::ZeroVector,{{0.,0.},{2.55,0.},{2.91,.34},{3.11,.9},{3.2,4.},
                {3.47,4.8},{4.22,5.4},{5.02,6.2},{5.64,7.1},{6.24,8.3},{6.84,10.2},
                {7.13,12.3},{7.25,12.8},{7.18,13.13},{6.87,13.2},{6.56,12.8},{0.,12.7}},48);
            Steelwork.Ring({0.,0.,12.97},7.24,.13,48);
            for(int I=0;I<14;++I)
            {
                const double A=I*2.*UE_DOUBLE_PI/14.;
                const FVector N(FMath::Cos(A),FMath::Sin(A),0.);
                Steelwork.Tube({N*3.12+FVector(0.,0.,1.8),N*3.21+FVector(0.,0.,3.47)},.13,N,6);
            }
            FRotator Aim=Axis.Rotation();
            Aim.Pitch-=90.;
            Bell.Pose(0,Head,Aim);
            Steelwork.Pose(0,Head,Aim);
            Bell.Install(Owner,Handle->GetMaterial(0),true,GearTag[0]);
            Steelwork.Tube({{22.,542.,82.},{18.,542.,84.},{19.,544.,92.},{25.,548.,110.},
                {24.,547.,114.},{21.,541.,116.},{14.,532.,124.},{10.,524.,132.}},.28,FVector::ForwardVector);
            Steelwork.Install(Owner,Ink->GetMaterial(0),false,GearTag[0]);
            for(FVector Joint : {Base,Elbow,Head})
            {
                Part(Hub,Joint-FVector(2.65,0.,0.),{2.38,2.38,.52},{90.,0.,0.});
                Part(Ink,Joint-FVector(2.96,0.,0.),{.12,1.52,.29},{0.,0.,-18.});
            }
            Rod(TaskDiffuser,Head+Axis*13,Head+Axis*13.6,12.5);
        }

        void Tools()
        {
            // A pair of small sorting trays, loose fasteners and salvage chips.
            Group=Vectra::EquipBench;
            constexpr double FastenersY = 518., SalvageY = 539.;
            for(double Y : {FastenersY,SalvageY})
            {
                Part(Slate,{-3,Y,80.52},{18,19,1});
                for(double Sign : {-1.,1.})
                {
                    Part(Enamel,{-3+8.5*Sign,Y,82.2},{1,19,4.15});
                    Part(Enamel,{-3,Y+9*Sign,82},{16,1,3.75});
                }
                Part(Enamel,{-3,Y,82},{16,.6,3.7});
                Part(Tape,{-12.15,Y,82},{.35,9,1.8});
            }
            for(int I=0; I<12; ++I)
            {
                const double X = -8+(I%4)*3.5;
                const double Y = FastenersY-6.25+(I/4)*2.4;
                Part(Hub,{X,Y,82.1},{1,1,2.2});
                Part(Black,{X,Y,83.4},{1.6,1.6,.6});
            }
            for(int I=-1; I<=1; ++I)
            {
                Part(Ink,{-3.+I*5,FastenersY+4,82.4},{4,5,2.8});
                Part(Nickel,{-3.+I*5,FastenersY+4,83.95},{2.6,3.3,.4});
                Part(Black,{-3.+I*5,SalvageY-5,82.6},{3.8,3.8,3.15});
            }
            Part(Copper,{-3,SalvageY+3,82.25},{10,5,2.5});
            // Both drivers belong to the same movable set. Only the first
            // leaves its rest to appear in the player's hand during use.
            Group=Vectra::EquipDriver;
            auto* GripFinish = Finish({.66f,.115f,.039f},{.Roughness=.49f,.Detail=.28f},Handle->GetStaticMesh());
            auto* ShaftFinish = Finish({.57f,.60f,.63f},{.Roughness=.46f,.Metallic=1.f},Hub->GetStaticMesh());
            for(int I=0; I<2; ++I)
            {
                const FVector Grip(-32.+6*I,510+I*16.,81.6);
                const FVector Axis = FRotator(0,81.+I*17,0).Vector();
                Rod(I ? Black : GripFinish,Grip,Grip+Axis*9,I ? 3.2 : 2.4);
                Rod(I ? Hub : ShaftFinish,Grip+Axis*9,Grip+Axis*17,.57);
                Rod(I ? Black : ShaftFinish,Grip+Axis*17,Grip+Axis*18,.32);
            }
            // Only the populated batches travel with the bay. Leave the two
            // empty material templates out of the driver's visibility query.
            ItemBatches[Group].FindChecked(GripFinish)->ComponentTags.Add(DriverTag);
            ItemBatches[Group].FindChecked(ShaftFinish)->ComponentTags.Add(DriverTag);
        }

        void Bench()
        {
            Group=Vectra::EquipBench;
            // Z 80 worktop, Z 81 mat. Keep the inspection camera and the
            // entire swept space of the movable card free of fixed geometry.
            InteriorJoinery::FSurface Mat,Seals;
            Vectra::InstallTimberTop(Owner,Paint,GearTag[0],{.15,460.,78.03},{79.7,190.,4.06},1.9,
                {.328f,.163f,.083f},.67f,.54f,.37f,true);
            constexpr double MatY = 465.;
            auto* Rubber = Finish({.022f,.033f,.038f},{.Roughness=.84f,.Detail=.94f});
            Mat.Housing({0.,MatY,80.5},{73.,86.,1.},2.1);
            Mat.Install(Owner,Rubber->GetMaterial(0),true,GearTag[Vectra::EquipMat]);
            // A faded centimeter scale on the near lip keeps the area under
            // the PCB, jig and parts tray uninterrupted.
            auto* Scale = Finish({.12f,.155f,.157f},{.Roughness=.82f,.Detail=.5f},nullptr,false);
            Group=Vectra::EquipMat;
            for(int I=0; I<=70; ++I)
            {
                const double Length = I%10==0 ? 1.55 : I%5==0 ? 1.05 : .57;
                Part(Scale,{-35.15+Length*.5,MatY-35.+I,81.025},{Length,.13,.08});
            }
            for(double S : {-1.,1.})
            {
                Group=Vectra::EquipBench;
                Seals.Housing({0.,MatY+41.8*S,81.025},{68.8,.18,.05},.07);
                Seals.Housing({35.4*S,MatY,81.025},{.17,76.7,.05},.07);
                const double Y = 460+S*85;
                Part(Steel,{0,Y,72},{68,4,8});
                Part(Steel,{0,Y,21},{64,3,4});
                Part(Steel,{32*S,460,73},{4,166,6});
                for(double X : {-32.,32.})
                {
                    Part(Slate,{X,Y,35.25},{4,4,65.5});
                    Part(Ink,{X,Y,1.8},{4.8,4.8,3});
                    Part(Hub,{X-2.15,Y,64},{1.45,1.45,.5},{90,0,0});
                    Part(Ink,{X-2.43,Y,64},{.14,.86,.19},{0.,0.,26.});
                    Part(Steel,{X,Y,66.2},{4.5,4.5,3.7});
                    Part(Steel,{X,Y,6.3},{4.24,4.24,.5});
                }
            }
            Seals.Install(Owner,Scale->GetMaterial(0),false,GearTag[Vectra::EquipMat]);
            // The glue lines in the exposed ply run under both tape repairs.
            for(int I=0;I<5;++I)
                Part(Wood,{-39.71,460,76.93+.5*I},{.056,186.,.095});
            for(double Y : {370.,501.})
                Part(Tape,{-39.79,Y,78.1},{.42,4.3,3.7});
            for(int I:{0,4,5,10}) Part(Kraft,{-39.76,375.+I*14,79.04},{.21,1.+I%3,.18},{0,0,I%2==0 ? 4. : -6.});
            Group=Vectra::EquipComputer;
            Monitor();
            Group=Vectra::EquipBench;
            TaskLamp();
            Tools();
            // Side-by-side tool rests on the far strip beside the screw trays.
            Group=Vectra::EquipPaste;
            Rod(Linen,{10.,510.,81.35},{10.,518.5,81.35},2.65);
            Rod(Enamel,{10.,511.,81.35},{10.,515.,81.35},2.72);
            Rod(Black,{10.,518.5,81.35},{10.,521.,81.35},1.08);
            Rod(Hub,{10.,521.,81.35},{10.,522.15,81.35},2.);
            Rod(Black,{10.,510.,81.35},{10.,508.65,81.35},.82);
            Group=Vectra::EquipIron;
            Part(Steel,{-16.,529.,80.8},{5.,26.,1.6});
            for (double Y:{522.,535.}) Part(Nickel,{-16.,Y,82.1},{4.,1.2,1.});
            Rod(Handle,{-16.,540.,84.},{-16.,528.,84.},3.);
            for(int K=0; K<5; ++K) Rod(Black,{-16.,530.+K*1.7,84.},{-16.,530.5+K*1.7,84.},3.12);
            Rod(Hub,{-16.,528.,84.},{-16.,519.,84.},1.16);
            Rod(Hub,{-16.,519.,84.},{-16.,516.3,84.},.4);
            Group=Vectra::EquipHeatGun;
            // The grip clears the paste syringe and the fixed tray lip at
            // zero offset. The nozzle ends just short of the lamp foot.
            Rod(Black,{26.,510.,83.2},{26.,524.,83.2},6.4);
            Rod(Handle,{26.,513.,83.2},{26.,521.,83.2},6.54);
            Rod(Hub,{26.,524.,83.2},{26.,530.,83.2},3.9);
            Rod(Black,{26.,529.98,83.2},{26.,530.08,83.2},3.15);
            Rod(Black,{25.,513.,83.2},{14.,516.,85.6},3.8);
            Part(Enamel,{21.8,515.55,85.7},{2.,2.,1.});
            Group=INDEX_NONE;
        }

        void BackWall()
        {
            // Two overlapping sash tracks. The lower leaf lifts 42 cm to
            // expose the garden, with its pull moving with the meeting rail.
            auto* WindowRoot = Slider(SashTag);
            auto* Lower = Finish({.42f,.38f,.315f},{.Roughness=.49f});
            auto* Pull = Finish({.53f,.34f,.175f},{.Roughness=.42f,.Metallic=1.f});
            Lower->SetupAttachment(WindowRoot);
            Pull->SetupAttachment(WindowRoot);
            for(double X : {-305.,-81.}) Part(Casement,{X,704,166},{5,16,98});
            Part(Casement,{-193,704,213},{229,16,6});
            Part(Casement,{-193,698,120},{235,24,4});
            for(int I=0;I<2;++I)
            {
                const double Y = I ? 706. : 699.;
                const double Z = I ? 187. : 145.;
                auto* Sash = I ? Casement : Lower;
                for(double X : {-300.5,-85.5}) Part(Sash,{X,Y,Z},{5,5,46});
                for(double X : {-246.,-140.}) Part(Sash,{X,Y,Z},{2,3,38});
                for(double S : {-1.,1.}) Part(Sash,{-193,Y,Z+S*21},{211,5,4});
                Glaze(I ? Owner->GetRootComponent() : WindowRoot,{-193,Y,Z},{211,.35,38});
            }
            Part(Lower,{-193,699,145},{6,5,39});
            Part(Casement,{-193,706,187},{6,5,39});
            for(double Z : {140.,152.}) Part(Pull,{-193,693,Z},{2,8,2});
            Part(Pull,{-193,689,146},{2.6,2.6,14});
            // A gathered roman shade leaves daylight above the radiator.
            Part(Wood,{-193,691,218},{240,7,5});
            for(int I=0; I<4; ++I)
                Part(Linen,{-193,689,215.-I*3.4},{229,5,3},{0,0,26});
            Part(Steel,{-300,686,183},{.46,.46,59});
            Part(Wood,{-300,686,153},{1.5,1.5,5});
            for(double Z : {27.,70.})
                Rod(Hub,{-367,687,Z},{-116,687,Z},3.5);
            Rod(Hub,{-367,687,25},{-367,687,284},4.2);
            for(int I=0; I<19; ++I)
            {
                const double X = -256.+I*7;
                Part(Plaster,{X,686,49},{5.75,13,58});
                Part(Linen,{X,679,49},{4.2,1.5,54});
            }
            for(double X : {-249.,-137.})
                Part(Plaster,{X,686,12},{5,7,23});
            Rod(Black,{-115,687,70},{-115,687,78},5);
        }

        void Lab()
        {
            BackWall();
            // Both wall plates stay in place when the workbench changes rooms.
            Part(Putty,{58.6,400,59},{3.4,239,3});
            for(double Y:{Vectra::Bay::BenchOutlet(0.).Y,Vectra::Bay::BenchOutlet(460.).Y})
            {
                Part(Linen,{56.5,Y-2.,59},{2.6,18,8});
                for(double Jack:{Y-7.5,Y})
                {
                    for(double Side:{-1.,1.}) Part(Steel,{55.1,Jack+Side*.8,59.63},{.25,.31,1.35});
                    Part(Black,{55.09,Jack,57.43},{.82,.82,.24},{90.,0.,0.});
                }
            }
            // The controller reshapes this movable lead with the workbench.
            InteriorJoinery::FSurface Cable;
            Cable.Housing({54.,411.,59.},{4.7,5.1,5.1},.76);
            Cable.Install(Owner,Ink->GetMaterial(0),false,MainsTag[0]);

            // A printed board plan beside a torn checklist. Marks follow the
            // paper rotation so the tape and diagrams sit flat on the sheet.
            for(int I=0;I<2;I++)
            {
                const FVector Center(59.5,397.+I*28,145.-I*5);
                const FRotator Tilt(0,0,I ? 4. : -2.);
                auto Mark = [&](FBatch* M,double Y,double Z,double W,double H)
                {
                    Part(M,Center+Tilt.RotateVector({-.18,Y,Z}),{.095,W,H},Tilt);
                };
                Part(Linen,Center,{.3,21,29.7},Tilt);
                Mark(Tape,I ? -3. : 3.,14.,5.,3.4);
                Mark(Enamel,-2.,10.,12.,1.25);
                if(I==0)
                {
                    for(double S : {-1.,1.})
                    {
                        Mark(Slate,0,S*7.-1.,15.,.32);
                        Mark(Slate,S*7.5,-1.,.32,14.);
                        for(int J=-1;J<=1;++J) Mark(Slate,S*5.,-1.+J*3.2,1.6,2.1);
                    }
                    Mark(Enamel,0,-1.,4.8,4.8);
                    Mark(Slate,-3.,-11.,9.,.32);
                }
                else
                    for(int J=0;J<5;++J)
                    {
                        Mark(J<2 ? Enamel : Tape,-7.,6.-3.8*J,1.65,1.65);
                        Mark(Slate,.5,6.-3.8*J,8.+(J*2)%5,.43);
                    }
            }
            // Pencil study of the first cooler, held up by a short strip of tape.
            const FRotator Sketch(0.,0.,-6.);
            const FVector Page(59.5,456.,143.);
            Part(Linen,Page,{.3,29.7,21.},Sketch);
            Part(Tape,Page+Sketch.RotateVector({-.19,1.,10.}),{.14,6.5,2.7},Sketch);
            const auto Pencil=[&](FBatch* Material,double X,double Y,double Width,double Angle=0.)
            {
                Part(Material,Page+Sketch.RotateVector({-.22,X,Y}),{.10,Width,.24},
                    FRotator(0.,0.,Sketch.Roll+Angle));
            };
            for(double S : {-1.,1.})
            {
                Pencil(Slate,0.,S*6.,24.);
                Pencil(Slate,S*12.,0.,12.,90.);
                Pencil(Slate,S*6.,0.,2.);
                for(int I=0;I<24;++I)
                {
                    const double A=15.*I;
                    const double U=FMath::Cos(FMath::DegreesToRadians(A)),V=FMath::Sin(FMath::DegreesToRadians(A));
                    Pencil(Slate,S*6.+U*4.6,V*4.6,1.26,90.-A);
                    if(I%3==0) Pencil(Enamel,S*6.+U*2.64,V*2.64,3.2,21.-A);
                }
            }
            Pencil(Enamel,-7.,8.,10.);
            Pencil(Enamel,8.,-6.7,9.);
            Pencil(Enamel,-5.,-8.1,14.);
            Pencil(Tape,9.,7.5,5.,-36.);
            Pencil(Tape,9.,7.5,5.,36.);
            Bench();
        }

        void Illuminate()
        {
            // Warm pool under the linen pendant. Preserve soft contact shadows
            // while keeping the daylight fill out of the monitor materials.
            Light({-196,-18,203},{1,.82f,.64f},2.41f,468,true,true,13.f);
            Light({-366,0,178},{1,.75f,.51f},.94f,196);
            Light({-146,-162,161},{1,.74f,.48f},1.02f,255,false,true);
            Light({-147,119,159},{.81f,.90f,1},1.24f,275,false,true);
            Light({-47,180,130},{1.f,.84f,.65f},1.07f,104,false,true);
            Light({-211,472,194},{1,.91f,.79f},1.96f,415,false,true);
            Light({-188,674,172},{.71f,.84f,1},1.51f,315,false,true);
            // Soft unswitched moonlight floor so rooms stay readable with wall switches off.
            Light({-196,-18,196},{.48f,.62f,.88f},.52f,420,false,true);
            Light({-211,472,190},{.48f,.62f,.88f},.48f,400,false,true);
            Light({-81,424,152},{1,.91f,.81f},3.64f,268,true,false,17.f);
            Light(BayPoint(Vectra::Bay::Original.At(Vectra::Bay::TaskLight)),{.72f,.84f,1},1.97f,158)->ComponentTags.Add(TaskLightTag);
            Light(BayPoint(Vectra::Bay::Original.At(Vectra::Bay::TaskFill)),{.87f,.94f,1},1.57f,144)->ComponentTags.Add(TaskFillTag);
        }
    };
}

void Vectra::BuildRooms(AActor* Rig, UStaticMesh* Cube, UStaticMesh* Cylinder, UStaticMesh* Sphere, UMaterialInterface* Paint)
{
    FWorkshop Rooms(Rig,Cube,Cylinder,Sphere,Paint);
    Rooms.Shell();
    Rooms.Office();
    Rooms.Lab();
    for(auto* BatchMesh : Rooms.Batches) { BatchMesh->RegisterComponent(); }
    Rooms.Illuminate();
    // Match the original furnished room until the company is bound.
    SetWorkshopBay(Rig,false,FWorkshopEquipment{EquipmentLegacy},{0.,460.,0.});
}

void Vectra::UpdateDeskLead(AActor* Office,const FTransform& DeskPose,bool IsCustom)
{
    // Sync runs every frame. Resolve once per room and only update the
    // existing section while moving. A preset needs no floor mesh here.
    static TWeakObjectPtr<AActor> LastOffice;
    static TWeakObjectPtr<UProceduralMeshComponent> LastCord;
    static FTransform LastPose=FTransform::Identity;
    static bool WasCustom=false;
    if(!Office) return;
    if(LastOffice.Get()!=Office)
    {
        LastOffice=Office;
        LastCord=Office->FindComponentByTag<UProceduralMeshComponent>(DeskLeadTag);
    }
    else if(IsCustom==WasCustom && (!IsCustom || DeskPose.Equals(LastPose,1.e-6))) return;
    auto* Cord=LastCord.Get();
    if(!Cord) return;
    WasCustom=IsCustom;
    LastPose=DeskPose;
    Cord->ComponentTags.Remove(LoosePlugTag);
    if(!IsCustom)
    {
        Cord->SetVisibility(false);
        return;
    }

    const FVector Start=DeskPose.TransformPosition({37.,79.,1.});
    const double CenterY=DeskPose.GetLocation().Y;
    const FVector Plug=BayPoint(Bay::DeskOutlet(CenterY));
    InteriorJoinery::FSurface CordShape;
    if(!Bay::DeskReach(CenterY,Start.X,Start.Y))
    {
        LooseLead(CordShape,Start,Plug);
        CordShape.Write(Cord);
        Cord->ComponentTags.Add(LoosePlugTag);
        Cord->SetVisibility(true);
        return;
    }
    const FVector Run(Plug.X-Start.X,Plug.Y-Start.Y,0.);
    const double Length=Run.Size();
    const FVector Along=Run.GetSafeNormal(1.e-8,FVector::ForwardVector);
    const FVector Across=FVector::UpVector^Along;
    TArray<FVector> Path;
    Path.Reserve(15);
    if(Length<2.)
    {
        // Directly underneath the socket, avoid a collapsed bend.
        for(int32 I=0;I<=14;++I) Path.Add(FMath::Lerp(Start,Plug,I/14.));
    }
    else
    {
        const double Radius=FMath::Min(6.,Length*.34);
        const FVector Corner(Plug.X,Plug.Y,.86);
        const FVector FloorEnd=Corner-Along*Radius;
        // Bias the slack away from the wall continuously as the desk turns.
        const double Slack=-Across.X*FMath::Min(9.,Length*.065);
        for(int32 I=0;I<=8;++I)
        {
            const double T=I/8.;
            FVector P=FMath::Lerp(Start,FloorEnd,T);
            P+=Across*(16.*T*T*(1.-T)*(1.-T)*Slack);
            Path.Add(P);
        }
        // Round into the outlet with a vertical tangent. The transverse
        // vector remains perpendicular at any desk heading.
        for(int32 I=1;I<=4;++I)
        {
            const double A=I*UE_DOUBLE_PI/8.;
            Path.Add(FloorEnd+Along*(Radius*FMath::Sin(A))+FVector::UpVector*(Radius*(1.-FMath::Cos(A))));
        }
        Path.Add(Plug-FVector(0.,0.,6.));
        Path.Add(Plug);
    }
    CordShape.Tube(Path,.51,Across,8);
    DeskPlug(CordShape,Plug.Y);
    CordShape.Write(Cord);
    Cord->SetVisibility(true);
}

void Vectra::SetWorkshopEquipment(AActor* Rig,const FWorkshopEquipment& Gear)
{
    if (!Rig) return;
    for (int32 Item=0; Item<int32(EquipPrinter); ++Item)
        for (auto* Part : Rig->GetComponentsByTag(UPrimitiveComponent::StaticClass(), GearTag[Item]))
        {
            auto* Mesh=CastChecked<UPrimitiveComponent>(Part);
            // A pose refresh must not put a held driver back on the mat.
            if(Item==EquipDriver && Mesh->bHiddenInGame && Gear.Has(Item) && Mesh->ComponentHasTag(DriverTag))
                Mesh->SetVisibility(true);
            Mesh->SetHiddenInGame(!Gear.Has(Item));
        }
}

void Vectra::SetWorkshopBay(AActor* Rig,bool Inset,const FWorkshopEquipment& Gear,FVector Pose,
                            const WorkshopMovement::FSeats* Layout)
{
    if(!Rig) return;
    const FQuat Turn=FRotator(0.,Pose.Z,0.).Quaternion();
    const FVector Center(Pose.X,Pose.Y,0.);
    const FVector Offset=Center-Turn.RotateVector({0.,460.,0.});
    // Every component stores vertices in the original apartment frame. Add
    // each group's offset in the worktop axes before turning the whole bay.
    FVector ComputerShift=FVector::ZeroVector;
    for(int32 Item=0;Item<int32(EquipPrinter);++Item)
    {
        const FVector Shift=Layout && Item!=EquipBench ?
            Turn.RotateVector({Layout->ToolX[Item],Layout->ToolY[Item],0.}) : FVector::ZeroVector;
        if(Item==EquipComputer) ComputerShift=Shift;
        for(auto* Part:Rig->GetComponentsByTag(UPrimitiveComponent::StaticClass(),GearTag[Item]))
            CastChecked<UPrimitiveComponent>(Part)->SetRelativeLocationAndRotation(Offset+Shift,Turn);
    }
    const auto Point=[&](const Bay::FSocket& Socket) { return Center+Turn.RotateVector(BayPoint(Socket.Offset)); };
    if(auto* Lamp=Rig->FindComponentByTag<UPointLightComponent>(TaskLightTag))
        Lamp->SetRelativeLocation(Point(Bay::TaskLight));
    if(auto* Fill=Rig->FindComponentByTag<UPointLightComponent>(TaskFillTag))
        Fill->SetRelativeLocation(Point(Bay::TaskFill));
    // Route the existing lead from its fixed wall socket. Only rewrite its
    // vertices on placement or equipment changes, never on steady frames.
    if(auto* Cord=Rig->FindComponentByTag<UProceduralMeshComponent>(MainsTag[0]))
    {
        Cord->SetHiddenInGame(!Gear.Has(EquipComputer));
        Cord->ComponentTags.Remove(LoosePlugTag);
        if(Gear.Has(EquipComputer))
        {
            const FVector End=Point(Bay::MainsLead)+ComputerShift, Start=BayPoint(Bay::BenchOutlet(Pose.Y));
            InteriorJoinery::FSurface Cable;
            if(!Bay::BenchReach(Pose.Y,End.X,End.Y))
            {
                LooseLead(Cable,End,Start);
                Cord->ComponentTags.Add(LoosePlugTag);
            }
            else
            {
                Cable.Housing(Start+FVector(2.,0.,0.),{4.7,5.1,5.1},.76);
                const FVector Along=FVector(End.X-Start.X,End.Y-Start.Y,0.).GetSafeNormal(1.e-8,-FVector::ForwardVector);
                const FVector Across=FVector::UpVector^Along;
                const double Run=(End-Start).Size2D();
                // At midrange the flex rests on the floor. Take up the slack
                // near maximum reach and keep the bend above the carpet pile.
                const double Drop=FMath::Min(65.48,26.+Run*.32)-FMath::Max(0.,Run-240.)*.34;
                const FVector Bend=(Start+End)*.5-FVector(0.,0.,Drop);
                const FVector Tangent=Along*FMath::Clamp(Run*.21,1.,22.);
                Cable.Lead(Start,Start-FVector(6.,0.,3.),Bend-Tangent,Bend,.48,Across);
                Cable.Lead(Bend,Bend+Tangent,End+Turn.RotateVector({2.,0.,-4.}),End,.48,Across);
            }
            Cable.Write(Cord);
        }
    }

    // The carry solver needs the visible fixtures, including during a preview.
    const auto Mark=[Rig](FName Tag,bool Present)
    {
        if(Present) Rig->Tags.AddUnique(Tag);
        else Rig->Tags.Remove(Tag);
    };
    Mark(GearTag[EquipBench],Gear.Has(EquipBench));
    Mark(GearTag[EquipComputer],Gear.Has(EquipComputer));
    Mark(InsetTag,Inset);
}

Vectra::FWorkshopBayFixtures Vectra::GetWorkshopBayFixtures(const AActor* Rig)
{
    if(!Rig) return {};
    FWorkshopBayFixtures Result{Rig->ActorHasTag(GearTag[EquipBench]),Rig->ActorHasTag(GearTag[EquipComputer]),Rig->ActorHasTag(InsetTag)};
    if(Result.bBench)
        if(auto* Fixture=Rig->FindComponentByTag<UPrimitiveComponent>(GearTag[EquipBench]))
            Result.Transform=Fixture->GetRelativeTransform();
    Result.ComputerTransform=Result.Transform;
    if(Result.bComputer)
        if(auto* Computer=Rig->FindComponentByTag<UPrimitiveComponent>(GearTag[EquipComputer]))
            Result.ComputerTransform=Computer->GetRelativeTransform();
    return Result;
}

void Vectra::SetPatioDoor(AActor* Rig, float Fraction)
{
    if(Rig)
        if(auto* Panel = Rig->FindComponentByTag<USceneComponent>(PatioSliderTag))
            Panel->SetRelativeLocation(FVector(0,-120.*FMath::Clamp(Fraction,0.f,1.f),0));
}

void Vectra::SetDriverAtRest(AActor* Rig, bool AtRest)
{
    if (Rig)
        for (UActorComponent* Part : Rig->GetComponentsByTag(UInstancedStaticMeshComponent::StaticClass(),DriverTag))
            CastChecked<UInstancedStaticMeshComponent>(Part)->SetVisibility(AtRest);
}

void Vectra::SetLabWindow(AActor* Rig, float Fraction)
{
    if(Rig)
        if(auto* Panel = Rig->FindComponentByTag<USceneComponent>(SashTag))
            Panel->SetRelativeLocation(FVector(0,0,42.*FMath::Clamp(Fraction,0.f,1.f)));
}
