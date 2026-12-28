// The working end is the origin. Hand tools run along local +Z, plugs use
// the seated harness axes. None of these components belong to the card.
#include "BenchToolMeshes.h"
#include "BenchStencil.h"
#include "../../Tools/Blender/BenchToolGeometry.inl"

namespace BenchToolMeshes
{
    int32 Sections(int32 Kind)
    {
        int32 Count=0;
        for(const auto& Entry:BenchToolGeometry::Finishes)
            if(Entry.Kind==Kind) ++Count;
        return Count;
    }

    void Append(VectraHardware::FMetalwork& Out,int32 Kind,int32 Section,const FTransform& Pose,
                FLinearColor& Tint,float& Roughness,float& Metallic)
    {
        for(const auto& Entry:BenchToolGeometry::Finishes)
        {
            if(Entry.Kind!=Kind || Section--!=0) continue;
            Tint=FLinearColor(Entry.R,Entry.G,Entry.B);
            Roughness=Entry.Rough;
            Metallic=Entry.Metal;
            const int32 First=Out.Points.Num();
            const int32 Capacity=First+Entry.Size;
            Out.Points.Reserve(Capacity);
            Out.Normals.Reserve(Capacity);
            Out.UV.Reserve(Capacity);
            Out.Tangents.Reserve(Capacity);
            Out.Indices.Reserve(Out.Indices.Num()+Entry.Count);
            const FVector Scale=Pose.GetScale3D();
            const FVector Inverse=FTransform::GetSafeScaleReciprocal(Scale);
            const bool Mirrored=Scale.X*Scale.Y*Scale.Z<0.;
            for(int32 I=0;I<Entry.Size;++I)
            {
                const auto& V=BenchToolGeometry::Vertices[Entry.Start+I];
                const FVector Local=FVector(V.NX,V.NY,V.NZ).GetSafeNormal();
                const FVector Normal=Pose.TransformVectorNoScale(Local*Inverse).GetSafeNormal();
                const FVector Axis=FMath::Abs(Local.X)<.98 ? FVector::ForwardVector : FVector::RightVector;
                const FVector Tangent=Pose.TransformVector(FVector::VectorPlaneProject(Axis,Local)).GetSafeNormal();
                Out.Points.Add(Pose.TransformPosition(FVector(V.X,V.Y,V.Z)*.001));
                Out.Normals.Add(Normal);
                Out.UV.Emplace(V.U*.001,V.V*.001);
                Out.Tangents.Emplace(Tangent,Mirrored);
            }
            for(int32 I=Entry.First;I<Entry.First+Entry.Count;I+=3)
            {
                const uint16* Face=&BenchToolGeometry::Indices[I];
                Out.Indices.Add(First+Face[0]);
                Out.Indices.Add(First+Face[Mirrored ? 2 : 1]);
                Out.Indices.Add(First+Face[Mirrored ? 1 : 2]);
            }
            return;
        }
    }

    void Build(USceneComponent* Root,int32 Kind,VectraHardware::FHardware& Hardware)
    {
        // Section order is intentional. The plunger is the first syringe child
        // and the heating coil is the last wand child.
        const int32 Count=Sections(Kind);
        for(int32 I=0;I<Count;++I)
        {
            VectraHardware::FMetalwork Shape;
            FLinearColor Tint=FLinearColor::White;
            float Roughness=.5f,Metallic=0.f;
            Append(Shape,Kind,I,FTransform::Identity,Tint,Roughness,Metallic);
            Hardware.Finish(Root,Shape,Tint,Roughness,Metallic,true);
        }
    }
}

namespace BenchProps
{
#include "BenchPrecisionGrip.inl"

    // Authored by the harness builder. The loose and seated gloves share
    // knuckles, wrist and contact coordinates, even on an angled cradle.
    void BuildCableGrip(UProceduralMeshComponent* Mesh,UMaterialInterface* Surface);
    void FlexCableGrip(USceneComponent* Palm,double Load,double Release,double Clearance);

    void HoldCable(USceneComponent* Tool,UMaterialInterface* Surface,bool Aux,bool Held,double Pressure)
    {
        static const FName Tag(TEXT("BenchCablePalm"));
        USceneComponent* Palm=nullptr;
        for(USceneComponent* Child:Tool->GetAttachChildren())
            if(Child->ComponentHasTag(Tag)) {Palm=Child;break;}
        if(!Held)
        {
            if(Palm && Palm->IsVisible()) Palm->SetVisibility(false,true);
            return;
        }
        if(!Palm)
        {
            auto* Mesh=NewObject<UProceduralMeshComponent>(Tool->GetOwner());
            Mesh->SetupAttachment(Tool);
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(false);
            Mesh->SetVisibleInRayTracing(false);
            Mesh->ComponentTags.Add(Tag);
            auto* Finish=UMaterialInstanceDynamic::Create(Surface,Mesh);
            Finish->SetVectorParameterValue(TEXT("Color"),FLinearColor(.043f,.081f,.129f));
            Finish->SetScalarParameterValue(TEXT("Roughness"),.79f);
            Finish->SetScalarParameterValue(TEXT("Metallic"),0.f);
            Finish->SetScalarParameterValue(TEXT("Detail"),.09f);
            Finish->SetScalarParameterValue(TEXT("Fabric"),.68f);
            Mesh->SetMaterial(0,Finish);
            const FQuat Wrist=FRotator(0.,Aux ? -39. : 141.,0.).Quaternion();
            const FVector Contact(Aux ? 2.8 : -2.8,0.,0.);
            Mesh->SetRelativeTransform(FTransform(Wrist,Contact-Wrist.RotateVector(FVector(.21,0.,0.))));
            Mesh->RegisterComponent();
            BuildCableGrip(Mesh,Surface);
            Palm=Mesh;
        }
        FlexCableGrip(Palm,Pressure,0.,0.);
        if(!Palm->IsVisible()) Palm->SetVisibility(true,true);
    }

    void Build(USceneComponent* Root,int32 Kind,VectraHardware::FHardware& Hardware)
    {
        if(Kind!=5 && Kind!=6)
        {
            BenchToolMeshes::Build(Root,Kind,Hardware);
            return;
        }
        // Plugs retain their original harness dimensions and seating axes.
        VectraHardware::FMetalwork Rubber,Steel,Shell,Trim;
        const bool Aux=Kind==6;
        const double D=Aux ? 1. : -1., W=Aux ? 3.42 : 11.34;
        Rubber.Housing({D*1.03,0.,0.},{2.06,W,1.44},.16);
        Shell.Housing({D*2.32,0.,0.},{1.5,2.36,1.36},.15);
        Steel.Block({D*.71,0.,.756},{.73,W-.4,.1});
        const int32 N=Aux ? 4 : 16;
        for (int32 I=0; I<N; ++I)
        {
            const double Y=(I-(N-1)*.5)*(W-.54)/N;
            Rubber.Block({D*.74,Y,.825},{.49,.32,.073});
            Trim.Block({D*.22,Y,.745},{.33,.22,.067});
        }
        for (double Sign : {-1.,1.})
            Shell.Housing({D*1.06,Sign*(W*.5-.16),.74},{1.45,.33,.25},.075);
        if (Aux)
        {
            Steel.Housing({D*1.64,0.,.886},{1.76,.72,.14},.1);
            // Recessed 12 + 4 power plug, matching the keyed board socket.
            for(int32 Pin=0;Pin<6;++Pin)
                for(double Z:{-.245,.245})
                    Rubber.Housing({-.25,(Pin-2.5)*.49,Z},{.50,.34,.34},.045);
            Rubber.Housing({-.2,0.,.575},{.4,1.2,.12},.022);
        }
        Trim.Block({D*2.63,0.,.73},{.27,1.65,.11});
        Rubber.Housing({D*3.39,0.,0.},{.88,.815,.815},.15);
        for (int32 J=0; J<4; ++J)
            Shell.Block({D*(3.06+.23*J),0.,0.},{.15,1.13-.08*J,1.03-.06*J});
        Hardware.Finish(Root,Rubber,Hardware.Carbon,.54f,.03f);
        Hardware.Finish(Root,Steel,Hardware.Aluminium,.31f,.71f);
        Hardware.Finish(Root,Shell,Hardware.Graphite,.43f,.06f);
        Hardware.Finish(Root,Trim,{.47f,.875f,.036f},.42f,.08f);
    }
}

void AVectraLab::ShowBenchTool(int32 Kind,FVector2D At)
{
#include "BenchDocks.inl"
    const bool AtTable=View==EView::Lab && !bTitle && !bSettings && !bBenchGuide &&
        Mode && Office && Surface && ViewCamera;
    Vectra::UseToolDocks(Office,AtTable);
    if (!AtTable || !bToolHeld || Kind!=3 || bAlcoholEraser || bReducedMotion) SyringeGripAt40=-1.;
    if (!AtTable)
    {
        if(PowerPod37 && PowerPod37->IsVisible()) PowerPod37->SetVisibility(false,true);
        for (auto& Tool:BenchPickups)
            if (Tool && Tool->IsVisible()) Tool->SetVisibility(false,true);
        if (AlcoholSwabProp && AlcoholSwabProp->IsVisible()) AlcoholSwabProp->SetVisibility(false,true);
        if (PickupLead && PickupLead->IsVisible()) PickupLead->SetVisibility(false);
        return;
    }

    const auto& Sim=Mode->Simulation;
    const auto& Gear=Sim.Equipment();
    if(Board && Gear.Mask!=Vectra::EquipmentLegacy)
    {
        const int32 Layout=Sim.GetOrder().Lab.Selection();
        const bool Printing=NeedsStencil();
        const double Fraction=Printing ? double(ToolCharge) : bStenciled[Layout] ? 1. : 0.;
        BenchStencil::Present(Board.Get(),Surface.Get(),Sim.ChipsRequired(),Sim.Fitted(),Sim.ChipsFitted(),Fraction,
            [](int32 Bank){return MemoryPad(Bank);});
    }
    const bool AuxSeated=bRigConnected && Sim.GetOrder().Lab.Board().PowerWatts>75;
    const FQuat Bay=Home.BayTurn();
    if(BenchDriver && BenchDriver->IsVisible() && DriverStart>=0.)
    {
        // The bit can ratchet through several revolutions per screw. Let
        // the wrist rock within its range instead of spinning the forearm.
        const double Twist=BenchDriver->GetRelativeRotation().Yaw;
        const double Stroke=bReducedMotion ? 0. : FMath::Sin(FMath::DegreesToRadians(2.*Twist));
        BenchProps::PrecisionGrip(BenchDriver.Get(),4,Surface.Get(),true,.55+.45*FMath::Abs(Stroke),
            true,16.*Stroke-Twist-Turn-51.);
    }
    // Keep the working point on its ray through zoom and board rotation. Only
    // the back of the grip should lag a fast motion. Lift beyond the work area.
    const auto ContactPoint=[&](FVector Origin,FVector Dir,FVector Hover,int32 Id,bool Engaged)
    {
        if(!Board || Id==4 || Id==5 || Id==6) return Hover;
        const FTransform& Frame=Board->GetComponentTransform();
        const FVector Source=Frame.InverseTransformPosition(Origin);
        const FVector Strike=Frame.InverseTransformVector(Dir);
        const bool Stenciling=Id==3 && NeedsStencil();
        // Keep a lifted nozzle clear of the fresh film while aiming the
        // next stroke. A tilt only changes the ray, not the painted UV.
        const double Lift39=Id==3 && !Stenciling && !Engaged && !bReducedMotion ?
            .43*(1.-FMath::SmoothStep(0.,.65,double(SyringePlungerPress))) : 0.;
        const double Plane=Id==1 ? 2.15 : Id==2 ? .59 : Stenciling ? .19 : .515+Lift39;
        if(Strike.Z>=-.001 || Source.Z<=Plane) return Hover;
        const FVector Touch=Source+Strike*((Plane-Source.Z)/Strike.Z);
        const double Edge=Stenciling || Id==1 || Id==2 ? 6.9 : 2.85;
        const double Outside=FMath::Max(FMath::Abs(Touch.X),FMath::Abs(Touch.Y))-Edge;
        const double Lift=Engaged ? 0. : FMath::SmoothStep(0.,2.,Outside);
        return FMath::Lerp(Frame.TransformPosition(Touch),Hover,Lift);
    };
    const FVector Eye=ViewCamera->GetActorLocation();
    const FQuat Lens=ViewCamera->GetActorQuat();
    const double Focal=800./FMath::Tan(FMath::DegreesToRadians(double(ViewCamera->GetCameraComponent()->FieldOfView)*.5));
    const auto ProjectContact=[&](FVector Position)
    {
        const FVector V=Lens.UnrotateVector(Position-Eye);
        const double PixelsPerCM=Focal/FMath::Max(V.X,.01);
        return FVector2D(800.+V.Y*PixelsPerCM,450.-V.Z*PixelsPerCM);
    };
    // Fixed unzoomed base camera for parked/docked tools so RMB zoom NEVER drags parked tools across the mat!
    const FRotator BaseAim(-60., Home.BayYaw(), 0.);
    const FVector BaseEye = LabCenter + BaseAim.RotateVector(FVector(-87.5, 9.722, -1.65));
    const FQuat BaseLens = BaseAim.Quaternion();
    const double BaseFocal = 800. / FMath::Tan(FMath::DegreesToRadians((PreparingBoard() ? 37.5 : 44.0) * .5));
    if (BenchPickups.IsEmpty()) BenchPickups.SetNum(UE_ARRAY_COUNT(ToolDocks));
    // Wired momentary start switch. Use the same world projection for
    // pointer input and the engraved cap, including relocated worktops.
    const double LiftAge=GetWorld()->GetTimeSeconds()-UnplugAt37;
    const bool Retracting=!bReducedMotion && LiftAge>=0 && LiftAge<(bUnplugPower37 ? .59 : .32);
    const bool PodVisible=Gear.Has(Vectra::EquipComputer) && Sim.Assembled();
    if(PodVisible)
    {
        if(!PowerPod37)
        {
            PowerPod37=MakeLayer(Office,Office->GetRootComponent());
            PowerKey37=MakeLayer(Office,PowerPod37.Get());
            VectraHardware::FHardware Finish37{Surface.Get()};
            VectraHardware::FMetalwork Casing,Bezel,Cap,Legend;
            Casing.Housing({0,0,.62},{3.8,4.4,1.24},.39);
            Casing.Tube({{1.55,0.,.57},{2.3,0.,.57},{3.2,.16,.25},{6.,.3,.16},{10.,-.1,.16},{16.,-.2,.16}},.14);
            Bezel.Housing({0.,0.,1.23},{3.18,3.65,.17},.26);
            Cap.Housing({0.,0.,1.47},{2.91,3.32,.46},.23);
            TArray<FVector> Arc;
            for(int32 K=0;K<=24;++K)
            {
                const double A=.57+(2.*PI-1.14)*K/24.;
                Arc.Add({.72*FMath::Cos(A),.72*FMath::Sin(A),1.698});
            }
            Legend.Tube(Arc,.072);
            Legend.Tube({{.05,0.,1.70},{1.,0.,1.70}},.075);
            Finish37.Finish(PowerPod37,Casing,Finish37.Carbon,.44f,.07f,true);
            Finish37.Finish(PowerPod37,Bezel,Finish37.Aluminium,.34f,.74f,true);
            Finish37.Finish(PowerKey37,Cap,Finish37.Graphite,.38f,.06f,true);
            Finish37.Finish(PowerKey37,Legend,{.50f,.90f,.09f},.28f,.04f);
        }
        const FVector PodRay=BaseLens.RotateVector({800./FMath::Tan(FMath::DegreesToRadians(22.)),120.,-196.});
        const FVector PodOrigin=BaseEye+PodRay*((BenchMatZ-BaseEye.Z)/PodRay.Z);
        PowerPod37->SetWorldLocationAndRotation(PodOrigin,Bay);
        const double Depression=bReducedMotion ? 0. : .20*FMath::Sin(PI*FMath::Clamp((GetWorld()->GetTimeSeconds()-PressedPower37)/.16,0.,1.));
        PowerKey37->SetRelativeLocation({0.,0.,-Depression});
        PowerPoint37=ProjectContact(PodOrigin+FVector(0.,0.,1.70));
    }
    if(PowerPod37 && PowerPod37->IsVisible()!=PodVisible) PowerPod37->SetVisibility(PodVisible,true);
    bool AnyLooseLead=false;
    for (int32 Id:{1,2,3,4,5,6})
    {
        auto& Tool=BenchPickups[Id];
        // A parked model and a tool working on the board are the same item.
        // Slot-only cards leave the unused power cable on the mat.
        const bool Plug=Id>=5;
        const int32 Item=Id==2 ? Vectra::EquipPaste : Id==1 ? Vectra::EquipHeatGun : Id==3 ? Vectra::EquipPaste :
            Id==4 ? Vectra::EquipDriver : Vectra::EquipComputer;
        const bool Seated=Id==5 ? bRigConnected || bRiserSeated || Retracting :
            Id==6 && (AuxSeated || (Retracting && bUnplugPower37 && LiftAge<.27));
        const bool TakingLoad=Id==4 && DriverStart>=0. && BenchDriver && !BenchDriver->IsVisible() && bDriverPicked;
        const bool Working=(Id==4 && DriverStart>=0. && !TakingLoad) ||
            (Id==1 && ReflowHead && ReflowHead->IsVisible()) ||
            (Id==3 && PasteTool && PasteTool->IsVisible());
        const int32 LayoutIndex=Sim.GetOrder().Lab.Selection();
        const bool StencilSyringe=(Id==3 && NeedsStencil());
        const bool SwapToQtip=(Id==3 && Kind==3 && bAlcoholEraser && PreparingBoard() && Prep[LayoutIndex]==2);
        const bool PadReady=Id==2 && PreparingBoard() && Prep[LayoutIndex]==1 &&
            Sim.ChipsFitted()>PlacedPads[LayoutIndex].Count() && Gear.Mask!=Vectra::EquipmentLegacy;
        if (SwapToQtip || Working || Seated || (Id==2 ? !PadReady : (!StencilSyringe && !Gear.Has(Item))))
        {
            if (Tool && Tool->IsVisible()) Tool->SetVisibility(false,true);
            if (Plug && PickupLead && PickupLead->IsMeshSectionVisible(Id-5))
                PickupLead->SetMeshSectionVisible(Id-5,false);
            continue;
        }

        if (!Tool)
        {
            Tool=MakeLayer(Office,Office->GetRootComponent());
            VectraHardware::FHardware Hardware{Surface.Get()};
            BenchProps::Build(Tool,Id,Hardware);
            // Fresh materials are too late for this frame's Evolution pass.
            if (LastVisualStage==0)
                for (USceneComponent* Child:Tool->GetAttachChildren())
                    if (auto* Part=Cast<UMeshComponent>(Child))
                        for (int32 Index=0;Index<Part->GetNumMaterials();++Index)
                            if (auto* Paint=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(Index)))
                                Paint->SetScalarParameterValue(TEXT("DetailTier"),0.f);
        }

        const bool Held=TakingLoad || (Id==Kind && (Id==4 ? bDriverPicked : bToolHeld));
        const auto& Dock=ToolDocks[Id];
        FVector2D Pixel=Held && !At.IsNearlyZero() ? At : FVector2D(Dock.X,Dock.Y);
        if(TakingLoad && Pivot && TurnFirst>=0 && TurnFirst<4)
        {
            const int32 First=(ScrewOrder[LayoutIndex]>>(2*TurnFirst))&3;
            Pixel=ProjectContact(Pivot->GetComponentTransform().TransformPosition(ScrewPosition(First)));
        }
        FRotator VelTilt=FRotator::ZeroRotator;
        if (Held && !Plug)
        {
            const float ToolDt=GetWorld() ? FMath::Clamp(GetWorld()->GetDeltaSeconds(),0.001f,0.05f) : 0.016f;
            if (LastHeldToolId!=Id || bReducedMotion)
            {
                ToolSmoothedPixel=Pixel;
                ToolVel=FVector2D::ZeroVector;
                LastHeldToolId=Id;
            }
            else
            {
                const FVector2D Prev=ToolSmoothedPixel;
                ToolSmoothedPixel=FMath::Vector2DInterpTo(ToolSmoothedPixel,Pixel,ToolDt,18.f);
                const FVector2D RawVel=(ToolSmoothedPixel-Prev)/ToolDt;
                ToolVel=FMath::Vector2DInterpTo(ToolVel,RawVel,ToolDt,12.f);
            }
            const float Damping39=(Id==1 && bReflowHeatActive) || (Id==3 && (StencilSyringe || bHadPrevPasteUV))
                ? .28f : (Id==2 ? .36f : 1.f);
            VelTilt=FRotator(
                Damping39*FMath::Clamp(-float(ToolVel.Y)*0.014f,-14.f,14.f),
                0.f,
                Damping39*FMath::Clamp(float(ToolVel.X)*0.016f,-16.f,16.f));
        }
        else if (!Held && LastHeldToolId==Id)
        {
            LastHeldToolId=0;
            ToolVel=FVector2D::ZeroVector;
        }
        // Subtle plunger depression feedback while dispensing thermal paste / BGA solder dots.
        if (Id==3 && Tool)
        {
            const auto& ToolParts=Tool->GetAttachChildren();
            if (ToolParts.Num()>=1)
            {
                if (auto* PlungerPart=Cast<USceneComponent>(ToolParts[0]))
                    PlungerPart->SetRelativeLocation(FVector(0.,0.,-1.35*FMath::Clamp(SyringePlungerPress,0.f,1.f)));
            }
        }
        // Pulse warm orange-red heating coil glow inside the hot-air nozzle while actively heating.
        if (Id==1 && Tool)
        {
            const float HeatGlow=(bReflowHeatActive && ReflowLiveTempC>75.f)
                ? FMath::Clamp((ReflowLiveTempC-75.f)/160.f,0.f,1.f)*9.0f : 0.f;
            const auto& ToolParts=Tool->GetAttachChildren();
            if (ToolParts.Num()>0)
            {
                if (auto* CoilMesh=Cast<UMeshComponent>(ToolParts.Last()))
                    if (auto* CoilMat=Cast<UMaterialInstanceDynamic>(CoilMesh->GetMaterial(0)))
                        CoilMat->SetScalarParameterValue(TEXT("Emission"),HeatGlow);
            }
        }
        // The PH1 is the full 17.7 cm Blender export from dock to screw.
        const double Factor=Id==1 ? .77 : Id==5 && !Held ? .74 : 1.;
        const double Radius=Id==2 ? .18 : Id==1 ? 1.86 : Id==3 ? 1.11 : Id==4 ? 1.28 : .72;
        const double Height=Held ? LabCenter.Z+10. : BenchMatZ+Radius*Factor+.045;
        const FVector UseEye = Held ? Eye : BaseEye;
        const FQuat UseLens = Held ? Lens : BaseLens;
        const double UseFocal = Held ? Focal : BaseFocal;
        const FVector Ray=UseLens.RotateVector({UseFocal,Pixel.X-800.,450.-Pixel.Y});
        if (Ray.Z>=-.001) continue;
        const FVector Hover=UseEye+Ray*((Height-UseEye.Z)/Ray.Z);
        const FVector Aim=Held ? ContactPoint(UseEye,Ray,Hover,Id,
            Id==3 ? (StencilSyringe ? bToolHeld : bHadPrevPasteUV) : Id==1 && bReflowHeatActive) : Hover;
        const FQuat BaseFacing=Plug || Id==2 ? Bay : Bay*FRotator(0.,Held ? 0. : 90.,Held ? 52. : 90.).Quaternion();
        FQuat Facing=Held && !Plug ? BaseFacing*VelTilt.Quaternion() : BaseFacing;
        if(Held && !Plug && Board)
        {
            const FVector Axis=Facing.GetUpVector();
            const FVector Normal=Board->GetUpVector();
            const double Dot=Axis|Normal;
            if(Dot<.41)
                Facing=FQuat::FindBetweenNormals(Axis,(Axis+Normal*(.46-Dot)).GetSafeNormal())*Facing;
        }
        const FVector Centre=Plug ? FVector(Id==5 ? -1.64 : 1.64,0.,0.) :
            FVector(Id==1 ? -1.33 : 0.,0.,Id==4 ? 8.85 : Id==3 ? 4.4 : 6.);
        FVector Tip=Held || Id==2 ? Aim : Aim-Facing.RotateVector(Centre*Factor);
        double Unit=Factor,GripYaw=0.,GripPressure=Plug ? 0. : Id==3 ? double(SyringePlungerPress) : double(ToolCharge);
        if(Held && Id==2 && Board)
        {
            // Roll the pad into the same plane as the chip and turn it
            // crosswise for the side banks. The contact point stays put.
            const FTransform& PadFrame39=Board->GetComponentTransform();
            const FVector OnBoard39=PadFrame39.InverseTransformPosition(Tip);
            double Nearest39=1.e9;
            int32 PadBank39=INDEX_NONE;
            for (int32 Bank=0; Bank<Sim.ChipsFitted(); ++Bank)
            {
                const double Distance39=(OnBoard39-MemoryPad(Bank)-FVector(0.,0.,.595)).SizeSquared();
                if(Distance39<Nearest39) { Nearest39=Distance39; PadBank39=Bank; }
            }
            if(PadBank39!=INDEX_NONE)
            {
                const double Align39=1.-FMath::SmoothStep(.38,3.2,Nearest39);
                const FQuat PadRotation39=PadFrame39.GetRotation()*FRotator(0.,PadBank39>=4 ? 90. : 0.,0.).Quaternion();
                Facing=FQuat::Slerp(Facing,PadRotation39,Align39);
                Unit=FMath::Lerp(Unit,PadFrame39.GetScale3D().X,Align39);
                GripPressure=.24+.65*Align39;
            }
        }
        if(Held && (Id==4 || Plug) && Pivot && Board)
        {
            // Use the input's projected hit rectangles, then close the last
            // few centimetres on the physical screw/plug axis. No time gate.
            const FTransform& Frame=Plug ? Board->GetComponentTransform() : Pivot->GetComponentTransform();
            FVector Ready=FVector::ZeroVector;
            double Best=1.e9;
            const auto Candidate=[&](FVector Seat,FVector StandOff)
            {
                const FVector2D Offset=Pixel-ProjectContact(Frame.TransformPosition(Seat));
                const double Dist=FMath::Max(FMath::Abs(Offset.X),FMath::Abs(Offset.Y));
                if(Dist>=Best) return;
                Best=Dist;
                Ready=Frame.TransformPosition(Seat+StandOff);
            };
            if(Plug)
            {
                if(Id==6) Candidate({6.45,5.78,1.01},{3.8,0.,0.});
                else Candidate({-5.91,-3.32,.43},{-4.2,0.,0.});
            }
            // Keep the bit directly over a just-tightened head until the
            // pointer leaves it. Only the controller can start another turn.
            else for(int32 Slot=0;Slot<4;++Slot)
            {
                const int32 Screw=(ScrewOrder[LayoutIndex]>>(2*Slot))&3;
                const double Spring=Slot<ScrewCount[LayoutIndex] ? 0. : .26;
                Candidate(ScrewPosition(Screw),{0.,0.,Spring+.42});
            }
            const double HitRadius=Plug ? 48. : 27.;
            const double Lock=1.-FMath::SmoothStep(HitRadius,HitRadius+(Plug ? 106. : 72.),Best);
            if(Lock>0.)
            {
                Tip=FMath::Lerp(Tip,Ready,Lock);
                Facing=FQuat::Slerp(Facing,Frame.GetRotation(),Lock);
                Unit=FMath::Lerp(Unit,Frame.GetScale3D().X,Lock);
            }
            if(Plug) GripPressure=.48*Lock;
            else
            {
                GripYaw=-51.-FMath::UnwindDegrees(double(Turn))*Lock;
                GripPressure=.55*Lock;
            }
        }
        const FTransform Pose(Facing,Tip,FVector(Unit));
        const bool Moved=!Tool->GetComponentTransform().Equals(Pose,1.e-6);
        if (Moved) Tool->SetWorldTransform(Pose);
        if (Plug)
        {
            AnyLooseLead=true;
            if (Moved || !Tool->IsVisible() || !PickupLead || !PickupLead->IsVisible() ||
                !PickupLead->IsMeshSectionVisible(Id-5))
                UpdatePickupLead(Pose,Id==6);
        }
        if (!Tool->IsVisible()) Tool->SetVisibility(true,true);
        // On pickup, slide the glove up to the plunger from the rear of the
        // barrel. Do not delay a stroke or move its nozzle off the die.
        double Reach40=0.;
        if(Id==3 && Held && !StencilSyringe && !bReducedMotion)
        {
            const double Now40=GetWorld()->GetTimeSeconds();
            if(SyringeGripAt40<0.) SyringeGripAt40=Now40;
            Reach40=5.8*(1.-FMath::SmoothStep(0.,.24,Now40-SyringeGripAt40));
        }
        if(Plug) BenchProps::HoldCable(Tool.Get(),Surface.Get(),Id==6,Held,bReducedMotion ? 0. : GripPressure);
        else BenchProps::PrecisionGrip(Tool.Get(),Id,Surface.Get(),Held,
            bReducedMotion ? 0. : GripPressure,false,GripYaw,Reach40,VelTilt);
    }
    if (!AnyLooseLead && PickupLead && PickupLead->IsVisible()) PickupLead->SetVisibility(false);

    // Swap held syringe to white cotton Isopropyl Alcohol Q-Tip prop when Alcohol Eraser mode is active.
    const int32 ActiveLayout=Sim.GetOrder().Lab.Selection();
    const bool ShowQtip=(Kind==3 && bAlcoholEraser && PreparingBoard() && Prep[ActiveLayout]==2);
    if (ShowQtip)
    {
        if (!AlcoholSwabProp)
        {
            AlcoholSwabProp=MakeLayer(Office,Office->GetRootComponent());
            VectraHardware::FHardware Hardware{Surface.Get()};
            BenchProps::Build(AlcoholSwabProp,7,Hardware);
        }
        const FVector2D Pixel=bToolHeld ? At : FVector2D(ToolDocks[3].X,ToolDocks[3].Y);
        const double Height=bToolHeld ? LabCenter.Z+10. : BenchMatZ+0.42;
        const FVector UseEye = bToolHeld ? Eye : BaseEye;
        const FQuat UseLens = bToolHeld ? Lens : BaseLens;
        const double UseFocal = bToolHeld ? Focal : BaseFocal;
        const FVector Ray=UseLens.RotateVector({UseFocal,Pixel.X-800.,450.-Pixel.Y});
        if (Ray.Z<-.001)
        {
            const FVector Hover=UseEye+Ray*((Height-UseEye.Z)/Ray.Z);
            const FVector Aim=bToolHeld ? ContactPoint(UseEye,Ray,Hover,7,bHadPrevPasteUV) : Hover;
            const double Wipe39=bToolHeld && !bReducedMotion && bHadPrevPasteUV ? 3.5*FMath::Sin(GetWorld()->GetTimeSeconds()*13.) : 0.;
            const FQuat Facing=Bay*FRotator(Wipe39,bToolHeld ? 0. : 90.,bToolHeld ? 48. : 90.).Quaternion();
            const FTransform Pose(Facing,Aim,FVector(1.0));
            if (!AlcoholSwabProp->GetComponentTransform().Equals(Pose,1.e-6)) AlcoholSwabProp->SetWorldTransform(Pose);
            if (!AlcoholSwabProp->IsVisible()) AlcoholSwabProp->SetVisibility(true,true);
            BenchProps::PrecisionGrip(AlcoholSwabProp.Get(),7,Surface.Get(),bToolHeld,
                bReducedMotion || !bHadPrevPasteUV ? 0. : .68);
        }
    }
    else if (AlcoholSwabProp && AlcoholSwabProp->IsVisible())
    {
        AlcoholSwabProp->SetVisibility(false,true);
    }
}
