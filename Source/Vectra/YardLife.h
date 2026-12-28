#pragma once

#include "CoreMinimal.h"

class AActor;
class UStaticMesh;
class UMaterialInterface;

namespace Vectra
{
    struct FInWorldTime;
    struct FYardScene;

    struct FYardLife
    {
        void Setup(AActor* Office, UStaticMesh* Cube, UStaticMesh* Cylinder, UStaticMesh* Sphere, UMaterialInterface* Paint);
        void SetFidelity(int Stage,int Atmosphere,int Shadows);
        void Update(const FInWorldTime& Time,bool ReducedMotion=true);
        void Footfall(FVector Foot,FVector Forward,int32 StepIndex,const FInWorldTime& Time);

    private:
        TSharedPtr<FYardScene> Scene;
    };
}
