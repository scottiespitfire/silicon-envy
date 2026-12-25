// The working end is the origin. Hand tools run along local +Z, plugs use
// the seated harness axes. None of these components belong to the card.
namespace BenchProps
{
    void Build(USceneComponent* Root,int32 Kind,VectraHardware::FHardware& Hardware)
    {
        if (Kind==2)
        {
            VectraHardware::FMetalwork Sheet, Film, Tab;
            Sheet.Housing({}, {1.62,2.22,.13},.105);
            Film.Housing({0.,0.,.072},{1.56,2.16,.025},.09);
            Tab.Housing({0.,1.17,.097},{.57,.39,.04},.05);
            Hardware.Finish(Root,Sheet,{.04f,.32f,.36f},.75f,0.f);
            Hardware.Finish(Root,Film,{.16f,.68f,.66f},.54f,0.f);
            Hardware.Finish(Root,Tab,{.64f,.91f,.90f},.4f,0.f);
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
            // Recessed hot-air nozzle, shielding collar and ribbed intake.
            Steel.Revolve({},{{.72,1.75},{.72,0.},{.84,0.},{.89,.12},{.89,2.54},
                {1.24,2.71},{1.24,3.42},{1.45,3.54}},32);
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
            // Same tip, lime band and black label as the dispensing stroke.
            Steel.Revolve({},{{.058,0.},{.12,1.04},{.25,1.12},{.25,1.49},
                {.61,1.6},{.66,1.7},{.66,5.86},{1.09,5.86},{1.11,6.1},{0.,6.1}},32);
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
            Hardware.Finish(Root,Shell,Heat ? FLinearColor(.73f,.092f,.018f) : Hardware.Graphite,.43f,.06f);
        Hardware.Finish(Root,Trim,{.47f,.875f,.036f},.46f,.04f);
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
        const FVector2D Pixel=Held ? At : FVector2D(Dock.X,Dock.Y);
        const double Factor=Id==4 ? .705 : Id==1 ? .77 : Id==5 && !Held ? .74 : 1.;
        const double Radius=Id==2 ? .067 : Id==1 ? 1.86 : Id==3 ? 1.11 : Id==4 ? 1.28 : .72;
        const double Height=Held ? LabCenter.Z+10. : BenchMatZ+Radius*Factor+.045;
        const FVector Ray=Lens.RotateVector({Focal,Pixel.X-800.,450.-Pixel.Y});
        if (Ray.Z>=-.001) continue;
        const FVector Aim=Eye+Ray*((Height-Eye.Z)/Ray.Z);
        const FQuat Facing=Plug || Id==2 ? Bay : Bay*FRotator(0.,Held ? 0. : 90.,Held ? 52. : 90.).Quaternion();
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
