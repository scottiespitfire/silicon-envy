#include "VectraLab.h"
#include "BenchFeel39.h"
#include "GPUHardware.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
    enum EHarnessPart : int32
    {
        PlugHousing, PlugMetal, PlugIndicator, CableSleeve, CableCore, Grip,
        BenchSocket, PackedSocket, FirstHead, HarnessPartCount=FirstHead+8
    };

    // The removable harness is made of two leads. From the test port each
    // one rests on the mat outside the board's swept radius before rising
    // to meet the plug in the direction of the board's local X axis.
    constexpr int32 MatSections = 32;
    constexpr int32 LiftSections = 14;
    constexpr int32 CordSides = 16;
    constexpr int32 Rings = MatSections+LiftSections+1;
    constexpr double MatTop = 81.;
    constexpr double CordRadius = .38;
    const FVector DefaultRigPort(0.,421.,82.);
    constexpr double GripAngle=39.;
    const FVector GripCentre(.21,0.,0.);
    const FVector RiserFace(-5.91,-3.32,.43);
    const FVector AuxFace(6.45,5.78,1.01);

    FVector HarnessCurve(FVector A,FVector B,FVector C,FVector D,double T)
    {
        const double U = 1.-T;
        return A*(U*U*U) + B*(3.*U*U*T) + C*(3.*U*T*T) + D*(T*T*T);
    }

    // A single reusable ESD glove posed around the moulded cable boot.
    // Local +X runs from the latch out to the wrist. The middle, ring and
    // little fingers curl up behind the index so the pinching tips stay clear.
    void BuildGrip(UProceduralMeshComponent* Mesh,UProceduralMeshComponent* ThumbMesh,UProceduralMeshComponent* IndexMesh)
    {
        KitchenGeometry::FShape Palm,Thumb,IndexFinger;
        struct FLoop { FVector At; double Width,Depth; };
        const auto Sweep=[](KitchenGeometry::FShape& Shape,std::initializer_list<FLoop> Loops,bool Pinching=false)
        {
            constexpr int32 Sides=20;
            TArray<FLoop,TInlineAllocator<24>> Row(Loops);
            // The hand approaches from the side, but the two contact pads
            // oppose each other across the boot. Untwist through the knuckle
            // before computing each transported ring and its tangent frame.
            if(Pinching)
                for(FLoop& Joint:Row)
                {
                    const double Turn=GripAngle*(1.-FMath::SmoothStep(.70,4.3,Joint.At.Z));
                    Joint.At=GripCentre+(Joint.At-GripCentre).RotateAngleAxis(Turn,FVector::UpVector);
                }
            FVector Axis=FVector::ForwardVector,Across=FVector::RightVector;
            const int32 Last=int32(Loops.size())-1;
            double Distance=0.;
            for (int32 I=0; I<=Last; ++I)
            {
                if(I) Distance+=FVector::Distance(Row[I-1].At,Row[I].At);
                const FLoop& A=Row[FMath::Max(0,I-1)];
                const FLoop& B=Row[FMath::Min(Last,I+1)];
                const FVector Next=(B.At-A.At).GetSafeNormal();
                Across=FQuat::FindBetweenNormals(Axis,Next).RotateVector(Across);
                Axis=Next;
                const FVector Up=Axis^Across;
                for (int32 J=0;J<=Sides;++J)
                {
                    const double Angle=J*2.*UE_DOUBLE_PI/Sides;
                    const double C=FMath::Cos(Angle),S=FMath::Sin(Angle);
                    const FVector Offset=Across*(C*Row[I].Width)+Up*(S*Row[I].Depth);
                    const double Slope=(C*C*(B.Width-A.Width)+S*S*(B.Depth-A.Depth))/(B.At-A.At).Size();
                    const FVector N=((Across*(C*Row[I].Depth)+Up*(S*Row[I].Width)).GetSafeNormal()-Axis*Slope).GetSafeNormal();
                    Shape.Vertex(Row[I].At+Offset,N,Axis^N,J,Sides,I);
                    // Keep the knit continuous through closely spaced cuff
                    // ridges instead of repeating one texture row per loop.
                    Shape.UV.Last().Y=Distance/12.;
                }
            }
        };
        Sweep(Palm,{{{3.,.45,4.6},.01,.01},{{3.7,.45,4.9},2.9,1.3},{{5.4,.55,5.7},3.93,1.83},
               {{8.,.35,6.05},4.,2.01},{{10.,.18,6.19},3.4,1.84},{{11.,.12,6.25},3.1,1.75},
               {{11.7,.04,6.38},3.07,1.86},{{12.,.04,6.43},3.20,1.98},{{12.29,.03,6.44},3.03,1.83},
               {{12.65,.01,6.46},3.17,1.97},{{13.,0.,6.5},3.,1.96},
               {{13.4,0.,6.6},3.38,2.24},{{13.54,0.,6.63},3.42,2.27},{{13.63,0.,6.65},3.35,2.2},
               {{13.72,0.,6.67},3.44,2.29},{{13.9,0.,6.7},3.43,2.28},{{14.07,0.,6.73},3.34,2.18},
               {{14.16,0.,6.745},2.86,1.78}});
        Sweep(Thumb,{{{.21,-1.91,-.57},.01,.01},{{.21,-1.91,-.18},.73,.7},{{.29,-1.99,.65},.9,.88},
               {{1.2,-2.65,2.1},.99,1.04},{{2.9,-2.94,3.21},1.08,1.15},{{5.,-2.42,4.48},1.36,1.53},
               {{7.7,-1.85,5.31},1.45,1.2},{{8.8,-1.5,5.53},.01,.01}},true);
        for (int32 I=0; I<4; ++I)
        {
            const double X=I ? .22+I*1.61 : .36, Y=I ? 2.03+I*.57 : 1.90, Z=I ? 1.+I*.27 : 0.;
            const double R=.84-I*.047;
            Sweep(I==0 ? IndexFinger : Palm,{{{X,Y,Z-.59},.01,.01},{{X,Y,Z-.42},R*.60,R*.61},{{X,Y,Z-.25},R*.78,R*.81},
                   {{X-.08,Y+.12,Z+.46},R,R},{{X-.06,Y+.25,Z+1.15},R*.92,R*.92},
                   {{X-.03,Y+.31,Z+1.33},R*.99,R*.99},{{X+.03,Y+.36,Z+1.7},R*.94,R*.97},
                   {{X+.54,Y+.41,Z+2.87},R*1.04,R},{{X+.68,Y+.42,Z+3.05},R*1.08,R*1.08},
                   {{X+2.,Y-.12,Z+3.94},R,R},{{4.7+I*.84,-1.32+I*1.51,5.63},R*1.15,R*1.11},
                   {{6.5+I*.58,-1.32+I*1.51,5.79},.01,.01}},I==0);
        }
        Palm.Write(Mesh);
        Thumb.Write(ThumbMesh);
        IndexFinger.Write(IndexMesh);
    }

    // Continue under the rolled hem. Both sections stay in the glove's local
    // frame so withdrawal, reduced motion and visibility need no extra state.
    void BuildForearm(UProceduralMeshComponent* Mesh,UMaterialInterface* Surface)
    {
        const auto Point=[](double T,double A)
        {
            const double C=FMath::Cos(A),S=FMath::Sin(A);
            const double Belly=FMath::Sin(UE_DOUBLE_PI*T);
            const double Dorsal=FMath::Max(0.,S);
            const double Tendons=.055*(1.-T)*Dorsal*Dorsal*FMath::Cos(10.*A+1.65*T);
            // Leave clearance inside the lower-resolution knitted rim.
            const double Compression=.20*(1.-FMath::SmoothStep(0.,.044,T));
            const double Across=C*(3.03+1.92*T+.17*Belly-Compression)+.12*Belly;
            const double Height=S*(2.+2.15*T+.14*Belly-.08*C-Compression)+Tendons;
            return FVector(13.2+20.8*T-.164*Height,Across,6.58+3.42*T+.986*Height);
        };
        const auto Publish=[&](int32 Section,const KitchenGeometry::FShape& Geometry,
                               FLinearColor Color,float Rough,float Slot)
        {
            auto* Finish=UMaterialInstanceDynamic::Create(Surface,Mesh);
            Finish->SetVectorParameterValue(TEXT("Color"),Color);
            Finish->SetScalarParameterValue(TEXT("SurfaceSlot"),Slot);
            Finish->SetScalarParameterValue(TEXT("Roughness"),Rough);
            Finish->SetScalarParameterValue(TEXT("Metallic"),0.f);
            Finish->SetScalarParameterValue(TEXT("Fabric"),0.f);
            Finish->SetScalarParameterValue(TEXT("Detail"),.085f);
            Mesh->SetMaterial(Section,Finish);
            Mesh->CreateMeshSection(Section,Geometry.Points,Geometry.Indices,Geometry.Normals,
                Geometry.UV,TArray<FColor>(),Geometry.Tangents,false);
        };
        KitchenGeometry::FShape Skin,Fibres;
        constexpr int32 Sides=40,Steps=22;
        for (int32 I=0;I<=Steps;++I)
        {
            const double T=double(I)/Steps;
            for (int32 J=0;J<=Sides;++J)
            {
                const double A=J*2.*UE_DOUBLE_PI/Sides;
                const FVector Around=(Point(T,A+.001)-Point(T,A-.001)).GetSafeNormal();
                const FVector Along=Point(T+.001,A)-Point(T-.001,A);
                Skin.Vertex(Point(T,A),(Around^Along).GetSafeNormal(),Around,J,Sides,I);
                Skin.UV.Last().Y=T;
            }
        }
        Publish(0,Skin,{.515f,.216f,.112f},.49f,11.f);

        // Short hairs lie toward the wrist. Embed roots in the surface and
        // taper the tips. No masked cards or independent strand animation.
        FRandomStream Groom(2291);
        for (int32 I=0;I<284;++I)
        {
            const double T=.095+.9*Groom.FRand();
            const double A=-.37+(UE_DOUBLE_PI+.74)*Groom.FRand();
            const double Reach=.021+.037*Groom.FRand();
            const double Sweep=.09*FMath::Cos(A)+.15*(Groom.FRand()-.5);
            const double Lift=.083+.107*Groom.FRand();
            const FVector N=FVector(-.164*FMath::Sin(A),FMath::Cos(A),.986*FMath::Sin(A));
            for (int32 K=0;K<=3;++K)
            {
                const double U=K/3.;
                const FVector P=Point(T-Reach*U,A+Sweep*U)+N*(Lift*U*(2.9-2.1*U)-.043);
                const FVector Axis=(Point(T-Reach,A+Sweep)-Point(T,A)+N*(Lift*(2.9-4.2*U))).GetSafeNormal();
                const FVector B=(N^Axis).GetSafeNormal(),H=Axis^B;
                for (int32 J=0;J<=3;++J)
                {
                    const double Angle=J*2.*UE_DOUBLE_PI/3.;
                    const FVector Radial=B*FMath::Cos(Angle)+H*FMath::Sin(Angle);
                    Fibres.Vertex(P+Radial*(.014-.012*U),Radial,Axis^Radial,J,3,K);
                }
            }
        }
        Publish(1,Fibres,{.108f,.05f,.028f},.63f,9.f);
    }

    // Both the loose and latched plugs route to the same guide, strain
    // relief and tangent. Changing meshes on release must not reroute a cord.
    void RouteLead40(FVector (&Path)[Rings],FVector Start,FVector End,FVector Out,double Unit,double Side,FVector MatOffset)
    {
        const FVector Bench=FVector(0.,460.,MatTop+CordRadius+.025)+MatOffset;
        // Feed both leads through the free space just past the PH1 handle.
        // The guide stays fixed on the mat as the cradle turns. Starting the
        // sweep at the port instead would pull it across the parked tools.
        constexpr int32 FeedSections=10;
        const FVector Guide=Bench+FVector(Side<0. ? -5.3 : -3.5,-21.4,0.);
        Path[0]=Start;
        for (int32 I=1; I<=FeedSections; ++I)
            Path[I]=HarnessCurve(Start,Start+FVector(0.,5.,0.),Guide-FVector(0.,4.,0.),Guide,
                double(I)/FeedSections);

        // Follow separate radii outside the board, then lift to the boot.
        const FVector Approach = End + Out*12. - Bench;
        const double StartAngle = FMath::Atan2(Guide.X-Bench.X,Bench.Y-Guide.Y);
        const double Angle = FMath::Atan2(Approach.X,-Approach.Y);
        // atan2 changes sign on the far edge. Blend the two possible mat
        // arcs in Cartesian space, with equal weight exactly at the seam.
        // No winding history to reset on unplug, reload or another turn.
        constexpr double BlendWidth=1.25;
        const double Other=Angle>0. ? Angle-2.*UE_DOUBLE_PI : Angle+2.*UE_DOUBLE_PI;
        const double Cross=FMath::SmoothStep(-BlendWidth,BlendWidth,FMath::Abs(Angle)-UE_DOUBLE_PI);
        // A loose plug can be dragged directly through the centre. Fade
        // the angular response there instead of amplifying pointer jitter.
        const double Influence=FMath::SmoothStep(0.,9.,Approach.Size2D());
        const auto Radial=[](double A){return FVector(FMath::Sin(A),-FMath::Cos(A),0.);};
        const FVector Feed=Radial(StartAngle);
        const double Radius = Side<0. ? 20.2 : 18.8;
        const double InitialRadius = (Guide-Bench).Size2D();
        for (int32 I=FeedSections+1; I<=MatSections; ++I)
        {
            const double T = double(I-FeedSections)/(MatSections-FeedSections);
            const double BendEase = T*T*(3.-2.*T);
            FVector Direction=Radial(FMath::Lerp(StartAngle,Angle,BendEase));
            if(Cross>0.)
                Direction=FMath::Lerp(Direction,Radial(FMath::Lerp(StartAngle,Other,BendEase)),Cross);
            const double R = FMath::Lerp(InitialRadius,Radius,T*(1.7-.7*T));
            Path[I]=Bench+FMath::Lerp(Feed,Direction,Influence)*R;
        }
        // When the card faces back across the feed, the two runs trade
        // sides. Arch the riser over the power lead at the crossing.
        if (Side<0.)
        {
            const double Rise=1.18*Influence*FMath::Lerp(FMath::SmoothStep(-.85,-.2,Angle),
                FMath::SmoothStep(-.85,-.2,Other),Cross);
            for (int32 I=FeedSections-3; I<MatSections-1; ++I)
            {
                const double U=FMath::Min((I-FeedSections+4)/5.,(MatSections-1-I)/8.);
                Path[I].Z+=Rise*FMath::SmoothStep(0.,1.,U);
            }
        }
        // Roll into the rising run before turning inward. This keeps the
        // sweep from doubling back on the mat when both arcs overlap.
        const double Rise=FMath::Clamp((End.Z-Bench.Z-.5)*.38,0.,2.6);
        for(int32 I=MatSections-11; I<=MatSections; ++I)
            Path[I].Z+=Rise*FMath::SmoothStep(0.,12.,double(I-MatSections+12));
        const FVector Bend = Path[MatSections];
        const FVector Tangent = (End-Bend)/FMath::Max(3.5,(End-Bend).Size2D());
        FVector NearPlug = End+Out*(3.15*Unit);
        NearPlug.Z=FMath::Max(NearPlug.Z,Bench.Z+.06);
        for (int32 I=1; I<=LiftSections; ++I)
            Path[MatSections+I]=HarnessCurve(Bend,Bend+FVector(Tangent.X*3.5,Tangent.Y*3.5,0.),NearPlug,End,double(I)/LiftSections);

        // Round the guide and outer elbow, preserving the two boot rings
        // and port feed. Keep the hidden run below the swivel's rubber foot.
        for(int32 Pass=0;Pass<5;++Pass)
        {
            FVector Previous=Path[4];
            for(int32 I=5;I<MatSections+8;++I)
            {
                const FVector Current=Path[I];
                Path[I]=(Previous+Current*2.+Path[I+1])*.25;
                Previous=Current;
            }
        }
        for(int32 I=FeedSections;I<=MatSections;++I)
        {
            const double Under=1.-FMath::SmoothStep(6.,8.5,(Path[I]-Bench).Size2D());
            Path[I].Z=FMath::Lerp(Path[I].Z,Bench.Z-.86,Under);
        }
    }

    // The two leads share one indexed section. Transport each ring along
    // the centreline so a steep lift cannot flip a fixed-axis cross section.
    // The end rings sit flush against the wider, capped strain reliefs.
    void SweepLead(KitchenGeometry::FShape& Mesh,const FVector (&Path)[Rings],FVector Out)
    {
        FVector Axis=FVector::RightVector;
        FVector U=FVector::UpVector;
        for (int32 I=0;I<Rings;++I)
        {
            if (I>0)
            {
                const FVector Next=I==Rings-1 ? -Out : (Path[I+1]-Path[I-1]).GetSafeNormal();
                U=FQuat::FindBetweenNormals(Axis,Next).RotateVector(U);
                Axis=Next;
            }
            const FVector V=Axis^U;
            for (int32 J=0;J<=CordSides;++J)
            {
                const double A=2.*UE_DOUBLE_PI*J/CordSides;
                const FVector N=U*FMath::Cos(A)+V*FMath::Sin(A);
                Mesh.Vertex(Path[I]+N*CordRadius,N,Axis^N,J,CordSides,I);
            }
        }
    }
}

namespace BenchProps
{
    void BuildCableGrip(UProceduralMeshComponent* Mesh,UMaterialInterface* Surface)
    {
        // Three joints on the same glove. No mesh rebuild on movement.
        const auto Joint=[Mesh](){
            auto* Part=NewObject<UProceduralMeshComponent>(Mesh->GetOwner());
            Part->SetupAttachment(Mesh);
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            Part->SetCastShadow(false);
            Part->SetVisibleInRayTracing(false);
            Part->SetVisibility(Mesh->IsVisible());
            Part->RegisterComponent();
            return Part;
        };
        auto* Thumb=Joint();
        auto* Index=Joint();
        Thumb->SetMaterial(0,Mesh->GetMaterial(0));
        Index->SetMaterial(0,Mesh->GetMaterial(0));
        BuildGrip(Mesh,Thumb,Index);
        BuildForearm(Joint(),Surface);
    }

    void FlexCableGrip(USceneComponent* Palm,double Load,double Release,double Clearance)
    {
        if(!Palm || Palm->GetNumChildrenComponents()!=3) return;
        // The pad axis in the mesh is rotated back by the seated wrist.
        // Oppose pressure across the boot, then peel the thumb away just
        // ahead of the index. Keep both roots embedded in the palm.
        const FVector Axis=FVector::ForwardVector.RotateAngleAxis(GripAngle,FVector::UpVector);
        const auto Flex=[Palm](int32 Child,FVector Pivot,FQuat Turn){
            auto* Part=Palm->GetChildComponent(Child);
            const FTransform Pose(Turn,Pivot-Turn.RotateVector(Pivot));
            if(!Part->GetRelativeTransform().Equals(Pose,1.e-5)) Part->SetRelativeTransform(Pose);
        };
        const double FreeThumb=FMath::SmoothStep(0.,.7,Release);
        const double FreeIndex=FMath::SmoothStep(.16,1.,Release);
        Flex(0,{7.7,-1.85,5.31},FQuat(Axis,FMath::DegreesToRadians(.31*Load-8.*FreeThumb)));
        Flex(1,{4.7,-1.32,5.63},FQuat(Axis,FMath::DegreesToRadians(5.2*FreeIndex-.26*Load)));
        // Counter the hand's roll at the cuff. Its skin and hair move together.
        Flex(2,{13.63,0.,6.65},FRotator(1.5*Load-5.*Clearance,-3.2*Clearance,
            -1.4*Load+5.*Clearance).Quaternion());
    }
}

// One independently cached section per loose plug. Work in the bay frame
// throughout, including the test port and the curved approach to the boot.
void AVectraLab::UpdatePickupLead(const FTransform& Connector,bool bAuxiliary)
{
    if (!Harness || !Office || !Surface || HarnessLinks.Num()!=HarnessPartCount) return;
    const FTransform BayFrame=Harness->GetActorTransform();
    const FTransform LocalPlug=Connector.GetRelativeTransform(BayFrame);
    const double Side=bAuxiliary ? 1. : -1.;
    const FVector Out=LocalPlug.GetRotation().RotateVector(FVector(Side,0.,0.));
    const FVector RigPort=DefaultRigPort+Home.ToolDelta(DisplayedWorktop,Vectra::EquipComputer);
    const FVector Start=RigPort+FVector(1.13*Side,3.91,0.);
    const FVector End=LocalPlug.TransformPosition(FVector(3.82*Side,0.,0.));
    FVector Path[Rings];
    RouteLead40(Path,Start,End,Out,LocalPlug.GetScale3D().X,Side,Home.ToolDelta(DisplayedWorktop,Vectra::EquipMat));
    // Until the rig housing and sleeve appear on connection, continue
    // straight through the hidden sleeve to the physical port.
    Path[1]=Start;
    Path[0]=Start-FVector(0.,3.96,0.);
    KitchenGeometry::FShape Cord;
    SweepLead(Cord,Path,Out);
    if (!PickupLead)
    {
        PickupLead=NewObject<UProceduralMeshComponent>(Office.Get());
        PickupLead->SetMobility(EComponentMobility::Movable);
        PickupLead->SetupAttachment(Office->GetRootComponent());
        PickupLead->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        PickupLead->SetCanEverAffectNavigation(false);
        PickupLead->SetCastShadow(false);
        PickupLead->SetVisibleInRayTracing(false);
        auto* Insulation=CastChecked<UProceduralMeshComponent>(HarnessLinks[CableCore].Get())->GetMaterial(0);
        PickupLead->SetMaterial(0,Insulation);
        PickupLead->SetMaterial(1,Insulation);
        PickupLead->RegisterComponent();
    }
    if (!PickupLead->GetComponentTransform().Equals(BayFrame,1.e-6))
        PickupLead->SetWorldTransform(BayFrame);
    const int32 Section=bAuxiliary ? 1 : 0;
    if (const auto* Mesh=PickupLead->GetProcMeshSection(Section);
        Mesh && Mesh->ProcVertexBuffer.Num()==Cord.Points.Num())
        PickupLead->UpdateMeshSection(Section,Cord.Points,Cord.Normals,Cord.UV,TArray<FColor>(),Cord.Tangents);
    else
        PickupLead->CreateMeshSection(Section,Cord.Points,Cord.Indices,Cord.Normals,Cord.UV,TArray<FColor>(),Cord.Tangents,false);
    if (!PickupLead->IsMeshSectionVisible(Section)) PickupLead->SetMeshSectionVisible(Section,true);
    if (!PickupLead->IsVisible()) PickupLead->SetVisibility(true);
}

void AVectraLab::CreateHarness()
{
    if (!Office || !Board || !BoxMesh || !RoundMesh || !Surface) return;
    Harness = GetWorld()->SpawnActor<AActor>();
    if (!Harness) return;
    auto* Root = NewObject<USceneComponent>(Harness.Get());
    Root->SetMobility(EComponentMobility::Movable);
    Harness->SetRootComponent(Root);
    Root->RegisterComponent();
    Harness->SetActorLocationAndRotation(Office->GetActorLocation()+Home.BayPoint(FVector::ZeroVector),Home.BayTurn());
    Harness->SetActorHiddenInGame(true);

    // Plug batches and cable geometry use the same actor and lighting.
    const auto Install = [&](UMeshComponent* Group,FLinearColor Color,float Metallic=0.f,bool Textile=false)
    {
        Group->SetMobility(EComponentMobility::Movable);
        Group->SetupAttachment(Root);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCanEverAffectNavigation(false);
        Group->SetCastShadow(true);
        auto* Finish = UMaterialInstanceDynamic::Create(Surface,Group);
        Finish->SetVectorParameterValue(TEXT("Color"),Color);
        Finish->SetScalarParameterValue(TEXT("Roughness"),Textile ? .79f : Metallic>.5f ? .31f : .54f);
        Finish->SetScalarParameterValue(TEXT("Metallic"),Metallic);
        Finish->SetScalarParameterValue(TEXT("Detail"),Textile ? .09f : .22f);
        Finish->SetScalarParameterValue(TEXT("Fabric"),Textile ? .68f : 0.f);
        Group->SetMaterial(0,Finish);
        Group->RegisterComponent();
        HarnessLinks.Add(Group);
    };
    const auto Batch = [&](UStaticMesh* Mesh,FLinearColor Color,float Metallic=0.f)
    {
        auto* Group = NewObject<UInstancedStaticMeshComponent>(Harness.Get());
        Group->SetStaticMesh(Mesh);
        Install(Group,Color,Metallic);
    };
    Batch(BoxMesh,{.018f,.024f,.031f});
    Batch(BoxMesh,{.23f,.27f,.28f},.74f);
    Batch(BoxMesh,{.47f,.875f,.036f});
    Batch(RoundMesh,{.048f,.056f,.060f});
    Install(NewObject<UProceduralMeshComponent>(Harness.Get()),{.018f,.023f,.028f},0.f,true);
    auto* Hand=NewObject<UProceduralMeshComponent>(Harness.Get());
    Install(Hand,{.043f,.081f,.129f},0.f,true);
    Hand->SetVisibility(false);
    Hand->SetCastShadow(false);
    Hand->SetVisibleInRayTracing(false);
    BenchProps::BuildCableGrip(Hand,Surface);

    // These remain on the card when unplugged. Cache their references here
    // alongside the cables, but keep their transforms in the assembly frames.
    using namespace VectraHardware;
    FHardware Hardware{Surface.Get()};
    HarnessLinks.Add(Hardware.PowerSocket(Board.Get()));
    USceneComponent* PackedBoard=ReferenceMemoryBanks.Num() && ReferenceMemoryBanks[0] ?
        ReferenceMemoryBanks[0]->GetAttachParent() : nullptr;
    HarnessLinks.Add(PackedBoard ? Hardware.PowerSocket(PackedBoard) : nullptr);

    FMetalwork Head,Slot,Coil;
    FHardware::ScrewHead(Head,Slot,FVector::ZeroVector);
    FHardware::ScrewSpring(Coil);
    UMaterialInstanceDynamic *Nickel=nullptr,*Steel=nullptr;
    const auto AddHead=[&](USceneComponent* Frame,const FMetalwork& Body,const FMetalwork& Cross)
    {
        auto* Mesh=Hardware.Finish(Frame,Body,Hardware.Aluminium,.27f,.84f,false,Nickel);
        if(!Nickel) Nickel=CastChecked<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
        Mesh->SetMaterial(1,CastChecked<UMeshComponent>(HarnessLinks[PlugHousing].Get())->GetMaterial(0));
        Mesh->CreateMeshSection(1,Cross.Points,Cross.Indices,Cross.Normals,Cross.UV,
            TArray<FColor>(),Cross.Tangents,false);
        return Mesh;
    };
    FMetalwork PackedHeads,PackedSlots;
    for(int32 I=0; I<4; ++I)
    {
        const FVector Seat=ScrewPosition(I)-FVector(0.,0.,1.70);
        auto* Cap=AddHead(Shroud.Get(),Head,Slot);
        Cap->SetRelativeLocation(Seat);
        auto* Spring=Hardware.Finish(Shroud.Get(),Coil,Hardware.Titanium,.28f,.75f,false,Steel);
        if(!Steel) Steel=CastChecked<UMaterialInstanceDynamic>(Spring->GetMaterial(0));
        Spring->SetRelativeLocation(Seat-FVector(0.,0.,.162));
        HarnessLinks.Add(Cap);
        HarnessLinks.Add(Spring);
        FHardware::ScrewHead(PackedHeads,PackedSlots,Seat);
    }
    // The packaged card is always secured, so all four caps share one batch.
    if(auto* Frame=ReferenceRig ? ReferenceRig->FindComponentByTag<USceneComponent>(FrameTag) : nullptr)
        AddHead(Frame,PackedHeads,PackedSlots);
}

void AVectraLab::UpdateHarness()
{
    if (!Harness || HarnessLinks.Num()!=HarnessPartCount || !Board || !Mode) return;
    const auto& Sim = Mode->Simulation;
    const auto& Spec=Sim.GetOrder().Lab.Board();
    const bool NeedsPower=Spec.PowerWatts>75;
    for(int32 Index=BenchSocket;Index<=PackedSocket;++Index)
        if(auto* SocketMesh=HarnessLinks[Index].Get(); SocketMesh && SocketMesh->IsVisible()!=NeedsPower)
            SocketMesh->SetVisibility(NeedsPower,true);

    // Follow the actual cross-tightening sequence in both directions. Use
    // the same time sample as UpdateDriver even before it commits this turn.
    const int32 Design=Sim.GetOrder().Lab.Selection();
    const bool Turning=DriverStart>=0. && DriverPer>0.;
    const bool Reverse=TurnLast<TurnFirst;
    const double Phase=Turning ? (bReducedMotion ? 4. :
        FMath::Max(0.,(GetWorld()->GetTimeSeconds()-DriverStart)/DriverPer)) : 0.;
    const int32 Whole=FMath::FloorToInt(Phase);
    const double TurnFraction=FMath::SmoothStep(.31,.97,Phase-Whole);
    const double Tight=Turning ? (Reverse ? FMath::Max(double(TurnLast),TurnFirst-Whole-TurnFraction) :
        FMath::Min(double(TurnLast),TurnFirst+Whole+TurnFraction)) : double(ScrewCount[Design]);
    for(int32 Place=0;Place<4;++Place)
    {
        const int32 Index=(ScrewOrder[Design]>>(Place*2))&3;
        const double Seated=FMath::Clamp(Tight-Place,0.,1.);
        const double Lift=.26*(1.-Seated);
        auto* Cap=HarnessLinks[FirstHead+Index*2].Get();
        auto* Spring=HarnessLinks[FirstHead+Index*2+1].Get();
        const double Z=.54+Lift;
        if(FMath::IsNearlyEqual(Cap->GetRelativeLocation().Z,Z,1.e-6) &&
           FMath::IsNearlyEqual(Spring->GetRelativeScale3D().Z,(.057+Lift)/.317,1.e-6)) continue;
        const FVector At=Cap->GetRelativeLocation();
        Cap->SetRelativeLocationAndRotation({At.X,At.Y,Z},FRotator(0.,-450.*Seated,0.));
        Spring->SetRelativeScale3D(FVector(1.,1.,(.057+Lift)/.317));
    }
    const double UnplugAge=GetWorld()->GetTimeSeconds()-UnplugAt37;
    const bool Withdrawing=!bReducedMotion && UnplugAge>=0. && UnplugAge<(bUnplugPower37 ? .59 : .32);
    const bool RemovingAux=Withdrawing && bUnplugPower37 && UnplugAge<.27;
    const bool Show = (bRigConnected || bRiserSeated || Withdrawing) && !bExploded && Sim.Assembled() &&
        Sim.Kit()==Vectra::EKit::AtBench && Sim.Dispatch()==Vectra::EDispatch::Bench;
    if (!Show)
    {
        if (!Harness->IsHidden()) Harness->SetActorHiddenInGame(true);
        return;
    }

    const FTransform Card=Board->GetComponentTransform().GetRelativeTransform(Harness->GetActorTransform());
    const FQuat Q = Card.GetRotation();
    const double Unit = Card.GetScale3D().X;
    // The 60 W sample draws only from the slot. The second starter click
    // inserts the auxiliary plug without replaying the seated riser.
    const bool Power=(bRigConnected || RemovingAux) && NeedsPower;
    const bool HandleLeads=Sim.Starter() || Sim.Equipment().Mask!=Vectra::EquipmentLegacy;
    const bool AuxiliaryOnly=Power && HandleLeads;
    const int32 LeadCount=Power ? 2 : 1;
    const double Age=Withdrawing ? FMath::Max(0.,.31-UnplugAge+(bUnplugPower37 && !RemovingAux ? .27 : 0.)) :
        bReducedMotion ? 1. : GetWorld()->GetTimeSeconds()-ConnectAt;
    const double LeadTravel=Vectra::Bench39::PlugTravel(Age);
    const double RiserTravel=AuxiliaryOnly ? 0. : 4.2*(HandleLeads ? LeadTravel : 1.-FMath::SmoothStep(0.,.24,Age));
    const double PowerTravel=!Power ? 0. : 3.8*(AuxiliaryOnly ? LeadTravel : 1.-FMath::SmoothStep(.12,.38,Age));
    // The long finger ends at Y +2.30. Enclose both ends of the PCB tab
    // while retaining the cable, hand and plug attachment coordinates.
    const FTransform Riser(Q,Card.TransformPosition(RiserFace-FVector(1.03+RiserTravel,0.,0.)),FVector(2.06,11.34,1.44)*(Unit*.01));
    const FTransform Auxiliary(Q,Card.TransformPosition(AuxFace+FVector(1.03+PowerTravel,0.,0.)),FVector(2.06,3.42,1.44)*(Unit*.01));
    // Withdraw independently of the cable cache once the plug stops.
    auto* Hand=HarnessLinks[Grip].Get();
    const bool Gripping=HandleLeads && !bToolHeld && View==EView::Lab && Age>=0. && Age<.42;
    if (Gripping)
    {
        const double Away=FMath::SmoothStep(.24,.42,Age);
        const FVector Anchor=AuxiliaryOnly ? AuxFace+FVector(2.8+PowerTravel+Away*24.,0.,Away*6.) :
            RiserFace+FVector(-2.8-RiserTravel-Away*24.,0.,Away*6.);
        // The cable stays perpendicular to the socket. Reach diagonally over
        // the mat, pivoting about the pinch instead of twisting the plug.
        const double WristYaw=(AuxiliaryOnly ? 0. : 180.)-GripAngle;
        // Release into a small wrist extension. Approach and withdrawal
        // both have zero extra rotation for the whole insertion interval.
        const double Pressure=Vectra::Bench39::LatchLift(LeadTravel);
        const FQuat Wrist=FRotator(8.*Away-2.4*Pressure,WristYaw+5.*Away,-7.*Away+2.*Pressure).Quaternion();
        // Centre the soft grip near the rear of the boot. The wide riser
        // body starts just ahead of the thumb, past the index pad.
        Hand->SetRelativeTransform(FTransform(Wrist,Anchor-Wrist.RotateVector(GripCentre))*Card);
        const double Release53=FMath::SmoothStep(.239,.334,Age);
        BenchProps::FlexCableGrip(Hand,Pressure,Release53,Away);
    }
    if (Hand->IsVisible()!=Gripping) Hand->SetVisibility(Gripping,true);
    auto* Housing = CastChecked<UInstancedStaticMeshComponent>(HarnessLinks[PlugHousing].Get());
    const auto* Sleeves=CastChecked<UInstancedStaticMeshComponent>(HarnessLinks[CableSleeve].Get());
    // Both plug poses and the lead count must match. A still riser alone
    // cannot distinguish an unfinished second click or a different sample.
    FTransform Previous,PreviousAux;
    const FVector RigPort=DefaultRigPort+Home.ToolDelta(DisplayedWorktop,Vectra::EquipComputer);
    if (CachedRigPort==RigPort && RiserTravel==0. && PowerTravel==0. && Sleeves->GetInstanceCount()==LeadCount*6 &&
        Housing->GetInstanceTransform(0,Previous,false) && Previous.Equals(Riser,.0001) &&
        (!Power || (Housing->GetInstanceTransform(1,PreviousAux,false) && PreviousAux.Equals(Auxiliary,.0001))))
    {
        if (Harness->IsHidden()) Harness->SetActorHiddenInGame(false);
        return;
    }

    CachedRigPort=RigPort;
    TArray<FTransform> Pieces[CableCore];
    Pieces[PlugHousing].Add(Riser);
    if (Power) Pieces[PlugHousing].Add(Auxiliary);
    const auto Socket = [&](int32 Style,FVector Center,FVector Dimensions)
    {
        Center.X+=Center.X<0. ? -RiserTravel : PowerTravel;
        Pieces[Style].Emplace(Q,Card.TransformPosition(Center),Dimensions*(Unit*.01));
    };
    // Match the lateral ribs, latch and strain relief of the loose plugs.
    // Every piece is measured from the mouth, never the moving wrist.
    for(int32 I=0; I<LeadCount; ++I)
    {
        const FVector At=I ? AuxFace : RiserFace;
        const double D=I ? 1. : -1.,W=I ? 3.42 : 11.34;
        Socket(PlugHousing,At+FVector(D*2.32,0.,0.),{1.50,2.36,1.36});
        Socket(PlugMetal,At+FVector(D*.71,0.,.756),{.73,W-.4,.1});
        const int32 Windows=I ? 4 : 16;
        for(int32 J=0; J<Windows; ++J)
        {
            const double Y=(J-(Windows-1)*.5)*(W-.54)/Windows;
            Socket(PlugHousing,At+FVector(D*.74,Y,.825),{.49,.32,.073});
            Socket(PlugIndicator,At+FVector(D*.22,Y,.745),{.33,.22,.067});
        }
        for(double Sign : {-1.,1.})
            Socket(PlugHousing,At+FVector(D*1.06,Sign*(W*.5-.16),.74),{1.45,.33,.25});
        Socket(PlugIndicator,At+FVector(D*2.63,0.,.73),{.27,1.65,.11});
        if(!I) continue;
        const double ClipLift=AuxiliaryOnly ? .14*Vectra::Bench39::LatchLift(LeadTravel) : 0.;
        Socket(PlugMetal,At+FVector(1.64,0.,.886+ClipLift),{1.76,.72,.14});
        for(int32 Pin=0;Pin<6;++Pin)
            for(double Z:{-.245,.245})
                Socket(PlugHousing,At+FVector(-.25,(Pin-2.5)*.49,Z),{.50,.34,.34});
        Socket(PlugHousing,At+FVector(-.2,0.,.575),{.4,1.2,.12});
    }

    Pieces[PlugHousing].Emplace(FQuat::Identity,RigPort+FVector(0,1.15,0),FVector(.047,.023,.018));
    Pieces[PlugMetal].Emplace(FQuat::Identity,RigPort+FVector(0,.22,0),FVector(.049,.0044,.019));
    Pieces[PlugIndicator].Emplace(FQuat::Identity,RigPort+FVector(0,1.44,.94),FVector(.029,.003,.001));

    const auto Segment = [&](int32 Style,FVector A,FVector B,double Diameter)
    {
        const FVector Axis = B-A;
        Pieces[Style].Emplace(FQuat::FindBetweenNormals(FVector::UpVector,Axis.GetSafeNormal()),
            (A+B)*.5,FVector(Diameter,Diameter,Axis.Size()+.015)*.01);
    };
    KitchenGeometry::FShape Leads;
    const int32 Vertices=LeadCount*Rings*(CordSides+1);
    Leads.Points.Reserve(Vertices);
    Leads.Normals.Reserve(Vertices);
    Leads.UV.Reserve(Vertices);
    Leads.Tangents.Reserve(Vertices);
    Leads.Indices.Reserve(LeadCount*(Rings-1)*CordSides*6);
    for (double Side : {-1.,1.})
    {
        if (Side>0. && !Power) continue;
        const FVector Out = Q.RotateVector(FVector(Side,0.,0.));
        const FVector Plug = Card.TransformPosition(Side<0. ? RiserFace-FVector(2.96+RiserTravel,0.,0.) :
            AuxFace+FVector(2.96+PowerTravel,0.,0.));
        const FVector End = Plug + Out*(.86*Unit);
        const FVector Start = RigPort+FVector(1.13*Side,3.91,0.);
        Segment(CableSleeve,Start-FVector(0.,1.71,0.),Start,.99);
        Segment(CableSleeve,Plug,End,Unit*.815);
        for (int32 I=0; I<4; ++I)
        {
            const FVector Rib = Plug+Out*((.025+I*.23)*Unit);
            Segment(CableSleeve,Rib,Rib+Out*(.15*Unit),Unit*(1.13-.08*I));
        }

        FVector Path[Rings];
        RouteLead40(Path,Start,End,Out,Unit,Side,Home.ToolDelta(DisplayedWorktop,Vectra::EquipMat));
        SweepLead(Leads,Path,Out);
    }
    Leads.Write(CastChecked<UProceduralMeshComponent>(HarnessLinks[CableCore].Get()));
    for (int32 I=0; I<CableCore; ++I)
    {
        auto* Group = CastChecked<UInstancedStaticMeshComponent>(HarnessLinks[I].Get());
        if (Group->GetInstanceCount()!=Pieces[I].Num())
        {
            if (Group->GetInstanceCount()) Group->ClearInstances();
            Group->AddInstances(Pieces[I],false,false,false);
        }
        else Group->BatchUpdateInstancesTransforms(0,Pieces[I],false,true,true);
    }
    if (Harness->IsHidden()) Harness->SetActorHiddenInGame(false);
}
