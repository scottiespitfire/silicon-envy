#pragma once

#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UStaticMesh;
class UMaterialInterface;

namespace Vectra
{
    struct FInWorldTime;

    struct FYardWind
    {
        void Bind(AActor* Rig);
        void Update(const FInWorldTime& Time,bool ReducedMotion);

    private:
        struct FGroup
        {
            TWeakObjectPtr<USceneComponent> Mesh;
            int32 Profile;
            bool HasPose=false;
        };
        TArray<FGroup> Groups;
        int64 LastFrame=-1;
    };

    void PlantYard(AActor* Rig, UStaticMesh* Cube, UStaticMesh* Cylinder, UStaticMesh* Sphere, UMaterialInterface* Paint);
}
