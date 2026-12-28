#include "WorkshopRooms.h"
#include "WorkshopEquipment.h"
#include "ModularBay.h"
#include "WorkshopMovement.h"
#include "InteriorJoinery.h"
#include "TimberTop.h"
#include "GPUHardware.h"
#include "BenchToolMeshes.h"

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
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
    const FName RestTag(TEXT("BenchParkedTools")),DockTag(TEXT("BenchMatActive"));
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
        float MinRoughness = -1.f;
        float DetailTier = 0.f;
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
        static constexpr int32 EntryGroup=Vectra::EquipPrinter+1;
        TMap<FBatch*,FBatch*> ItemBatches[EntryGroup+1];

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
            if (Surface.MinRoughness >= 0.f)
                Material->SetScalarParameterValue(TEXT("MinRoughness"),Surface.MinRoughness);
            if (Surface.DetailTier > 0.f)
                Material->SetScalarParameterValue(TEXT("DetailTier"),Surface.DetailTier);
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
            Plaster = Finish({.35f,.327f,.29f},{.Roughness=.86f,.Detail=.92f,.MinRoughness=.68f,.DetailTier=1.f});
            Slate = Finish({.144f,.164f,.188f},{.Roughness=.64f,.Detail=.46f});
            Ink = Finish({.014f,.018f,.024f},{.Roughness=.66f,.Detail=.49f});
            Steel = Finish({.051f,.064f,.081f},{.Roughness=.38f,.Detail=.36f,.MinRoughness=.20f,.DetailTier=1.f});
            Nickel = Finish({.57f,.60f,.63f},{.Roughness=.30f,.Detail=.28f,.Metallic=1.f,.MinRoughness=.16f,.DetailTier=1.f});
            Wood = Finish({.169f,.071f,.037f},{.Roughness=.66f,.Detail=.52f,.Grain=.91f,.MinRoughness=.42f,.DetailTier=1.f});
            Oak = Finish({.328f,.163f,.083f},{.Roughness=.50f,.Detail=.46f,.Grain=.67f,.MinRoughness=.32f,.DetailTier=1.f});
            Copper = Finish({.79f,.413f,.18f},{.Roughness=.43f,.Metallic=1.f});
            Linen = Finish({.71f,.68f,.59f},{.Roughness=.87f,.Detail=.57f});
            Lime = Finish({.56f,.94f,.012f},{.Roughness=.56f,.Detail=.08f,.Emission=.14f},nullptr,false);
            Black = Finish({.013f,.018f,.023f},{.Roughness=.71f,.Detail=.50f},Round);
            Hub = Finish({.54f,.57f,.60f},{.Roughness=.28f,.Detail=.26f,.Metallic=1.f,.MinRoughness=.15f,.DetailTier=1.f},Round);
            Enamel = Finish({.075f,.149f,.153f},{.Roughness=.57f,.Detail=.42f});
            Handle = Finish({.66f,.115f,.039f},{.Roughness=.49f,.Detail=.28f},Round);
            Kraft = Finish({.42f,.241f,.12f},{.Roughness=.86f,.Detail=.96f});
            Tape = Finish({.71f,.53f,.29f},{.Roughness=.44f,.Detail=.2f});
            Putty = Finish({.394f,.397f,.355f},{.Roughness=.80f,.Detail=.84f,.MinRoughness=.62f,.DetailTier=1.f});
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
                    Batch->ComponentTags.Add(Group==EntryGroup ? FName(TEXT("Entry36Closed")) :
                        Group==Vectra::EquipPrinter ? FName(TEXT("HomeOfficeGroup")) : GearTag[Group]);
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
                // These are channel-one opaque wall bounces. Translucent glass
                // and the atmosphere already receive the real sun and task keys.
                if(!Shadows)
                {
                    Lamp->SetAffectTranslucentLighting(false);
                    Lamp->SetVolumetricScatteringIntensity(0.f);
                }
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
            if (Parent==Owner->GetRootComponent()) return;
            // A thumb and fingertip near the moving pull, on the inside face.
            // Attach to the sash so marks slide away with the pane.
            const bool Patio=Size.X<1.;
            const FVector Side=Patio ? FVector::RightVector : FVector::ForwardVector;
            const FVector Touch=P+(Patio ? FVector(-.24,46.,-5.) : FVector(5.1,-.24,1.6));
            KitchenGeometry::FShape Traces;
            Traces.Fingerprint(Touch,Side,FVector::UpVector+Side*.31);
            Traces.Fingerprint(Touch-Side*1.77+FVector::UpVector*1.38,Side*.82,FVector::UpVector*.88-Side*.15);
            KitchenGeometry::FBuilder Marks{Owner,Paint,Glass};
            auto* Prints=Marks.Skin(Parent,Marks.Finish({.59f,.55f,.43f,.086f}),Traces);
            Prints->SetTranslucentSortPriority(1);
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
                Part(Grip,{65+S*2.65,678,108},{.5,5.4,31});
                Part(Rails,{65+S*2.95,678,108},{.35,3.2,27});
                Part(Grip,{65+S*3.15,679.5,108},{.4,1.3,30});
                for(double Z:{94.6,121.4})
                    Part(Rails,{65+S*3.3,679.5,Z},{.15,.75,.17},{0.,0.,30.});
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
            // Clear opening to the landing. The closed panel fills the reveal
            // outside the one-time walk through the front door.
            Part(Plaster,{-367,-225,142},{166,10,290});
            Part(Plaster,{-43,-225,142},{226,10,290});
            Part(Plaster,{-220,-225,253.5},{128,10,67});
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
                if(Y<0.)
                {
                    Part(Casement,{-356.25,Y,5},{144.5,6,10});
                    Part(Casement,{-48.75,Y,5},{214.5,6,10});
                }
                else Part(Casement,{-185,Y,5},{487,6,10});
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
            Part(Black,{-197,0,269},{1.2,1.2,18});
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
                constexpr double BottomR=24.4, TopR=22.4, BotZ=247.8, TopZ=266.2, PleatAmp=0.46;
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
            Part(Diffuser,{-197,0,247.85},{46.5,46.5,.6});
            InteriorJoinery::FSurface LampRims;
            LampRims.Ring({-197.,0.,248.05},24.35,.26,64);
            LampRims.Ring({-197.,0.,266.05},22.40,.24,64);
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
            for(double X : {-287.5,-152.5}) Part(Casement,{X,-221,110},{7,18,220});
            Part(Casement,{-220,-221,223.5},{142,18,7});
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
            Group=EntryGroup;
            Part(Casement,{-220,-216,110},{128,8,220});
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
            Group=INDEX_NONE;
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
            CastChecked<UMaterialInstanceDynamic>(Fronts->GetMaterial(0))->SetScalarParameterValue(TEXT("World"),0.f);
            // The hand-painted end panel returns to the backsplash. Hide the
            // open carcass edge above the recessed kick and stop at the slab.
            Doors.Housing({21.11,187.1,48.85},{1.46,53.52,78.18},.28);
            Doors.Housing({-69.58,161.08,48.85},{.47,2.17,78.22},.15);
            Doors.Housing({-24.5,161.78,87.61},{89.75,1.44,.68},.18);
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
            Doors.Veneer();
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
            // Sleek beveled compact horizontal mini-PC under the monitor.
            for(double X : {9.,29.})
                for(double Y : {379.,403.}) Part(Black,{X,Y,80.3},{2.4,2.4,.6});
            auto* AnodizedPC = Finish({.10f,.115f,.13f},{.Roughness=.36f,.Detail=.22f,.Metallic=.76f});
            auto* MattePanel = Finish({.028f,.032f,.038f},{.Roughness=.58f,.Detail=.18f,.Metallic=.06f});
            auto* UsbBlue    = Finish({.06f,.26f,.68f},{.Roughness=.42f,.Detail=.05f,.Metallic=.08f});

            InteriorJoinery::FSurface Chassis;
            Chassis.Housing({19.,391.,84.3},{24.,29.,7.4},.65);
            Chassis.Install(Owner,AnodizedPC->GetMaterial(0),true,GearTag[Vectra::EquipComputer]);

            // Recessed front I/O bay with chamfered dark bezel & intake louvers.
            Part(MattePanel,{7.05,391,84.3},{.35,27.8,6.2});
            for(int I=0; I<18; ++I)
                Part(Slate,{6.82,378.2+I*.76,84.3},{.32,.30,4.8},{0,0,6});

            // Machined power button with crisp #76B900 lime ring LED.
            Part(Hub,{6.78,402.8,84.35},{1.85,1.85,.42},{90,0,0});
            Part(Lime,{6.52,402.8,84.35},{.12,1.15,.22});
            Part(Lime,{6.74,400.6,82.45},{.18,1.2,.18});

            // Recessed front I/O: dual USB-A (steel shield + blue tongue), USB-C oval, 3.5mm jack.
            for(double Y : {394.6,397.2})
            {
                Part(Nickel,{6.84,Y,84.35},{.22,1.58,.78});
                Part(Ink,{6.68,Y,84.35},{.18,1.32,.54});
                Part(UsbBlue,{6.56,Y,84.24},{.12,1.10,.16});
            }
            Part(Nickel,{6.84,399.5,84.35},{.20,1.02,.44});
            Part(Ink,{6.68,399.5,84.35},{.16,.80,.26});
            Part(Nickel,{6.84,401.0,84.35},{.18,.48,.48},{90,0,0});
            Part(Ink,{6.70,401.0,84.35},{.16,.30,.30},{90,0,0});

            // Detailed Relay Test-Bench Adapter Hub at (0, 417, 82) with beveled shell, top cooling fins,
            // corner screws, status LEDs, and braided dual-sleeve PCIe riser cabling to rear of mini-PC.
            InteriorJoinery::FSurface HubBox;
            HubBox.Housing({0.,417.,82.},{7.4,6.4,4.2},.38);
            HubBox.Install(Owner,AnodizedPC->GetMaterial(0),true,GearTag[Vectra::EquipComputer]);
            for(int F=-3; F<=3; ++F)
                Part(Slate,{F*.82,417.,84.18},{.34,5.4,.28});
            for(double SX : {-3.1,3.1}) for(double SY : {-2.6,2.6})
                Part(Nickel,{SX,417.+SY,84.14},{.32,.32,.14});
            Part(Lime,{0,414.2,84.22},{4.8,.42,.14});
            Part(Lime,{0,420.28,82},{5.6,.44,2.78});
            Part(Ink,{0,420.78,82},{4.98,.52,2.26});
            Part(Slate,{3.9,417,82},{1.3,2.8,2.4});
            for(double OffsetZ : {-.52,.52})
            {
                Rod(Black,{4.5,417,82+OffsetZ},{10.5,416,80.7+OffsetZ*.3},.62);
                Rod(Black,{10.5,416,80.7+OffsetZ*.3},{28.,413,80.7+OffsetZ*.3},.62);
                Rod(Black,{28.,413,80.7+OffsetZ*.3},{33.,408,82.2+OffsetZ*.5},.62);
                Rod(Black,{33.,408,82.2+OffsetZ*.5},{33.,402,84.+OffsetZ*.5},.62);
            }
            for(double CombX : {12.,20.,27.})
                Part(Slate,{CombX,415.2-(CombX-12.)*.15,80.7},{.85,1.55,1.45});
            Part(Ink,{32,402,84},{2.2,3.4,2.1});
            // Mains strain relief and bundled display cable at the back.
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
            auto* MonitorShell = Finish({.042f,.048f,.055f},{.Roughness=.42f,.Detail=.16f,.Metallic=.24f});
            auto* BrushedStand = Finish({.16f,.18f,.20f},{.Roughness=.32f,.Detail=.20f,.Metallic=.82f});
            auto* KeyAlpha     = Finish({.032f,.036f,.042f},{.Roughness=.64f,.Detail=.14f,.Metallic=.04f});
            auto* KeyMod       = Finish({.056f,.064f,.074f},{.Roughness=.48f,.Detail=.12f,.Metallic=.10f});
            auto* MouseMatte   = Finish({.036f,.041f,.048f},{.Roughness=.42f,.Detail=.12f,.Metallic=.08f});
            auto* MouseButton  = Finish({.052f,.058f,.066f},{.Roughness=.48f,.Detail=.10f,.Metallic=.12f});

            // Beveled weighted stand base & brushed aluminum neck on the PC lid at Z 88.
            InteriorJoinery::FSurface StandBase;
            StandBase.Housing({20.,391.,88.42},{14.2,20.2,.84},.32);
            StandBase.Install(Owner,BrushedStand->GetMaterial(0),true,GearTag[Vectra::EquipComputer]);
            Part(BrushedStand,{24,391,97.5},{3.2,5.4,17});
            Part(Ink,{22.3,391,95.3},{.35,2.2,9.2});
            Part(MonitorShell,{22.8,391,106.3},{6.2,9.8,7.8});
            Part(Hub,{24,391,106},{3.0,3.0,11.0},{0,0,90});

            // Beveled monitor display housing. Blank glass faces -X; BenchWidget owns the active Relay UI.
            InteriorJoinery::FSurface DisplayBody;
            DisplayBody.Housing({19.3,391.,108.59},{2.9,44.8,26.72},.36);
            DisplayBody.Install(Owner,MonitorShell->GetMaterial(0),true,GearTag[Vectra::EquipComputer]);
            auto* Screen = Finish({.002f,.004f,.008f},{.Roughness=.18f,.Detail=0.f,.Metallic=.08f,.Emission=0.f},nullptr,false);
            Part(Screen,{17.65,391,109},{.25,43.2,24.3});
            for(double Sign : {-1.,1.})
                Part(MonitorShell,{17.68,391.+Sign*22,109},{.45,.78,24.3});
            Part(MonitorShell,{17.68,391,121.55},{.45,44.8,.78});
            Part(MonitorShell,{17.68,391,96.04},{.45,44.8,1.58});
            Part(Lime,{17.36,411.15,96.02},{.16,1.26,.26});
            Part(Slate,{17.38,391,96.04},{.14,3.8,.4});

            // Sleek, low-profile 65% compact mechanical keyboard with beveled aluminum deck,
            // properly staggered keycap rows, spacebar, modifiers, and subtle roughness variation.
            InteriorJoinery::FSurface KbDeck;
            KbDeck.Housing({-15.2,389.,80.58},{13.4,35.2,1.02},.34);
            KbDeck.Install(Owner,BrushedStand->GetMaterial(0),true,GearTag[Vectra::EquipComputer]);
            Part(Ink,{-15.2,389.,81.05},{12.2,33.8,.22});

            InteriorJoinery::FSurface AlphaCaps, ModCaps, AccentCaps;
            VectraHardware::FMetalwork KeyLegends;
            const double UnitY = 2.12;
            const double OriginY = 372.55;
            // Clean crisp vector-stroke glyph renderer for every keycap (no blocky pixels).
            const auto StrokeChar = [&](double CX, double CY, double CZ, char Ch, double S=0.46)
            {
                const auto Seg = [&](double X0, double Y0, double X1, double Y1)
                {
                    // Printed legends use one planar quad per stroke instead
                    // of hundreds of bevelled triangles above the key.
                    const FVector A(CX+X0,CY+Y0,CZ),B(CX+X1,CY+Y1,CZ);
                    const FVector Ext=(B-A).GetSafeNormal()*.033;
                    if (!Ext.IsNearlyZero()) KeyLegends.Line(A-Ext,B+Ext,.074);
                };
                // Local glyph coords: +X = up toward top row, +Y = right along row, normalized [-0.5..0.5].
                const auto L = [&](double R0, double C0, double R1, double C1)
                {
                    Seg(R0 * S, C0 * S * 0.78, R1 * S, C1 * S * 0.78);
                };
                switch (Ch)
                {
                case 'A': L(-0.5,-0.45, 0.5,0.0); L(0.5,0.0,-0.5,0.45); L(-0.08,-0.26,-0.08,0.26); break;
                case 'B': L(-0.5,-0.4, 0.5,-0.4); L(0.5,-0.4,0.5,0.25); L(0.5,0.25,0.05,0.35); L(0.05,0.35,0.05,-0.4); L(0.05,0.30,-0.5,0.38); L(-0.5,0.38,-0.5,-0.4); break;
                case 'C': L(0.5,0.4,0.5,-0.35); L(0.5,-0.35,-0.5,-0.35); L(-0.5,-0.35,-0.5,0.4); break;
                case 'D': L(-0.5,-0.4,0.5,-0.4); L(0.5,-0.4,0.35,0.35); L(0.35,0.35,-0.35,0.35); L(-0.35,0.35,-0.5,-0.4); break;
                case 'E': L(-0.5,-0.4,0.5,-0.4); L(0.5,-0.4,0.5,0.4); L(0.0,-0.4,0.0,0.28); L(-0.5,-0.4,-0.5,0.4); break;
                case 'F': L(-0.5,-0.4,0.5,-0.4); L(0.5,-0.4,0.5,0.4); L(0.0,-0.4,0.0,0.28); break;
                case 'G': L(0.5,0.4,0.5,-0.4); L(0.5,-0.4,-0.5,-0.4); L(-0.5,-0.4,-0.5,0.4); L(-0.5,0.4,0.0,0.4); L(0.0,0.4,0.0,0.05); break;
                case 'H': L(-0.5,-0.4,0.5,-0.4); L(-0.5,0.4,0.5,0.4); L(0.0,-0.4,0.0,0.4); break;
                case 'I': L(-0.5,0.0,0.5,0.0); L(0.5,-0.3,0.5,0.3); L(-0.5,-0.3,-0.5,0.3); break;
                case 'J': L(0.5,0.3,-0.35,0.3); L(-0.35,0.3,-0.5,-0.1); L(-0.5,-0.1,-0.3,-0.4); break;
                case 'K': L(-0.5,-0.4,0.5,-0.4); L(0.5,0.4,0.0,-0.4); L(0.0,-0.4,-0.5,0.4); break;
                case 'L': L(0.5,-0.4,-0.5,-0.4); L(-0.5,-0.4,-0.5,0.4); break;
                case 'M': L(-0.5,-0.45,0.5,-0.45); L(0.5,-0.45,-0.05,0.0); L(-0.05,0.0,0.5,0.45); L(0.5,0.45,-0.5,0.45); break;
                case 'N': L(-0.5,-0.4,0.5,-0.4); L(0.5,-0.4,-0.5,0.4); L(-0.5,0.4,0.5,0.4); break;
                case 'O': case '0': L(0.5,-0.38,0.5,0.38); L(0.5,0.38,-0.5,0.38); L(-0.5,0.38,-0.5,-0.38); L(-0.5,-0.38,0.5,-0.38); break;
                case 'P': L(-0.5,-0.4,0.5,-0.4); L(0.5,-0.4,0.5,0.35); L(0.5,0.35,0.0,0.35); L(0.0,0.35,0.0,-0.4); break;
                case 'Q': L(0.5,-0.38,0.5,0.38); L(0.5,0.38,-0.5,0.38); L(-0.5,0.38,-0.5,-0.38); L(-0.5,-0.38,0.5,-0.38); L(-0.15,0.05,-0.55,0.48); break;
                case 'R': L(-0.5,-0.4,0.5,-0.4); L(0.5,-0.4,0.5,0.35); L(0.5,0.35,0.0,0.35); L(0.0,0.35,0.0,-0.4); L(0.0,0.0,-0.5,0.4); break;
                case 'S': case '5': L(0.5,0.38,0.5,-0.38); L(0.5,-0.38,0.02,-0.38); L(0.02,-0.38,0.02,0.38); L(0.02,0.38,-0.5,0.38); L(-0.5,0.38,-0.5,-0.38); break;
                case 'T': L(0.5,-0.45,0.5,0.45); L(0.5,0.0,-0.5,0.0); break;
                case 'U': L(0.5,-0.4,-0.5,-0.4); L(-0.5,-0.4,-0.5,0.4); L(-0.5,0.4,0.5,0.4); break;
                case 'V': L(0.5,-0.45,-0.5,0.0); L(-0.5,0.0,0.5,0.45); break;
                case 'W': L(0.5,-0.45,-0.5,-0.25); L(-0.5,-0.25,0.1,0.0); L(0.1,0.0,-0.5,0.25); L(-0.5,0.25,0.5,0.45); break;
                case 'X': L(0.5,-0.4,-0.5,0.4); L(0.5,0.4,-0.5,-0.4); break;
                case 'Y': L(0.5,-0.42,0.0,0.0); L(0.5,0.42,0.0,0.0); L(0.0,0.0,-0.5,0.0); break;
                case 'Z': L(0.5,-0.4,0.5,0.4); L(0.5,0.4,-0.5,-0.4); L(-0.5,-0.4,-0.5,0.4); break;
                case '1': L(0.5,0.0,-0.5,0.0); L(0.32,-0.25,0.5,0.0); L(-0.5,-0.3,-0.5,0.3); break;
                case '2': L(0.5,-0.38,0.5,0.38); L(0.5,0.38,0.02,0.38); L(0.02,0.38,-0.5,-0.38); L(-0.5,-0.38,-0.5,0.38); break;
                case '3': L(0.5,-0.38,0.5,0.38); L(0.5,0.38,-0.5,0.38); L(0.0,-0.2,0.0,0.38); L(-0.5,-0.38,-0.5,0.38); break;
                case '4': L(0.5,-0.38,0.0,-0.38); L(0.0,-0.38,0.0,0.38); L(0.5,0.38,-0.5,0.38); break;
                case '6': L(0.5,0.35,0.5,-0.38); L(0.5,-0.38,-0.5,-0.38); L(-0.5,-0.38,-0.5,0.38); L(-0.5,0.38,0.0,0.38); L(0.0,0.38,0.0,-0.38); break;
                case '7': L(0.5,-0.4,0.5,0.4); L(0.5,0.4,-0.5,-0.1); break;
                case '8': L(0.5,-0.38,0.5,0.38); L(0.5,0.38,-0.5,0.38); L(-0.5,0.38,-0.5,-0.38); L(-0.5,-0.38,0.5,-0.38); L(0.0,-0.38,0.0,0.38); break;
                case '9': L(0.5,-0.38,0.5,0.38); L(0.5,0.38,-0.5,0.38); L(0.0,-0.38,0.0,0.38); L(0.5,-0.38,0.0,-0.38); break;
                case '-': L(0.0,-0.35,0.0,0.35); break;
                case '=': L(0.18,-0.35,0.18,0.35); L(-0.18,-0.35,-0.18,0.35); break;
                case '[': L(0.5,0.15,0.5,-0.2); L(0.5,-0.2,-0.5,-0.2); L(-0.5,-0.2,-0.5,0.15); break;
                case ']': L(0.5,-0.15,0.5,0.2); L(0.5,0.2,-0.5,0.2); L(-0.5,0.2,-0.5,-0.15); break;
                case ';': L(0.25,0.0,0.15,0.0); L(-0.15,0.0,-0.4,-0.15); break;
                case '\'': L(0.45,0.0,0.12,0.0); break;
                case ',': L(-0.2,0.0,-0.48,-0.18); break;
                case '.': L(-0.35,-0.06,-0.35,0.06); break;
                case '/': L(-0.5,-0.3,0.5,0.3); break;
                case '\\': L(0.5,-0.3,-0.5,0.3); break;
                case '^': L(-0.2,-0.35,0.3,0.0); L(0.3,0.0,-0.2,0.35); break;
                case 'v': L(0.2,-0.35,-0.3,0.0); L(-0.3,0.0,0.2,0.35); break;
                case '<': L(0.3,0.25,0.0,-0.3); L(0.0,-0.3,-0.3,0.25); break;
                case '>': L(0.3,-0.25,0.0,0.3); L(0.0,0.3,-0.3,-0.25); break;
                default: break;
                }
            };
            const auto AddKey = [&](InteriorJoinery::FSurface& Target, int32 Row, double ColStart, double Units, const char* Label=nullptr, bool bHoming=false)
            {
                const double KX = -19.55 + Row * 2.18;
                const double KW = Units * UnitY - 0.24;
                const double KY = OriginY + (ColStart + Units * 0.5) * UnitY;
                const double KZ = 81.48 + Row * 0.06;
                Target.Housing({KX, KY, KZ}, {1.88, KW, 0.72}, 0.16);
                if (Label && Label[0])
                {
                    const int32 Len = int32(FCStringAnsi::Strlen(Label));
                    const double CharScale = Len == 1 ? 0.52 : (Len == 2 ? 0.42 : 0.34);
                    const double StepY = CharScale * 0.92;
                    const double StartY = KY - (Len - 1) * 0.5 * StepY;
                    for (int32 C = 0; C < Len; ++C)
                        StrokeChar(KX + 0.06, StartY + C * StepY, KZ + 0.375, Label[C], CharScale);
                }
                if (bHoming)
                    KeyLegends.Housing({KX - 0.54, KY, KZ + 0.385}, {0.09, 0.72, 0.05}, 0.02);
            };
            // Row 4: ESC, 1..0, -, =, BS, DEL
            AddKey(AccentCaps, 4, 0.0, 1.0, "ESC");
            const char* NumLabels[12] = {"1","2","3","4","5","6","7","8","9","0","-","="};
            for(int K=0; K<12; ++K) AddKey(AlphaCaps, 4, 1.0 + K, 1.0, NumLabels[K]);
            AddKey(ModCaps, 4, 13.0, 2.0, "BS");
            AddKey(ModCaps, 4, 15.0, 1.0, "DEL");
            // Row 3: TAB, Q..P, [, ], \, PG
            AddKey(ModCaps, 3, 0.0, 1.5, "TAB");
            const char* R3Labels[12] = {"Q","W","E","R","T","Y","U","I","O","P","[","]"};
            for(int K=0; K<12; ++K) AddKey(AlphaCaps, 3, 1.5 + K, 1.0, R3Labels[K]);
            AddKey(ModCaps, 3, 13.5, 1.5, "\\");
            AddKey(ModCaps, 3, 15.0, 1.0, "PGU");
            // Row 2: CAPS, A..L, ;, ', ENT, PGD
            AddKey(ModCaps, 2, 0.0, 1.75, "CAP");
            const char* R2Labels[11] = {"A","S","D","F","G","H","J","K","L",";","'"};
            for(int K=0; K<11; ++K) AddKey(AlphaCaps, 2, 1.75 + K, 1.0, R2Labels[K], K==3 || K==6);
            AddKey(ModCaps, 2, 12.75, 2.25, "ENT");
            AddKey(ModCaps, 2, 15.0, 1.0, "PGD");
            // Row 1: SHF, Z..M, ,, ., /, SHF, ^, END
            AddKey(ModCaps, 1, 0.0, 2.25, "SHF");
            const char* R1Labels[10] = {"Z","X","C","V","B","N","M",",",".","/"};
            for(int K=0; K<10; ++K) AddKey(AlphaCaps, 1, 2.25 + K, 1.0, R1Labels[K]);
            AddKey(ModCaps, 1, 12.25, 1.75, "SHF");
            AddKey(ModCaps, 1, 14.0, 1.0, "^");
            AddKey(ModCaps, 1, 15.0, 1.0, "END");
            // Row 0: CTL, WIN, ALT, SPACE, ALT, FN, CTL, <, v, >
            AddKey(ModCaps, 0, 0.0, 1.25, "CTL");
            AddKey(ModCaps, 0, 1.25, 1.25, "OS");
            AddKey(ModCaps, 0, 2.50, 1.25, "ALT");
            AddKey(AlphaCaps, 0, 3.75, 6.25, "-");
            AddKey(ModCaps, 0, 10.0, 1.0, "ALT");
            AddKey(ModCaps, 0, 11.0, 1.0, "FN");
            AddKey(ModCaps, 0, 12.0, 1.0, "CTL");
            AddKey(ModCaps, 0, 13.0, 1.0, "<");
            AddKey(ModCaps, 0, 14.0, 1.0, "v");
            AddKey(ModCaps, 0, 15.0, 1.0, ">");

            AlphaCaps.Install(Owner,KeyAlpha->GetMaterial(0),false,GearTag[Vectra::EquipComputer]);
            ModCaps.Install(Owner,KeyMod->GetMaterial(0),false,GearTag[Vectra::EquipComputer]);
            AccentCaps.Install(Owner,Lime->GetMaterial(0),false,GearTag[Vectra::EquipComputer]);
            KitchenGeometry::FBuilder{Owner,Paint,nullptr}.Skin(Owner->GetRootComponent(),Linen->GetMaterial(0),KeyLegends)->ComponentTags.Add(GearTag[Vectra::EquipComputer]);

            // Braided USB-C keyboard cable routed cleanly toward the BACK of the desk behind the mini-PC.
            Part(Nickel,{-8.2,389.,80.58},{.9,.75,.48});
            Rod(Black,{-7.7,389.,80.55},{-2.0,389.,80.32},.46);
            Rod(Black,{-2.0,389.,80.32},{4.5,375.5,80.32},.46);
            Rod(Black,{4.5,375.5,80.32},{29.0,375.5,80.32},.46);
            Rod(Black,{29.0,375.5,80.32},{33.0,381.0,82.5},.46);

            // Seamless sculpted ergonomic mouse: continuous curved shell with integrated L/R buttons
            // (razor-thin center seam groove instead of separate blocky paddles) & textured scroll wheel.
            InteriorJoinery::FSurface Mouse;
            Mouse.Housing({-14.2,413.,80.38},{11.4,6.25,.64},2.85);
            const int32 ShellStart=Mouse.Points.Num();
            Mouse.Revolve({},{{0.,0.},{1.25,.08},{2.52,.42},{3.04,1.02},{3.10,1.62},
                {2.94,2.24},{2.48,2.88},{1.76,3.26},{.92,3.44},{0.,3.50}},44);
            for (int32 I=ShellStart;I<Mouse.Points.Num();++I)
            {
                FVector& Q=Mouse.Points[I];
                // Smooth ergonomic front slope & palm contour (integrated L/R button flow)
                const double FrontSlope = Q.X > 0. ? -0.18 * Q.X : 0.;
                Q.X=Q.X*1.52-.42*Q.Z;
                Q.Z=FMath::Max(0., Q.Z + FrontSlope);
                Mouse.Normals[I]=FVector(Mouse.Normals[I].X/1.52,Mouse.Normals[I].Y,
                    Mouse.Normals[I].Z+.42*Mouse.Normals[I].X/1.52).GetSafeNormal();
                Q+=FVector(-14.6,413.,80.50);
            }
            Mouse.Install(Owner,MouseMatte->GetMaterial(0),true,GearTag[Vectra::EquipComputer]);
            // Subtle dark center seam separating integrated L/R click areas + sculpted side thumb buttons
            Part(Ink,{-11.15,413.,82.65},{4.6,.10,.45},{-12,0,0});
            Part(MouseButton,{-13.8,410.02,81.75},{1.30,.18,.38});
            Part(MouseButton,{-15.3,410.02,81.75},{1.30,.18,.38});
            Part(MouseButton,{-13.05,413.,83.12},{.78,.42,.18});
            // Textured grooved scroll wheel + brushed metallic axle rings
            Part(Black,{-10.95,413.,82.48},{1.50,1.50,.76},{0,0,90});
            for(int32 Rib=0; Rib<10; ++Rib)
            {
                const double Ang=Rib*PI/5.;
                Part(Slate,{-10.95+FMath::Cos(Ang)*.73,413.,82.48+FMath::Sin(Ang)*.73},{.10,.66,.12},{0,0,90});
            }
            for(double Side : {-.39,.39})
                Part(Hub,{-10.95,413.+Side,82.48},{1.38,1.38,.09},{0,0,90});
        }

        void TaskLamp()
        {
            // Powder-coated sprung task lamp with a spun-steel counterweight,
            // recessed switch, arm pivots and extension springs.
            InteriorJoinery::FSurface Shoe,Knob,Springs;
            const FVector Foot(25.,541.,80.055);
            Shoe.Revolve(Foot,{{0.,0.},{7.92,0.},{8.32,.14},{8.37,.47},{8.19,.72},{7.48,1.15},
                {5.83,1.53},{3.78,1.74},{2.03,1.76},{1.93,1.97},{1.74,2.92},{1.50,3.45},{0.,3.45}},48);
            Knob.Ring(Foot+FVector(0.,0.,.49),8.29,.055,48);
            Knob.Revolve(Foot+FVector(-5.9,0.,1.39),{{.89,0.},{.95,.21},{.91,.46},{.76,.54},{0.,.54}},24);
            Shoe.Install(Owner,Black->GetMaterial(0),true,GearTag[0]);
            Knob.Install(Owner,Steel->GetMaterial(0),true,GearTag[0]);
            const FVector Base(25,541,84), Elbow(28,548,114), Head(10,524,132);
            for(double S:{-1.,1.})
            {
                const FVector Offset(S*.73,-.81,0.);
                const FVector From=Base+Offset+FVector(0.,0.,3.);
                const FVector To=Elbow+Offset-FVector(0.,.8,6.);
                const FVector Along=(To-From).GetSafeNormal();
                const FVector U=(Along^FVector::ForwardVector).GetSafeNormal(),V=Along^U;
                TArray<FVector> Points={Base+Offset,From-Along*.95};
                for(int I=0;I<=160;++I)
                {
                    const double A=I*.25*UE_DOUBLE_PI;
                    Points.Add(FMath::Lerp(From,To,I/160.)+.405*(U*FMath::Cos(A)+V*FMath::Sin(A)));
                }
                Points.Add(To+Along*.85);
                Points.Add(Elbow+Offset);
                Springs.Tube(Points,.075,(U+V+Along).GetSafeNormal(),5);
            }
            Springs.Install(Owner,Steel->GetMaterial(0),false,GearTag[0]);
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

        // Nestable ESD sorters. Sweep a drafted shell from the foot, over
        // the rolled lip, down to the continuous interior floor.
        void SortingTrays()
        {
            using InteriorJoinery::FSurface;
            FSurface Shell,Feet,NickelParts,Sockets,Gold,Insulator,Pad,Liner,Ticket,Marking;
            constexpr double FastenersY=518.,SalvageY=539.;
            constexpr double Floor=80.74;
            const auto Tray=[&](double Y)
            {
                struct FEdge { double X,Y,Z,R; };
                constexpr FEdge Section[]={
                    {8.24,8.8,80.16,1.21},{8.47,8.98,80.21,1.32},{8.57,9.05,80.38,1.38},
                    {8.82,9.32,83.39,1.48},{8.88,9.39,83.53,1.53},{9.,9.5,83.61,1.59},
                    {9.02,9.52,83.81,1.61},{8.94,9.44,83.91,1.54},{8.56,9.06,83.91,1.29},
                    {8.45,8.95,83.80,1.22},{8.39,8.89,83.55,1.18},{8.13,8.61,81.18,1.07},
                    {8.03,8.51,80.95,.97},{7.77,8.25,80.78,.71},{7.45,7.93,Floor,.47}};
                constexpr int32 N=9;
                for(int32 I=0;I<int32(UE_ARRAY_COUNT(Section));++I)
                {
                    const auto& P=Section[I];
                    const auto& A=Section[FMath::Max(0,I-1)];
                    const auto& B=Section[FMath::Min(int32(UE_ARRAY_COUNT(Section))-1,I+1)];
                    for(int32 J=0;J<=4*N;++J)
                    {
                        const int32 Q=J%(4*N)/N;
                        const double Angle=(Q+double(J%N)/(N-1))*.5*UE_DOUBLE_PI;
                        const FVector Out(FMath::Cos(Angle),FMath::Sin(Angle),0);
                        const FVector Pos(-3.+(Q==0||Q==3 ? 1.:-1.)*(P.X-P.R),
                            Y+(Q<2 ? 1.:-1.)*(P.Y-P.R),P.Z);
                        const FVector Normal=(Out*(B.Z-A.Z)-FVector::UpVector*(B.X-A.X)).GetSafeNormal();
                        Shell.Vertex(Pos+Out*P.R,Normal,{-Out.Y,Out.X,0},J,4*N,I);
                    }
                }
                Shell.Housing({-3,Y,80.45},{16.61,17.65,.54},1.08);
                Feet.Housing({-3,Y,80.11},{16.45,17.46,.16},1.24);
                Feet.Housing({-3,Y,80.678},{15.70,16.68,.124},.81);
                Shell.Housing({-3,Y,82.03},{16.48,.36,2.67},.17);
                for(double S:{-1.,1.})
                {
                    Shell.Housing({-3+8.14*S,Y,82.05},{.57,.84,2.77},.23);
                    Shell.Housing({-3+8.53*S,Y,83.46},{.76,3.34,.57},.32);
                }
                // Recessed front badge with a small colour key and moulded ribs.
                Feet.Housing({-11.84,Y,82.24},{.32,10.2,2.04},.14);
                Ticket.Housing({-12.015,Y,82.24},{.064,9.52,1.60},.03);
                for(int Sign : {-1,1})for(int I=0;I<3;++I)
                    Shell.Housing({-11.67,Y+Sign*(5.82+.46*I),82.12},{.38,.17,2.68},.08);
            };
            Tray(FastenersY); Tray(SalvageY);

            // Lathed screw heads, rolled threads, recessed cross drives and
            // captive return springs. Shafts lie along the storage channels.
            for(int I=0;I<12;++I)
            {
                const bool Spring=I>=6;
                const double Radius=Spring?.43:.36;
                const FVector End(-9.1+(I%6)*1.91,FastenersY-7.05+(I/6)*3.5,Floor+Radius);
                const FRotator Lay(0.,(I%4)*3.5-4.,90.);
                const int32 N0=NickelParts.Points.Num(), S0=Sockets.Points.Num();
                auto& Alloy=Spring ? Sockets : NickelParts;
                Alloy.Revolve({},{{0.,0.},{.11,.02},{.159,.10},{.159,1.65},{Radius-.04,1.67},
                    {Radius,1.72},{Radius,1.91},{Radius-.065,2.01},{.13,2.06},{.09,2.02},{0.,2.02}},14);
                TArray<FVector> Coil;
                for(int J=0;J<=60;++J)
                {
                    const double A=2.*UE_DOUBLE_PI*J/10.;
                    const double R=Spring?.266:.16;
                    Coil.Emplace(R*FMath::Cos(A),R*FMath::Sin(A),.18+J*.023);
                }
                NickelParts.Tube(Coil,Spring?.046:.024,FVector::UpVector,5);
                for(double S : {0.,90.})
                {
                    const int32 First=Sockets.Points.Num();
                    Sockets.Housing({0,0,2.06},{.39,.085,.021},.035);
                    Sockets.Pose(First,{},{0.,S,0.});
                }
                NickelParts.Pose(N0,End,Lay); Sockets.Pose(S0,End,Lay);
            }
            for(int I=0;I<4;++I)
            {
                const FVector P(2.25+(I%2)*1.62,FastenersY-6.+(I/2)*3.,Floor);
                Gold.Revolve(P,{{0.,0.},{.42,0.},{.5,.07},{.5,1.30},{.43,1.37},{.21,1.37},{.16,1.28},{.16,1.04}},6);
                Sockets.Revolve(P,{{0.,1.14},{.17,1.14}},10);
            }
            // Protective liner with separated precut pad strips.
            for(int I=0;I<3;++I)
            {
                int32 K=Pad.Points.Num();
                Pad.Housing({},{8.5,6.,.18},.12);
                Pad.Pose(K,{-4.75+.13*I,FastenersY+4.12,Floor+.09+.18*I},{0.,-6.+I*3.,0.});
            }
            for(int I=-1;I<=1;++I)
                Marking.Housing({-4.49+I*2.09,FastenersY+4.12,Floor+.55},{.049,5.89,.02},.02);
            Liner.Housing({-1.2,FastenersY+6.56,Floor+.57},{1.28,1.04,.06},.22);
            for(int I=0;I<3;++I)
                Pad.Housing({1.44+I*1.01,FastenersY+4.18,Floor+.15},{.89,6.08,.3},.085);

            // Rolled aluminium cans with a crimped neck, scored vent,
            // insulating sleeve, polarity stripe and paired tinned leads.
            for(int I=0;I<6;++I)
            {
                const bool Flat=I>=4;
                const FVector Base(Flat?-1.13:-8.45+(I%2)*3.2,SalvageY-6.1+(I%2)*3.12,Floor+(Flat?.84:0.));
                const FVector Where=Flat?Base:FVector(-8.45+(I/2)*3.2,Base.Y,Floor);
                const FRotator Pose=Flat?FRotator(-90.,I==4?-5.:7.,0.):FRotator(0.,28.*I,0.);
                const int32 N0=NickelParts.Points.Num(),S0=Sockets.Points.Num(),I0=Insulator.Points.Num(),M0=Marking.Points.Num();
                Sockets.Revolve({},{{0.,0.},{.69,0.},{.74,.09},{.73,.24}},24);
                NickelParts.Revolve({},{{.71,.09},{.8,.12},{.82,.19},{.73,.28},{.74,.39},{.82,.47},
                    {.82,2.27},{.81,2.32},{.73,2.37},{.66,2.33},{.59,2.305},{0.,2.305}},28);
                Insulator.Revolve({},{{.81,.47},{.842,.52},{.842,2.22},{.81,2.28},{.74,2.30}},28);
                for(int J=0;J<3;++J)
                {
                    const int32 T=Sockets.Points.Num();
                    Sockets.Housing({.26,0.,2.317},{.533,.037,.019},.015);
                    Sockets.Pose(T,{},{0.,120.*J,0.});
                    Marking.Housing({-.842,0.,.85+J*.5},{.02,.28,.062},.009);
                }
                if(Flat)for(int Sign:{-1,1})
                    NickelParts.Tube({{.28*Sign,0.,.035},{.28*Sign,0.,-.57},{.41*Sign,0.,-1.45+Sign*.18}},.046,FVector::RightVector,7);
                NickelParts.Pose(N0,Where,Pose);Sockets.Pose(S0,Where,Pose);
                Insulator.Pose(I0,Where,Pose);Marking.Pose(M0,Where,Pose);
            }
            // A cut strip of carrier tape plus a few offcuts of copper shim.
            Sockets.Housing({-5.9,SalvageY+4.08,Floor+.095},{8.18,5.65,.19},.27);
            for(int I=0;I<5;++I)
            {
                const double X=-8.99+I*1.52;
                Feet.Housing({X,SalvageY+3.04,Floor+.58},{1.19,1.28,.81},.12);
                NickelParts.Housing({X,SalvageY+5.46,Floor+.27},{.49,1.10,.19},.05);
                Gold.Housing({X,SalvageY+5.46,Floor+.31},{.50,.69,.20},.06);
            }
            for(int I=0;I<3;++I){
                int32 First=Gold.Points.Num();
                Gold.Housing({},{3.48,4.35,.11},.19);
                Gold.Pose(First,{1.58,SalvageY+4.31,Floor+.055+.11*I},{0.,-9.+I*7.,0.});
            }
            const auto Install=[&](const FSurface& S,FBatch* M,bool Cast=true){
                S.Install(Owner,M->GetMaterial(0),Cast,GearTag[Vectra::EquipBench]);
            };
            Install(Shell,Finish({.025f,.084f,.093f},{.Roughness=.43f,.Detail=.73f,.MinRoughness=.23f,.DetailTier=1.f}));
            Install(Feet,Ink);Install(Sockets,Steel,false);Install(NickelParts,Nickel);
            Install(Insulator,Finish({.021f,.059f,.15f},{.Roughness=.29f,.Detail=.23f,.Metallic=.22f}));
            Install(Gold,Finish({.68f,.39f,.126f},{.Roughness=.29f,.Detail=.27f,.Metallic=.91f}));
            Install(Pad,Finish({.161f,.395f,.58f},{.Roughness=.68f,.Detail=.6f}));
            Install(Liner,Linen,false);Install(Marking,Putty,false);
            KitchenGeometry::FBuilder Maker{Owner,Paint,nullptr};
            auto* Badge=Maker.Skin(Owner->GetRootComponent(),Linen->GetMaterial(0),Ticket);
            Badge->ComponentTags.Add(GearTag[Vectra::EquipBench]);
            for(double Y : {FastenersY,SalvageY})
            {
                auto* Label=NewObject<UTextRenderComponent>(Owner);
                Label->SetMobility(EComponentMobility::Movable);
                Label->SetupAttachment(Badge);
                Label->SetRelativeLocationAndRotation(FVector(-12.055,Y,82.25),FRotator(0.,180.,0.));
                Label->SetHorizontalAlignment(EHTA_Center);
                Label->SetVerticalAlignment(EVRTA_TextCenter);
                Label->SetCanEverAffectNavigation(false);
                Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Label->SetCastShadow(false);
                Label->SetWorldSize(.9f);
                Label->SetTextRenderColor(FColor(19,27,31));
                Label->SetText(FText::FromString(Y==FastenersY ? TEXT("M3  /  PADS") : TEXT("CAPS  /  SMD")));
                Label->RegisterComponent();
            }
        }
        // Use the same Blender exports as the pickup and screw animation.
        // Bake each rest pose into the vertices. Applying a layout replaces
        // the component transform, so it must not contain the tool's pose.
        void RestTool(int32 Kind,int32 Item,FVector Tip,FVector Axis,double Scale,bool Spare=false)
        {
            const FTransform Pose(FQuat::FindBetweenNormals(FVector::UpVector,Axis.GetSafeNormal()),Tip,FVector(Scale));
            VectraHardware::FHardware Hardware{Paint};
            const int32 Sections=BenchToolMeshes::Sections(Kind);
            for(int32 I=0;I<Sections;++I)
            {
                VectraHardware::FMetalwork Shape;
                FLinearColor Tint=FLinearColor::White;
                float Roughness=.5f,Metallic=0.f;
                BenchToolMeshes::Append(Shape,Kind,I,Pose,Tint,Roughness,Metallic);
                if(Spare && Kind==4 && I==3) Tint=FLinearColor(.046f,.072f,.087f);
                auto* M=Hardware.Finish(Owner->GetRootComponent(),Shape,Tint,Roughness,Metallic,true);
                M->SetLightingChannels(true,true,false);
                M->ComponentTags.Add(GearTag[Item]);
                if(!Spare) M->ComponentTags.Add(RestTag);
                if(Kind==4 && !Spare) M->ComponentTags.Add(DriverTag);
            }
        }

        void Tools()
        {
            SortingTrays();
            for(int I=0;I<2;++I)
            {
                const FVector Axis=FRotator(0,81.+I*17.,0.).Vector();
                const FVector End(-32.+I*6.,510.+I*16.,81.34);
                RestTool(4,Vectra::EquipDriver,End+Axis*17.7,-Axis,1.,I==1);
            }
        }

        void CompoundStand()
        {
            // An injection-moulded cradle with two U-shaped reliefs and
            // rubber feet. The centre line matches the 13 mm barrel.
            const auto Tag=GearTag[Vectra::EquipPaste];
            InteriorJoinery::FSurface Stand,Insert;
            Stand.Housing({10.,515.8,80.41},{4.36,10.6,.51},.64);
            Insert.Housing({10.,515.8,80.12},{3.97,10.12,.14},.55);
            Insert.Housing({10.,515.8,80.68},{3.8,10.0,.052},.48);
            for(double Y:{514.,516.72})
            {
                Stand.Housing({10.,Y,80.9},{3.66,.82,.48},.39);
                TArray<FVector> Arc;
                for(int J=0;J<=18;++J)
                {
                    const double A=UE_DOUBLE_PI*J/18.;
                    Arc.Emplace(10.+.85*FMath::Cos(A),Y,81.92-.85*FMath::Sin(A));
                }
                Stand.Tube(Arc,.197,FVector::RightVector,10);
                for(double S:{-1.,1.}) Stand.Housing({10.+S*1.09,Y,81.49},{.49,.81,1.23},.21);
            }
            Stand.Install(Owner,Steel->GetMaterial(0),true,Tag);
            Insert.Install(Owner,Ink->GetMaterial(0),false,Tag);
            // Clean applicators beside the cradle, clear of the latch.
            for(int I=0;I<2;++I)
                RestTool(7,Vectra::EquipPaste,{13.1+I*1.06,511.2+I*.52,80.43},FVector::RightVector,1.,true);
            RestTool(3,Vectra::EquipPaste,{10.,511.63,81.92},FVector::RightVector,1.);
        }

        void IronStation()
        {
            using InteriorJoinery::FSurface;
            const auto Tag=GearTag[Vectra::EquipIron];
            FSurface Base,Tray,Coil,SteelTip,BlackGrip,Stripe,Wire,Sponge;
            Base.Housing({-16.,529.,80.21},{5.98,16.7,.32},.72);
            Tray.Housing({-16.,529.,80.64},{6.36,17.1,.65},.84);
            Base.Housing({-16.,529.,81.01},{5.92,16.5,.14},.57);
            Tray.Housing({-16.,524.05,81.13},{4.97,5.9,.28},.64);
            Sponge.Housing({-16.,524.05,81.41},{4.44,5.34,.48},.54);
            Base.Housing({-16.,524.05,81.654},{.25,3.88,.02},.12);
            for(double Sign:{-1.,1.})
            {
                Base.Housing({-16.+Sign*2.05,531.94,81.36},{.95,7.54,.63},.38);
                for(double Y:{529.,534.96})
                    SteelTip.Revolve({-16.+Sign*2.05,Y,81.68},{{.245,0.},{.25,.045},{.19,.11},{0.,.11}},12);
            }
            // Both basis vectors must be orthogonal to the iron axis. A
            // second vector parallel to X collapses a coil into a zigzag.
            const FVector Axis=FVector(0.,.85,.527).GetSafeNormal();
            const FVector Side=FVector::ForwardVector, Perp=Axis^Side;
            const FVector Origin(-16.,528.18,82.47);
            TArray<FVector> Path;
            for(int I=0;I<=144;++I)
            {
                const double T=I/144.,A=12.*UE_DOUBLE_PI*T;
                const double Radius=.71+T*.79;
                Path.Add(Origin+Axis*(7.23*T)+(Side*FMath::Cos(A)+Perp*FMath::Sin(A))*Radius);
            }
            Coil.Tube(Path,.134,Axis,8);
            for(double Sign:{-1.,1.})
                Coil.Tube({{-16.+Sign*2.,534.2,81.65},{-16.+Sign*2.,534.3,84.65},
                    {-16.+Sign*1.78,534.29,85.81},Origin+Axis*7.23+Side*(Sign*1.49)},.17,Perp,10);
            Tray.Housing({-16.,528.66,81.57},{3.,1.66,.95},.40);
            // Spin a stepped nickel ferrule, insulated handle and flexible
            // strain relief around the actual axis of the wire stand.
            const FVector Tip=Origin+Axis*.12;
            const FRotator Aim=FRotator(Axis.Rotation().Pitch-90.,90.,0.);
            const int32 ToolStart=SteelTip.Points.Num();
            SteelTip.Revolve({},{{0.,0.},{.075,.28},{.184,1.06},{.18,1.46},{.30,1.53},
                {.32,2.78},{.37,2.86},{.37,6.92},{.51,7.06},{.53,7.53},{.47,7.65}},24);
            SteelTip.Pose(ToolStart,Tip,Aim);
            for(int K=0;K<4;++K) BlackGrip.Ring({0.,0.,3.52+K*.75},.365,.046,20);
            BlackGrip.Revolve({},{{.45,7.55},{.59,7.65},{.8,8.09},{1.08,8.22},{1.09,8.53},
                {.89,8.74},{.84,9.07},{.84,13.02},{.89,13.31},{.88,15.88},{.71,16.38},{.42,16.56},
                {.32,17.84},{.21,18.05}},32);
            for(int K=0;K<11;++K) BlackGrip.Ring({0.,0.,9.16+K*.324},.842,.047,24);
            for(int K=0;K<5;++K) BlackGrip.Ring({0.,0.,16.69+K*.243},.405-K*.019,.054,20);
            Stripe.Revolve({},{{.87,13.34},{.909,13.41},{.91,14.39},{.878,14.46}},32);
            Stripe.Ring({0.,0.,8.28},1.06,.05,28);
            BlackGrip.Pose(0,Tip,Aim); Stripe.Pose(0,Tip,Aim);
            const FVector End=Tip+Axis*17.96;
            Wire.Lead(End,End+Axis*6.,{-9.,551.,82.},{-6.,551.,80.33},.24,FVector::ForwardVector);
            Wire.Lead({-6.,551.,80.33},{4.,552.,80.33},{29.,552.,80.32},{39.4,551.2,80.32},.24,FVector::UpVector);
            Wire.Lead({39.4,551.2,80.32},{42.,551.,80.26},{41.,550.,70.},{36.,546.,69.},.24,FVector::RightVector);
            Base.Install(Owner,Ink->GetMaterial(0),true,Tag);
            Tray.Install(Owner,Steel->GetMaterial(0),true,Tag);
            Coil.Install(Owner,Nickel->GetMaterial(0),true,Tag);
            SteelTip.Install(Owner,Nickel->GetMaterial(0),false,Tag);
            BlackGrip.Install(Owner,Black->GetMaterial(0),true,Tag);
            Stripe.Install(Owner,Handle->GetMaterial(0),false,Tag);
            Wire.Install(Owner,Black->GetMaterial(0),false,Tag);
            Sponge.Install(Owner,Finish({.48f,.295f,.053f},{.Roughness=.93f,.Detail=1.f,.Cloth=.45f})->GetMaterial(0),false,Tag);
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
            auto* Rubber = Finish({.019f,.031f,.034f},{.Roughness=.76f,.Detail=1.0f,.MinRoughness=.51f,.DetailTier=1.f});
            Mat.Housing({0.,MatY,80.5},{73.,86.,1.},2.1);
            Mat.Install(Owner,Rubber->GetMaterial(0),true,GearTag[Vectra::EquipMat]);
            // Subtle speckled technical ESD grid etched across the anti-static mat surface.
            auto* GridInk = Finish({.055f,.085f,.095f},{.Roughness=.84f,.Detail=.65f},nullptr,false);
            InteriorJoinery::FSurface EsdGrid;
            for(int GX=-6; GX<=6; ++GX)
                EsdGrid.Housing({GX*5.,MatY,81.015},{.07,74.,.02},.01);
            for(int GY=-7; GY<=7; ++GY)
                EsdGrid.Housing({0.,MatY+GY*5.,81.015},{64.,.07,.02},.01);
            EsdGrid.Install(Owner,GridInk->GetMaterial(0),false,GearTag[Vectra::EquipMat]);

            // Machined stud, moulded button and helical ESD lead. The lead and
            // the roll belong to the removable mat, never to the bare table.
            const FName MatTag=GearTag[Vectra::EquipMat];
            InteriorJoinery::FSurface BrassSnap,Coiled,Collar;
            const FVector Button(31.8,MatY-38.5,81.04);
            BrassSnap.Revolve(Button,{{0.,0.},{.94,0.},{.97,.08},{.86,.19},{.63,.21},{.60,.37},{0.,.37}},32);
            Coiled.Revolve(Button,{{.64,.17},{.7,.22},{.70,.41},{.58,.56},{.24,.58},{.22,.51},{0.,.51}},32);
            BrassSnap.Revolve(Button,{{.20,.52},{.18,.57},{0.,.57}},16);
            TArray<FVector> LeadPath={{32.26,426.5,81.38},{33.,426.5,81.52}};
            for(int I=0;I<=128;++I)
            {
                const double A=I*UE_DOUBLE_PI/8.;
                LeadPath.Emplace(33.12+I*.027,426.5+.461*FMath::Sin(A),81.62+.461*FMath::Cos(A));
            }
            LeadPath.Append({{36.84,426.5,81.74},{37.41,426.5,81.04},{38.14,426.5,80.25},
                {39.86,426.5,80.24},{40.32,426.5,79.9},{40.46,426.5,78.7},{40.5,426.5,76.6}});
            Coiled.Tube(LeadPath,.142,FVector(1.,.2,.3).GetSafeNormal(),9);
            Collar.Housing({40.34,426.5,76.71},{1.38,1.36,1.39},.28);
            BrassSnap.Install(Owner,Copper->GetMaterial(0),true,MatTag);
            Coiled.Install(Owner,Ink->GetMaterial(0),true,MatTag);
            Collar.Install(Owner,Steel->GetMaterial(0),true,MatTag);
            // Keep the amber roll outside the loaded 44 x 30 cm parts tray.
            auto* KaptonAmber = Finish({.54f,.196f,.016f},{.Roughness=.23f,.Detail=.18f,.Metallic=.08f});
            InteriorJoinery::FSurface TapeRoll,TapeCore;
            const FVector Roll(-26.8,495.3,81.035);
            TapeRoll.Revolve(Roll,{{2.12,.0},{3.29,0.},{3.35,.05},{3.35,1.77},{3.29,1.83},{2.12,1.83},{2.12,0.}},48);
            for(double R : {2.31,2.61,2.86,3.11}) TapeRoll.Ring(Roll+FVector(0,0,1.832),R,.016,48);
            TapeRoll.Housing(Roll+FVector(-3.35,1.46,.901),{.036,2.95,1.78},.017);
            TapeRoll.Install(Owner,KaptonAmber->GetMaterial(0),true,MatTag);
            TapeCore.Revolve(Roll,{{1.88,0.},{2.16,0.},{2.16,1.86},{1.88,1.86},{1.88,0.}},48);
            TapeCore.Install(Owner,Kraft->GetMaterial(0),false,MatTag);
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
            CompoundStand();
            IronStation();
            // Same vented handpiece on the counter and in the player's hand.
            // Keep the hose on wood, outside the organizer and the mat lip.
            RestTool(1,Vectra::EquipHeatGun,{26.,529.,81.92},-FVector::RightVector,1.);
            InteriorJoinery::FSurface AirHose;
            const TArray<FVector> HoseCtrl={
                {26.,517.10,81.92},{26.02,515.45,81.85},{26.75,513.42,81.32},
                {29.,512.06,80.71},{32.5,512.34,80.52},{36.9,515.1,80.52},
                {39.2,519.,80.52},{40.37,521.18,80.24},{40.83,522.55,78.86},
                {40.96,524.,74.28},{40.75,524.7,69.24}
            };
            TArray<FVector> SmoothHose;
            const int32 N=HoseCtrl.Num();
            for(int32 S=0; S<N-1; ++S)
            {
                const FVector P0=HoseCtrl[FMath::Max(0,S-1)];
                const FVector P1=HoseCtrl[S];
                const FVector P2=HoseCtrl[S+1];
                const FVector P3=HoseCtrl[FMath::Min(N-1,S+2)];
                for(int32 Sub=0; Sub<4; ++Sub)
                {
                    const double T=double(Sub)/4.;
                    const double T2=T*T, T3=T2*T;
                    const FVector Pt=0.5*((2.*P1)+(-P0+P2)*T+(2.*P0-5.*P1+4.*P2-P3)*T2+(-P0+3.*P1-3.*P2+P3)*T3);
                    SmoothHose.Add(Pt);
                }
            }
            SmoothHose.Add(HoseCtrl.Last());
            AirHose.Tube(SmoothHose,0.44,FVector::UpVector,16);
            auto* Hose=KitchenGeometry::FBuilder{Owner,Paint,nullptr}.Skin(Owner->GetRootComponent(),Black->GetMaterial(0),AirHose);
            Hose->SetCastShadow(true);
            Hose->ComponentTags.Add(GearTag[Vectra::EquipHeatGun]);
            Hose->ComponentTags.Add(RestTag);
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
            // Recessed sash guides, rubber seals and a stepped sill. Keep the
            // brass pull and its fixing plates on the moving leaf.
            for(double Side : {-1.,1.})
            {
                const double X=-193.+Side*109.45;
                Part(Slate,{X,696.3,166.},{.68,.65,87.});
                Part(Casement,{X+Side*1.53,695.2,166.},{1.52,1.62,88.});
                Part(Lower,{-193.,696.27,145.+Side*18.92},{209.,.58,.63});
                Part(Pull,{-193.,696.12,146.+Side*6.},{4.65,.83,4.15});
                for(double Offset : {-1.58,1.58})
                    Part(Pull,{-193.+Offset,695.55,146.+Side*6.},{.59,.45,.59});
            }
            Part(Casement,{-193.,692.45,118.15},{235.8,1.65,1.35});
            Part(Putty,{-193.,695.9,116.6},{229.,2.15,2.02});
            Part(Casement,{-193.,696.,114.7},{228.,2.45,2.2});
            // A gathered roman shade leaves daylight above the radiator.
            Part(Wood,{-193,691,218},{240,7,5});
            auto* Valance=Slider(TEXT("HomeSashLinen"));
            auto* ShadeLinen=Finish({.71f,.68f,.59f},{.Roughness=.87f,.Detail=.57f,.Cloth=1.f},nullptr,false);
            ShadeLinen->SetupAttachment(Valance);
            for(int I=0; I<4; ++I)
                Part(ShadeLinen,{-193,689,215.-I*3.4},{229,5,3},{0,0,26});
            Part(ShadeLinen,{-300,686,183},{.46,.46,59});
            Part(ShadeLinen,{-300,686,153},{1.5,1.5,5});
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
            // Supply union, thermostatic head with knurled enamel grip and
            // a separate return valve. Shared batches, no new shadow light.
            for(double Z : {27.,70.})
            {
                Rod(Hub,{-129.,687.,Z},{-126.,687.,Z},5.75);
                Rod(Black,{-125.98,687.,Z},{-125.36,687.,Z},4.86);
                Rod(Hub,{-125.3,687.,Z},{-122.7,687.,Z},5.33);
                Rod(Hub,{-115.,687.,Z-3.5},{-115.,687.,Z+3.5},6.45);
                Rod(Hub,{-367.,687.,Z-3.1},{-367.,687.,Z+3.1},5.64);
            }
            Rod(Hub,{-115.,687.,78.},{-115.,687.,79.2},6.45);
            Rod(Black,{-115.,687.,79.2},{-115.,687.,85.},6.2);
            for(int I=0; I<20; ++I)
            {
                const double A=I*UE_DOUBLE_PI/10.;
                Part(Putty,{-115.+3.08*FMath::Cos(A),687.+3.08*FMath::Sin(A),82.4},
                     {.58,.54,4.85},{0.,18.*I,0.});
            }
            Rod(Hub,{-115.,687.,85.},{-115.,687.,85.42},6.5);
            Part(Handle,{-115.,684.36,85.62},{.67,.67,.42});
            Rod(Black,{-115.,687.,30.5},{-115.,687.,34.8},4.76);
            for(double Z : {104.,199.,269.})
            {
                Rod(Hub,{-367.,687.,Z-1.1},{-367.,687.,Z+1.1},5.9);
                Part(Steel,{-367.,692.,Z},{2.8,6.,1.8});
            }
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
            // Subtle warm bounce fills around PC desk and kitchen under-cabinet counter.
            Light({-8,-28,112},{1.f,.85f,.68f},.55f,210.f,false,true,42.f)->ComponentTags.Add(TEXT("ApartmentBounceLight"));
            Light({-47,174,146},{1.f,.84f,.64f},.62f,150.f,false,true,36.f)->ComponentTags.Add(TEXT("ApartmentBounceLight"));
            Light({-188,674,172},{.71f,.84f,1},1.51f,315,false,true);
            // Soft unswitched moonlight floor so rooms stay readable with wall switches off.
            Light({-196,-18,196},{.48f,.62f,.88f},.52f,420,false,true,64.f)->ComponentTags.Add(TEXT("LoungeSkylight51"));
            // The ceiling wash and sky bounced from the same ceiling patch,
            // 4 cm apart. HomeControls combines their linear RGB contributions.
            Light({-211,472,193},{.94f,.86f,.82f},2.44f,412,false,true,22.f)->ComponentTags.Add(TEXT("BedroomSkylight51"));
            auto* BenchKey=Light({-81,424,152},{1,.91f,.81f},3.64f,268,true,false,17.f);
            // Restrict the screen-space contact pass to the existing shadowed key light.
            BenchKey->ContactShadowLengthInWS=true;
            BenchKey->ContactShadowLength=3.5f;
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
            if(Item==EquipDriver && Mesh->bHiddenInGame && Gear.Has(Item) && Mesh->ComponentHasTag(DriverTag) && !Rig->ActorHasTag(DockTag))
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
            Panel->SetRelativeLocation(FVector(0,-108.*FMath::Clamp(Fraction,0.f,1.f),0));
}

// Switch between the stowed tool and its live counterpart only on view
// transitions. An equipment purchase still controls HiddenInGame separately.
void Vectra::UseToolDocks(AActor* Rig, bool Active)
{
    if(!Rig || Rig->ActorHasTag(DockTag)==Active) return;
    if(Active) Rig->Tags.Add(DockTag);
    else Rig->Tags.Remove(DockTag);
    for(auto* Part:Rig->GetComponentsByTag(UPrimitiveComponent::StaticClass(),RestTag))
        CastChecked<UPrimitiveComponent>(Part)->SetVisibility(!Active);
}

void Vectra::SetDriverAtRest(AActor* Rig, bool AtRest)
{
    if (Rig && !Rig->ActorHasTag(DockTag))
        for (UActorComponent* Part : Rig->GetComponentsByTag(UPrimitiveComponent::StaticClass(),DriverTag))
            CastChecked<UPrimitiveComponent>(Part)->SetVisibility(AtRest);
}

void Vectra::SetLabWindow(AActor* Rig, float Fraction)
{
    if(Rig)
        if(auto* Panel = Rig->FindComponentByTag<USceneComponent>(SashTag))
            Panel->SetRelativeLocation(FVector(0,0,42.*FMath::Clamp(Fraction,0.f,1.f)));
}
