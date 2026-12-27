// Keep finish changes on the visit actor. Never edit the shared material.
namespace Vectra
{
    inline void ShowSaveIssue45(UCanvas* C)
    {
        using namespace VectraUI;
        const float Scale45=FMath::Min(C->SizeX/1600.f,C->SizeY/900.f);
        const FStudioUI Banner45(C,C->SizeX*.5f-800*Scale45,C->SizeY*.5f-450*Scale45,Scale45);
        Banner45.Chip(355,4,890,38,StudioInk,6);
        Banner45.Type(TEXT("Progress not saved    /    Retrying before you make another change"),800,23,19,
            Swatch(0xFFC37A),600,.5f,850);
    }

    inline void SetGarageFinish45(AActor* Garage,uint8 Style)
    {
        if(!Garage || !Garage->GetRootComponent()) return;
        auto* Root=Garage->GetRootComponent();
        const FName Applied(TEXT("GarageFinish45"),int(Style)+1);
        if(Root->ComponentHasTag(Applied)) return;
        const FLinearColor Slabs[]={{.193f,.195f,.187f},{.084f,.107f,.126f},{.315f,.245f,.168f}};
        const FLinearColor Bands[]={{.065f,.139f,.147f},{.039f,.101f,.297f},{.276f,.067f,.037f}};
        const auto Tint45=[Garage](FName Tag,FLinearColor Tint)
        {
            for(auto* Part:Garage->GetComponentsByTag(UProceduralMeshComponent::StaticClass(),Tag))
                if(auto* Finish=Cast<UMaterialInstanceDynamic>(CastChecked<UProceduralMeshComponent>(Part)->GetMaterial(0)))
                    Finish->SetVectorParameterValue(TEXT("Color"),Tint);
        };
        Tint45(TEXT("GarageFloor45"),Slabs[FMath::Min<int>(Style&3,2)]);
        Tint45(TEXT("GarageBand45"),Bands[FMath::Min<int>((Style>>2)&3,2)]);
        for(auto* Part:Garage->GetComponentsByTag(USceneComponent::StaticClass(),TEXT("GarageStock45")))
            CastChecked<USceneComponent>(Part)->SetRelativeLocation(FVector(FGaragePlan44::CartX((Style>>4)&3),306.,0.));
        Root->ComponentTags.RemoveAll([Applied](const FName& T){return T.GetComparisonIndex()==Applied.GetComparisonIndex();});
        Root->ComponentTags.Add(Applied);
    }
}

void AVectraLab::UpdateFloorMix45()
{
    using FLine=Vectra::FLine45;
    const bool Audible=bAtGarage44 && !bTitle && !bSettings && !bMuted && (!bAutomated || bRouteAudio);
    if(!Audible && !FloorMotor45)
    {
        GarageLastStage45=GarageLastContact45=INDEX_NONE;
        return;
    }
    const auto& Lot45=Mode->Simulation.Line45();
    const double Time45=Mode->Simulation.ElapsedSeconds();
    const int Stage45=Audible ? Lot45.Stage(Time45) : INDEX_NONE;
    const FVector Origin45=AWorkshopPawn::GarageOrigin44();
    const FVector Test45=Origin45+FVector(420.,165.,115.);
    const FVector Assembly45=Origin45+FVector(420.,-165.,108.);
    const FVector Shipping45=Origin45+FVector(-110.,300.,97.);
    const bool Testing45=Stage45==FLine::Testing;
    if(Testing45 || FloorMotor45)
    {
        UAudioComponent* Voice=FloorMotor45.Get();
        const double Progress45=Testing45 ? 1.-Lot45.Left(Time45)/Lot45.TestSeconds() : 0.;
        const float Demand45=float(FMath::Sin(PI*Progress45));
        Vectra::UpdateBenchFan(GetWorld(),Voice,Test45,Testing45 ? 820.f+1380.f*Demand45 : 0.f,
            Testing45 ? 17.f+80.f*Demand45 : 0.f);
        FloorMotor45=Voice;
    }
    // Sample the current phase, never replay missed contacts after time skips or re-entry.
    if(Audible && GarageLastStage45!=INDEX_NONE && GarageLastStage45!=Stage45)
    {
        if(Stage45==FLine::Assembling) Vectra::PlayFixture(GetWorld(),TEXT("Latch"),Assembly45,.17f,.91f);
        if(Testing45 || Stage45==FLine::Tested) Vectra::PlayFixture(GetWorld(),TEXT("Switch"),Test45,.15f,Testing45 ? 1.09f : .87f);
        if(Stage45==FLine::Shipping) Vectra::PlayFixture(GetWorld(),TEXT("BoxThud1"),Shipping45,.21f);
    }
    const int Contact45=Stage45==FLine::Assembling ?
        FMath::FloorToInt((Lot45.AssemblySeconds()-Lot45.Left(Time45))/((Lot45.Tools&4) ? .86 : 1.36)) : INDEX_NONE;
    if(Contact45>0 && GarageLastContact45>=0 && Contact45==GarageLastContact45+1)
    {
        const bool Jig45=(Contact45&1)!=0;
        Vectra::PlayFixture(GetWorld(),Jig45 ? TEXT("Latch") : TEXT("Switch"),Assembly45,
            Jig45 ? .115f : .14f,.88f+.055f*(Contact45%5));
    }
    GarageLastContact45=Contact45;
    GarageLastStage45=Stage45;
}
