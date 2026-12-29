#include "CoreMinimal.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS && defined(VECTRA_SITES_LAB) && VECTRA_SITES_LAB
#include "Misc/AutomationTest.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "UObject/Package.h"
#include "WorldPartition/WorldPartitionStreamingSource.h"
#include "Data/PCGPointArrayData.h"
#include "MassEntityManager.h"
#include "MassEntityManagerStorage.h"
#include "GarageRoute49.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSitePreflight54,"SiliconEnvy.Expansion.Garage",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::EngineFilter)
bool FSitePreflight54::RunTest(const FString&)
{
    using Route = Vectra::FGarageRoute49;
    // Check actual engine classes. Do not convert procedural components or modify packages.
    auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
    Registry.WaitForCompletion();
    TArray<FAssetData> Assets;
    Registry.GetAssetsByClass(UStaticMesh::StaticClass()->GetClassPathName(),Assets,true);
    int32 Candidates=0;
    for(const auto& Item:Assets)
        if(Item.PackageName.ToString().StartsWith(TEXT("/Game/"))) ++Candidates;
    AddInfo(FString::Printf(TEXT("Nanite preflight: %d project static meshes"),Candidates));

    FWorldPartitionStreamingSource Approach;
    Approach.Location=FVector(Route::Yard,Route::CenterY,0.);
    const FBox Bounds=Approach.CalcBounds(1400.f,NAME_None);
    TestTrue(TEXT("Garage origin inside prefetch bounds"),Bounds.IsInside(FVector(Route::CenterX,Route::CenterY,0.)));
    TestFalse(TEXT("Distant site outside prefetch bounds"),Bounds.IsInside(Approach.Location+FVector(1700.,0.,0.)));

    auto* Points=NewObject<UPCGPointArrayData>();
    Points->SetNumPoints(31*51);
    auto Transforms=Points->GetTransformValueRange();
    int32 N=0;
    for(int32 X=0;X<=300;X+=10)
        for(int32 Y=-250;Y<=250;Y+=10)
            Transforms[N++]=FTransform(FVector(Route::Yard+X,Route::CenterY+Y,0.));
    int32 Excluded=0;
    for(int32 I=0;I<Points->GetNumPoints();++I)
        if(FMath::Abs(Points->GetTransform(I).GetLocation().Y-Route::CenterY)<=Route::Mouth+65.) ++Excluded;
    TestEqual(TEXT("Keep scatter out of accessible garage route"),Excluded,961);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMassBackground54,"SiliconEnvy.Expansion.Mass",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::EngineFilter)
bool FMassBackground54::RunTest(const FString&)
{
    auto Manager=MakeShared<FMassEntityManager>(GetTransientPackage());
    FMassEntityManagerStorageInitParams Options(TInPlaceType<FMassEntityManager_InitParams_Concurrent>{});
    Manager->Initialize(Options);
    Manager->PostInitialize();
    TArray<FMassEntityHandle> Shift;
    for (int32 I=0;I<128;++I) Shift.Add(Manager->ReserveEntity());
    for (const auto Handle:Shift)
    {
        TestTrue(TEXT("Valid background worker reservation"),Manager->IsEntityValid(Handle));
        Manager->ReleaseReservedEntity(Handle);
        TestFalse(TEXT("Released worker cannot be reused by stale handle"),Manager->IsEntityValid(Handle));
    }
    Manager->Deinitialize();
    return true;
}
#endif
