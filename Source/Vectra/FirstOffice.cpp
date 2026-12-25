#include "FirstOffice.h"
#include "BotanicalLeaves.h"
#include "HouseplantShape.h"
#include "InteriorJoinery.h"
#include "TimberTop.h"

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

void Vectra::BuildOffice(AActor* Rig, UStaticMesh* Cube, UStaticMesh* Cylinder, UStaticMesh* Sphere, UMaterialInterface* Paint)
{
    using Mesh = UInstancedStaticMeshComponent;
    auto Finish = [&](FLinearColor Tint, bool Round = false, bool Shadows = true, float GrainAmount=0.f,
                      float Rough=.64f, float Metallic=0.f, bool RoomLight=false)
    {
        Mesh* M = NewObject<Mesh>(Rig);
        M->SetupAttachment(Rig->GetRootComponent());
        M->SetMobility(EComponentMobility::Movable);
        M->SetStaticMesh(Round ? Cylinder : Cube);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCanEverAffectNavigation(false);
        M->SetCastShadow(Shadows);
        M->SetLightingChannels(true, RoomLight, false);
        auto* Surface = UMaterialInstanceDynamic::Create(Paint, M);
        Surface->SetVectorParameterValue(TEXT("Color"), Tint);
        Surface->SetScalarParameterValue(TEXT("Roughness"),Rough);
        Surface->SetScalarParameterValue(TEXT("Grain"),GrainAmount);
        Surface->SetScalarParameterValue(TEXT("World"),1.f);
        Surface->SetScalarParameterValue(TEXT("Detail"), Metallic > 0.f ? .14f : GrainAmount > 0.f ? .27f : .45f);
        Surface->SetScalarParameterValue(TEXT("Metallic"),Metallic);
        M->SetMaterial(0, Surface);
        M->RegisterComponent();
        return M;
    };
    auto Put = [](Mesh* M, FVector P, FVector S, double Yaw = 0, double Pitch = 0, double Roll = 0)
    {
        M->AddInstance(FTransform(FRotator(Pitch, Yaw, Roll), P, S / 100.0));
    };
    auto Lamp = [&](FVector P, FLinearColor Color, float Power, float Radius, bool Shadows)
    {
        auto* L = NewObject<UPointLightComponent>(Rig);
        L->SetupAttachment(Rig->GetRootComponent());
        L->SetMobility(EComponentMobility::Movable);
        L->SetRelativeLocation(P);
        L->SetCastShadows(Shadows);
        L->bUseInverseSquaredFalloff = false;
        L->SetAttenuationRadius(Radius);
        L->SetLightColor(Color);
        L->SetIntensity(Power);
        L->SetSourceRadius(19.f);
        L->RegisterComponent();
        return L;
    };
    const FName DeskTag(TEXT("HomeOfficeGroup"));
    Lamp({58,-74,151}, {1,.55f,.28f}, 1.25f, 210, false);
    Lamp({-81,-17,137}, {.78f,.87f,1}, 1.50f, 195, false)->ComponentTags.Add(DeskTag);
    // A short soft fill keeps the packing corner readable.
    Lamp({-29,69,113}, {.76f,.87f,1}, 1.4f, 150, false)->ComponentTags.Add(DeskTag);
    auto* Iron = Finish({.022f,.029f,.04f});
    // Give the desk frame the same room wash as the adjacent chair.
    auto* Frame = Finish({.092f,.112f,.128f},false,true,0.f,.48f,0.f,true);
    auto* Ink = Finish({.021f,.026f,.032f},false,true,0.f,.76f,0.f,true);
    auto* Alloy = Finish({.45f,.49f,.53f},false,true,0.f,.38f,1.f,true);
    auto* Felt = Finish({.047f,.061f,.068f});
    auto* Bone = Finish({.68f,.63f,.53f});
    auto* Grain = Finish({.245f,.102f,.046f},false,false);
    auto* Knob = Finish({.55f,.57f,.6f},true,true,0.f,.4f,1.f,true);
    auto* Cream = Finish({.59f,.533f,.416f},true,true,0.f,.23f);


    // The courtyard extends beyond the sill. End the office slab here.
    Put(Felt,{71,0,39},{5,400,78});
    Put(Iron,{67,0,79},{17,400,3});
    Put(Alloy,{58.4,0,79.7},{.3,400,.4});
    for(int I=-2; I<=3; ++I)
    {
        const double Y = I*72.0 + 8;
        Put(Iron,{68,Y,155},{7,4,152});
        Put(Felt,{64.35,Y,155},{.4,2.6,152});
    }
    Put(Iron,{68,0,110},{5,400,2});
    for(int I=0; I<5; ++I)
        Put(Iron,{62,0,195+I*6.0},{7,400,.42},0,24);

    // Split window and sill meshes from the desk before registering its parts.
    Felt=Finish({.047f,.061f,.068f});
    for(auto* Batch : {Frame,Ink,Knob,Grain,Felt}) Batch->ComponentTags.Add(DeskTag);

    // Recessed apron and powder-coated square tube legs. The open sides
    // let the floor show through. Keep the feet within the old footprint.
    Put(Frame,{0,0,69},{66,164,6});
    for(double Y : {-77.,77.})
    {
        Put(Frame,{0,Y,3.5},{59,4,3});
        for(double X : {-27.,27.})
        {
            Put(Frame,{X,Y,35.5},{4,4,61});
            // Front feet rest on the rug. Rear feet meet the oak beyond it.
            const double FloorZ = X < 0. ? .43 : .12;
            Put(Ink,{X,Y,(2.+FloorZ)*.5},{4,4,2.-FloorZ});
        }
        Put(Knob,{-33.15,Y,69},{1.5,1.5,.3},0,90);
    }
    InstallTimberTop(Rig,Paint,DeskTag,{0,0,73.5},{79,180,3},.78,
        {.194f,.105f,.055f},.97f,.39f,.27f,false);
    Put(Grain,{-39.52,0,73.2},{.06,180,.26});
    // Leave the right side clear for the mailer and label printer.
    InteriorJoinery::FSurface Pottery,Coffee,Trim,Paper,Chrome;
    KitchenGeometry::FBuilder Studio{Rig,Paint,nullptr};
    auto* Roast=Studio.Finish({.041f,.013f,.0043f},.146f);
    auto* Indigo=Studio.Finish({.023f,.065f,.086f},.36f);
    const FVector Cup(-7.,-58.,75.54);
    Trim.Revolve(Cup,{{0.,-.54},{5.65,-.54},{5.91,-.48},{6.,-.34},{6.,-.12},
        {5.91,-.03},{5.63,0.},{0.,0.}},56);
    // Continuous foot, belly, rolled lip, interior and a low meniscus.
    Pottery.Revolve(Cup,{{0.,.11},{2.53,.11},{2.81,0.},{3.12,0.},{3.25,.23},
        {3.28,.45},{3.65,.58},{3.94,.88},{4.1,1.52},{4.35,6.21},
        {4.45,8.67},{4.47,9.11},{4.42,9.25},{4.29,9.32},{4.14,9.27},
        {4.07,9.12},{4.06,8.71},{3.94,6.29},{3.67,1.72},{3.51,1.29},
        {3.17,1.09},{0.,1.09}},64);
    const FVector Out(-.438,-.899,0.);
    const auto GripPoint=[&](double Radius,double Z){return Cup+Out*Radius+FVector::UpVector*Z;};
    TArray<FVector> Grip;
    // An asymmetric D-shaped handle. Both terminals bury into the wall.
    for(int I=0;I<=28;++I)
    {
        const double T=I/28.,S=1.-T;
        Grip.Add(GripPoint(4.22*S*S*S+3.*S*T*(9.35*S+7.81*T)+3.98*T*T*T,
            7.56*S*S*S+3.*S*T*(8.89*S+2.44*T)+2.13*T*T*T));
    }
    Pottery.Tube(Grip,.597,FVector(-Out.Y,Out.X,0.),16);
    Pottery.Bead(GripPoint(4.48,7.58),.72,.769);
    Pottery.Bead(GripPoint(4.33,2.19),.69,.69);
    Trim.Ring(Cup+FVector(0.,0.,8.94),4.452,.127,64);
    Trim.Ring(Cup+FVector(0.,0.,8.60),4.447,.058,64);
    Coffee.Revolve(Cup,{{0.,7.25},{4.02,7.25},{4.035,7.66},{3.96,7.64},{3.82,7.55},
        {3.23,7.54},{0.,7.54}},64);
    Coffee.Install(Rig,Roast,false,DeskTag);

    // A pocket notepad and metal click pen on the left side of the keyboard.
    const int32 PadStart=Trim.Points.Num();
    Trim.Housing({0.,0.,.14},{17.1,11.1,.28},.48);
    const FVector Pad(-23.,-74.,75.02);
    const FRotator Slant(0.,-11.,0.);
    Trim.Pose(PadStart,Pad,Slant);
    Paper.Housing({0.,0.,.59},{16.75,10.8,.68},.29);
    Paper.Housing({-.12,.12,.98},{16.62,10.7,.10},.29);
    Paper.Pose(0,Pad,Slant);
    Paper.Install(Rig,Bone->GetMaterial(0),false,DeskTag);
    for(int I=0;I<13;++I)
    {
        const double X=6.4-I*1.01;
        const FVector P=Pad+Slant.RotateVector({X,.12,1.035});
        Put(Felt,P,{.024,9.44,.009},Slant.Yaw);
    }
    // A stitched spine and a pair of dog-eared page markers in the same
    // notebook batches. They follow the slipcover when the workstation turns.
    for(double Y:{-3.8,-1.5,1.5,3.8})
        Put(Felt,Pad+Slant.RotateVector({7.56,Y,1.05}),{.105,1.35,.066},Slant.Yaw);
    for(int I=0;I<2;++I)
        Put(Grain,Pad+Slant.RotateVector({3.75-2.68*I,5.45,.91-.32*I}),
            {1.25,1.1,.057},Slant.Yaw+3.*I);
    const int32 PenBegin=Trim.Points.Num();
    Trim.Revolve(FVector::ZeroVector,{{0.,1.65},{.42,1.65},{.5,1.85},{.5,12.9},{.42,13.22},{0.,13.22}},16);
    Chrome.Revolve(FVector::ZeroVector,{{0.,0.},{.085,.27},{.16,.44},{.43,1.5},{.43,1.9},{0.,1.9}},16);
    Chrome.Revolve(FVector::ZeroVector,{{0.,13.1},{.46,13.1},{.46,13.43},{.27,13.44},{.27,14.13},{0.,14.13}},16);
    Chrome.Tube({{-.36,0.,12.8},{-.69,0.,12.6},{-.69,0.,9.35},{-.53,0.,9.24}},.105,FVector::RightVector);
    const FVector Pen(-29.2,-64.2,75.51);
    const FRotator PenAngle(-90.,-8.,0.);
    Trim.Pose(PenBegin,Pen,PenAngle);
    Chrome.Pose(0,Pen,PenAngle);
    Chrome.Install(Rig,Alloy->GetMaterial(0),false,DeskTag);
    Trim.Install(Rig,Indigo,true,DeskTag);

    Pottery.Install(Rig,Cream->GetMaterial(0),true,DeskTag);
    Pottery=InteriorJoinery::FSurface{};
    auto* Oak=Finish({.194f,.105f,.055f},false,true,.97f,.39f);
    Frame=Finish({.092f,.112f,.128f},false,true,0.f,.48f,0.f,true);
    // Sill extension supports the planter and clears the desk fan.
    Put(Oak,{37.,-121.,78.25},{14.,32.,2.5});
    for(double Y:{-132.,-110.})
    {
        Put(Frame,{46.,Y,76.2},{22.,1.8,1.6});
        Put(Frame,{55.8,Y,69.5},{1.6,1.8,14.});
        Put(Frame,{47.,Y,69.7},{20.7,1.4,1.45},0.,-36.);
    }
    // The bracket belongs to the wall. Only this one local root follows
    // the plant between stands, shelves and a rotated desktop.
    auto* Planter=Studio.Group({39.,-121.,79.5});
    Planter->ComponentTags.Add(TEXT("HomeDeskPlant"));
    Pottery.Revolve({},{{0.,.18},{4.92,.18},{5.21,0.},{5.42,0.},{5.68,.29},
        {5.79,.73},{6.89,10.23},{6.85,10.36},{6.84,10.46},{7.2,10.66},
        {7.32,10.94},{7.31,11.82},{7.16,12.06},{6.94,12.14},{6.66,12.12},
        {6.46,11.88},{6.18,10.14},{0.,10.14}},36);
    Pottery.Ring({0.,0.,1.04},5.82,.089,32);
    Pottery.Ring({0.,0.,1.54},5.88,.074,32);
    // Light aggregate visible through the leaves stays in the glaze section.
    for(int32 I=0;I<13;++I)
    {
        const double A=I*2.39996,R=2.1+.3*I;
        Pottery.Revolve({R*FMath::Cos(A),R*FMath::Sin(A),10.97},
            {{.18,-.07},{.23,.03},{.14,.13},{0.,.16}},6);
    }
    auto* Glaze=Studio.Finish({.437f,.553f,.498f},.285f);
    Glaze->SetScalarParameterValue(TEXT("Detail"),.24f);
    Studio.Skin(Planter,Glaze,Pottery)->SetCastShadow(true);
    const auto PlantBatch=[&](FName Tag,FLinearColor Color,bool Soil)
    {
        auto* Batch=NewObject<Mesh>(Rig);
        auto* Material=Studio.Finish(Color,Soil ? .94f : .47f);
        Material->SetScalarParameterValue(TEXT("SurfaceSlot"),Soil ? 3.f : 8.f);
        Material->SetScalarParameterValue(TEXT("Detail"),Soil ? .76f : .31f);
        Studio.Configure(Batch,Planter,Material);
        Batch->SetStaticMesh(Soil || !Sphere ? Cylinder : Sphere);
        Batch->SetCastShadow(!Soil);
        Batch->ComponentTags.Add(Tag);
        Batch->RegisterComponent();
        return Batch;
    };
    auto* SoilBed=PlantBatch(TEXT("HomeDeskPlantSoil"),{.084f,.041f,.019f},true);
    Put(SoilBed,{0.,0.,10.62},{12.76,12.76,.66});
    for(int32 I=0;I<26;++I)
    {
        const double A=I*2.39996+.75,R=5.93*FMath::Sqrt((I+.5)/26.);
        Put(SoilBed,{R*FMath::Cos(A),R*FMath::Sin(A),10.94},
            {.69,.38+.073*(I%3),.21},I*47.,I%2 ? 12. : -8.);
    }
    for(int32 Layer=0;Layer<2;++Layer)
    {
        auto* Material=Studio.Finish(Layer ? FLinearColor(.126f,.226f,.079f) : FLinearColor(.041f,.109f,.058f),.47f);
        Material->SetScalarParameterValue(TEXT("SurfaceSlot"),8.f);
        Material->SetScalarParameterValue(TEXT("Detail"),.31f);
        auto* Blades=NewObject<UProceduralMeshComponent>(Rig);
        Studio.Configure(Blades,Planter,Material);
        Blades->SetCastShadow(true);
        Blades->ComponentTags.Add(Layer ? TEXT("DeskShoot") : TEXT("DeskLeaf"));
        Vectra::BotanicalLeaves::RebuildLayer(Blades,true,Layer,0.,false);
        Blades->RegisterComponent();
    }
}
