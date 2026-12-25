// The working end is the origin. Hand tools run along local +Z, plugs use
// the seated harness axes. None of these components belong to the card.
namespace BenchProps
{
    void Build(USceneComponent* Root,int32 Kind,VectraHardware::FHardware& Hardware)
    {
        if (Kind==2)
        {
            // Precision ESD angled stainless tweezers gripping a matte sky-blue silicone thermal pad.
            VectraHardware::FMetalwork Pad, Liner, Tweezer, Grip;
            Pad.Housing({}, {1.82,1.82,.14},.06);
            Liner.Housing({0.,0.,.082},{1.74,1.74,.014},.04);
            // Twin angled stainless tweezer arms converging onto the pad edge
            Tweezer.Tube({{0.25,0.22,0.06},{0.55,0.28,1.8},{1.05,0.34,5.4},{1.35,0.12,8.6}},0.12,FVector::RightVector,12);
            Tweezer.Tube({{0.25,-0.22,0.06},{0.55,-0.28,1.8},{1.05,-0.34,5.4},{1.35,-0.12,8.6}},0.12,FVector::RightVector,12);
            Tweezer.Housing({1.35,0.,8.75},{.26,.46,.55},.08);
            Grip.Housing({1.12,0.,5.6},{.36,.82,2.4},.08);
            Hardware.Finish(Root,Pad,{.28f,.56f,.84f},.88f,0.f);
            Hardware.Finish(Root,Liner,{.78f,.88f,.95f},.48f,0.f);
            Hardware.Finish(Root,Tweezer,Hardware.Aluminium,.22f,.86f);
            Hardware.Finish(Root,Grip,Hardware.Carbon,.58f,.05f);
            return;
        }
        if (Kind==4)
        {
            Hardware.Driver(Root);
            return;
        }
        VectraHardware::FMetalwork Rubber,Steel,Shell,Trim;
        const bool Heat=Kind==1;
        if (Heat)
        {
            // Refined tapered hot-air rework wand nozzle, air-concentrator collar, orange body & ribbed intake.
            Steel.Revolve({},{{.38,0.},{.52,0.},{.68,1.15},{.74,1.95},{.89,2.54},
                {1.24,2.71},{1.24,3.42},{1.45,3.54}},32);
            // Glowing inner heating element ring inside the nozzle tip
            Trim.Revolve({},{{0.,.22},{.36,.22},{.36,.65},{0.,.65}},24);
            Rubber.Revolve({},{{0.,1.74},{.73,1.74},{.73,2.2}},28);
            Rubber.Revolve({},{{1.19,3.04},{1.55,3.36},{1.72,3.79},{1.78,4.1},
                {1.78,10.31},{1.67,11.61},{1.44,12.05},{0.,12.05}},32);
            Shell.Revolve({},{{1.76,4.02},{1.86,4.32},{1.86,9.52},{1.76,9.89}},36);
            for (int32 I=0; I<5; ++I)
            {
                const double Z=9.95+.36*I;
                Shell.Revolve({},{{1.63,Z},{1.82,Z+.05},{1.82,Z+.18},{1.63,Z+.23}},32);
            }
            Rubber.Tube({{-1.,0.,8.39},{-2.,0.,8.46},{-3.,0.,8.72},{-3.96,0.,9.47},
                {-4.24,0.,9.61}},.94,FVector::RightVector,24);
            Rubber.Housing({-4.24,0.,9.65},{.58,2.06,2.52},.24);
            Trim.Housing({-2.66,0.,7.6},{1.34,1.21,.66},.2);
            Rubber.Housing({0.,-1.85,6.06},{1.07,.11,2.44},.05);
            Steel.Block({0.,-1.92,6.06},{.36,.03,1.83});
            Trim.Block({0.,-1.95,6.56},{.43,.07,.53});
        }
        else if (Kind==3)
        {
            // Calibrated thermal paste / liquid-metal syringe + precision cotton/foam applicator swab tip.
            Steel.Revolve({},{{.045,0.},{.085,0.},{.12,1.04},{.25,1.12},{.25,1.49},
                {.61,1.6},{.66,1.7},{.66,5.86},{1.09,5.86},{1.11,6.1},{0.,6.1}},32);
            // Precision applicator swab bud at the working tip
            Shell.Revolve({},{{0.,0.},{.22,.08},{.26,.34},{.14,.62},{0.,.62}},20);
            Rubber.Revolve({},{{.16,.98},{.31,1.06},{.31,1.49},{.25,1.55}},24);
            Rubber.Revolve({},{{.66,2.24},{.68,2.26},{.68,5.06},{.66,5.08}},32);
            Trim.Revolve({},{{.69,2.29},{.69,2.54}},32);
            Rubber.Revolve({},{{.39,6.09},{.39,8.49},{.88,8.51},{.93,8.6},{.93,8.76},{0.,8.81}},32);
            for (int32 I=0; I<11; ++I)
                Steel.Block({0.,-.683,2.79+.2*I},{I%5==0 ? .65 : .32,.021,.056});
        }
        else
        {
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
            if (Aux) Steel.Housing({D*1.64,0.,.886},{1.76,.72,.14},.1);
            Trim.Block({D*2.63,0.,.73},{.27,1.65,.11});
            for (int32 J=0; J<4; ++J)
                Shell.Block({D*(3.06+.23*J),0.,0.},{.15,1.13-.08*J,1.03-.06*J});
        }
        Hardware.Finish(Root,Rubber,Hardware.Carbon,.54f,.03f);
        Hardware.Finish(Root,Steel,Hardware.Aluminium,.31f,.71f);
        if (!Shell.Points.IsEmpty())
            Hardware.Finish(Root,Shell,Heat ? FLinearColor(.88f,.24f,.03f) : (Kind==3 ? FLinearColor(.88f,.91f,.95f) : Hardware.Graphite),Heat ? .40f : (Kind==3 ? .20f : .43f),Kind==3 ? .75f : .06f);
        Hardware.Finish(Root,Trim,Heat ? FLinearColor(1.f,.42f,.05f) : FLinearColor(.47f,.875f,.036f),.42f,.08f);
    }
}

void AVectraLab::ShowBenchTool(int32 Kind,FVector2D At)
{
#include "BenchDocks.inl"
    const bool AtTable=View==EView::Lab && !bTitle && !bSettings && !bBenchGuide &&
        Mode && Office && Surface && ViewCamera;
    if (!AtTable)
    {
        for (auto& Tool:BenchPickups)
            if (Tool && Tool->IsVisible()) Tool->SetVisibility(false,true);
        if (PickupLead && PickupLead->IsVisible()) PickupLead->SetVisibility(false);
        return;
    }

    const auto& Sim=Mode->Simulation;
    const auto& Gear=Sim.Equipment();
    const bool AuxSeated=bRigConnected && Sim.GetOrder().Lab.Board().PowerWatts>75;
    const FQuat Bay=Home.BayTurn();
    const FVector Eye=ViewCamera->GetActorLocation();
    const FQuat Lens=ViewCamera->GetActorQuat();
    const double Focal=800./FMath::Tan(FMath::DegreesToRadians(double(ViewCamera->GetCameraComponent()->FieldOfView)*.5));
    if (BenchPickups.IsEmpty()) BenchPickups.SetNum(UE_ARRAY_COUNT(ToolDocks));
    bool AnyLooseLead=false;
    for (int32 Id:{1,2,3,4,5,6})
    {
        auto& Tool=BenchPickups[Id];
        // A parked model and a tool working on the board are the same item.
        // Slot-only cards leave the unused power cable on the mat.
        const bool Plug=Id>=5;
        const int32 Item=Id==2 ? Vectra::EquipPaste : Id==1 ? Vectra::EquipHeatGun : Id==3 ? Vectra::EquipPaste :
            Id==4 ? Vectra::EquipDriver : Vectra::EquipComputer;
        const bool Seated=Id==5 ? bRigConnected || bRiserSeated : Id==6 && AuxSeated;
        const bool Working=(Id==4 && DriverStart>=0.) ||
            (Id==1 && ReflowHead && ReflowHead->IsVisible()) ||
            (Id==3 && PasteTool && PasteTool->IsVisible());
        const int32 LayoutIndex=Sim.GetOrder().Lab.Selection();
        const bool PadReady=Id==2 && PreparingBoard() && Prep[LayoutIndex]==1 &&
            Sim.ChipsFitted()>PlacedPads[LayoutIndex].Count() && Gear.Mask!=Vectra::EquipmentLegacy;
        if (Working || Seated || (Id==2 ? !PadReady : !Gear.Has(Item)))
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

        const bool Held=Id==Kind && (Id==4 ? bDriverPicked : bToolHeld);
        const auto& Dock=ToolDocks[Id];
        FVector2D Pixel=Held ? At : FVector2D(Dock.X,Dock.Y);
        FRotator VelTilt=FRotator::ZeroRotator;
        if (Held && !Plug)
        {
            const float ToolDt=GetWorld() ? FMath::Clamp(GetWorld()->GetDeltaSeconds(),0.001f,0.05f) : 0.016f;
            if (LastHeldToolId!=Id || bReducedMotion)
            {
                ToolSmoothedPixel=At;
                ToolVel=FVector2D::ZeroVector;
                LastHeldToolId=Id;
            }
            else
            {
                const FVector2D Prev=ToolSmoothedPixel;
                ToolSmoothedPixel=FMath::Vector2DInterpTo(ToolSmoothedPixel,At,ToolDt,18.f);
                const FVector2D RawVel=(ToolSmoothedPixel-Prev)/ToolDt;
                ToolVel=FMath::Vector2DInterpTo(ToolVel,RawVel,ToolDt,12.f);
            }
            Pixel=ToolSmoothedPixel;
            VelTilt=FRotator(
                FMath::Clamp(-float(ToolVel.Y)*0.014f,-14.f,14.f),
                0.f,
                FMath::Clamp(float(ToolVel.X)*0.016f,-16.f,16.f));
        }
        else if (!Held && LastHeldToolId==Id)
        {
            LastHeldToolId=0;
            ToolVel=FVector2D::ZeroVector;
        }
        // Tint the swab tip crisp icy-blue when Alcohol Q-Tip Eraser mode is active.
        if (Id==3 && Tool)
        {
            const auto& ToolParts=Tool->GetAttachChildren();
            if (ToolParts.Num()>=3)
            {
                if (auto* BudMesh=Cast<UMeshComponent>(ToolParts[2]))
                    if (auto* BudMat=Cast<UMaterialInstanceDynamic>(BudMesh->GetMaterial(0)))
                    {
                        BudMat->SetVectorParameterValue(TEXT("Color"), bAlcoholEraser ? FLinearColor(.52f,.94f,1.f) : FLinearColor(.88f,.91f,.95f));
                        BudMat->SetScalarParameterValue(TEXT("Emission"), bAlcoholEraser ? 1.8f : 0.f);
                    }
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
        const double Factor=Id==4 ? .705 : Id==1 ? .77 : Id==5 && !Held ? .74 : 1.;
        const double Radius=Id==2 ? .067 : Id==1 ? 1.86 : Id==3 ? 1.11 : Id==4 ? 1.28 : .72;
        const double Height=Held ? LabCenter.Z+10. : BenchMatZ+Radius*Factor+.045;
        const FVector Ray=Lens.RotateVector({Focal,Pixel.X-800.,450.-Pixel.Y});
        if (Ray.Z>=-.001) continue;
        const FVector Aim=Eye+Ray*((Height-Eye.Z)/Ray.Z);
        const FQuat BaseFacing=Plug || Id==2 ? Bay : Bay*FRotator(0.,Held ? 0. : 90.,Held ? 52. : 90.).Quaternion();
        const FQuat Facing=Held && !Plug ? BaseFacing*VelTilt.Quaternion() : BaseFacing;
        const FVector Centre=Plug ? FVector(Id==5 ? -1.64 : 1.64,0.,0.) :
            FVector(Id==1 ? -1.33 : 0.,0.,Id==4 ? 8.85 : Id==3 ? 4.4 : 6.);
        const FVector Tip=Held || Id==2 ? Aim : Aim-Facing.RotateVector(Centre*Factor);
        const FTransform Pose(Facing,Tip,FVector(Factor));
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
    }
    if (!AnyLooseLead && PickupLead && PickupLead->IsVisible()) PickupLead->SetVisibility(false);
}
