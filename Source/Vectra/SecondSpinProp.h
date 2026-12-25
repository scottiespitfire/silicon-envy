#pragma once

#include "CoreMinimal.h"

class AActor;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UProceduralMeshComponent;

namespace Vectra
{
    // Both forms use a support-plane pivot in the office's local space.
    // The owning room retains the components even when a save is unloaded.
    struct FSecondSpinProp
    {
        void Update(AActor* Office,int32 Style,bool Box,bool Lit,const FTransform& LocalPose);
        void Reset();

    private:
        TWeakObjectPtr<UProceduralMeshComponent> Body;
        TWeakObjectPtr<UPointLightComponent> Light;
        TWeakObjectPtr<UMaterialInstanceDynamic> Shade;
        TWeakObjectPtr<UMaterialInstanceDynamic> Bulb;
        int32 Model=0;
        bool Powered=false;
    };
}
